// vesper-files: the one who does what the page Files (src/ui/files.c) asks for: copies, moves, deletes, makes a folder, gives a new name, lets a USB drive go. vesperd starts it as root (`files`), since a
// stick is laid out to be read and nothing else (system/bin/vesper-sticks): for as long as this writes to one it is made writable, and it is synced and only-read again before this ends, so that
// pulling a stick stays harmless all the rest of the time. Root believes nobody. What is to be done is read from <run>/files.job (src/files.h), and every path in it is walked from its place's root
// one folder at a time, no link followed and no other drive entered; what the console itself starts or runs from is refused (files_kept); what is read is read as the player would read it.
// A file is written beside its place under a name of its own, flushed, and only then given its name: a stick that is pulled leaves no half file under a whole one's name. A move to another drive
// takes the thing away only after its copy is whole and on the drive. It runs at the lowest priority there is: a game that is played meanwhile comes first.
//   <run>/files.status says how far it is; <run>/files.answer answers its questions; SIGTERM stops it where it is, tidily. Leaves with 0 done, 2 refused, 3 failed on the way, 4 stopped.
#define _GNU_SOURCE
#include "files.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <signal.h>
#include <stdarg.h>
#include <sys/file.h>
#include <sys/mount.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/syscall.h>
#include <sys/vfs.h>
#include <unistd.h>

static volatile sig_atomic_t stop; static void on_term(int s) { (void)s; stop = 1; }
static bool root, mounts; static uid_t uid; static gid_t gid;      // root: it may change who it is; mounts: sticks are laid out as on a console; uid, gid: whose the games and saves are
static void as(bool player) { if (!root) return; if (player ? setegid(gid) || seteuid(uid) : seteuid(0) || setegid(0)) _exit(70); }      // reading, and writing what the screens read, is done as the player: a link laid in the way leads root nowhere

