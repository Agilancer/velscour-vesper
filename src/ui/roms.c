// The consoles of old: a page a console with the games there are for it, and a page that says how to bring some. The games lie in <data>/roms/<system>, on a USB stick (vesper-sticks lays it under USB, only to
// be read), or in roms/<system> on the part of the card any computer can read; a few free ones come with it (<share>/roms/<system>); what is a game of whose is said by src/systems.c. They are looked for by a thread of its own, so nothing here ever waits for a slow stick.
#define _GNU_SOURCE
#include "ui.h"
#include "../systems.h"
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/wait.h>
#include <unistd.h>
typedef struct { char *path, *name, *more, *by; bool away, small; } Rom;      // more: the other discs of it, a line each; by: whose it is, of the free ones that come with the console (tools/homebrew.sh); away: on a stick; small: on the card's small part, which is only read
void busy(float cx, float cy, float r);
static const Sys *sy; static Game *tile_; static Rom *L; static int nl, sel; static float ly, glow_y; static bool known; static Tex big[NSYS];
static const char *usb(void) { static char p[300]; if (!*p) { if (getenv("VV_DEV")) snprintf(p, sizeof p, "%s/usb", dir_run()); else snprintf(p, sizeof p, "/run/vesper-usb"); } return p; }
static const char *boot_part(void) { static char p[300]; if (!*p) { if (getenv("VV_DEV")) snprintf(p, sizeof p, "%s/card", dir_data()); else snprintf(p, sizeof p, "/boot/firmware"); } return p; }

