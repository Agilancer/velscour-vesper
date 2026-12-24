#define _GNU_SOURCE
#include "common.h"
#include <ctype.h>
#include <errno.h>
#include <glob.h>
#include <signal.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/sysinfo.h>
#include <time.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

static const char *envor(const char *k, const char *d) { const char *v = getenv(k); return v && *v ? v : d; }
const char *dir_data(void) { return envor("VV_DATA", "/data/vesper"); }
const char *dir_run(void) { return envor("VV_RUN", "/run/vesper"); }
const char *dir_share(void) { return envor("VV_SHARE", "/usr/share/vesper"); }
const char *dir_lib(void) { return envor("VV_LIB", "/usr/lib/vesper"); }

int64_t now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000; }

void vlog(const char *fmt, ...) {
  char b[1024]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
  fprintf(stderr, "%s: %s\n", program_invocation_short_name, b);
}
char *fmts(char *out, size_t n, const char *fmt, ...) { va_list ap; va_start(ap, fmt); vsnprintf(out, n, fmt, ap); va_end(ap); return out; }

bool mkdirs(const char *path) {
  char b[512]; if (snprintf(b, sizeof b, "%s", path) >= (int)sizeof b) return false;
  for (char *p = b + 1; *p; p++) if (*p == '/') { *p = 0; if (mkdir(b, 0755) && errno != EEXIST) return false; *p = '/'; }
  return !mkdir(b, 0755) || errno == EEXIST;
}
bool mkparent(const char *path) { char b[512]; snprintf(b, sizeof b, "%s", path); char *s = strrchr(b, '/'); if (!s || s == b) return true; *s = 0; return mkdirs(b); }

char *read_all(const char *path, size_t *len) {
  int fd = open(path, O_RDONLY | O_CLOEXEC); if (fd < 0) return NULL;
  size_t n = 0, cap = 4096; struct stat st; if (!fstat(fd, &st) && st.st_size > 0) cap = (size_t)st.st_size + 1;
  char *b = malloc(cap);
  while (b) {
    if (n + 1 >= cap) { char *q = realloc(b, cap *= 2); if (!q) { free(b); b = NULL; break; } b = q; }
    ssize_t r = read(fd, b + n, cap - n - 1); if (r < 0 && errno == EINTR) continue; if (r < 0) { free(b); b = NULL; break; } if (!r) break; n += (size_t)r;
  }
  close(fd); if (b) { b[n] = 0; if (len) *len = n; } return b;
}
bool write_atomic(const char *path, const void *data, size_t n) {
  char t[600]; static unsigned serial; snprintf(t, sizeof t, "%s.%d.%u.part", path, (int)getpid(), __atomic_add_fetch(&serial, 1, __ATOMIC_RELAXED));
  int fd = open(t, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644); if (fd < 0) return false;
  const char *p = data; size_t left = n;
  while (left) { ssize_t w = write(fd, p, left); if (w < 0 && errno == EINTR) continue; if (w <= 0) { close(fd); unlink(t); return false; } p += w; left -= (size_t)w; }
  bool ok = !fsync(fd); ok = !close(fd) && ok; if (!ok || rename(t, path)) { unlink(t); return false; } return true;
}
void trim(char *s) { char *p = s; while (isspace((unsigned char)*p)) p++; memmove(s, p, strlen(p) + 1); size_t n = strlen(s); while (n && isspace((unsigned char)s[n - 1])) s[--n] = 0; }
int read_line(const char *path, char *out, size_t n) {
  int fd = open(path, O_RDONLY | O_CLOEXEC); if (fd < 0) return -1; ssize_t r = read(fd, out, n - 1); close(fd); if (r < 0) return -1;
  out[r] = 0; out[strcspn(out, "\n")] = 0; trim(out); return (int)strlen(out);
}
bool safe_id(const char *s) { if (!s || !*s || *s == '.' || strlen(s) > 100) return false; for (; *s; s++) if (!isalnum((unsigned char)*s) && !strchr("-_.", *s)) return false; return true; }

bool kv_load(Kv *kv, const char *path) {
  char *t = read_all(path, NULL); if (!t) return false; char *save = NULL;
  for (char *l = strtok_r(t, "\n", &save); l; l = strtok_r(NULL, "\n", &save)) { trim(l); char *e; if (*l == '#' || !(e = strchr(l, '='))) continue; *e = 0; trim(l); trim(e + 1); if (*l) kv_set(kv, l, e + 1); }
  free(t); return true;
}
const char *kv_get(const Kv *kv, const char *k, const char *def) { for (int i = 0; i < kv->n; i++) if (!strcmp(kv->a[i].k, k)) return kv->a[i].v; return def; }
int kv_int(const Kv *kv, const char *k, int def) { const char *v = kv_get(kv, k, NULL); return v && *v ? atoi(v) : def; }
void kv_set(Kv *kv, const char *k, const char *v) {
  for (int i = 0; i < kv->n; i++) if (!strcmp(kv->a[i].k, k)) { if (v && !strcmp(v, kv->a[i].v)) return; if (v) { char *q = strdup(v); free(kv->a[i].v); kv->a[i].v = q; } else { free(kv->a[i].k); free(kv->a[i].v); kv->a[i] = kv->a[--kv->n]; } return; }
  if (!v) return; if (kv->n == kv->cap) { int c = kv->cap ? kv->cap * 2 : 16; KvPair *q = realloc(kv->a, (size_t)c * sizeof *q); if (!q) return; kv->a = q; kv->cap = c; }
  kv->a[kv->n].k = strdup(k); kv->a[kv->n++].v = strdup(v);
}
bool kv_save(const Kv *kv, const char *path) {
  char *b = NULL; size_t n = 0; FILE *f = open_memstream(&b, &n); if (!f) return false;
  for (int i = 0; i < kv->n; i++) { fprintf(f, "%s=", kv->a[i].k); for (const char *p = kv->a[i].v; *p; p++) fputc(*p == '\n' || *p == '\r' ? ' ' : *p, f); fputc('\n', f); }
  fclose(f); mkparent(path); bool ok = write_atomic(path, b, n); free(b); return ok;
}
void kv_free(Kv *kv) { for (int i = 0; i < kv->n; i++) { free(kv->a[i].k); free(kv->a[i].v); } free(kv->a); memset(kv, 0, sizeof *kv); }