// ---- saying how far it is ----
static struct { const char *op; char phase[12], name[300], ask[300], error[500]; long long n, of, bytes, ofbytes, left; int64_t at; } S = {.op = "", .phase = "counting"};
static void plain(char *o, size_t n, const char *s) { size_t i = 0; for (; *s && i + 1 < n; s++) o[i++] = (unsigned char)*s < 32 ? ' ' : *s; o[i] = 0; }      // (a name may hold a new line; a line of the status may not)
static void tell(bool now) {
  int64_t t = now_ms(); if (!now && t - S.at < 140) return; S.at = t; char b[2400], p[400], q[420]; int n = snprintf(b, sizeof b, "phase=%s\nop=%s\nn=%lld\nof=%lld\nbytes=%lld\nofbytes=%lld\nleft=%lld\nname=%s\nask=%s\nerror=%s\n", S.phase, S.op, S.n, S.of, S.bytes, S.ofbytes, S.left, S.name, S.ask, S.error);
  fmts(p, sizeof p, "%s/" FILES_STATUS, dir_run()); fmts(q, sizeof q, "%s.new", p); as(true); unlink(q); int f = open(q, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0644); if (f >= 0) { if (write(f, b, (size_t)n) == n) rename(q, p); close(f); } as(false);
}
static int fail(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static int fail(const char *fmt, ...) { char b[500]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (!*S.error) plain(S.error, sizeof S.error, b); return -1; }      // (the first thing that went wrong is the one that is said)
static const char *size_say(long long b, char *o, size_t n) { if (b < 1000000) snprintf(o, n, "%lld KB", (b + 999) / 1000); else if (b < 1000000000) snprintf(o, n, "%lld MB", b / 1000000); else snprintf(o, n, "%.1f GB", (double)b / 1e9); return o; }
static const char *why(int e) { return e == ENOSPC || e == EDQUOT ? "there is no more room" : e == EROFS ? "it can only be read" : e == EIO || e == ENODEV || e == ENXIO ? "the drive gives no answer: was it pulled out?" : e == EFBIG ? "it is larger than a drive of this kind can hold in one file" : e == EACCES || e == EPERM ? "it is not allowed" : e == ENAMETOOLONG || e == EINVAL || e == EILSEQ ? "the drive cannot hold that name" : e == ENOENT ? "it is not there any more" : strerror(e); }

// ---- a path, walked ----
typedef struct { int place, dir, nup; dev_t dev; ino_t up[66]; bool strict, fat; char root[300], rel[1300], name[256]; } At;      // dir: the folder it lies in, open; name: its own ("": the place's root); up: every folder on the way down; strict: a drive that holds fewer names; fat: and no file of 4 GB
static void leave_(At *a) { if (a->dir >= 0) close(a->dir); a->dir = -1; }
static bool reach(const char *path, At *a, bool into) {   // into: the path is a folder that something is to be put in; else a thing, and the folder it lies in is opened
  memset(a, 0, sizeof *a); a->dir = -1; const char *rel; a->place = files_place(path, a->root, sizeof a->root, &rel); if (a->place < 0 || strlen(rel) >= sizeof a->rel || strstr(rel, "//") || (*rel && rel[strlen(rel) - 1] == '/')) return false; strcpy(a->rel, rel);
  struct stat st, ab; as(true); int d = open(a->root, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC); if (d < 0 || fstat(d, &st)) { as(false); if (d >= 0) close(d); return false; } a->dev = st.st_dev; a->up[a->nup++] = st.st_ino;
  if (a->place == PL_USB && mounts && (stat(files_usb(), &ab) || ab.st_dev == st.st_dev)) { as(false); close(d); return false; }      // (a folder where a stick was is no stick)
  char w[1300]; strcpy(w, rel); for (char *c = w, *e; *c; c = e) { e = c + strcspn(c, "/"); bool last = !*e; if (*e) *e++ = 0; if (!strcmp(c, ".") || !strcmp(c, "..") || strlen(c) > 255) { as(false); close(d); return false; }
    if (last && !into) { strcpy(a->name, c); break; } int n = openat(d, c, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC); close(d); d = n; if (d < 0 || fstat(d, &st) || (a->place != PL_SYS && st.st_dev != a->dev) || a->nup > 64) { as(false); if (d >= 0) close(d); return false; } a->up[a->nup++] = st.st_ino; }
  as(false); struct statfs f; if (!fstatfs(d, &f)) { unsigned long t = (unsigned long)f.f_type; a->fat = t == 0x4d44; a->strict = a->fat || t == 0x2011BAB0ul || t == 0x7366746eul || t == 0x5346544eul || t == 0x65735546ul; } if (getenv("VV_DEV") && getenv("VV_STRICT") && a->place == PL_USB) a->strict = a->fat = true;      // (FAT, exFAT, NTFS by either of its drivers, or one that is reached through FUSE)
  a->dir = d; return true;
}
static const char *kept(const At *a, const char *name) { char r[1600]; snprintf(r, sizeof r, "%s%s%s", a->rel, *a->rel && *name && !*a->name ? "/" : "", !*a->name ? name : ""); return files_kept(a->place, r); }      // the thing itself (name ""), or what would be made in the folder

// ---- a drive made writable for as long as it is written to ----
static struct { char root[300]; unsigned long keep; } wet[6]; static int nwet, lock = -1;
static bool wet_(const At *a) {
  if (!mounts || (a->place != PL_USB && a->place != PL_CARD)) return true; for (int i = 0; i < nwet; i++) if (!strcmp(wet[i].root, a->root)) return true; struct statvfs v; if (statvfs(a->root, &v) || nwet == 6) return false; if (!(v.f_flag & ST_RDONLY)) return true;
  unsigned long k = (v.f_flag & ST_NOSUID ? MS_NOSUID : 0) | (v.f_flag & ST_NODEV ? MS_NODEV : 0) | (v.f_flag & ST_NOEXEC ? MS_NOEXEC : 0) | (v.f_flag & ST_NOATIME ? MS_NOATIME : 0) | (v.f_flag & ST_NODIRATIME ? MS_NODIRATIME : 0) | (v.f_flag & ST_RELATIME ? MS_RELATIME : 0);
  if (mount("", a->root, "", MS_REMOUNT | k, NULL)) { fail(a->place == PL_USB ? "This drive can only be read here: %s" : "The card's small part can only be read: %s", errno == EROFS || errno == EACCES ? "it is protected, or was not closed properly by the computer it was in" : strerror(errno)); return false; }
  snprintf(wet[nwet].root, 300, "%s", a->root); wet[nwet++].keep = k; return true;
}
static void dry(void) { for (int i = 0; i < nwet; i++) { int d = open(wet[i].root, O_RDONLY | O_DIRECTORY | O_CLOEXEC); if (d >= 0) { syncfs(d); close(d); } if (mount("", wet[i].root, "", MS_REMOUNT | MS_RDONLY | wet[i].keep, NULL)) vlog("%s stays writable: %s", wet[i].root, strerror(errno)); } nwet = 0; }
static void end(int code) __attribute__((noreturn));
static void end(int code) { if (stop && code) code = 4; snprintf(S.phase, sizeof S.phase, "%s", !code ? "done" : code == 4 ? "stopped" : "failed"); *S.ask = 0; dry(); tell(true); if (*S.error) vlog("%s", S.error); exit(code); }

// ---- counting beforehand ----
typedef struct { long long files, dirs, bytes, left; char bad[300]; const char *say; bool big; } Sum;
static DIR *list(int dir, const char *name, bool player, int *fd) { if (player) as(true); int d = openat(dir, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC); if (player) as(false); if (d < 0) return NULL; int e = dup(d); DIR *q = e >= 0 ? fdopendir(e) : NULL; if (!q) { if (e >= 0) close(e); close(d); return NULL; } *fd = d; return q; }
static bool scan(int dir, const char *name, dev_t dev, const At *to, Sum *s, int depth) {      // to: where it is to go, if anywhere: its names and sizes must fit there
  struct stat st; if (stop) return false; if (fstatat(dir, name, &st, AT_SYMLINK_NOFOLLOW)) { fail("%s: %s", name, why(errno)); return false; } if ((!S_ISREG(st.st_mode) && !S_ISDIR(st.st_mode)) || st.st_dev != dev || (to && files_part(name))) { s->left++; return true; }
  if (to && !s->say) { const char *w = files_name(name, to->strict); if (w) { s->say = w; plain(s->bad, sizeof s->bad, name); } else if (to->fat && S_ISREG(st.st_mode) && st.st_size >= 0xffffffffll) { s->big = true; plain(s->bad, sizeof s->bad, name); } }
  if (S_ISREG(st.st_mode)) { s->files++; s->bytes += st.st_size; return true; } s->dirs++; if (depth > 60) { fail("%s: its folders lie too deep in each other", name); return false; }
  int d; DIR *q = list(dir, name, true, &d); if (!q) { fail("%s: %s", name, why(errno)); return false; } bool ok = true; for (struct dirent *e; ok && (e = readdir(q));) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) ok = scan(d, e->d_name, dev, to, s, depth + 1); closedir(q); close(d); return ok;
}