// ---- looking ----
static struct { pthread_t th; bool on, again; atomic_bool done; const Sys *s; Rom *a; int n, cap; } W;
static const char *file_of(const char *p) { const char *s = strrchr(p, '/'); return s ? s + 1 : p; }
static size_t stem(const char *p) { const char *f = file_of(p), *e = strrchr(f, '.'); return e && e > f ? (size_t)(e - p) : strlen(p); }      // how much of it is not its ending
static int rank(const char *p) { static const char *const E[] = {".m3u", ".cue", ".chd", ".pbp", ".ccd", ".mds", ".iso", ".img", ".bin"}; const char *e = strrchr(p, '.'); for (int i = 0; e && i < 9; i++) if (!strcasecmp(e, E[i])) return i; return 9; }
static bool really(const char *p, bool in) { const char *e = strrchr(p, '.'); if (in || !e || strcasecmp(e, ".md")) return true; char b[4] = ""; int f = open(p, O_RDONLY | O_CLOEXEC); if (f < 0) return false; bool y = pread(f, b, 4, 0x100) == 4 && (!memcmp(b, "SEGA", 4) || !memcmp(b, " SEG", 4)); close(f); return y; }      // (.md is also what one's notes end in)
static bool gift(const char *p) { const char *d = dir_share(); size_t l = strlen(d); return !strncmp(p, d, l) && p[l] == '/'; }
static char *about(const char *p, const char *what) { char f[1000]; Kv k = {0}; fmts(f, sizeof f, "%.*s.about", (int)stem(p), p); kv_load(&k, f); char *o = strdup(kv_get(&k, what, "")); kv_free(&k); return o; }
static void found(const char *p, bool away, bool small) { if (W.n == W.cap) { int c = W.cap ? W.cap * 2 : 64; Rom *a = c > 20000 ? NULL : realloc(W.a, (size_t)c * sizeof *a); if (!a) return; W.a = a; W.cap = c; } char n[300]; sys_clean(n, sizeof n, p); W.a[W.n++] = (Rom){strdup(p), strdup(n), NULL, gift(p) ? about(p, "by") : NULL, away, small}; }
static void drop_rom(Rom *r) { free(r->path); free(r->name); free(r->more); free(r->by); memset(r, 0, sizeof *r); }
static void own_file(const char *p, const char *as) {     // a file of the maker's own, on a stick or on the card's small part: kept with the console, where the cores look
  char d[600], t[620]; mkdirs(fmts(d, sizeof d, "%s/roms/bios", dir_data())); strcat(strcat(d, "/"), as); struct stat a, b; if (stat(p, &a) || a.st_size > 4 << 20 || (!stat(d, &b) && b.st_size == a.st_size)) return; size_t n; char *x = read_all(p, &n); if (!x) return; int f = open(fmts(t, sizeof t, "%s.part", d), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644); bool ok = f >= 0 && write(f, x, n) == (ssize_t)n && !fsync(f); if (f >= 0) close(f); if (!ok || rename(t, d)) unlink(t); free(x);
}
static bool lone(const char *f) { const char *e = strrchr(f, '.'), *t = strcasestr(f, "(track"); return e && !strcasecmp(e, ".bin") && (!t || strtol(t + 6, NULL, 10) < 2); }      // a disc that is one .bin; with a .cue beside it, that one stands for it (looking)
static void named(int c) {                                // what this .cue names is not a game of its own
  size_t n, d = (size_t)(file_of(W.a[c].path) - W.a[c].path); struct stat s; if (stat(W.a[c].path, &s) || s.st_size > 1 << 18) return; char *b = read_all(W.a[c].path, &n); if (!b) return;
  for (char *q = b; (q = strcasestr(q, "FILE \""));) { q += 6; char *e = strchr(q, '"'); if (!e) break; *e = 0; for (char *k; (k = strpbrk(q, "/\\"));) q = k + 1; for (int i = 0; i < W.n; i++) if (W.a[i].path && i != c && (size_t)(file_of(W.a[i].path) - W.a[i].path) == d && !strncmp(W.a[i].path, W.a[c].path, d) && !strcasecmp(W.a[i].path + d, q)) drop_rom(&W.a[i]); q = e + 1; } free(b);
}
static void walk(const char *d, int deep, bool in, bool away, bool small) {
  DIR *q = opendir(d); struct dirent *e; if (!q) return; while ((e = readdir(q))) { if (*e->d_name == '.' || *e->d_name == '$' || !strcmp(e->d_name, "System Volume Information")) continue; char p[1000]; fmts(p, sizeof p, "%s/%s", d, e->d_name); if (strlen(p) > 900) continue; bool dir = e->d_type == DT_DIR; if (e->d_type == DT_UNKNOWN || e->d_type == DT_LNK) { struct stat s; dir = !stat(p, &s) && S_ISDIR(s.st_mode); }
    if (dir) { const Sys *o = sys_of_folder(e->d_name); if (deep) walk(p, deep - 1, o ? o == W.s : in, away, small); } else if (sys_own(W.s, e->d_name)) own_file(p, sys_own(W.s, e->d_name)); else if ((sys_takes(W.s, e->d_name, in) && really(p, in)) || (W.s->disc && in && lone(e->d_name))) found(p, away, small); } closedir(q);
}
static int by_place(const void *x, const void *y) { const Rom *a = x, *b = y; size_t i = (size_t)(file_of(a->path) - a->path), j = (size_t)(file_of(b->path) - b->path); int c = i != j ? (i < j ? -1 : 1) : strncmp(a->path, b->path, i); if (!c) c = strcasecmp(a->name, b->name); if (!c) c = rank(a->path) - rank(b->path); return c ? c : strcasecmp(a->path, b->path); }
static int by_name(const void *x, const void *y) { const Rom *a = x, *b = y; const char *s = a->name, *t = b->name; if (!strncasecmp(s, "The ", 4)) s += 4; if (!strncasecmp(t, "The ", 4)) t += 4; int c = strcasecmp(s, t); if (!c) c = a->away - b->away; return c ? c : strcasecmp(a->path, b->path); }
static void close_up(void) { int n = 0; for (int i = 0; i < W.n; i++) if (W.a[i].path) W.a[n++] = W.a[i]; W.n = n; }
static bool numbered(const char *p) { const char *f = file_of(p); return strcasestr(f, "(dis") || strcasestr(f, " disc ") || strcasestr(f, "(cd"); }
static void *looking(void *u) {
  (void)u; char p[700]; walk(fmts(p, sizeof p, "%s/roms/%s", dir_data(), W.s->id), 3, true, false, false); walk(fmts(p, sizeof p, "%s/roms/%s", dir_share(), W.s->id), 0, true, false, false); walk(fmts(p, sizeof p, "%s/roms", boot_part()), 3, false, false, true); walk(usb(), 6, false, true, false);
  if (W.s->disc) { for (int i = 0; i < W.n; i++) if (W.a[i].path && rank(W.a[i].path) == 1) named(i); close_up(); }
  if (W.s->disc) {                                       // one game, however many files it is made of, and however many discs it came on
    qsort(W.a, (size_t)W.n, sizeof *W.a, by_place); for (int i = 0, j; i < W.n; i = j) { Rom *a = &W.a[i]; size_t d = (size_t)(file_of(a->path) - a->path); for (j = i + 1; j < W.n && (size_t)(file_of(W.a[j].path) - W.a[j].path) == d && !strncmp(W.a[j].path, a->path, d) && !strcasecmp(W.a[j].name, a->name);) j++;
      if (!rank(a->path)) { for (int k = i + 1; k < j; k++) drop_rom(&W.a[k]); continue; } for (int k = i + 1; k < j; k++) for (int m = i; m < k && W.a[k].path; m++) if (W.a[m].path && stem(W.a[m].path) == stem(W.a[k].path) && !strncasecmp(W.a[m].path, W.a[k].path, stem(W.a[k].path))) drop_rom(&W.a[k]);
      int left = 0; bool all = true; for (int k = i; k < j; k++) if (W.a[k].path) { left++; all &= numbered(W.a[k].path); } if (left < 2 || !all) continue; size_t n = 1; for (int k = i + 1; k < j; k++) if (W.a[k].path) n += strlen(W.a[k].path) + 1; if (!(a->more = calloc(1, n))) continue; for (int k = i + 1; k < j; k++) if (W.a[k].path) { strcat(strcat(a->more, W.a[k].path), "\n"); drop_rom(&W.a[k]); } } close_up(); }
  qsort(W.a, (size_t)W.n, sizeof *W.a, by_name); for (int i = 0, j; i < W.n; i = j) { for (j = i + 1; j < W.n && !strcasecmp(W.a[j].name, W.a[i].name);) j++; if (j - i < 2) continue; for (int k = i + 1; k < j; k++) for (int m = i; m < k; m++) if (W.a[m].path && W.a[k].path && (W.a[k].away || W.a[k].by || W.a[m].by) && !strcasecmp(file_of(W.a[m].path), file_of(W.a[k].path))) drop_rom(&W.a[W.a[m].by ? m : k]);      // (on the stick and on the console: the console's)
    int left = 0; for (int k = i; k < j; k++) left += !!W.a[k].path; for (int k = i; k < j && left > 1; k++) if (W.a[k].path && !W.a[k].more) { const char *f = file_of(W.a[k].path); free(W.a[k].name); W.a[k].name = strndup(f, stem(W.a[k].path) - (size_t)(f - W.a[k].path)); } } close_up(); atomic_store(&W.done, true); return NULL;
}
static void look_again(void) { if (W.on) { W.again = true; return; } if (!sy) return; W.s = sy; W.a = NULL; W.n = W.cap = 0; W.again = false; atomic_store(&W.done, false); W.on = !pthread_create(&W.th, NULL, looking, NULL); }
static void looked(void) {
  if (!W.on || !atomic_load(&W.done)) return; pthread_join(W.th, NULL); W.on = false; moving = true; if (W.s != sy || W.again) { for (int i = 0; i < W.n; i++) drop_rom(&W.a[i]); free(W.a); look_again(); return; }
  char keep[300] = ""; if (known && sel < nl) snprintf(keep, sizeof keep, "%s", L[sel].name); else { Kv g = {0}; if (game_load(&g, sy->id)) snprintf(keep, sizeof keep, "%s", kv_get(&g, "rom_name", "")); kv_free(&g); } for (int i = 0; i < nl; i++) drop_rom(&L[i]); free(L); L = W.a; nl = W.n; sel = sel < nl ? sel : nl ? nl - 1 : 0; for (int i = 0; i < nl; i++) if (!strcmp(L[i].name, keep)) { sel = i; break; } known = true;
}
int roms_count(const char *id) { char p[500]; int n = 0; const Sys *s = sys_get(id); for (int i = 0; i < 2; i++) { DIR *d = s ? opendir(fmts(p, sizeof p, "%s/roms/%s", i ? dir_share() : dir_data(), id)) : NULL; struct dirent *e; if (!d) continue; while ((e = readdir(d))) n += *e->d_name != '.' && (e->d_type == DT_DIR || (sys_takes(s, e->d_name, true) && (!s->disc || rank(e->d_name) < 9))); closedir(d); } return n; }      // (for the line under its name on home: near enough)

