// vesper-drop: a page for any browser in the house to drop games onto, there only while somebody has "Add games" open on the television (src/ui/roms.c starts it and ends it).
//   vesper-drop <system>     port 80, or 8080; what goes on is in <run>/web/drop.status: port, last (its name), pct (of what is coming in; 100 when nothing is), count
// GET /            share/drop.html                       GET /what       the systems, what their games end in, and which one is open, as JSON
// PUT /add/<system>/<name>   the file itself; X-Vesper: 1 must be there, which no other site's page can send, and Host must be a bare address, so that no site can pass itself off as us
// Only games are taken: a known ending, under a name that is one plain name; they lie as <name>.part until they are whole. Nothing here is ever run, sent out again, or listed.
#define _GNU_SOURCE
#include "systems.h"
#include <arpa/inet.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/statvfs.h>
#include <sys/time.h>
#include <unistd.h>
static const char *open_ = "gb"; static int port, count, busy_; static char last[300]; static int pct = 100; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static void status(void) { char p[400], b[500]; int n = snprintf(b, sizeof b, "port=%d\nlast=%s\npct=%d\ncount=%d\n", port, last, pct, count); mkparent(fmts(p, sizeof p, "%s/web/drop.status", dir_run())); write_atomic(p, b, (size_t)n); }
static bool all(int s, const void *b, size_t n) { const char *p = b; while (n) { ssize_t w = send(s, p, n, MSG_NOSIGNAL); if (w <= 0) return false; p += w; n -= (size_t)w; } return true; }
static void answer(int s, int code, const char *type, const char *b, size_t n) {
  char h[500]; const char *w = code == 200 ? "OK" : code == 201 ? "Created" : code == 403 ? "Forbidden" : code == 404 ? "Not Found" : code == 411 ? "Length Required" : code == 415 ? "Unsupported Media Type" : code == 507 ? "Insufficient Storage" : code == 503 ? "Service Unavailable" : "Bad Request";
  int k = snprintf(h, sizeof h, "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nX-Frame-Options: DENY\r\nContent-Security-Policy: default-src 'self' 'unsafe-inline'; img-src 'self' data:; frame-ancestors 'none'\r\nConnection: close\r\n\r\n", code, w, type, n); all(s, h, (size_t)k); if (n) all(s, b, n);
}
static void says(int s, int code, const char *t) { answer(s, code, "text/plain; charset=utf-8", t, strlen(t)); }
static bool header(const char *req, const char *name, char *o, size_t n) { size_t l = strlen(name); for (const char *p = strstr(req, "\r\n"); p; p = strstr(p + 2, "\r\n")) if (!strncasecmp(p + 2, name, l) && p[2 + l] == ':') { p += 3 + l; while (*p == ' ') p++; snprintf(o, n, "%.*s", (int)strcspn(p, "\r"), p); return true; } return false; }
static bool plain(char *o, size_t n, const char *in, size_t len) {      // %41 -> A; then: is it one name, and no trick?
  size_t k = 0; for (size_t i = 0; i < len; i++) { int c = (unsigned char)in[i]; if (c == '%') { char x[3]; if (i + 2 >= len || !isxdigit((unsigned char)in[i + 1]) || !isxdigit((unsigned char)in[i + 2])) return false; x[0] = in[i + 1]; x[1] = in[i + 2]; x[2] = 0; c = (int)strtol(x, NULL, 16); i += 2; } if (c < 32 || c == 127 || c == '/' || c == '\\' || k + 1 >= n) return false; o[k++] = (char)c; } o[k] = 0; return k && *o != '.' && k < 220;
}
static bool wanted(const Sys *y, const char *f) { return sys_takes(y, f, true) || (y->disc && sys_part(f)) || sys_own(y, f); }
static void take(int s, const char *path, const char *req, const char *body, size_t have) {
  char v[80], id[20], name[240], d[500], to[800], part[810]; const char *q = strchr(path, '/'); if (!header(req, "X-Vesper", v, sizeof v)) { says(s, 403, "no"); return; } if (!q || q == path || (size_t)(q - path) >= sizeof id) { says(s, 404, "no such system"); return; } snprintf(id, sizeof id, "%.*s", (int)(q - path), path); const Sys *y = sys_get(id); if (!y || !plain(name, sizeof name, q + 1, strlen(q + 1))) { says(s, 400, "a name the console cannot use"); return; }
  if (!wanted(y, name)) { says(s, 415, "not a game of this console's"); return; } if (!header(req, "Content-Length", v, sizeof v) || !isdigit((unsigned char)*v)) { says(s, 411, "how long is it?"); return; } long long size = atoll(v), got = 0; if (size < 1 || size > 9LL << 30) { says(s, 400, "an empty file"); return; }
  const char *own = sys_own(y, name); if (own) { fmts(d, sizeof d, "%s/roms/bios", dir_data()); snprintf(name, sizeof name, "%s", own); } else fmts(d, sizeof d, "%s/roms/%s", dir_data(), y->id); mkdirs(d); struct statvfs f; if (!statvfs(d, &f) && (long long)f.f_bavail * (long long)f.f_frsize < size + 200000000) { says(s, 507, "the console's card is full"); return; }
  fmts(to, sizeof to, "%s/%s", d, name); static int turn; pthread_mutex_lock(&mu); int me = turn++; snprintf(last, sizeof last, "%s", name); pct = 0; status(); pthread_mutex_unlock(&mu); fmts(part, sizeof part, "%s/.%d.part", d, me); int o = open(part, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC | O_NOFOLLOW, 0644); bool good = o >= 0; char e[60] = ""; if (header(req, "Expect", e, sizeof e)) all(s, "HTTP/1.1 100 Continue\r\n\r\n", 25);
  char *b = malloc(1 << 18); long long since = 0; if (!b) good = false; if (have > (size_t)size) have = (size_t)size; for (const char *p = body; good && have;) { ssize_t w = write(o, p, have); if (w <= 0) good = false; else { p += w; have -= (size_t)w; got += w; } }
  while (good && got < size) { ssize_t r = recv(s, b, (size_t)(size - got < 1 << 18 ? size - got : 1 << 18), 0); if (r <= 0) { good = false; break; } for (ssize_t a = 0; a < r && good;) { ssize_t w = write(o, b + a, (size_t)(r - a)); if (w <= 0) good = false; else a += w; } got += r; if ((since += r) > 16 << 20) { fdatasync(o); since = 0; } int k = (int)(got * 99 / size); if (k != pct) { pthread_mutex_lock(&mu); pct = k; status(); pthread_mutex_unlock(&mu); } } free(b);
  if (o >= 0 && (fsync(o) | close(o))) good = false; if (good) good = !rename(part, to); if (!good && o >= 0) unlink(part); pthread_mutex_lock(&mu); pct = 100; if (good) { count++; snprintf(last, sizeof last, "%s", name); } status(); pthread_mutex_unlock(&mu); says(s, good ? 201 : 400, good ? "here" : "it did not come in whole"); vlog("%s: %s (%lld bytes)", y->id, good ? "a game came in" : "one did not come in whole", got);
}
static void what(int s) { char b[12000]; int n = snprintf(b, sizeof b, "{\"open\":\"%s\",\"systems\":[", open_); for (int i = 0, k = 0; i < NSYS; i++) if (sys_there(&SYS[i])) n += snprintf(b + n, sizeof b - (size_t)n, "%s{\"id\":\"%s\",\"name\":\"%s\",\"ext\":\"%s\",\"disc\":%s,\"ask\":\"%s\"}", k++ ? "," : "", SYS[i].id, SYS[i].name, SYS[i].ext, SYS[i].disc ? "true" : "false", SYS[i].ask ? SYS[i].ask + (*SYS[i].ask == '+') : ""); n += snprintf(b + n, sizeof b - (size_t)n, "]}"); answer(s, 200, "application/json", b, (size_t)n); }
static bool bare(const char *h) { char a[80]; snprintf(a, sizeof a, "%s", h); char *c = strrchr(a, ':'); if (c && !strchr(a, '[')) *c = 0; struct in_addr x; return inet_pton(AF_INET, a, &x) == 1 || !strcmp(a, "localhost") || *a == '['; }
static void *serve(void *u) {
  int s = (int)(intptr_t)u; char r[8200]; size_t n = 0; char *end = NULL; while (n < sizeof r - 1) { ssize_t k = recv(s, r + n, sizeof r - 1 - n, 0); if (k <= 0) break; n += (size_t)k; r[n] = 0; if ((end = strstr(r, "\r\n\r\n"))) break; }
  char verb[8] = "", path[1000] = "", host[100] = ""; if (end) { *end = 0; size_t head = (size_t)(end + 4 - r); if (sscanf(r, "%7s %999s", verb, path) != 2 || !header(r, "Host", host, sizeof host) || !bare(host)) says(s, 403, "Open it by the address that is on the television");
    else if (!strcmp(verb, "PUT") && !strncmp(path, "/add/", 5)) take(s, path + 5, r, r + head, n - head); else if (strcmp(verb, "GET")) says(s, 400, "no"); else if (!strcmp(path, "/what")) what(s); else if (!strcmp(path, "/") || !strncmp(path, "/?", 2)) { char p[400]; size_t l = 0; char *t = read_all(fmts(p, sizeof p, "%s/drop.html", dir_share()), &l); if (t) answer(s, 200, "text/html; charset=utf-8", t, l); else says(s, 404, "the page is not there"); free(t); } else says(s, 404, "There is nothing here"); }
  shutdown(s, SHUT_WR); struct timeval t = {.tv_sec = 1}; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t); for (int i = 0; i < 40 && recv(s, r, sizeof r, 0) > 0; i++); close(s); pthread_mutex_lock(&mu); busy_--; pthread_mutex_unlock(&mu); return NULL;      // (what is still under way is read, or the browser never sees the answer)
}
int main(int c, char **v) {
  prctl(PR_SET_PDEATHSIG, SIGTERM); signal(SIGPIPE, SIG_IGN); if (c > 1 && sys_get(v[1])) open_ = v[1]; const char *want = getenv("DROP_PORT"); int P[] = {want ? atoi(want) : 80, 8080, 8081}, l = -1;
  for (int i = 0; i < 3 && l < 0; i++) { l = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0); int on = 1; setsockopt(l, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on); struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons((uint16_t)P[i]), .sin_addr.s_addr = INADDR_ANY}; if (bind(l, (struct sockaddr *)&a, sizeof a) || listen(l, 16)) { close(l); l = -1; } else port = P[i]; } if (l < 0) { vlog("no port to be had: %s", strerror(errno)); return 1; } status(); vlog("open on port %d", port);
  for (;;) { int s = accept4(l, NULL, NULL, SOCK_CLOEXEC); if (s < 0) { if (errno == EINTR) continue; usleep(100000); continue; } struct timeval t = {.tv_sec = 30}; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t); setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &t, sizeof t); pthread_mutex_lock(&mu); bool room = busy_ < 8; if (room) busy_++; pthread_mutex_unlock(&mu); pthread_t h; if (!room || pthread_create(&h, NULL, serve, (void *)(intptr_t)s)) { if (room) { pthread_mutex_lock(&mu); busy_--; pthread_mutex_unlock(&mu); } says(s, 503, "one moment"); close(s); continue; } pthread_detach(h); }
}