// ---- taking away ----
static int rm_tree(int dir, const char *name, dev_t dev, int depth) {      // 0, or -1 with the reason said
  struct stat st; if (stop) return -1; if (fstatat(dir, name, &st, AT_SYMLINK_NOFOLLOW)) return errno == ENOENT ? 0 : fail("%s: %s", name, why(errno)); plain(S.name, sizeof S.name, name);
  if (!S_ISDIR(st.st_mode)) { if (unlinkat(dir, name, 0)) return fail("%s: %s", name, why(errno)); S.n++; tell(false); return 0; } if (st.st_dev != dev || depth > 60) return fail("%s: it is not a folder of this place", name);
  int d; DIR *q = list(dir, name, false, &d); if (!q) return fail("%s: %s", name, why(errno)); int r = 0; for (struct dirent *e; !r && (e = readdir(q));) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) r = rm_tree(d, e->d_name, dev, depth + 1); closedir(q); close(d);
  if (!r && unlinkat(dir, name, AT_REMOVEDIR)) r = fail("%s: %s", name, why(errno)); if (!r) { S.n++; tell(false); } return r;
}

// ---- putting there ----
static int seq_, slow;      // slow: so many thousandths of a second after each megabyte, for tests/files_test.py to stop it half way (on a desk only)
static int put_file(int sd, const char *sn, int dd, const char *dn, bool own) {
  static char buf[1 << 20]; struct stat st, dt; char tmp[80]; as(true); int in = openat(sd, sn, O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC); as(false); if (in < 0) return fail("%s: %s", sn, why(errno)); if (fstat(in, &st) || !S_ISREG(st.st_mode)) { close(in); S.left++; return 0; }
  snprintf(tmp, sizeof tmp, ".vesper-part-%d-%d", (int)getpid(), seq_++); int out = openat(dd, tmp, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0644); if (out < 0) { int e = errno; close(in); return fail("%s: %s", dn, why(e)); } plain(S.name, sizeof S.name, dn); int bad = 0;
  for (;;) { if (stop) { bad = EINTR; break; } ssize_t n = read(in, buf, sizeof buf); if (n < 0) { if (errno == EINTR) continue; bad = errno; break; } if (!n) break; for (ssize_t o = 0; o < n;) { ssize_t k = write(out, buf + o, (size_t)(n - o)); if (k < 0) { if (errno == EINTR && !stop) continue; bad = errno; break; } o += k; } if (bad) break; S.bytes += n; tell(false); if (slow) usleep((useconds_t)slow * 1000); }
  if (!bad) { struct timespec t[2] = {st.st_atim, st.st_mtim}; futimens(out, t); if (own && root && fchown(out, uid, gid)) { /* it is the player's all the same where that means nothing */ } if (fsync(out)) bad = errno; } close(in); if (close(out) && !bad) bad = errno;
  if (!bad && !fstatat(dd, dn, &dt, AT_SYMLINK_NOFOLLOW) && S_ISDIR(dt.st_mode) && rm_tree(dd, dn, dt.st_dev, 0)) bad = EEXIST; if (!bad && renameat(dd, tmp, dd, dn)) bad = errno;
  if (bad) { unlinkat(dd, tmp, 0); return stop ? -1 : fail("%s: %s", dn, why(bad)); } S.n++; return 0;
}
static int put(int sd, const char *sn, int dd, const char *dn, dev_t sdev, bool own, int depth) {      // a thing and all that is in it
  struct stat st, dt; if (stop) return -1; if (fstatat(sd, sn, &st, AT_SYMLINK_NOFOLLOW)) return fail("%s: %s", sn, why(errno)); if ((!S_ISREG(st.st_mode) && !S_ISDIR(st.st_mode)) || st.st_dev != sdev || files_part(sn)) { S.left++; return 0; } if (S_ISREG(st.st_mode)) return put_file(sd, sn, dd, dn, own);
  if (depth > 60) return fail("%s: its folders lie too deep in each other", sn); if (!fstatat(dd, dn, &dt, AT_SYMLINK_NOFOLLOW) && !S_ISDIR(dt.st_mode) && unlinkat(dd, dn, 0)) return fail("%s: %s", dn, why(errno));
  if (mkdirat(dd, dn, 0755) && errno != EEXIST) return fail("%s: %s", dn, why(errno)); if (own && root && fchownat(dd, dn, uid, gid, AT_SYMLINK_NOFOLLOW)) { /* as above */ }
  int s, d = openat(dd, dn, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC); if (d < 0) return fail("%s: %s", dn, why(errno)); DIR *q = list(sd, sn, true, &s); if (!q) { int e = errno; close(d); return fail("%s: %s", sn, why(e)); }
  int r = 0; for (struct dirent *e; !r && (e = readdir(q));) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) r = put(s, e->d_name, d, e->d_name, sdev, own, depth + 1); closedir(q); close(s); if (!r) { struct timespec t[2] = {st.st_atim, st.st_mtim}; futimens(d, t); fsync(d); S.n++; } close(d); return r;
}