// ---- sticks: whenever one comes or goes, vesperd is asked to lay out what there is ----
static unsigned long mark_of(const char *d, const char *pre) { unsigned long h = 5381; DIR *q = opendir(d); struct dirent *e; if (!q) return 0; while ((e = readdir(q))) if (!strncmp(e->d_name, pre, strlen(pre)) && *e->d_name != '.') { unsigned long k = 7; for (const char *c = e->d_name; *c; c++) k = k * 33 + (unsigned char)*c; h += k * k; } closedir(q); return h; }
static void sticks(bool now) { static float at; static unsigned long dev, laid; static long mt; if (!now && T - at < 1 && T >= at) return; at = T; unsigned long d = mark_of("/sys/class/block", "sd"), l = mark_of(usb(), ""); if (now || d != dev) { dev = d; ask("sticks"); } struct stat s; char p[500]; long m = sy && !stat(fmts(p, sizeof p, "%s/roms/%s", dir_data(), sy->id), &s) ? (long)s.st_mtim.tv_sec ^ s.st_mtim.tv_nsec : 0; if (l != laid || m != mt) { laid = l; mt = m; look_again(); } }

// ---- a game's files, copied over from a stick or taken off the console ----
static int parts(const Rom *r, char out[][700], int most) {      // all that belongs to it, the files that name others last (so that half a copy is never listed)
  int n = 0; char w[8][700]; int nw = 0; snprintf(w[nw++], 700, "%s", r->path); for (const char *m = r->more; m && *m && nw < 8;) { size_t l = strcspn(m, "\n"); if (l < 700) snprintf(w[nw++], 700, "%.*s", (int)l, m); m += l + (m[l] == '\n'); }
  for (int i = 0; i < nw && n < most - 1; i++) { int k = rank(w[i]); int d = (int)(file_of(w[i]) - w[i]); if (k == 1 || k == 0) { size_t len; char *t = read_all(w[i], &len), *sv = NULL; if (t && len < 200000) for (char *l = strtok_r(t, "\r\n", &sv); l; l = strtok_r(NULL, "\r\n", &sv)) { char f[300] = ""; if (k) { char *a = strcasestr(l, "FILE"), *b = a ? strchr(a, '"') : NULL, *e = b ? strrchr(b + 1, '"') : NULL; if (e) snprintf(f, sizeof f, "%.*s", (int)(e - b - 1), b + 1); } else if (*l != '#') snprintf(f, sizeof f, "%.299s", l); if (!*f || strchr(f, '/') || strchr(f, '\\')) continue; if (!k && nw < 8 && rank(f) < 9) { snprintf(w[nw++], 700, "%.*s%s", d, w[i], f); continue; } if (n < most - 1) snprintf(out[n++], 700, "%.*s%s", d, w[i], f); } free(t); }
    else if (k == 4 || k == 5) { static const char *const E[] = {".img", ".sub", ".mdf"}; for (int e = k == 4 ? 0 : 2; e < (k == 4 ? 2 : 3); e++) { char f[700]; snprintf(f, sizeof f, "%.*s%s", (int)stem(w[i]), w[i], E[e]); if (!access(f, R_OK) && n < most - 1) snprintf(out[n++], 700, "%s", f); } } if (n < most) snprintf(out[n++], 700, "%s", w[i]); } return n;
}
#define PARTS 120
static struct { pthread_t th; bool on; atomic_bool done, stop; atomic_int pct; bool good, full; char f[PARTS][700], to[500], name[300]; int n; int64_t all; } C;
static void *copying(void *u) {
  (void)u; int64_t did = 0; bool good = true; char *b = malloc(1 << 20), p[1300], q[1310]; for (int i = 0; i < C.n && good && b; i++) { fmts(p, sizeof p, "%s/%s", C.to, file_of(C.f[i])); fmts(q, sizeof q, "%s.part", p); int a = open(C.f[i], O_RDONLY | O_CLOEXEC), z = a < 0 ? -1 : open(q, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644); good = z >= 0; ssize_t r = 0; int64_t since = 0; while (good && !atomic_load(&C.stop) && (r = read(a, b, 1 << 20)) > 0) { for (ssize_t o = 0; o < r && good;) { ssize_t w = write(z, b + o, (size_t)(r - o)); if (w <= 0) { good = false; C.full = errno == ENOSPC; } else o += w; } did += r; if ((since += r) > 32 << 20) { fdatasync(z); since = 0; } atomic_store(&C.pct, C.all ? (int)(did * 100 / C.all) : 0); }
    if (r < 0 || atomic_load(&C.stop)) good = false; if (z >= 0 && (fsync(z) || close(z))) good = false; if (a >= 0) close(a); if (good) good = !rename(q, p); if (!good) unlink(q); } free(b); C.good = good; atomic_store(&C.done, true); return NULL;
}
static void human(char *o, size_t n, int64_t b) { if (b < 1000000) snprintf(o, n, "%d KB", (int)(b / 1000)); else if (b < 1000000000) snprintf(o, n, "%d MB", (int)(b / 1000000)); else snprintf(o, n, "%.1f GB", (double)b / 1e9); }
static int64_t weigh(const Rom *r) { static char f[PARTS][700]; int n = parts(r, f, PARTS); int64_t a = 0; struct stat s; for (int i = 0; i < n; i++) if (!stat(f[i], &s)) a += s.st_size; return a; }
static void copy_it(void) {
  if (C.on || sel >= nl) return; mkdirs(fmts(C.to, sizeof C.to, "%s/roms/%s", dir_data(), sy->id)); C.n = parts(&L[sel], C.f, PARTS); C.all = weigh(&L[sel]); struct statvfs v; if (!statvfs(C.to, &v) && (int64_t)v.f_bavail * (int64_t)v.f_frsize < C.all + 200000000) { toast("There is not enough room on the console's card"); sound(S_NO); return; }
  snprintf(C.name, sizeof C.name, "%s", L[sel].name); C.good = C.full = false; atomic_store(&C.pct, 0); atomic_store(&C.done, false); atomic_store(&C.stop, false); C.on = !pthread_create(&C.th, NULL, copying, NULL); sound(S_OK);
}
static void copied(void) { if (!C.on) return; static int was; int p = atomic_load(&C.pct); if (p != was) { was = p; moving = true; } if (!atomic_load(&C.done)) return; pthread_join(C.th, NULL); C.on = false; toast(C.good ? "%s is on the console now" : C.full ? "The card is full: %s was not copied" : "%s could not be copied", C.name); sound(C.good ? S_OK : S_NO); look_again(); }
static void delete_it(void) { static char f[PARTS][700]; char in[400]; if (sel >= nl || L[sel].away || L[sel].small || L[sel].by) return; size_t l = strlen(fmts(in, sizeof in, "%s/roms/", dir_data())); int n = parts(&L[sel], f, PARTS); for (int i = n; i--;) if (!strncmp(f[i], in, l) && !strstr(f[i] + l, "..")) unlink(f[i]); toast("%s is gone from the console", L[sel].name); sound(S_OK); look_again(); }
static void play_it(void);
static void options(void) {
  if (sel >= nl) return; Rom *r = &L[sel]; char b[600], a[30], c[30]; if (r->by) { char *l = about(r->path, "licence"), *f = about(r->path, "from"), *q = about(r->path, "also"); snprintf(b, sizeof b, "%s made it and gives it away: it comes with the console. Licence: %s. Its source: %s.%s%s", r->by, l, f, *q ? " " : "", q); free(l); free(f); free(q); ask_yes(r->name, b, "Play it", play_it); return; } struct statvfs v; human(a, sizeof a, weigh(r)); human(c, sizeof c, statvfs(dir_data(), &v) ? 0 : (int64_t)v.f_bavail * (int64_t)v.f_frsize); if (r->small) { toast("It is on the part of the card that only a computer writes to"); sound(S_NO); return; } sound(S_OPEN);
  if (r->away) { snprintf(b, sizeof b, "%s is on a stick. Copied to the console (%s, of %s that are free) it is there without it, and it loads faster.", r->name, a, c); ask_yes("Copy it to the console?", b, "Copy it", copy_it); } else { snprintf(b, sizeof b, "%s goes from the console's card, which gives back %s. What you have saved in it stays.", r->name, a); ask_yes("Delete this game?", b, "Delete it", delete_it); }
}