char *game_path(char *out, size_t n, const char *id) { return fmts(out, n, "%s/library/%s.game", dir_data(), id); }
bool game_load(Kv *kv, const char *id) {
  if (!safe_id(id)) return false; char p[512]; bool a = kv_load(kv, fmts(p, sizeof p, "%s/library/%s.game", dir_share(), id)), b = kv_load(kv, game_path(p, sizeof p, id));
  return (a || b) && !kv_int(kv, "hidden", 0);
}

const Machine *machine(void) {
  static Machine m; if (m.name[0]) return &m;
  if (read_line(envor("VV_MODEL", "/proc/device-tree/model"), m.name, sizeof m.name) <= 0) snprintf(m.name, sizeof m.name, "Unknown machine");
  const char *p = strstr(m.name, "Raspberry Pi "); if (p) { p += 13; if (!strncmp(p, "Compute Module ", 15)) p += 15; if (!strncmp(p, "Zero 2", 6)) m.gen = 3; else if (isdigit((unsigned char)*p)) { m.gen = atoi(p); if (m.gen >= 100) m.gen /= 100; } }
  char *t = read_all("/proc/meminfo", NULL); if (t) { long kb = 0; if (sscanf(t, "MemTotal: %ld", &kb) == 1) m.ram_mb = (int)(kb / 1024); free(t); }
  const char *r = getenv("VV_RAM"); if (r) m.ram_mb = atoi(r); return &m;
}
bool tell_console(const char *m) {
  int s = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0); struct sockaddr_un a = {.sun_family = AF_UNIX}; snprintf(a.sun_path, sizeof a.sun_path, "%.90s/ctl", dir_run()); if (s < 0) return false;
  bool ok = !connect(s, (struct sockaddr *)&a, sizeof a) && send(s, m, strlen(m), MSG_NOSIGNAL) >= 0; close(s); return ok;
}
void note(const char *s) { char p[400], b[200]; int n = snprintf(b, sizeof b, "%s\n", s); write_atomic(getenv("VV_DEV") ? fmts(p, sizeof p, "%s/note", dir_run()) : NOTE, b, n < (int)sizeof b ? (size_t)n : sizeof b - 1); }
pid_t read_ahead(const char *list) {                     // (made by tools/warm.py: "offset length path" in the order of need. It stops while there is still room: what is read must never push anything out)
  char p[400]; char *t = read_all(fmts(p, sizeof p, "/usr/share/vesper/%s", list), NULL); if (!t || getenv("VV_DEV")) { free(t); return 0; } pid_t k = fork(); if (k) { free(t); return k; }
  prctl(PR_SET_PDEATHSIG, SIGKILL); setpriority(PRIO_PROCESS, 0, 19); syscall(SYS_ioprio_set, 1, 0, 3 << 13); static char b[256 << 10]; char *sv = NULL; int64_t t0 = now_ms(), sum = 0;
  for (char *l = strtok_r(t, "\n", &sv); l; l = strtok_r(NULL, "\n", &sv)) {
    long long o, n; int at = 0; if (sscanf(l, "%lld %lld %n", &o, &n, &at) != 2 || !at) continue; struct sysinfo si; if (!sysinfo(&si) && (uint64_t)si.freeram * si.mem_unit < (uint64_t)(150 << 20) + (uint64_t)n) break; int f = open(l + at, O_RDONLY | O_CLOEXEC); if (f < 0) continue;
    for (ssize_t r; n > 0 && (r = pread(f, b, n < (long long)sizeof b ? (size_t)n : sizeof b, (off_t)o)) > 0; o += r, n -= r) sum += r; close(f); }
  vlog("%s: %d MB read ahead in %d ms", list, (int)(sum >> 20), (int)(now_ms() - t0)); _exit(0);
}
int low_power(void) {                                    // the firmware's own word: bit 0 now, bit 16 since it was switched on
  static char at[200]; static bool none, sensor; const char *own = getenv("VV_POWER"); if (own) snprintf(at, sizeof at, "%s", own); if (none) return -1;
  if (!*at) { glob_t g; if (!glob("/sys/devices/platform/soc*/soc*:firmware/get_throttled", 0, NULL, &g) && g.gl_pathc) snprintf(at, sizeof at, "%s", g.gl_pathv[0]); globfree(&g); if (!*at && !glob("/sys/class/hwmon/hwmon*/in0_lcrit_alarm", 0, NULL, &g)) for (size_t i = 0; i < g.gl_pathc && !*at; i++) { char n[200], w[20]; snprintf(n, sizeof n, "%.*s/name", (int)(strrchr(g.gl_pathv[i], '/') - g.gl_pathv[i]), g.gl_pathv[i]); if (read_line(n, w, sizeof w) > 0 && !strcmp(w, "rpi_volt")) { snprintf(at, sizeof at, "%s", g.gl_pathv[i]); sensor = true; } } if (!*at && now_ms() > 90000) none = true; globfree(&g); if (!*at) return -1; }
  char b[40]; if (read_line(at, b, sizeof b) <= 0) return -1; unsigned long v = strtoul(b, NULL, 16); if (sensor) return v ? 1 : 0; return v & 1 ? 2 : v & 0x10000 ? 1 : 0;
}