// ---- a name that is there already ----
static char rule[12] = "ask";
static int clash(const At *to, char *name, const struct stat *src, bool move) {      // 0: go on (name may be another now); 1: leave this one out; -1: stopped
  struct stat dt; if (fstatat(to->dir, name, &dt, AT_SYMLINK_NOFOLLOW)) return 0; bool same = dt.st_dev == src->st_dev && dt.st_ino == src->st_ino; if (same && move) return 1; char how[12]; snprintf(how, sizeof how, "%s", same ? "both" : rule);      // (pasted where it was copied from: a second one)
  if (!strcmp(how, "ask")) { char p[400], b[40] = ""; fmts(p, sizeof p, "%s/" FILES_ANSWER, dir_run()); as(true); unlink(p); as(false); snprintf(S.phase, sizeof S.phase, "asking"); plain(S.ask, sizeof S.ask, name); tell(true);
    while (!*b) { if (stop) return -1; usleep(50000); as(true); int f = open(p, O_RDONLY | O_NOFOLLOW | O_CLOEXEC); if (f >= 0) { ssize_t n = read(f, b, sizeof b - 1); b[n > 0 ? n : 0] = 0; close(f); unlink(p); } as(false); trim(b); }
    snprintf(S.phase, sizeof S.phase, "working"); *S.ask = 0; char *all = strstr(b, " all"); if (all) *all = 0; snprintf(how, sizeof how, "%s", !strcmp(b, "replace") || !strcmp(b, "both") ? b : "skip"); if (all) snprintf(rule, sizeof rule, "%s", how); tell(true); }
  if (!strcmp(how, "skip")) return 1; if (!strcmp(how, "replace")) return 0;
  char base[256], ext[256] = "", next[300]; snprintf(base, sizeof base, "%s", name); char *dot = strrchr(base, '.'); if (dot && dot != base && !S_ISDIR(src->st_mode) && strlen(dot) < 12) { strcpy(ext, dot); *dot = 0; }
  for (int k = 2; k < 1000; k++) { snprintf(next, sizeof next, "%s (%d)%s", base, k, ext); if (strlen(next) > 255) { size_t over = strlen(next) - 255, cut = strlen(base); if (over >= cut) return 1; cut -= over; while (cut && ((unsigned char)base[cut] & 0xC0) == 0x80) cut--; base[cut] = 0; k--; continue; } if (fstatat(to->dir, next, &dt, AT_SYMLINK_NOFOLLOW)) { strcpy(name, next); return 0; } } return 1;
}