// ---- playing one ----
static void play_it(void) {
  if (sel >= nl || !tile_) return; if (C.on) { toast("Let the copy finish first: %d%%", atomic_load(&C.pct)); sound(S_NO); return; } Rom *r = &L[sel]; int gen = machine()->gen; if (sy->chip && gen == 3) { toast("The %s needs a Raspberry Pi 4 or 5: this one's graphics chip cannot draw it", sy->name); sound(S_NO); return; } if (sys_lacks(sy)) { toast("It needs the start-up file (BIOS) of your own %s first: X shows how", sy->name); sound(S_NO); return; } if (sy->heavy && gen && gen < 5) toast("%s asks more of a machine than this one has: it will be slow", sy->name); else if (sy->heavy > 1 && gen) toast("The %s asks much even of a Pi 5: some games will be slow", sy->name);
  char p[900]; snprintf(p, sizeof p, "%s", r->path); if (r->more) { char d[500], n[300]; mkdirs(fmts(d, sizeof d, "%s/roms/%s/.sets", dir_data(), sy->id)); snprintf(n, sizeof n, "%.200s", r->name); fmts(p, sizeof p, "%s/%s.m3u", d, n); size_t l = strlen(r->path) + strlen(r->more) + 3; char *t = malloc(l); if (!t) return; snprintf(t, l, "%s\n%s", r->path, r->more); write_atomic(p, t, strlen(t)); free(t); }
  Kv o = {0}; char f[400]; kv_load(&o, game_path(f, sizeof f, sy->id)); kv_set(&o, "rom", p); kv_set(&o, "rom_name", r->name); kv_save(&o, f); kv_free(&o); static Game one; one = *tile_; one.sys = false; snprintf(one.title, sizeof one.title, "%s", r->name); start(&one);
}
void roms_name(Game *g) { if (!g || !sys_get(g->id)) return; Kv k = {0}; if (game_load(&k, g->id) && *kv_get(&k, "rom_name", "")) snprintf(g->title, sizeof g->title, "%s", kv_get(&k, "rom_name", "")); kv_free(&k); }      // what the menu over it calls it