int main(void) {
  root = !geteuid(); mounts = root && (!getenv("VV_DEV") || getenv("VV_MOUNTS")); struct stat ds; if (stat(dir_data(), &ds)) return 2; uid = ds.st_uid; gid = ds.st_gid; if (root && setgroups(0, NULL)) return 2;
  if (getenv("VV_DEV") && getenv("VV_FILES_SLOW")) slow = atoi(getenv("VV_FILES_SLOW"));
  struct sigaction sa = {.sa_handler = on_term}; sigaction(SIGTERM, &sa, NULL); sigaction(SIGINT, &sa, NULL); signal(SIGPIPE, SIG_IGN); setpriority(PRIO_PROCESS, 0, 10); syscall(SYS_ioprio_set, 1, 0, 3 << 13);      // (the idle class: the card is a game's first)
  if (mounts) { lock = open("/run/vesper-files.lock", O_WRONLY | O_CREAT | O_CLOEXEC, 0600); if (lock >= 0) flock(lock, LOCK_EX); }      // (while it is held, vesper-sticks leaves a writable stick as it is)
  char p[400]; fmts(p, sizeof p, "%s/" FILES_JOB, dir_run()); static char job[1 << 20]; as(true); int f = open(p, O_RDONLY | O_NOFOLLOW | O_CLOEXEC); ssize_t len = f >= 0 ? read(f, job, sizeof job - 2) : -1; if (f >= 0) close(f); unlink(p); as(false);
  if (len < 3 || job[len - 1]) { fail("Nothing was asked for"); end(2); } enum { MOST = 20000 }; static char *w[MOST]; int nw = 0; for (char *c = job; c < job + len && nw < MOST; c += strlen(c) + 1) w[nw++] = c; if (nw < 4) { fail("Nothing was asked for"); end(2); }
  const char *op = w[0]; S.op = !strcmp(op, "copy") || !strcmp(op, "move") || !strcmp(op, "delete") || !strcmp(op, "mkdir") || !strcmp(op, "rename") || !strcmp(op, "eject") ? op : ""; snprintf(rule, sizeof rule, "%s", !strcmp(w[1], "replace") || !strcmp(w[1], "both") || !strcmp(w[1], "skip") ? w[1] : "ask"); tell(true);
  At to, a; const char *k, *nm; struct stat st;
  if (!strcmp(op, "mkdir")) {
    if (!reach(w[2], &to, true)) { fail("That folder is not there"); end(2); } if ((k = kept(&to, "")) || (k = kept(&to, w[3]))) { fail("%s", k); end(2); } if ((nm = files_name(w[3], to.strict))) { fail("%s", nm); end(2); } if (!wet_(&to)) end(3);
    if (mkdirat(to.dir, w[3], 0755)) { fail(errno == EEXIST ? "There is one of that name already" : "The folder could not be made: %s", why(errno)); end(3); } if (to.place == PL_DATA && root && fchownat(to.dir, w[3], uid, gid, AT_SYMLINK_NOFOLLOW)) { /* see put_file */ } fsync(to.dir); end(0);
  }
  if (!strcmp(op, "rename")) {
    if (!reach(w[2], &a, false) || !*a.name || fstatat(a.dir, a.name, &st, AT_SYMLINK_NOFOLLOW)) { fail("It is not there any more"); end(2); } if ((k = kept(&a, ""))) { fail("%s", k); end(2); } if ((nm = files_name(w[3], a.strict))) { fail("%s", nm); end(2); }
    At b = a; char *cut = strrchr(b.rel, '/'); if (cut) *cut = 0; else *b.rel = 0; *b.name = 0; if ((k = kept(&b, w[3]))) { fail("%s", k); end(2); } struct stat o; if (!fstatat(a.dir, w[3], &o, AT_SYMLINK_NOFOLLOW) && (o.st_ino != st.st_ino || o.st_dev != st.st_dev)) { fail("There is one of that name already"); end(2); }
    if (!wet_(&a)) end(3); if (renameat(a.dir, a.name, a.dir, w[3])) { fail("It could not be given that name: %s", why(errno)); end(3); } fsync(a.dir); end(0);
  }
  if (!strcmp(op, "eject")) {
    const char *rel; char r[300]; if (files_place(w[3], r, sizeof r, &rel) != PL_USB || *rel || !reach(w[3], &a, true)) { fail("That is no USB drive"); end(2); } syncfs(a.dir); leave_(&a); const char *name = strrchr(r, '/') + 1;
    if (mounts) { if (umount2(r, 0)) { fail(errno == EBUSY ? "Something on it is still in use. Try again in a moment" : "It could not be let go: %s", strerror(errno)); end(3); } rmdir(r); }
    char m[700]; mkdir(files_out(), 0755); int o = open(fmts(m, sizeof m, "%s/%s", files_out(), name), O_WRONLY | O_CREAT | O_NOFOLLOW | O_CLOEXEC, 0644); if (o >= 0) close(o); end(0);      // (the mark: it is not laid out again until it has been pulled and put back in)
  }
  bool del = !strcmp(op, "delete"), move = !strcmp(op, "move"); if (!del && !move && strcmp(op, "copy")) { fail("Nothing was asked for"); end(2); }
  if (!del) { if (!reach(w[2], &to, true)) { fail("The folder it was to go into is not there"); end(2); } if ((k = kept(&to, ""))) { fail("%s", k); end(2); } }
  // first everything is looked at and counted, and nothing is touched: what cannot be done whole is not begun
  Sum all = {0}; long long need = 0;
  for (int i = 3; i < nw; i++) {
    if (!reach(w[i], &a, false) || !*a.name || fstatat(a.dir, a.name, &st, AT_SYMLINK_NOFOLLOW)) { char b[300]; plain(b, sizeof b, strrchr(w[i], '/') ? strrchr(w[i], '/') + 1 : w[i]); fail("%s is not there any more, or cannot be read", b); end(2); } if ((del || move) && (k = kept(&a, ""))) { fail("%s", k); end(2); }
    if (!del) { if ((k = kept(&to, a.name))) { fail("%s", k); end(2); } if (S_ISDIR(st.st_mode) && st.st_dev == to.dev) for (int j = 0; j < to.nup; j++) if (to.up[j] == st.st_ino) { fail("A folder cannot be put into itself"); end(2); } }
    Sum s = {0}; if (!scan(a.dir, a.name, st.st_dev, del ? NULL : &to, &s, 0)) end(stop ? 4 : 2); if (s.say && !all.say) { all.say = s.say; strcpy(all.bad, s.bad); } if (s.big && !all.big) { all.big = true; if (!all.say) strcpy(all.bad, s.bad); }
    all.files += s.files; all.dirs += s.dirs; all.bytes += s.bytes; all.left += s.left; if (!del && !(move && st.st_dev == to.dev)) need += s.bytes + (s.files + s.dirs) * 16384; leave_(&a);
  }
  if (all.say) { fail("%s: %s", all.bad, all.say); end(2); } if (all.big) { fail("%s is larger than 4 GB: a drive of this kind cannot hold that in one file", all.bad); end(2); }
  if (!del) { struct statvfs v; if (!fstatvfs(to.dir, &v) && need > (long long)v.f_bavail * (long long)v.f_frsize) { char x[30], y[30]; fail("Not enough room there: this needs %s, and %s are free", size_say(need, x, sizeof x), size_say((long long)v.f_bavail * (long long)v.f_frsize, y, sizeof y)); end(2); } if (!wet_(&to)) end(3); }
  S.of = all.files + all.dirs; S.ofbytes = del ? 0 : all.bytes; snprintf(S.phase, sizeof S.phase, "working"); tell(true); int r = 0;
  for (int i = 3; i < nw && !r && !stop; i++) {
    if (!reach(w[i], &a, false) || fstatat(a.dir, a.name, &st, AT_SYMLINK_NOFOLLOW)) { r = fail("%s is not there any more", w[i]); break; } if ((del || move) && !wet_(&a)) { r = -1; break; }
    if (del) { r = rm_tree(a.dir, a.name, st.st_dev, 0); if (!r) fsync(a.dir); leave_(&a); continue; } if (!S_ISREG(st.st_mode) && !S_ISDIR(st.st_mode)) { S.left++; leave_(&a); continue; }
    char name[300]; strcpy(name, a.name); int c = clash(&to, name, &st, move); if (c) { if (c < 0) r = -1; else { Sum s = {0}; scan(a.dir, a.name, st.st_dev, NULL, &s, 0); S.of -= s.files + s.dirs; S.ofbytes -= s.bytes; } leave_(&a); continue; } struct stat dt; bool there = !fstatat(to.dir, name, &dt, AT_SYMLINK_NOFOLLOW);
    if (move && st.st_dev == to.dev && !(there && S_ISDIR(dt.st_mode) && S_ISDIR(st.st_mode))) {      // on one drive a move is a new name and no more (a folder laid over a folder of that name is the one case that is not)
      Sum s = {0}; scan(a.dir, a.name, st.st_dev, NULL, &s, 0); plain(S.name, sizeof S.name, name); if (there && S_ISDIR(dt.st_mode) && rm_tree(to.dir, name, dt.st_dev, 0)) r = -1; else if (there && S_ISDIR(st.st_mode) && unlinkat(to.dir, name, 0)) r = fail("%s: %s", name, why(errno));
      if (!r && renameat(a.dir, a.name, to.dir, name)) r = fail("%s: %s", name, why(errno)); if (!r) { S.n += s.files + s.dirs; S.bytes += s.bytes; fsync(to.dir); fsync(a.dir); } leave_(&a); tell(false); continue;
    }
    long long had = S.left; r = put(a.dir, a.name, to.dir, name, st.st_dev, to.place == PL_DATA, 0); if (!r) fsync(to.dir); if (!r && move && S.left != had) r = fail("%s was copied, but holds links that cannot go along: the one you had stays where it is", name);
    if (!r && move) { if (syncfs(to.dir)) r = fail("%s: %s", name, why(errno)); else { long long n = S.n; r = rm_tree(a.dir, a.name, st.st_dev, 0); S.n = n; fsync(a.dir); } } leave_(&a); tell(false);      // (taken away only when the copy is whole and on the drive)
  }
  end(stop ? 4 : r ? 3 : 0);
}