#define RH 78.0f
// ==== the page of one ====
bool roms_for(const char *id) { const Sys *s = sys_get(id); if (!s) return false; tile_ = NULL; for (int i = 0; i < ngames; i++) if (!strcmp(games[i].id, id)) tile_ = &games[i]; if (!tile_) return false; if (s != sy) { sy = s; for (int i = 0; i < nl; i++) drop_rom(&L[i]); free(L); L = NULL; nl = sel = 0; known = false; ly = 0; } return true; }
static void roms_open(void) { games_load(); if (sy) roms_for(sy->id); sticks(true); look_again(); }
static Tex *machine_pic(void) { int i = (int)(sy - SYS); if (!big[i].id) { char p[400]; fmts(p, sizeof p, "%s/library/%s-big.png", dir_share(), sy->id); tex_ahead(p, 1024); if (tex_waiting(p)) moving = true; else big[i] = tex_load(p); } return &big[i]; }
static void the_machine(float cx, float cy, float w) { Tex *t = machine_pic(); if (!t->id) return; float h = w * (float)t->h / (float)t->w, b = sinf(T * .9f) * 7; soft(cx - w * .36f, cy + h * .44f, w * .72f, 18, 9, 90, 0x000000d0); soft(cx - w * .2f, cy - h * .1f, w * .4f, h * .2f, 60, 260, glow(tint_col(tile_ ? tile_->tint : (float[3]){.2f, .1f, .1f}, 1), .5f)); pic(t, cx - w / 2, cy - h / 2 + b, w, h, 0, 0xffffffff); moving = true; }
static void roms_draw(void) {
  if (!sy) return; topbar(sy->name); float x = 96, w = SW * .53f, y0 = 176, h = RH * 10; the_machine(SW - (SW - x - w) / 2, 470, fminf(660, SW - x - w - 130)); char b[80];
  float rx = SW - (SW - x - w) / 2; if (known && nl) text(F_BOLD, 34, rx, 800, CENTER, IVORY, nl == 1 ? "1 game" : fmts(b, sizeof b, "%d games", nl)); if (C.on) { float p = (float)atomic_load(&C.pct) / 100; text_fit(F_TEXT, 25, rx, 868, 560, CENTER, DIM, C.name); box(rx - 200, 890, 400, 6, 3, 0xffffff26); box(rx - 200, 890, 400 * p, 6, 3, GOLD); text(F_TEXT, 24, rx, 932, CENTER, DIM, fmts(b, sizeof b, "Copying to the console: %d%%", (int)(p * 100))); moving = true; } else if (known && nl && sy->heavy && machine()->gen && (machine()->gen < 5 || sy->heavy > 1)) { int gen = machine()->gen; text(F_TEXT, 25, rx, 850, CENTER, DIM, "It asks a lot of a machine:"); text(F_TEXT, 25, rx, 884, CENTER, DIM, sy->chip && gen == 3 ? "it needs a Raspberry Pi 4 or 5" : gen >= 5 ? "even on a Pi 5 some games are slow" : sy->heavy > 1 ? "slow on this one, and not all smooth on a Pi 5" : "smooth on a Pi 5, slow on this one"); }
  if (!known) { busy(x + w / 2, 480, 44); text(F_TEXT, 28, x + w / 2, 590, CENTER, DIM, "Looking for games"); static const char *const h1[] = {"B", "Back", NULL}; hints(h1); return; }
  if (!nl) { glass(x, 250, w, 420, 24, 0x0e0918b0); rule(x, 250, w, 420, 24, 1.4f, 0xffffff20); name(F_TITLE, 62, x + 56, 356, w - 112, LEFT, IVORY, "No games here yet"); text_fit(F_TEXT, 30, x + 56, 424, w - 112, LEFT, 0xf3eef0d0, "Bring your own, on a USB stick or from any computer in the house."); button("A", x + 56, 540, 50, 0); text(F_BOLD, 32, x + 124, 576, LEFT, IVORY, "Show me how"); static const char *const h2[] = {"A", "Add games", "B", "Back", NULL}; hints(h2); return; }
  float all = (float)nl * RH, to = (float)(sel - 4) * RH; if (to > all - h) to = all - h; if (to < 0) to = 0; ease(&ly, to, 14); ease(&glow_y, (float)sel * RH, 22); clip(x - 30, y0 - 8, w + 60, h + 16); push(); move(0, y0 - ly); lit(x, glow_y + 3, w, RH - 6, 14, 1);
  for (int i = (int)(ly / RH) - 1; i < nl && (float)i * RH < ly + h + RH; i++) { if (i < 0) continue; float y = (float)i * RH; bool s = i == sel; if (!s) box(x, y + 3, w, RH - 6, 14, 0x0e091866); name(F_TEXT, 32, x + 30, y + 49, w - (L[i].away ? 150 : L[i].by ? 420 : 60) - (L[i].more ? 80 : 0), LEFT, s ? IVORY : 0xf3eef0c8, L[i].name); float r = x + w - 28; if (L[i].by) text_fit(F_TEXT, 21, r, y + 46, 350, RIGHT, s ? GOLD : DIM, L[i].by); if (L[i].away) { text(F_BOLD, 21, r, y + 46, RIGHT, s ? GOLD : DIM, "USB"); r -= 74; } if (L[i].more) { int n = 1; for (const char *c = L[i].more; *c; c++) n += *c == '\n'; text(F_TEXT, 21, r, y + 46, RIGHT, DIM, fmts(b, sizeof b, "%d discs", n)); } } pop(); unclip();
  if (all > h) { float bh = h * h / all; if (bh < 40) bh = 40; box(x + w + 22, y0, 5, h, 2.5f, 0xffffff18); box(x + w + 22, y0 + (h - bh) * ly / (all - h), 5, bh, 2.5f, alpha(GOLD, .8f)); }
  static const char *const hu[] = {"A", "Play", "X", "Add games", "Y", "Copy it", "B", "Back", NULL}, *const ho[] = {"A", "Play", "X", "Add games", "Y", "Delete", "B", "Back", NULL}, *const hg[] = {"A", "Play", "X", "Add games", "Y", "About", "B", "Back", NULL}; hints(L[sel].by ? hg : L[sel].away ? hu : ho);
}
static int letter(int i) { const char *s = L[i].name; if (!strncasecmp(s, "The ", 4)) s += 4; return isalpha((unsigned char)*s) ? toupper((unsigned char)*s) : '#'; }
static void roms_key(int k, bool again) {
  int was = sel; if (nl && (k == K_UP || k == K_DOWN)) { int d = k == K_UP ? -1 : 1; sel = again ? (sel + d < 0 ? 0 : sel + d >= nl ? nl - 1 : sel + d) : (sel + d + nl) % nl; } else if (nl && (k == K_LEFT || k == K_RIGHT)) { sel += k == K_LEFT ? -8 : 8; if (sel < 0) sel = 0; if (sel >= nl) sel = nl - 1; }
  else if (nl && k == K_RB) { int c = letter(sel); while (sel < nl - 1 && letter(sel) == c) sel++; } else if (nl && k == K_LB) { int c = letter(sel); while (sel && letter(sel) == c) sel--; c = letter(sel); while (sel && letter(sel - 1) == c) sel--; } if (sel != was) { sound(S_MOVE); return; } if (again) return;
  if (k == K_A || k == K_START) { if (nl) play_it(); else if (known) { sound(S_OPEN); go(&ADDROM); } } else if (k == K_X) { sound(S_OPEN); go(&ADDROM); } else if (k == K_Y) options(); else if (k == K_B) { sound(S_BACK); go(&HOME); }
}
static void roms_tick(void) { looked(); copied(); sticks(false); }
const Page ROMS = {roms_open, roms_draw, roms_key, roms_tick, 1, .4f, .5f, .3f, .3f, true, false};

// ==== how to bring games: a stick, a computer in the house, the card itself ====
static pid_t drop; static Kv ds; static float seen_at;
static void drop_end(void) { if (drop > 0) kill(drop, SIGTERM); drop = 0; }
static void add_open(void) {
  drop_end(); char p[400]; unlink(fmts(p, sizeof p, "%s/web/drop.status", dir_run())); kv_free(&ds); seen_at = -9; pid_t up = getpid(); drop = fork(); if (drop) return; prctl(PR_SET_PDEATHSIG, SIGTERM); if (getppid() != up) _exit(0); for (int i = 3; i < 200; i++) close(i); fmts(p, sizeof p, "%s/vesper-drop", dir_lib()); execl(p, p, sy->id, (char *)NULL); _exit(127);
}
static void way(float y, float in, int no, int ic, const char *head, const char *a, const char *b_, bool warm) {
  float x = 96, w = SW - 192, h = 206, e = seg_(in * 1.6f - (float)no * .16f); push(); fade(e); move((1 - e) * 80, 0); glass(x, y, w, h, 22, 0x0e0918b8); if (warm) lit(x, y, w, h, 22, .7f); else rule(x, y, w, h, 22, 1.4f, 0xffffff20); box2(x + 34, y + 43, 120, 120, 60, 0x3a1a24ff, 0x1c0f22ff); rule2(x + 34, y + 43, 120, 120, 60, 2.4f, alpha(PALE, .8f), alpha(BRONZE, .8f)); icon(ic, x + 64, y + 73, 60, PALE); name(F_BOLD, 38, x + 196, y + 74, w - 240, LEFT, IVORY, head); text_fit(F_TEXT, 29, x + 196, y + 124, w - 240, LEFT, 0xf3eef0d8, a); text_fit(F_TEXT, 27, x + 196, y + 166, w - 240, LEFT, warm ? GOLD : DIM, b_); pop();
}
static void add_draw(void) {
  if (!sy) return; char t[80], a[300], b[400], ends[90] = ""; topbar(fmts(t, sizeof t, "%s: add games", sy->name)); for (const char *p = sy->ext, *q; *p; p = q + (*q != 0)) { q = p + strcspn(p, " |"); if (q > p && strlen(ends) < 60) { size_t l = strlen(ends); snprintf(ends + l, sizeof ends - l, "%s.%.*s", l ? " " : "", (int)(q - p), p); } } if (!sy->disc) strcat(ends, " .zip");
  int here = 0; for (int i = 0; i < nl; i++) here += L[i].away; bool stick = mark_of(usb(), "") > 5381;
  way(172, page_in, 0, I_PLUS, "A USB stick", "Put your games on a stick, in any folder, and plug it into the console. They are listed at once, and play from there.", stick ? here ? fmts(b, sizeof b, "A stick is in, with %d for the %s", here, sy->name) : fmts(b, sizeof b, "A stick is in, but nothing on it is for the %s. Try a folder called %s", sy->name, sy->id) : sy->disc ? fmts(b, sizeof b, "Put them into a folder called %s, the .cue and .bin files together", sy->id) : fmts(b, sizeof b, "Files ending in %s; a .zip goes into a folder called %s", ends, sy->id), stick && here);
  const char *port = kv_get(&ds, "port", ""), *last = kv_get(&ds, "last", ""); int pct = kv_int(&ds, "pct", -1), n = kv_int(&ds, "count", 0); if (!*N.ip) snprintf(a, sizeof a, "The console is not on a network yet: Settings, Network"); else if (!*port) snprintf(a, sizeof a, "One moment"); else snprintf(a, sizeof a, "On a computer or a phone in the house, open  http://%s%s%s  and drop your games in", N.ip, strcmp(port, "80") ? ":" : "", strcmp(port, "80") ? port : "");
  if (pct >= 0 && pct < 100) snprintf(b, sizeof b, "Coming in: %s, %d%%", last, pct); else if (n) snprintf(b, sizeof b, "%s is here (%d in all)", last, n); else snprintf(b, sizeof b, "It is open for as long as this page is"); way(400, page_in, 1, I_GLOBE, "From another computer", a, b, n > 0 || (pct >= 0 && pct < 100));
  snprintf(b, sizeof b, "The drive that shows up is called VESPER. Only small ones fit on it"); way(628, page_in, 2, I_CHIP, "The console's own card", fmts(a, sizeof a, "In a computer's card reader: make a folder roms, in it one called %s, and put them there", sy->id), b, false);
  if (sy->ask && *sy->ask == '+') { snprintf(a, sizeof a, sys_lacks(sy) ? "It also needs the start-up file (BIOS) out of your own %s, which nobody may give you. It goes the same way as a game: scph39001.bin, or whatever number yours has." : "The start-up file of your own %s is here.", sy->name); text_fit(F_TEXT, 25, 110, 890, SW - 220, LEFT, sys_lacks(sy) ? GOLD : DIM, a); } else if (sy->ask && sy->disc) { snprintf(a, sizeof a, "It does without the maker's own start-up file. If you have taken yours from your console, it goes the same way: %.*s", (int)strcspn(sy->ask, " "), sy->ask); text_fit(F_TEXT, 25, 110, 890, SW - 220, LEFT, DIM, a); } text_fit(F_TEXT, 25, 110, 930, SW - 220, LEFT, DIM, "The few games that are there from the start are free ones, given away by those who made them. Of all others, play the ones you own."); static const char *const h[] = {"B", "Done", NULL}; hints(h);
}
static void add_key(int k, bool again) { if (!again && (k == K_B || k == K_A || k == K_START)) { sound(k == K_B ? S_BACK : S_OK); drop_end(); go(&ROMS); } }
static void add_tick(void) { roms_tick(); if (T - seen_at > .3f || T < seen_at) { seen_at = T; char p[400]; Kv k = {0}; if (kv_load(&k, fmts(p, sizeof p, "%s/web/drop.status", dir_run()))) { if (strcmp(kv_get(&k, "pct", ""), kv_get(&ds, "pct", "")) || strcmp(kv_get(&k, "count", ""), kv_get(&ds, "count", "")) || strcmp(kv_get(&k, "port", ""), kv_get(&ds, "port", ""))) moving = true; kv_free(&ds); ds = k; } } }
bool roms_child(pid_t p) { if (p != drop) return false; drop = 0; return true; }
const Page ADDROM = {add_open, add_draw, add_key, add_tick, 2, .5f, .4f, .26f, .3f, true, false};
