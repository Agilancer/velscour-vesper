// vesper-web: the Web Player. It plays a game that lives on GitHub (or any site) in a full-screen browser.
//
// The browser never speaks to the internet for the game's own files. It speaks to this program, on this machine:
//     http://<id>.localhost:7717/<the path the site has>
// - A GitHub game is pinned to ONE commit while it is played: git's own listing of that commit says which files there
//   are and the hash of each, so no run ever mixes two versions, and an update fetches only the files that changed.
// - A file is fetched when it is first asked for, checked against its hash, and kept in <data>/web/store under it.
//   So a game is streamed the first time and local from then on; "keep" fetches the rest, and it plays with no network.
// - A site whose files are not the repository's (one built by a bundler) is read through and remembered page by page.
// - The address is the same however the files come, and with it the game's saves (a browser keeps them by address).
//
//   vesper-web play <id>          serve it, open the browser on it, end when the browser ends
//   vesper-web keep <id>          fetch everything           vesper-web drop <id>   forget it, files and all (not its saves)
//   vesper-web add <where>        owner/repo, or an address  vesper-web scan <who>  whose games does this GitHub name publish
//   vesper-web renew <id>         a game that comes with the console and lives on GitHub: fetch the version its branch has now   vesper-web back <id>   play the one before it again
//   vesper-web shelf list         what games there are that do not come with the console     vesper-web get <id>    fetch one of them (`drop` puts it back)
//   vesper-web serve <id>         serve only (for a look from a desk: open the address it prints)
// How it goes is told in <run>/web/<id>.status (key=value), which the screens read.
#define _GNU_SOURCE
#include "common.h"
#include "json.h"
#include <arpa/inet.h>
#include <ctype.h>
#include <curl/curl.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <malloc.h>
#include <netinet/tcp.h>
#include <openssl/evp.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdlib.h>
#include <strings.h>
#include <sys/file.h>
#include <sys/prctl.h>
#include <sys/sendfile.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <zlib.h>

#define PORT 7717
#define AGENT "VelscourVesper/" VV_VERSION
static Kv game; static char id[104], repo[160], site[400], base[300];        // site: where it is published, ending in '/'; base: that address's path ("/vesperwrithe/")
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t cv = PTHREAD_COND_INITIALIZER;
static int ready; static char failure[200];                                   // ready: 0 looking, 1 go, -1 it cannot be played (failure says why)

// ---- how it goes ----
static struct { char phase[24], step[90]; long files, nfiles; long long bytes, nbytes; int64_t told; } P;
static void tell(bool now) {
  int64_t t = now_ms(); pthread_mutex_lock(&mu); if (!now && t - P.told < 150) { pthread_mutex_unlock(&mu); return; } P.told = t; char p[400], b[900];
  int n = snprintf(b, sizeof b, "phase=%s\nstep=%s\nfiles=%ld\nof=%ld\nbytes=%lld\nofbytes=%lld\nerror=%s\n", P.phase, P.step, P.files, P.nfiles, P.bytes, P.nbytes, failure); write_atomic(fmts(p, sizeof p, "%s/web/%s.status", dir_run(), id), b, (size_t)n); pthread_mutex_unlock(&mu);
}
static void step(const char *s) { pthread_mutex_lock(&mu); snprintf(P.step, sizeof P.step, "%s", s); pthread_mutex_unlock(&mu); tell(true); }   // the same for a person to read
static void phase(const char *s) { pthread_mutex_lock(&mu); snprintf(P.phase, sizeof P.phase, "%s", s); pthread_mutex_unlock(&mu); tell(true); }

// ---- fetching ----
typedef struct { char *b; size_t n, cap; } Buf;
static size_t w_buf(char *p, size_t s, size_t n, void *u) { Buf *b = u; n *= s; if (b->n + n + 1 > b->cap) { size_t c = (b->n + n + 1) * 2; char *q = realloc(b->b, c); if (!q) return 0; b->b = q; b->cap = c; } memcpy(b->b + b->n, p, n); b->n += n; b->b[b->n] = 0; return n; }
typedef struct { char etag[120], type[100]; } Head;
static size_t w_head(char *p, size_t s, size_t n, void *u) {
  Head *h = u; n *= s; struct { const char *k; char *o; size_t c; } w[] = {{"etag:", h->etag, sizeof h->etag}, {"content-type:", h->type, sizeof h->type}};
  for (int i = 0; i < 2; i++) { size_t k = strlen(w[i].k); if (n > k && !strncasecmp(p, w[i].k, k)) { snprintf(w[i].o, w[i].c, "%.*s", (int)(n - k), p + k); trim(w[i].o); } } return n;
}
static CURL *easy(const char *url, long secs) {
  CURL *c = curl_easy_init(); if (!c) return NULL; curl_easy_setopt(c, CURLOPT_URL, url); curl_easy_setopt(c, CURLOPT_USERAGENT, AGENT); curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L); curl_easy_setopt(c, CURLOPT_MAXREDIRS, 5L); curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
  curl_easy_setopt(c, CURLOPT_PROTOCOLS_STR, "https,http"); curl_easy_setopt(c, CURLOPT_REDIR_PROTOCOLS_STR, "https,http"); curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, ""); curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 6L); curl_easy_setopt(c, CURLOPT_LOW_SPEED_LIMIT, 200L); curl_easy_setopt(c, CURLOPT_LOW_SPEED_TIME, 15L); if (secs) curl_easy_setopt(c, CURLOPT_TIMEOUT, secs); return c;
}
static long fetch(const char *url, Buf *out, Head *h, const char *accept, const char *etag, long secs) {   // the answer's code, 0 when there was none
  out->n = 0; CURL *c = easy(url, secs); if (!c) return 0; long code = 0; struct curl_slist *hs = NULL; char t[200]; if (accept) hs = curl_slist_append(hs, fmts(t, sizeof t, "Accept: %s", accept)); if (etag && *etag) hs = curl_slist_append(hs, fmts(t, sizeof t, "If-None-Match: %s", etag));
  if (hs) curl_easy_setopt(c, CURLOPT_HTTPHEADER, hs); curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, w_buf); curl_easy_setopt(c, CURLOPT_WRITEDATA, out); if (h) { memset(h, 0, sizeof *h); curl_easy_setopt(c, CURLOPT_HEADERFUNCTION, w_head); curl_easy_setopt(c, CURLOPT_HEADERDATA, h); }
  CURLcode r = curl_easy_perform(c); if (r == CURLE_OK) curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code); else vlog("%s: %s", url, curl_easy_strerror(r)); curl_easy_cleanup(c); curl_slist_free_all(hs); return code;
}
static char *join(const char *b, const char *rel, char *out, size_t n) {     // an address in a page, made whole
  CURLU *u = curl_url(); char *s = NULL; *out = 0; if (u && !curl_url_set(u, CURLUPART_URL, b, 0) && !curl_url_set(u, CURLUPART_URL, rel, CURLU_URLENCODE) && !curl_url_get(u, CURLUPART_URL, &s, 0)) snprintf(out, n, "%s", s); curl_free(s); curl_url_cleanup(u); return out;
}

// ---- the store: every file under git's hash of it ----
typedef struct { EVP_MD_CTX *c; } Sha;
static Sha sha_begin(long long size) { Sha s = {EVP_MD_CTX_new()}; char h[40]; int n = snprintf(h, sizeof h, "blob %lld", size) + 1; EVP_DigestInit_ex(s.c, EVP_sha1(), NULL); EVP_DigestUpdate(s.c, h, (size_t)n); return s; }
static void sha_end(Sha *s, char out[41]) { unsigned char d[20]; unsigned n = 0; EVP_DigestFinal_ex(s->c, d, &n); EVP_MD_CTX_free(s->c); for (int i = 0; i < 20; i++) snprintf(out + i * 2, 3, "%02x", d[i]); }
static void sha_of(const void *p, size_t n, char out[41]) { Sha s = sha_begin((long long)n); EVP_DigestUpdate(s.c, p, n); sha_end(&s, out); }
static char *store_path(char *o, size_t n, const char *sha) { return fmts(o, n, "%s/web/store/%.2s/%.40s", dir_data(), sha, sha); }
static bool stored(const char *sha, long long size) { char p[400]; struct stat st; return !stat(store_path(p, sizeof p, sha), &st) && st.st_size == size; }   // (a file cut short by the power going is the wrong size, and is fetched again)
static bool store_put(const char *sha, const void *b, size_t n) {
  char p[400], t[440]; static unsigned serial; store_path(p, sizeof p, sha); fmts(t, sizeof t, "%s.%d.%u", p, (int)getpid(), __atomic_add_fetch(&serial, 1, __ATOMIC_RELAXED));
  int fd = open(t, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644); if (fd < 0) { mkparent(p); fd = open(t, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644); } if (fd < 0) return false;
  const char *q = b; size_t left = n; while (left) { ssize_t w = write(fd, q, left); if (w < 0 && errno == EINTR) continue; if (w <= 0) { close(fd); unlink(t); return false; } q += w; left -= (size_t)w; } close(fd); if (rename(t, p)) { unlink(t); return false; } return true;
}

// ---- a commit's listing ----
typedef struct { char sha[41]; long long size; char *path; } File;
typedef struct { File *a; int n, cap; char commit[48], branch[100], dir[100]; } List;   // dir: the folder of the repository that is the site, "" or "docs/"
static List L;
static int by_path(const void *a, const void *b) { return strcmp(((const File *)a)->path, ((const File *)b)->path); }
static int by_sha(const void *a, const void *b) { return strcmp(((const File *)a)->sha, ((const File *)b)->sha); }
static void list_add(List *l, const char *sha, long long size, const char *path) { if (l->n == l->cap) { int c = l->cap ? l->cap * 2 : 1024; File *q = realloc(l->a, (size_t)c * sizeof *q); if (!q) return; l->a = q; l->cap = c; } File *f = &l->a[l->n++]; snprintf(f->sha, sizeof f->sha, "%.40s", sha); f->size = size; f->path = strdup(path); }
static void list_free(List *l) { for (int i = 0; i < l->n; i++) free(l->a[i].path); free(l->a); memset(l, 0, sizeof *l); }
static File *list_find(const List *l, const char *path) { File k = {.path = (char *)path}; return l->n ? bsearch(&k, l->a, (size_t)l->n, sizeof k, by_path) : NULL; }
static char *list_path(char *o, size_t n, const char *i) { return fmts(o, n, "%s/web/%s/listing", dir_data(), i); }
static bool list_read(List *l, const char *file) {
  char *t = read_all(file, NULL), *sv = NULL; if (!t) return false; char *h = strtok_r(t, "\n", &sv); l->dir[0] = 0;
  if (h && sscanf(h, "vesper-listing 1 %47s %99s %99s", l->commit, l->branch, l->dir) >= 2) for (char *q = strtok_r(NULL, "\n", &sv); q; q = strtok_r(NULL, "\n", &sv)) { char s[41]; long long z; int k = 0; if (sscanf(q, "%40s %lld %n", s, &z, &k) == 2 && k) list_add(l, s, z, q + k); }
  free(t); return l->n > 0;                                                    // (written sorted)
}
static bool list_load(List *l, const char *i) { char p[400]; return list_read(l, list_path(p, sizeof p, i)); }
static bool list_save(const List *l) { char *b = NULL, p[400]; size_t n = 0; FILE *f = open_memstream(&b, &n); if (!f) return false; fprintf(f, "vesper-listing 1 %s %s %s\n", l->commit, l->branch, l->dir); for (int i = 0; i < l->n; i++) fprintf(f, "%s %lld %s\n", l->a[i].sha, l->a[i].size, l->a[i].path); fclose(f); mkparent(list_path(p, sizeof p, id)); bool ok = write_atomic(p, b, n); free(b); return ok; }

#define API "https://api.github.com"
static const char *api(void) { const char *e = getenv("VV_API"); return e ? e : API; }
static const char *raw(void) { const char *e = getenv("VV_RAW"); return e ? e : "https://raw.githubusercontent.com"; }
static bool head_of(const char *branch, char out[48], long secs) { char u[500]; Buf b = {0}; long c = fetch(fmts(u, sizeof u, "%s/repos/%s/commits/%s", api(), repo, branch), &b, NULL, "application/vnd.github.sha", NULL, secs); bool ok = c == 200 && b.n >= 40 && b.n < 48; if (ok) snprintf(out, 48, "%.40s", b.b); else if (c == 403 || c == 429) vlog("GitHub asks us to wait"); free(b.b); return ok; }
static bool tree_of(List *l, long secs) {                                      // git's listing of l->commit
  char u[500]; Buf b = {0}; long c = fetch(fmts(u, sizeof u, "%s/repos/%s/git/trees/%s?recursive=1", api(), repo, l->commit), &b, NULL, "application/vnd.github+json", NULL, secs); bool cut = false; if (c != 200) { free(b.b); return false; }
  char k[64], v[1200]; const char *p = js_ws(b.b); if (*p == '{') p++; const char *q;
  while ((q = js_key(p, k, sizeof k))) {
    if (!strcmp(k, "truncated")) { p = js_val(q, v, sizeof v); cut = !strcmp(v, "true"); } else if (strcmp(k, "tree") || *q != '[') p = js_skip(q);
    else { p = js_ws(q + 1); while (*p == '{') { char path[1200] = "", type[12] = "", sha[44] = ""; long long z = 0; const char *e; p++; while ((e = js_key(p, k, sizeof k))) { if (!strcmp(k, "path")) p = js_val(e, path, sizeof path); else if (!strcmp(k, "type")) p = js_val(e, type, sizeof type); else if (!strcmp(k, "sha")) p = js_val(e, sha, sizeof sha); else if (!strcmp(k, "size")) { p = js_val(e, v, sizeof v); z = atoll(v); } else p = js_skip(e); } p = js_ws(p); if (*p == '}') p = js_ws(p + 1); if (!strcmp(type, "blob") && strlen(sha) == 40 && *path) list_add(l, sha, z, path); } if (*p == ']') p++; }
  }
  free(b.b); if (cut) { vlog("%s is too large to be listed whole", repo); return false; } qsort(l->a, (size_t)l->n, sizeof *l->a, by_path); return l->n > 0;
}
static void set_key(const char *k, const char *v) { Kv o = {0}; char p[400]; kv_load(&o, game_path(p, sizeof p, id)); kv_set(&o, k, v); kv_save(&o, p); kv_free(&o); kv_set(&game, k, v); }
static int words(const char *key, char w[12][60]) { int n = 0; char t[600], *sv = NULL; snprintf(t, sizeof t, "%s", kv_get(&game, key, "")); for (char *q = strtok_r(t, " ", &sv); q && n < 12; q = strtok_r(NULL, " ", &sv)) snprintf(w[n++], 60, "%s", q); return n; }
static bool under(const char *path, const char *w) { size_t l = strlen(w), n = strlen(path); if (*w == '*') return n >= l - 1 && !strcmp(path + n - (l - 1), w + 1); return !strncmp(path, w, l) && path[l] == '/'; }      // a folder, or "*.end"
static List card; static bool renewing;                                        // (renew) what the card itself has of it; nothing else is asked for but what the game takes
static bool skipped(const char *path) { static char no[12][60], yes[12][60]; static int n = -1, m; if (n < 0) { n = words("skip", no); m = words("takes", yes); } for (int i = 0; i < n; i++) if (under(path, no[i])) return true; if (renewing) { for (int i = 0; i < m; i++) if (under(path, yes[i])) return false; return true; } return path[0] == '.'; }
static bool on_card(const File *f) { File *c = card.n ? list_find(&card, f->path) : NULL; return c && !strcmp(c->sha, f->sha); }
static bool here(const File *f) { return on_card(f) || stored(f->sha, f->size); }

// Which commit is played? The one GitHub has now, if it can be asked in good time; else the one we have.
static int settle(void) {                                                      // 1: a listing stands ready (L); 0: read the site itself through; -1: neither
  bool have = list_load(&L, id); if (!*repo) return 0; char head[48]; const char *br = kv_get(&game, "branch", have ? L.branch : NULL); char bb[100] = ""; if (br) snprintf(bb, sizeof bb, "%s", br);
  if (!*bb) { char u[400], k[64], v[1200]; Buf b = {0}; if (fetch(fmts(u, sizeof u, "%s/repos/%s", api(), repo), &b, NULL, "application/vnd.github+json", NULL, 20) == 200) { const char *p = js_ws(b.b), *q; if (*p == '{') p++; while ((q = js_key(p, k, sizeof k))) { p = js_val(q, v, sizeof v); if (!strcmp(k, "default_branch")) snprintf(bb, sizeof bb, "%.99s", v); } } free(b.b); if (!*bb) return have ? 1 : 0; }
  if (!head_of(bb, head, have ? 6 : 20)) return have ? 1 : 0;
  if (have && !strcmp(head, L.commit)) return 1; if (!have && !strcmp(head, kv_get(&game, "unlike", ""))) return 0;
  // is the site this branch's own files? then its front page is one of them, byte for byte
  Buf pg = {0}; char s[41] = ""; bool seen = !have && fetch(site, &pg, NULL, NULL, NULL, 20) == 200; if (seen) sha_of(pg.b, pg.n, s); free(pg.b);
  const char *tryb[] = {bb, "gh-pages"}; for (int i = 0; i < 2; i++) {
    List l = {0}; snprintf(l.branch, sizeof l.branch, "%s", tryb[i]); if (i && (have || !strcmp(bb, "gh-pages") || !head_of("gh-pages", head, 15))) break; snprintf(l.commit, sizeof l.commit, "%s", head); if (!tree_of(&l, 60)) { list_free(&l); if (have) return 1; continue; }
    if (have) snprintf(l.dir, sizeof l.dir, "%s", L.dir);
    else { static const char *const dirs[] = {"", "docs/"}; bool hit = false; for (int d = 0; d < 2 && !hit; d++) { char ix[40]; File *f = list_find(&l, fmts(ix, sizeof ix, "%sindex.html", dirs[d])); if (f && (seen ? !strcmp(f->sha, s) : !d && !list_find(&l, "vite.config.js") && !list_find(&l, "vite.config.ts") && !list_find(&l, "webpack.config.js"))) { snprintf(l.dir, sizeof l.dir, "%s", dirs[d]); hit = true; } } if (!hit) { list_free(&l); continue; } }
    vlog("%s at %.10s: %d files", repo, l.commit, l.n); list_free(&L); L = l; list_save(&L); char p[500]; fmts(p, sizeof p, "rm -rf '%s/web/%s/browser/Default/Cache' '%s/web/%s/browser/Default/Code Cache'", dir_data(), id, dir_data(), id); if (system(p)) { /* nothing was there */ } return 1;   // (what the browser remembered was the version before)
  }
  if (!have) { char h0[48]; if (head_of(bb, h0, 10)) set_key("unlike", h0); } return have ? 1 : 0;
}

static int site_misses;                                                        // the site's own copy first (made to be fetched from), then GitHub's raw one at the very commit
static bool get_file(const File *f, const char *rel) {
  if (stored(f->sha, f->size)) return true; char u[1800], e[1300]; char *esc = NULL; { size_t o = 0; for (const char *p = f->path; *p && o < sizeof e - 4; p++) { if (isalnum((unsigned char)*p) || strchr("-_.~/", *p)) e[o++] = *p; else o += (size_t)snprintf(e + o, 4, "%%%02X", (unsigned char)*p); } e[o] = 0; esc = e + (rel - f->path ? strlen(L.dir) : 0); }
  for (int turn = 0; turn < 5; turn++) {
    bool own = turn == 0 && __atomic_load_n(&site_misses, __ATOMIC_RELAXED) < 6; if (turn == 0 && !own) continue; Buf b = {0};
    long c = fetch(own ? fmts(u, sizeof u, "%s%s", site, esc) : fmts(u, sizeof u, "%s/%s/%s/%s", raw(), repo, L.commit, e), &b, NULL, NULL, NULL, 0); char s[41] = ""; if (c == 200) sha_of(b.b ? b.b : "", b.n, s);
    bool ok = !strcmp(s, f->sha) && store_put(s, b.b ? b.b : "", b.n); size_t n = b.n; free(b.b);
    if (ok) { if (own) __atomic_store_n(&site_misses, 0, __ATOMIC_RELAXED); pthread_mutex_lock(&mu); P.bytes += (long long)n; P.files++; pthread_mutex_unlock(&mu); tell(false); return true; }
    if (own) __atomic_add_fetch(&site_misses, 1, __ATOMIC_RELAXED); else if (c == 404) return false; else usleep((useconds_t)(300000 << turn) + (useconds_t)(random() % 200000));
  }
  return false;
}
static bool get_once(const File *f, const char *rel) {                         // two that ask for the same file at once wait for one fetch
  static struct { char sha[41]; } busy[64]; int k = -1; pthread_mutex_lock(&mu);
  for (;;) { bool on = false; k = -1; for (int i = 0; i < 64; i++) { if (!strcmp(busy[i].sha, f->sha)) on = true; if (!busy[i].sha[0]) k = i; } if (!on) break; pthread_cond_wait(&cv, &mu); }
  if (k >= 0) memcpy(busy[k].sha, f->sha, 41); pthread_mutex_unlock(&mu); bool ok = get_file(f, rel); pthread_mutex_lock(&mu); if (k >= 0) busy[k].sha[0] = 0; pthread_cond_broadcast(&cv); pthread_mutex_unlock(&mu); return ok;
}

// ---- a site read through, for one that is no repository's own files ----
static bool live_get(const char *path, char *file, size_t fn, char *type, size_t tn) {   // path: with no leading '/', no query
  char s[41], u[1800], m[500], rel[1300]; snprintf(rel, sizeof rel, "./%s", path); sha_of(path, strlen(path), s); fmts(file, fn, "%s/web/%s/pages/%s", dir_data(), id, s); fmts(m, sizeof m, "%s.about", file); Kv a = {0}; bool have = kv_load(&a, m) && !access(file, R_OK); static char fresh[4096][41]; static int nf;
  pthread_mutex_lock(&mu); bool seen = false; for (int i = 0; i < nf && !seen; i++) seen = !strcmp(fresh[i], s); pthread_mutex_unlock(&mu); snprintf(type, tn, "%s", kv_get(&a, "type", ""));
  if (have && seen) { kv_free(&a); return true; } Buf b = {0}; Head h; long c = fetch(join(site, rel, u, sizeof u), &b, &h, NULL, have ? kv_get(&a, "etag", "") : NULL, have ? 20 : 0);
  if (c == 200) { mkparent(file); kv_set(&a, "etag", h.etag); kv_set(&a, "type", h.type); kv_set(&a, "path", path); snprintf(type, tn, "%s", h.type); have = write_atomic(file, b.b ? b.b : "", b.n) && kv_save(&a, m); pthread_mutex_lock(&mu); P.files++; P.bytes += (long long)b.n; pthread_mutex_unlock(&mu); tell(false); }
  if (c == 200 || c == 304) { pthread_mutex_lock(&mu); if (nf < 4096) memcpy(fresh[nf++], s, 41); pthread_mutex_unlock(&mu); } else if (c == 404 || c == 410) have = false; free(b.b); kv_free(&a); return have;
}

// ---- serving the browser ----
static const char *mime(const char *p) {
  static const char *const T[][2] = {{"html", "text/html; charset=utf-8"}, {"js", "text/javascript; charset=utf-8"}, {"mjs", "text/javascript; charset=utf-8"}, {"css", "text/css; charset=utf-8"}, {"json", "application/json"}, {"webmanifest", "application/manifest+json"}, {"wasm", "application/wasm"}, {"png", "image/png"}, {"jpg", "image/jpeg"}, {"jpeg", "image/jpeg"}, {"gif", "image/gif"}, {"webp", "image/webp"}, {"avif", "image/avif"}, {"svg", "image/svg+xml"}, {"ico", "image/x-icon"}, {"ogg", "audio/ogg"}, {"opus", "audio/ogg"}, {"mp3", "audio/mpeg"}, {"m4a", "audio/mp4"}, {"wav", "audio/wav"}, {"flac", "audio/flac"}, {"mp4", "video/mp4"}, {"webm", "video/webm"}, {"ttf", "font/ttf"}, {"otf", "font/otf"}, {"woff", "font/woff"}, {"woff2", "font/woff2"}, {"txt", "text/plain; charset=utf-8"}, {"md", "text/plain; charset=utf-8"}, {"xml", "application/xml"}, {"glb", "model/gltf-binary"}, {"gltf", "model/gltf+json"}};
  const char *d = strrchr(p, '.'); if (d && !strchr(d, '/')) for (size_t i = 0; i < sizeof T / sizeof *T; i++) if (!strcasecmp(d + 1, T[i][0])) return T[i][1]; return "application/octet-stream";
}
static bool sendall(int s, const char *b, size_t n) { while (n) { ssize_t w = send(s, b, n, MSG_NOSIGNAL); if (w < 0 && errno == EINTR) continue; if (w <= 0) return false; b += w; n -= (size_t)w; } return true; }
static bool answer(int s, int code, const char *type, const char *more, const char *body, size_t n, bool head) { char h[700]; int k = snprintf(h, sizeof h, "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\nCache-Control: no-store\r\n%s\r\n", code, code == 200 ? "OK" : code == 302 ? "Found" : code == 404 ? "Not Found" : "Error", type, n, more ? more : ""); return sendall(s, h, (size_t)k) && (head || sendall(s, body, n)); }
static bool send_file(int s, const char *file, const char *type, const char *range, bool keep, bool head) {
  int fd = open(file, O_RDONLY | O_CLOEXEC); struct stat st; if (fd < 0 || fstat(fd, &st)) { if (fd >= 0) close(fd); return answer(s, 404, "text/plain", NULL, "gone", 4, head); }
  off_t a = 0, z = st.st_size - 1; bool part = false; long long x, y; if (range && !strncmp(range, "bytes=", 6)) { if (sscanf(range + 6, "%lld-%lld", &x, &y) == 2 && x >= 0 && y >= x) { a = x; if (y < z) z = y; part = true; } else if (sscanf(range + 6, "-%lld", &y) == 1 && range[6] == '-' && y > 0) { a = y > st.st_size ? 0 : st.st_size - y; part = true; } else if (sscanf(range + 6, "%lld-", &x) == 1 && x >= 0) { a = x; part = true; } }
  char h[700], cr[100] = ""; if (part && a >= st.st_size) { close(fd); return answer(s, 416, "text/plain", NULL, "", 0, head); } if (part) snprintf(cr, sizeof cr, "Content-Range: bytes %lld-%lld/%lld\r\n", (long long)a, (long long)z, (long long)st.st_size);
  int k = snprintf(h, sizeof h, "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %lld\r\nAccept-Ranges: bytes\r\n%sCache-Control: %s\r\n\r\n", part ? "206 Partial Content" : "200 OK", type, (long long)(z - a + 1), cr, keep ? "max-age=31536000" : "no-store"); int on = 1; setsockopt(s, IPPROTO_TCP, TCP_CORK, &on, sizeof on); bool ok = sendall(s, h, (size_t)k);
  while (ok && !head && a <= z) { ssize_t w = sendfile(s, fd, &a, (size_t)(z - a + 1)); if (w < 0 && errno == EINTR) continue; if (w <= 0) ok = false; } on = 0; setsockopt(s, IPPROTO_TCP, TCP_CORK, &on, sizeof on); close(fd); return ok;
}
static void unescape(char *s) { char *o = s; for (; *s; s++) { if (*s == '%' && isxdigit((unsigned char)s[1]) && isxdigit((unsigned char)s[2])) { char h[3] = {s[1], s[2], 0}; *o++ = (char)strtol(h, NULL, 16); s += 2; } else *o++ = *s; } *o = 0; }
static bool boot_page(int s, bool head) {                                      // the loading screen again, in the browser's own hand, so that the one hands over to the other unseen (src/ui/pages.c)
  char p[400]; char *t = read_all(fmts(p, sizeof p, "%s/boot.html", dir_share()), NULL); if (!t) return answer(s, 404, "text/plain", NULL, "no page", 7, head); char *b = NULL; size_t n = 0; FILE *f = open_memstream(&b, &n);
  for (const char *q = t; *q;) { if (!strncmp(q, "%TITLE%", 7)) { for (const char *c = kv_get(&game, "title", id); *c; c++) if (*c == '<') fputs("&lt;", f); else if (*c == '&') fputs("&amp;", f); else fputc(*c, f); q += 7; } else if (!strncmp(q, "%STEP%", 6)) { pthread_mutex_lock(&mu); fputs(P.step, f); pthread_mutex_unlock(&mu); q += 6; } else if (!strncmp(q, "%DOTS%", 6)) { fputs(strstr(kv_get(&game, "hero", ""), "-dots.") ? "pixelated" : "auto", f); q += 6; } else if (!strncmp(q, "%TINT%", 6)) { const char *c = kv_get(&game, "tint", ""); fputs(*c == '#' && strlen(c) == 7 && strspn(c + 1, "0123456789abcdefABCDEF") == 6 ? c : "#7a2a26", f); q += 6; } else fputc(*q++, f); }
  fclose(f); bool ok = answer(s, 200, "text/html; charset=utf-8", NULL, b, n, head); free(b); free(t); return ok;
}
static char *library_file(char *o, size_t n, const char *c) { return *c == '/' ? fmts(o, n, "%s", c) : fmts(o, n, "%s/library/%s", access(fmts(o, n, "%s/library/%s", dir_data(), c), R_OK) ? dir_share() : dir_data(), c); }
static char *cover_file(char *o, size_t n) { const char *c = kv_get(&game, "cover", ""); if (!*c) return fmts(o, n, "%s/art/blank.png", dir_share()); return library_file(o, n, c); }
static char *wide_file(char *o, size_t n) { const char *c = kv_get(&game, "hero", ""); return *c ? library_file(o, n, c) : cover_file(o, n); }
static char go[700];                                                           // where the browser is sent once all is ready
static bool own_page(int s, const char *path, bool head) {                     // /.vesper/...: what the console itself says to the browser
  char p[500]; if (!strcmp(path, "boot")) return boot_page(s, head); if (!strcmp(path, "cover")) return send_file(s, cover_file(p, sizeof p), mime(p), NULL, false, head); if (!strcmp(path, "wide")) return send_file(s, wide_file(p, sizeof p), mime(p), NULL, false, head); if (!strcmp(path, "font")) return send_file(s, fmts(p, sizeof p, "%s/fonts/Marcellus.ttf", dir_share()), "font/ttf", NULL, false, head);
  if (!strcmp(path, "font2")) return send_file(s, fmts(p, sizeof p, "%s/fonts/Barlow-Medium.ttf", dir_share()), "font/ttf", NULL, false, head);
  if (!strcmp(path, "up")) { phase("page"); return answer(s, 200, "text/plain", NULL, "", 0, head); }                                  // the boot page has been drawn
  if (!strcmp(path, "step")) { char b[90]; pthread_mutex_lock(&mu); snprintf(b, sizeof b, "%s", P.step); pthread_mutex_unlock(&mu); return answer(s, 200, "text/plain; charset=utf-8", NULL, b, strlen(b), head); }
  if (!strcmp(path, "ready")) { pthread_mutex_lock(&mu); while (!ready) pthread_cond_wait(&cv, &mu); int r = ready; pthread_mutex_unlock(&mu); return r > 0 ? answer(s, 200, "text/plain", NULL, go, strlen(go), head) : answer(s, 503, "text/plain", NULL, failure, strlen(failure), head); }
  return answer(s, 404, "text/plain", NULL, "", 0, head);
}
static bool serve(int s, char *path, const char *range, bool head) {
  path[strcspn(path, "?#")] = 0; unescape(path); if (strstr(path, "..")) return answer(s, 404, "text/plain", NULL, "", 0, head); if (!strncmp(path, "/.vesper/", 9)) return own_page(s, path + 9, head);
  size_t bl = strlen(base); if (strncmp(path, base, bl)) { char h[400]; if (strlen(path) + 1 == bl && !strncmp(path, base, bl - 1)) return answer(s, 302, "text/plain", fmts(h, sizeof h, "Location: %s\r\n", base), "", 0, head); return answer(s, 404, "text/plain", NULL, "", 0, head); }
  char rel[1300]; snprintf(rel, sizeof rel, "%s", path + bl); size_t n = strlen(rel); if (L.n && (!n || rel[n - 1] == '/')) snprintf(rel + n, sizeof rel - n, "index.html"); char file[500], type[100];
  if (L.n) { char full[1420]; File *f = list_find(&L, fmts(full, sizeof full, "%s%s", L.dir, rel)); if (!f) { char ix[1440]; if (list_find(&L, fmts(ix, sizeof ix, "%s/index.html", full))) { char h[1500]; return answer(s, 302, "text/plain", fmts(h, sizeof h, "Location: %s/\r\n", path), "", 0, head); } return answer(s, 404, "text/plain", NULL, "", 0, head); }
    if (!get_once(f, f->path + strlen(L.dir))) return answer(s, 502, "text/plain", NULL, "not to be had", 13, head); const char *t = mime(rel); return send_file(s, store_path(file, sizeof file, f->sha), t, range, strstr(t, "script") || strstr(t, "wasm"), head); }   // (scripts are left to the browser to remember, compiled; pictures and sound are on this card already)
  if (!live_get(rel, file, sizeof file, type, sizeof type)) return answer(s, 404, "text/plain", NULL, "", 0, head); return send_file(s, file, *type ? type : mime(rel), range, false, head);
}
static void *connection(void *arg) {
  int s = (int)(intptr_t)arg, on = 1; setsockopt(s, IPPROTO_TCP, TCP_NODELAY, &on, sizeof on); char b[16384]; size_t n = 0;
  for (;;) {
    char *e; while (!(e = n ? memmem(b, n, "\r\n\r\n", 4) : NULL)) { if (n >= sizeof b - 1) goto done; ssize_t r = recv(s, b + n, sizeof b - 1 - n, 0); if (r < 0 && errno == EINTR) continue; if (r <= 0) goto done; n += (size_t)r; }
    e[2] = 0; size_t used = (size_t)(e + 4 - b); char *l = strstr(b, "\r\n"), m[8] = "", path[2100] = "", range[100] = "", host[200] = ""; if (sscanf(b, "%7s %2099s", m, path) != 2) break; bool closing = false;
    for (; l; l = strstr(l, "\r\n")) { l += 2; if (!strncasecmp(l, "range:", 6)) sscanf(l + 6, " %99[^\r\n]", range); else if (!strncasecmp(l, "host:", 5)) sscanf(l + 5, " %199[^\r\n]", host); else if (!strncasecmp(l, "connection:", 11)) closing = strcasestr(l + 11, "close") && strcasestr(l + 11, "close") < l + 30; }
    bool head = !strcmp(m, "HEAD"), ok; char h[40]; host[strcspn(host, ":")] = 0; size_t hl = strlen(host); if (strcmp(host, "localhost") && strcmp(host, "127.0.0.1") && !(hl > 10 && !strcmp(host + hl - 10, ".localhost"))) ok = answer(s, 403, "text/plain", NULL, "", 0, head);   // (a page elsewhere that points its own name here is not answered)
    else if (!head && strcmp(m, "GET")) ok = answer(s, 405, "text/plain", fmts(h, sizeof h, "Allow: GET, HEAD\r\nConnection: close\r\n"), "", 0, false), closing = true; else ok = serve(s, path, *range ? range : NULL, head);
    if (!ok || closing) break; memmove(b, b + used, n - used); n -= used;
  }
done: close(s); return NULL;
}
static void *listener(void *arg) { int l = (int)(intptr_t)arg; pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED); pthread_attr_setstacksize(&a, 512 << 10); for (;;) { int s = accept4(l, NULL, NULL, SOCK_CLOEXEC); if (s < 0) { if (errno == EMFILE) usleep(50000); continue; } pthread_t t; if (pthread_create(&t, &a, connection, (void *)(intptr_t)s)) close(s); } return NULL; }

// ---- everything at once ----
typedef struct { File *f; CURL *c; Buf b; int turn; } Job;
static long left_to_get(File ***out, long long *bytes) { size_t dl = strlen(L.dir); long n = 0; *bytes = 0; File **a = malloc((size_t)(L.n + 1) * sizeof *a); for (int i = 0; i < L.n; i++) { File *f = &L.a[i]; if (strncmp(f->path, L.dir, dl) || skipped(f->path + dl) || here(f)) continue; a[n++] = f; *bytes += f->size; } *out = a; return n; }
static CURL *job_for(File *f, Buf *b, bool own) { char u[1800], e[1300]; size_t o = 0; for (const char *p = f->path; *p && o < sizeof e - 4; p++) { if (isalnum((unsigned char)*p) || strchr("-_.~/", *p)) e[o++] = *p; else o += (size_t)snprintf(e + o, 4, "%%%02X", (unsigned char)*p); } e[o] = 0; CURL *c = easy(own ? fmts(u, sizeof u, "%s%s", site, e + strlen(L.dir)) : fmts(u, sizeof u, "%s/%s/%s/%s", raw(), repo, L.commit, e), 0); curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, w_buf); curl_easy_setopt(c, CURLOPT_WRITEDATA, b); curl_easy_setopt(c, CURLOPT_PIPEWAIT, 1L); return c; }
static long one_by_one(File **todo, long n) {                                  // many small files, many at a time over one connection; how many could not be had
#define LANES 24
  CURLM *m = curl_multi_init(); curl_multi_setopt(m, CURLMOPT_PIPELINING, CURLPIPE_MULTIPLEX); curl_multi_setopt(m, CURLMOPT_MAX_HOST_CONNECTIONS, 8L); Job j[LANES] = {0}; long next = 0, bad = 0, miss = 0; int run = 0;
  for (;;) {
    for (int i = 0; i < LANES && next < n; i++) if (!j[i].f) { j[i] = (Job){.f = todo[next++]}; j[i].c = job_for(j[i].f, &j[i].b, miss < 12); j[i].turn = miss < 12 ? 0 : 1; curl_easy_setopt(j[i].c, CURLOPT_PRIVATE, &j[i]); curl_multi_add_handle(m, j[i].c); }
    curl_multi_perform(m, &run); CURLMsg *g; int q; bool any = false;
    while ((g = curl_multi_info_read(m, &q))) if (g->msg == CURLMSG_DONE) {
      Job *k; long code = 0; curl_easy_getinfo(g->easy_handle, CURLINFO_PRIVATE, &k); curl_easy_getinfo(g->easy_handle, CURLINFO_RESPONSE_CODE, &code); char s[41] = ""; if (g->data.result == CURLE_OK && code == 200) sha_of(k->b.b ? k->b.b : "", k->b.n, s); bool ok = !strcmp(s, k->f->sha) && store_put(s, k->b.b ? k->b.b : "", k->b.n); curl_multi_remove_handle(m, k->c); curl_easy_cleanup(k->c);
      if (ok) { if (!k->turn) miss = 0; pthread_mutex_lock(&mu); P.files++; P.bytes += k->f->size; pthread_mutex_unlock(&mu); } else if (!k->turn) miss++; free(k->b.b); k->b = (Buf){0};
      if (!ok && k->turn++ < 4) { if (code == 429 || code == 403 || code >= 500) sleep((unsigned)(k->turn * 2)); k->c = job_for(k->f, &k->b, false); curl_easy_setopt(k->c, CURLOPT_PRIVATE, k); curl_multi_add_handle(m, k->c); any = true; } else { if (!ok) { bad++; vlog("not to be had: %s", k->f->path); } k->f = NULL; any = true; }
    }
    tell(false); if (any) continue; if (!run && next >= n) break; curl_multi_poll(m, NULL, 0, 500, NULL);
  }
  curl_multi_cleanup(m); return bad;
}
static void warm(void) {                                                       // a game's scripts lead one to the next, and a browser would ask for them so, each waiting on the last: have them all here before it starts
  size_t dl = strlen(L.dir); File **a = malloc((size_t)(L.n + 1) * sizeof *a); long n = 0; long long all = 0;
  for (int i = 0; i < L.n; i++) { File *f = &L.a[i]; const char *e = strrchr(f->path, '.'); if (!e || f->size > 2 << 20 || strncmp(f->path, L.dir, dl) || skipped(f->path + dl) || stored(f->sha, f->size) || (strcmp(e, ".js") && strcmp(e, ".mjs") && strcmp(e, ".css") && strcmp(e, ".html"))) continue; a[n++] = f; all += f->size; }
  if (n && all < 40 << 20) { char q[90]; vlog("%ld scripts, %lld KB, ahead of the browser", n, all >> 10); step(fmts(q, sizeof q, "Fetching the game: %ld files", n)); one_by_one(a, n); } free(a);
}
// The whole commit as one packed file, unpacked as it comes in: far kinder to GitHub and the card than ten thousand requests.
typedef struct { z_stream z; bool on, bad; unsigned char out[65536], hdr[512]; size_t have; long long left, pad; int kind; char name[1300], longname[1300]; char *body; size_t bn; bool want; long long size; size_t dl; } Tar;
static void tar_done(Tar *t) {
  if (t->kind == 'L' || t->kind == 'x') { t->body[t->bn] = 0; if (t->kind == 'L') snprintf(t->longname, sizeof t->longname, "%s", t->body); else for (char *p = t->body; p < t->body + t->bn;) { long k = strtol(p, NULL, 10); char *s = strchr(p, ' '); if (k <= 0 || !s || p + k > t->body + t->bn + 1) break; if (!strncmp(s + 1, "path=", 5)) snprintf(t->longname, sizeof t->longname, "%.*s", (int)(p + k - 1 - (s + 6)), s + 6); p += k; } }
  else if (t->want) { char s[41]; sha_of(t->body, t->bn, s); char *in = strchr(t->name, '/'); File *f = in ? list_find(&L, in + 1) : NULL; if (f && !strcmp(f->sha, s) && store_put(s, t->body, t->bn)) { pthread_mutex_lock(&mu); P.files++; P.bytes += f->size; pthread_mutex_unlock(&mu); tell(false); } }
  free(t->body); t->body = NULL; t->bn = 0; t->want = false;
}
static void tar_feed(Tar *t, const unsigned char *p, size_t n) {
  while (n) {
    if (t->left) { size_t k = n < (size_t)t->left ? n : (size_t)t->left; if (t->body) { memcpy(t->body + t->bn, p, k); t->bn += k; } p += k; n -= k; t->left -= (long long)k; if (!t->left) { if (t->body) tar_done(t); } continue; }
    if (t->pad) { size_t k = n < (size_t)t->pad ? n : (size_t)t->pad; p += k; n -= k; t->pad -= (long long)k; continue; }
    size_t k = 512 - t->have; if (k > n) k = n; memcpy(t->hdr + t->have, p, k); t->have += k; p += k; n -= k; if (t->have < 512) return; t->have = 0; if (!t->hdr[0]) continue;
    char z[13]; memcpy(z, t->hdr + 124, 12); z[12] = 0; t->size = t->left = strtoll(z, NULL, 8); t->pad = (512 - t->size % 512) % 512; t->kind = t->hdr[156];
    if (t->kind == '0' || !t->kind) { char pre[156], nm[101]; memcpy(pre, t->hdr + 345, 155); pre[155] = 0; memcpy(nm, t->hdr, 100); nm[100] = 0; if (t->longname[0]) memcpy(t->name, t->longname, sizeof t->name); else snprintf(t->name, sizeof t->name, "%s%s%s", pre, *pre ? "/" : "", nm); t->longname[0] = 0; char *in = strchr(t->name, '/'); File *f = in ? list_find(&L, in + 1) : NULL; t->want = f && f->size == t->size && !strncmp(f->path, L.dir, t->dl) && !skipped(f->path + t->dl) && !here(f); } else t->want = false;
    if (t->want || ((t->kind == 'L' || t->kind == 'x') && t->size < 100000)) { t->body = malloc((size_t)t->size + 1); t->bn = 0; if (!t->size) tar_done(t); }
  }
}
static size_t w_tar(char *p, size_t s, size_t n, void *u) {
  Tar *t = u; n *= s; t->z.next_in = (unsigned char *)p; t->z.avail_in = (uInt)n; while (t->z.avail_in && !t->bad) { t->z.next_out = t->out; t->z.avail_out = sizeof t->out; int r = inflate(&t->z, Z_NO_FLUSH); if (r != Z_OK && r != Z_STREAM_END && r != Z_BUF_ERROR) { t->bad = true; break; } tar_feed(t, t->out, sizeof t->out - t->z.avail_out); if (r == Z_STREAM_END) break; } return t->bad ? 0 : n;
}
static bool whole(void) { char u[500]; Tar *t = calloc(1, sizeof *t); t->dl = strlen(L.dir); inflateInit2(&t->z, 31); CURL *c = easy(fmts(u, sizeof u, "%s/%s/tar.gz/%s", getenv("VV_PACK") ? getenv("VV_PACK") : "https://codeload.github.com", repo, L.commit), 0); curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, NULL); curl_easy_setopt(c, CURLOPT_FAILONERROR, 1L); curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, w_tar); curl_easy_setopt(c, CURLOPT_WRITEDATA, t); CURLcode r = curl_easy_perform(c); if (r) vlog("the pack: %s", curl_easy_strerror(r)); curl_easy_cleanup(c); inflateEnd(&t->z); free(t->body); free(t); return !r; }
static void gc(void) {                                                         // files no game's listing names any more
  char p[600]; List all = {0}; DIR *d = opendir(fmts(p, sizeof p, "%s/web", dir_data())); struct dirent *e; if (!d) return; while ((e = readdir(d))) if (safe_id(e->d_name) && strcmp(e->d_name, "store")) list_load(&all, e->d_name); closedir(d); for (int i = 0; i < all.n; i++) free(all.a[i].path); qsort(all.a, (size_t)all.n, sizeof *all.a, by_sha); int gone = 0;
  for (int h = 0; h < 256; h++) { char dir[500]; DIR *s = opendir(fmts(dir, sizeof dir, "%s/web/store/%02x", dir_data(), h)); if (!s) continue; while ((e = readdir(s))) { File k; if (e->d_name[0] == '.') continue; snprintf(k.sha, sizeof k.sha, "%.40s", e->d_name); if (strlen(e->d_name) != 40 || !bsearch(&k, all.a, (size_t)all.n, sizeof k, by_sha)) { struct stat st; if (!stat(fmts(p, sizeof p, "%s/%.80s", dir, e->d_name), &st) && time(NULL) - st.st_mtime > 600 && !unlink(p)) gone++; } } closedir(s); } free(all.a); if (gone) vlog("%d old files cleared", gone);
}
static int keep(void) {
  phase("looking"); int r = settle(); if (r < 1) { snprintf(failure, sizeof failure, "%s", r ? "No network" : "This game can only be streamed"); phase("failed"); return 3; } File **todo; long long bytes; long n = left_to_get(&todo, &bytes); P.nfiles = n; P.nbytes = bytes; long long all = 0; for (int i = 0; i < L.n; i++) if (!skipped(L.a[i].path + strlen(L.dir))) all += L.a[i].size; phase("fetching"); vlog("%ld files, %lld MB to fetch", n, bytes >> 20);
  if (n > 1500 || (n > 200 && bytes > all / 2)) { whole(); free(todo); n = left_to_get(&todo, &bytes); } long bad = n ? one_by_one(todo, n) : 0; free(todo); sync(); if (bad) { snprintf(failure, sizeof failure, "%ld files could not be fetched", bad); phase("failed"); return 4; } set_key("kept", L.commit); gc(); P.files = P.nfiles; P.bytes = P.nbytes; phase("done"); return 0;
}

// ---- a game that comes with the console, in the version its repository has now ----
// The card has it whole in <share>/../<id> (one made before the game came with it has not: then all of it is fetched), with `listing` (what lies there, as git names it) and `version`. A newer one is a folder of its own, <data>/games/<id>/<commit>: only the files that are
// not the card's own, whatever the game's `build` makes of them, and a `version` that says over which of the card's it was laid. `current` leads to the one that is played (no such link: the card's),
// `before` to the one before it. Nothing is done to the one in use until the new one has been tried (system/bin/vesperwrithe-build); the player finds it by itself (games/page/page.c).
static char *own_dir(char *o, size_t n) { char p[500]; fmts(o, n, "%s/../%s", dir_share(), id); return access(fmts(p, sizeof p, "%s/version", o), R_OK) ? fmts(o, n, "/usr/share/%s", id) : o; }
static char *gdir(char *o, size_t n, const char *f) { return fmts(o, n, "%s/games/%s/%s", dir_data(), id, f); }
static char *lead(const char *name, char *o, size_t n) { char p[500]; ssize_t r = readlink(gdir(p, sizeof p, name), o, n - 1); o[r > 0 ? r : 0] = 0; if (strchr(o, '/') || *o == '.') *o = 0; return o; }
static bool point(const char *name, const char *to) { char p[500], t[520]; gdir(p, sizeof p, name); if (!*to) return !unlink(p) || errno == ENOENT; fmts(t, sizeof t, "%s.new", p); unlink(t); return !symlink(to, t) && !rename(t, p); }
static void away(const char *dir) { char c[600]; if (strstr(dir, "'") || system(fmts(c, sizeof c, "rm -rf '%s'", dir))) vlog("%s would not go", dir); }
static bool lies(const char *name, const char *over) { char p[500], q[540]; Kv v = {0}; bool ok = *name && kv_load(&v, fmts(q, sizeof q, "%s/version", gdir(p, sizeof p, name))) && !strcmp(kv_get(&v, "over", ""), over); kv_free(&v); return ok; }
static int make_it(const char *dir, const char *own) {                         // the game's own `build`; each line it says is a step for a person to read
  int fd[2]; char c[400]; if (pipe2(fd, O_CLOEXEC)) return 1; fmts(c, sizeof c, "%s \"$@\"", kv_get(&game, "build", "false")); pid_t k = fork(); if (!k) { dup2(fd[1], 1); execl("/bin/sh", "sh", "-c", c, "build", dir, own, (char *)NULL); _exit(127); }
  close(fd[1]); FILE *f = fdopen(fd[0], "r"); char l[90]; while (f && fgets(l, sizeof l, f)) { l[strcspn(l, "\n")] = 0; step(l); } if (f) fclose(f); int s = 0; while (waitpid(k, &s, 0) < 0 && errno == EINTR) { } return k > 0 && WIFEXITED(s) ? WEXITSTATUS(s) : 1;
}
static int no_good(int code, const char *why) { snprintf(failure, sizeof failure, "%s", why); vlog("%s: %s", id, why); phase("failed"); return code; }
static int renew(void) {                                                       // 0: a newer one is played from now on  10: there is none  else: everything is as it was
  char own[400], p[1700], q[540], was[60], over[48], name[60], day[24] = ""; Kv v = {0}; phase("looking"); own_dir(own, sizeof own);
  if (!*repo || !*kv_get(&game, "build", "")) return no_good(2, "This game is not one that can be renewed"); renewing = true; if (kv_load(&v, fmts(p, sizeof p, "%s/version", own)) && !list_read(&card, fmts(p, sizeof p, "%s/listing", own))) return no_good(2, "The card's own files of it cannot be read"); snprintf(over, sizeof over, "%s", kv_get(&v, "commit", "none")); if (!lies(lead("current", was, sizeof was), over)) *was = 0;      // ("none": a card that was made before the game came with it. Everything is fetched)
  const char *br = kv_get(&game, "branch", "main"); snprintf(L.branch, sizeof L.branch, "%s", br); if (!head_of(br, L.commit, 25)) return no_good(3, "GitHub gave no answer. Is the network up?"); snprintf(name, sizeof name, "%.12s", L.commit);
  if (!strncmp(*was ? was : over, name, 12)) { phase("newest"); return 10; }
  if (!strncmp(over, name, 12)) { point("before", was); point("current", ""); phase("done"); return 0; }                              // (the branch went back to the very one the card has)
  if (!lies(name, over)) {                                                     // (one that was gone back from lies there still)
    if (!tree_of(&L, 90)) return no_good(3, "GitHub gave no list of its files"); { Buf b = {0}; if (fetch(fmts(p, sizeof p, "%s/repos/%s/git/commits/%s", api(), repo, L.commit), &b, NULL, "application/vnd.github+json", NULL, 20) == 200) { char k[64]; const char *a = js_ws(b.b), *e; if (*a == '{') a++; while ((e = js_key(a, k, sizeof k))) { if (!strcmp(k, "committer") && *e == '{') { const char *c = e + 1, *x; while ((x = js_key(c, k, sizeof k))) { char t[80]; c = js_val(x, t, sizeof t); if (!strcmp(k, "date")) snprintf(day, sizeof day, "%.10s", t); } } a = js_skip(e); } } free(b.b); }
    File **todo; long long bytes; long n = left_to_get(&todo, &bytes); P.nfiles = n; P.nbytes = bytes; vlog("%s %.10s: %ld files, %lld KB to fetch", id, L.commit, n, bytes >> 10); struct statvfs fs; if (!statvfs(dir_data(), &fs) && (long long)fs.f_bavail * (long long)fs.f_frsize < bytes + (100LL << 20)) { free(todo); return no_good(4, "There is not enough room on the card"); }
    phase("fetching"); long long all = 0; for (int i = 0; i < L.n; i++) if (!skipped(L.a[i].path)) all += L.a[i].size; if (n > 200 && bytes > all / 2) { step("Fetching the game"); whole(); free(todo); n = left_to_get(&todo, &bytes); } long bad = n ? one_by_one(todo, n) : 0; free(todo); if (bad) return no_good(4, "Not everything could be fetched. Ask again to go on");
    char dir[500]; phase("building"); step("Putting it together"); away(gdir(dir, sizeof dir, "coming")); long laid = 0; for (int i = 0; i < L.n; i++) { File *f = &L.a[i]; if (skipped(f->path) || on_card(f) || strstr(f->path, "..")) continue; char from[400]; fmts(p, sizeof p, "%s/%s", dir, f->path); mkparent(p); store_path(from, sizeof from, f->sha); if (link(from, p)) { size_t z = 0; char *b = read_all(from, &z); bool ok = b && write_atomic(p, b, z); free(b); if (!ok) { away(dir); return no_good(4, "The card is full or locked"); } } laid++; }
    mkparent(fmts(p, sizeof p, "%s/version", dir)); int r = make_it(dir, own); if (r) { away(dir); return no_good(5, r == 2 ? "The newest version needs a newer console. Nothing was changed" : "The newest version could not be put together. Nothing was changed"); }
    Kv o = {0}; kv_set(&o, "commit", L.commit); kv_set(&o, "branch", br); kv_set(&o, "date", day); kv_set(&o, "over", over); bool ok = kv_save(&o, p); kv_free(&o); char to[500]; away(gdir(to, sizeof to, name)); sync(); if (!ok || rename(dir, to)) return no_good(4, "The card is full or locked"); vlog("%s %.10s: %ld files that the card has not", id, L.commit, laid); list_save(&L);
  }
  if (!point("before", *was ? was : card.n ? "card" : "") || !point("current", name)) return no_good(4, "The card is full or locked");
  DIR *d = opendir(gdir(p, sizeof p, "")); struct dirent *e; while (d && (e = readdir(d))) if (*e->d_name != '.' && strcmp(e->d_name, name) && strcmp(e->d_name, was) && strcmp(e->d_name, "current") && strcmp(e->d_name, "before")) away(gdir(q, sizeof q, e->d_name)); if (d) closedir(d); sync(); gc(); phase("done"); return 0;
}
static int back(void) {                                                        // the version before this one again (and this one, asked again)
  char own[400], p[500], now[60], was[60]; Kv v = {0}; kv_load(&v, fmts(p, sizeof p, "%s/version", own_dir(own, sizeof own))); const char *over = kv_get(&v, "commit", "none"); if (!lies(lead("current", now, sizeof now), over)) *now = 0; lead("before", was, sizeof was); bool own_one = !strcmp(was, "card"); if (!*was || (!own_one && !lies(was, over)) || (own_one && !*now)) return no_good(2, "There is no version before this one");
  if (!point("current", own_one ? "" : was) || !point("before", *now ? now : "card")) return no_good(4, "The card is full or locked"); sync(); phase("done"); return 0;
}

// ---- finding and adding games ----
static bool tag_find(const char *h, const char *tag, const char *attr, const char *val, const char *want, char *out, size_t n) {   // the first <tag ... attr="..val.." ... want="THIS">
  size_t tl = strlen(tag); for (const char *p = h; (p = strcasestr(p, "<")); p++) { if (strncasecmp(p + 1, tag, tl) || !isspace((unsigned char)p[1 + tl])) continue; const char *e = strchr(p, '>'); if (!e) return false; char t[2000]; snprintf(t, sizeof t, "%.*s", (int)(e - p), p); char *found = NULL; bool ok = false; char a[2][60]; snprintf(a[0], 60, " %s=", attr); snprintf(a[1], 60, " %s=", want); char v[2][1200] = {"", ""};
    for (int i = 0; i < 2; i++) if ((found = strcasestr(t, a[i]))) { found += strlen(a[i]); char q = *found; if (q == '"' || q == '\'') { found++; char *z = strchr(found, q); snprintf(v[i], sizeof v[i], "%.*s", (int)(z ? z - found : (long)strlen(found)), found); } else snprintf(v[i], sizeof v[i], "%.*s", (int)strcspn(found, " />"), found); } ok = strcasestr(v[0], val) && *v[1]; if (ok) { snprintf(out, n, "%s", v[1]); return true; } } return false;
}
static void entity(char *s) { static const char *const E[][2] = {{"&amp;", "&"}, {"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""}, {"&#39;", "'"}, {"&apos;", "'"}, {"&nbsp;", " "}}; for (size_t i = 0; i < 7; i++) for (char *p; (p = strstr(s, E[i][0]));) { *p = E[i][1][0]; memmove(p + 1, p + strlen(E[i][0]), strlen(p + strlen(E[i][0])) + 1); } trim(s); }
static bool picture(const char *url, const char *name) { Buf b = {0}; char p[500]; bool ok = fetch(url, &b, NULL, NULL, NULL, 30) == 200 && b.n > 60 && b.n < 8 << 20 && (!memcmp(b.b, "\x89PNG", 4) || !memcmp(b.b, "\xff\xd8\xff", 3)); if (ok) { fmts(p, sizeof p, "%s/library/%s", dir_data(), name); mkparent(p); ok = write_atomic(p, b.b, b.n); } free(b.b); return ok; }
static void repo_of(const char *w, char *r, size_t n) {                        // owner/repo in whatever way it was written, "" when it is not GitHub's
  const char *p = strstr(w, "://"); p = p ? p + 3 : w; if (!strncasecmp(p, "www.", 4)) p += 4; char o[80] = "", q[120] = ""; *r = 0; const char *gh = strcasestr(p, ".github.io");
  if (!strncasecmp(p, "github.com/", 11)) sscanf(p + 11, "%79[^/?#]/%119[^/?#]", o, q); else if (gh && strcspn(p, "/") >= (size_t)(gh - p)) { snprintf(o, sizeof o, "%.*s", (int)(gh - p), p); if (sscanf(gh + 10, "/%119[^/?#]", q) != 1) snprintf(q, sizeof q, "%s.github.io", o); } else if (!strstr(w, "://") && !strchr(p, '.') && sscanf(p, "%79[^/]/%119[^/?#]", o, q) != 2) return; else if (!strstr(w, "://") && !*o) { if (sscanf(p, "%79[^/]/%119[^/?#]", o, q) != 2 || strchr(o, '.')) return; }
  size_t l = strlen(q); if (l > 4 && !strcmp(q + l - 4, ".git")) q[l - 4] = 0; if (*o && *q && safe_id(o) && safe_id(q)) snprintf(r, n, "%s/%s", o, q);
}
static int add(const char *where) {
  char r[200], u[700], t[1300], w[700]; snprintf(w, sizeof w, "%s", where); trim(w); snprintf(id, sizeof id, "add"); phase("looking"); repo_of(w, r, sizeof r); if (*r) { char o[80], q[120]; sscanf(r, "%79[^/]/%119s", o, q); for (char *c = o; *c; c++) *c = (char)tolower((unsigned char)*c); char io[100]; snprintf(io, sizeof io, "%s.github.io", o); if (getenv("VV_PAGES")) snprintf(u, sizeof u, "%s/%s/%s/", getenv("VV_PAGES"), o, q); else snprintf(u, sizeof u, !strcasecmp(q, io) ? "https://%s/" : "https://%s/%s/", io, q); } else snprintf(u, sizeof u, "%s%s", strstr(w, "://") ? "" : "https://", w);
  Buf h = {0}; long c = fetch(u, &h, NULL, NULL, NULL, 25); if (c != 200) { snprintf(failure, sizeof failure, "%s", c ? *r ? "That repository publishes no page" : "Nothing is published there" : "No answer. Is the network up?"); phase("failed"); return 3; }
  char title[200] = "", nid[104], *p; if ((p = strcasestr(h.b, "<title")) && (p = strchr(p, '>'))) snprintf(title, sizeof title, "%.*s", (int)strcspn(p + 1, "<"), p + 1); entity(title); const char *nm = *r ? strchr(r, '/') + 1 : strstr(u, "://") + 3; size_t o = 0; for (; *nm && o < 60; nm++) nid[o++] = isalnum((unsigned char)*nm) ? (char)tolower((unsigned char)*nm) : '-'; while (o && nid[o - 1] == '-') o--; nid[o] = 0; if (!o) snprintf(nid, sizeof nid, "game");
  Kv old = {0}; char alt[104]; snprintf(alt, sizeof alt, "%s", nid); for (int k = 2; k < 99 && game_load(&old, alt) && strcasecmp(kv_get(&old, "url", ""), u); k++) { kv_free(&old); snprintf(alt, sizeof alt, "%.90s-%d", nid, k); } kv_free(&old);
  Kv g = {0}; char path[500], f[160], theme[40] = "", au[1500]; if (*title) kv_set(&g, "title", title); else kv_set(&g, "title", *r ? strchr(r, '/') + 1 : alt); if (*r) { char by[80]; sscanf(r, "%79[^/]", by); kv_set(&g, "repo", r); kv_set(&g, "by", by); } else kv_set(&g, "by", strstr(u, "://") + 3); kv_set(&g, "url", u); fmts(path, sizeof path, "%lld", (long long)time(NULL)); kv_set(&g, "added", path);
  char icon[1300] = ""; int best = 0; Buf m = {0}; if (tag_find(h.b, "link", "rel", "manifest", "href", t, sizeof t) && fetch(join(u, t, au, sizeof au), &m, NULL, NULL, NULL, 20) == 200) { char k[60], v[1300]; const char *q = js_ws(m.b), *e; if (*q == '{') q++; while ((e = js_key(q, k, sizeof k))) { if (!strcmp(k, "name") && *e == '"') { q = js_val(e, v, sizeof v); if (*v) { trim(v); v[80] = 0; kv_set(&g, "title", v); } } else if (!strcmp(k, "theme_color") || (!strcmp(k, "background_color") && !*theme)) { q = js_val(e, theme, sizeof theme); } else if (!strcmp(k, "icons") && *e == '[') { q = js_ws(e + 1); while (*q == '{') { char src[1300] = "", sz[60] = ""; q++; while ((e = js_key(q, k, sizeof k))) q = js_val(e, !strcmp(k, "src") ? src : !strcmp(k, "sizes") ? sz : v, !strcmp(k, "sizes") ? sizeof sz : sizeof v); q = js_ws(q); if (*q == '}') q = js_ws(q + 1); int z = atoi(sz); if (*src && z > best && z <= 1024 && !strcasestr(src, ".svg")) { best = z; join(au, src, icon, sizeof icon); } } if (*q == ']') q++; } else q = js_skip(e); } }
  if (!*icon && tag_find(h.b, "link", "rel", "apple-touch-icon", "href", t, sizeof t)) join(u, t, icon, sizeof icon); if (!*icon && tag_find(h.b, "link", "rel", "icon", "href", t, sizeof t)) join(u, t, icon, sizeof icon); if (*icon) { if (picture(icon, fmts(f, sizeof f, "%s.icon", alt))) kv_set(&g, "icon", f); } if (*theme == '#') kv_set(&g, "tint", theme);
  Buf vj = {0}; if (fetch(join(u, "vesper.json", au, sizeof au), &vj, NULL, NULL, NULL, 12) == 200 && *js_ws(vj.b) == '{') { char k[60], v[1300]; const char *q = js_ws(vj.b) + 1, *e; while ((e = js_key(q, k, sizeof k))) { q = js_val(e, v, sizeof v); if (!*v) continue; if (!strcmp(k, "cover") || !strcmp(k, "face") || !strcmp(k, "hero")) { char cu[1500]; if (picture(join(u, v, cu, sizeof cu), fmts(f, sizeof f, "%s.%s", alt, k))) kv_set(&g, k, f); } else if (!strcmp(k, "title") || !strcmp(k, "query") || !strcmp(k, "query_low") || !strcmp(k, "skip") || !strcmp(k, "tint")) kv_set(&g, k, v); } }   // what a game may say of itself (docs/GAMES.md)
  free(vj.b); free(m.b); free(h.b); bool ok = kv_save(&g, game_path(path, sizeof path, alt)); kv_free(&g); if (!ok) { snprintf(failure, sizeof failure, "The card is full or locked"); phase("failed"); return 5; } snprintf(failure, sizeof failure, "%s", alt); phase("done"); puts(alt); return 0;   // (a done "add" leaves the new game's id where the error would be)
}
static int scan(const char *who) {
  snprintf(id, sizeof id, "scan"); phase("looking"); char w[100], u[300]; snprintf(w, sizeof w, "%.90s", who); trim(w); if (!safe_id(w)) { snprintf(failure, sizeof failure, "That is no GitHub name"); phase("failed"); return 3; } char *b = NULL; size_t n = 0; FILE *f = open_memstream(&b, &n); int found = 0;
  for (int page = 1; page < 6; page++) { Buf h = {0}; long c = fetch(fmts(u, sizeof u, "%s/users/%s/repos?per_page=100&sort=pushed&page=%d", api(), w, page), &h, NULL, "application/vnd.github+json", NULL, 30); if (c != 200) { snprintf(failure, sizeof failure, "%s", c == 404 ? "No such name on GitHub" : c == 403 || c == 429 ? "GitHub asks us to wait a while" : "No answer. Is the network up?"); free(h.b); if (page > 1) break; fclose(f); free(b); phase("failed"); return 3; }
    const char *p = js_ws(h.b); int k = 0; if (*p == '[') p = js_ws(p + 1); while (*p == '{') { char key[60], v[600], name[200] = "", about[300] = ""; bool pages = false; const char *e; p++; k++; while ((e = js_key(p, key, sizeof key))) { p = js_val(e, v, sizeof v); if (!strcmp(key, "full_name")) snprintf(name, sizeof name, "%.199s", v); else if (!strcmp(key, "description")) snprintf(about, sizeof about, "%.299s", v); else if (!strcmp(key, "has_pages")) pages = !strcmp(v, "true"); } p = js_ws(p); if (*p == '}') p = js_ws(p + 1); if (pages && *name) { fprintf(f, "%s\t%s\n", name, about); found++; } } free(h.b); if (k < 100) break; }
  fclose(f); char p[400]; write_atomic(fmts(p, sizeof p, "%s/web/scan.list", dir_run()), b, n); free(b); P.nfiles = found; failure[0] = 0; phase("done"); return 0;
}
static int drop(void) { char p[700]; Kv g = {0}; bool ships = !access(fmts(p, sizeof p, "%s/library/%s.game", dir_share(), id), R_OK); game_path(p, sizeof p, id); if (ships) { kv_set(&g, "hidden", "1"); kv_save(&g, p); } else unlink(p); kv_free(&g); static const char *const ext[] = {"icon", "cover", "face", "hero"}; for (int i = 0; i < 4; i++) unlink(fmts(p, sizeof p, "%s/library/%s.%s", dir_data(), id, ext[i])); unlink(list_path(p, sizeof p, id)); fmts(p, sizeof p, "rm -rf '%s/web/%s/pages'", dir_data(), id); if (system(p)) return 1; if (safe_id(id)) { fmts(p, sizeof p, "%s/shelf/%s", dir_data(), id); away(p); } gc(); return 0; }

// ---- the shelf: games that do not come with the console and can be had. They lie in one release of the console's own repository, by the name of `shelf`: a pack each, and shelf.tar.xz, which says what there is (tools/shelf.sh) ----
//   <data>/shelf/.list    what there is: <game>.shelf (key=value) and <game>.png       <data>/shelf/<game>    one that is here: `game`, which becomes its line in the library, its program, what it reads
//   <data>/shelf/.coming  what is on its way: a pack cut short goes on where it stopped
static char *shelf_dir(char *o, size_t n, const char *f) { return fmts(o, n, "%s/shelf/%s", dir_data(), f); }
static char *shelf_at(char *o, size_t n, const char *f) {
  Kv s = {0}; char p[400]; kv_load(&s, fmts(p, sizeof p, "%s/settings.default", dir_share())); kv_load(&s, fmts(p, sizeof p, "%s/settings.conf", dir_data())); const char *d = getenv("VV_RELEASES"); fmts(o, n, "%s/%s/releases/download/shelf/%s", d ? d : "https://github.com", kv_get(&s, "updates", ""), f); kv_free(&s); return o; }
static bool sum_of(const char *path, char out[65]) {
  *out = 0; FILE *f = fopen(path, "rb"); if (!f) return false; EVP_MD_CTX *c = EVP_MD_CTX_new(); EVP_DigestInit_ex(c, EVP_sha256(), NULL); static unsigned char b[1 << 16]; size_t n; while ((n = fread(b, 1, sizeof b, f))) EVP_DigestUpdate(c, b, n);
  bool ok = !ferror(f); fclose(f); unsigned char d[32]; unsigned k = 0; EVP_DigestFinal_ex(c, d, &k); EVP_MD_CTX_free(c); for (int i = 0; i < 32; i++) snprintf(out + i * 2, 3, "%02x", d[i]); return ok; }
static size_t w_file(char *p, size_t s, size_t n, void *u) { n = fwrite(p, s, n, u); pthread_mutex_lock(&mu); P.bytes += (long long)(n * s); pthread_mutex_unlock(&mu); tell(false); return n; }
static int load(const char *url, const char *to, long long all) {              // 0: it is whole  3: no answer  4: the card would not take it. Asked again, it goes on where it was
  mkparent(to); for (int t = 0; t < 6; t++) {
    if (t) usleep(400000u << t); struct stat s; long long had = stat(to, &s) ? 0 : (long long)s.st_size; if (all && had == all) return 0; if (!all || had > all) { unlink(to); had = 0; } FILE *f = fopen(to, "ab"); if (!f) return 4; CURL *c = easy(url, 0); P.bytes = had;
    curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, NULL); curl_easy_setopt(c, CURLOPT_FAILONERROR, 1L); curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, w_file); curl_easy_setopt(c, CURLOPT_WRITEDATA, f); if (had) curl_easy_setopt(c, CURLOPT_RESUME_FROM_LARGE, (curl_off_t)had);
    CURLcode r = curl_easy_perform(c); long code = 0; curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code); curl_easy_cleanup(c); bool wrote = !fflush(f) && !fsync(fileno(f)); fclose(f); if (!wrote || r == CURLE_WRITE_ERROR) return 4;
    if (!r && (!all || (!stat(to, &s) && s.st_size == all))) return 0; vlog("%s: %s", url, r ? curl_easy_strerror(r) : "not as long as it should be"); if (had && (r == CURLE_RANGE_ERROR || code == 416)) unlink(to); if (code == 404) return 3; }
  return 3; }
static bool unpack(const char *file, const char *to) { mkdirs(to); pid_t k = fork(); if (!k) { execlp("tar", "tar", "-xJf", file, "-C", to, "--no-same-owner", (char *)NULL); _exit(127); } int s = 0; while (waitpid(k, &s, 0) < 0 && errno == EINTR) { } return k > 0 && WIFEXITED(s) && !WEXITSTATUS(s); }
static bool change(const char *new, const char *at) { char o[700]; fmts(o, sizeof o, "%s.old", at); away(o); if (rename(at, o) && errno != ENOENT) return false; if (rename(new, at)) { rename(o, at); return false; } away(o); return true; }      // the new folder in the old one's place
static int shelf(void) {                                                       // what is there? 0: it is known now
  char u[700], f[600], d[600], at[600], sum[65], has[80] = "", want[80] = ""; phase("looking"); Buf b = {0}; long c = fetch(shelf_at(u, sizeof u, "shelf.tar.xz.sha256"), &b, NULL, NULL, NULL, 20); if (c != 200) { free(b.b); return no_good(3, c ? "There is nothing on the shelf yet" : "No answer. Is the network up?"); }
  snprintf(want, sizeof want, "%.64s", b.b); free(b.b); char *w = read_all(shelf_dir(f, sizeof f, ".list/sum"), NULL); if (w) snprintf(has, sizeof has, "%.64s", w); free(w); if (*has && !strcmp(has, want)) { phase("done"); return 0; }
  phase("fetching"); shelf_dir(f, sizeof f, ".coming/shelf.tar.xz"); unlink(f); if (load(shelf_at(u, sizeof u, "shelf.tar.xz"), f, 0)) return no_good(3, "No answer. Is the network up?"); if (!sum_of(f, sum) || strcmp(sum, want)) { unlink(f); return no_good(5, "What came was not whole. Try again"); }
  away(shelf_dir(d, sizeof d, ".coming/list")); bool ok = unpack(f, d); unlink(f); if (ok) ok = write_atomic(fmts(at, sizeof at, "%s/sum", d), want, strlen(want)) && change(d, shelf_dir(at, sizeof at, ".list")); if (!ok) return no_good(4, "The card is full or locked"); phase("done"); return 0; }
static int get(void) {                                                         // one of them: 0 it is here  else why not
  char p[700], f[600], d[600], at[600], u[700], sum[65]; Kv g = {0}, k = {0}, was = {0}; if (!safe_id(id) || !kv_load(&g, fmts(p, sizeof p, "%s/shelf/.list/%s.shelf", dir_data(), id))) return no_good(2, "This game is not on the shelf"); const char *file = kv_get(&g, "file", ""); if (!safe_id(file)) return no_good(2, "This game is not on the shelf");
  long long all = atoll(kv_get(&g, "bytes", "0")), room = atoll(kv_get(&g, "room", "0")); fmts(f, sizeof f, "%s/shelf/.coming/%s", dir_data(), file); struct stat s; long long had = stat(f, &s) ? 0 : (long long)s.st_size; struct statvfs fs; mkparent(f);
  if (!statvfs(dir_data(), &fs) && (long long)fs.f_bavail * (long long)fs.f_frsize < all - had + room + (100LL << 20)) return no_good(4, "There is not enough room on the card"); P.nbytes = all; P.nfiles = 1; phase("fetching");
  int r = load(shelf_at(u, sizeof u, file), f, all); if (r) return no_good(r, r == 4 ? "The card is full or locked" : "It could not be fetched whole. Ask again to go on"); phase("building"); step("Looking it over"); if (!sum_of(f, sum) || strcmp(sum, kv_get(&g, "sha256", "-"))) { unlink(f); return no_good(5, "What came was not whole. Try again"); }
  step("Unpacking"); away(fmts(d, sizeof d, "%s/shelf/.coming/%s", dir_data(), id)); if (!unpack(f, d)) { away(d); return no_good(4, "The card is full or locked"); } if (!kv_load(&k, fmts(p, sizeof p, "%s/game", d)) || !*kv_get(&k, "exec", "")) { away(d); unlink(f); return no_good(5, "What came was not whole. Try again"); }
  shelf_dir(at, sizeof at, id); game_path(p, sizeof p, id); kv_load(&was, p); static const char *const keep_[] = {"played", "added", "volume"}; for (int i = 0; i < 3; i++) if (*kv_get(&was, keep_[i], "")) kv_set(&k, keep_[i], kv_get(&was, keep_[i], "")); if (!*kv_get(&k, "added", "")) { char t[40]; kv_set(&k, "added", fmts(t, sizeof t, "%lld", (long long)time(NULL))); }
  char x[1400]; kv_set(&k, "exec", fmts(x, sizeof x, "cd '%s' && %s", at, kv_get(&k, "exec", ""))); static const char *const pic[] = {"cover", "face", "hero", "icon"}; for (int i = 0; i < 4; i++) if (*kv_get(&k, pic[i], "")) kv_set(&k, pic[i], fmts(x, sizeof x, "%s/%s", at, kv_get(&k, pic[i], ""))); kv_set(&k, "type", "native"); kv_set(&k, "shelf", file); sync();
  if (!change(d, at) || !kv_save(&k, p)) return no_good(4, "The card is full or locked"); unlink(f); sync(); vlog("%s: %s is here", id, file); phase("done"); return 0; }

static pid_t browser; static void on_term(int s) { (void)s; if (browser > 0) kill(browser, SIGTERM); else _exit(0); }
int main(int argc, char **argv) {
  setvbuf(stderr, NULL, _IOLBF, 0); signal(SIGPIPE, SIG_IGN); if (argc < 3) { fprintf(stderr, "vesper-web play|keep|drop|renew|back|serve|get <id>, add <owner/repo or address>, scan <github name>, shelf list\n"); return 2; } const char *cmd = argv[1]; mallopt(M_ARENA_MAX, 2); mallopt(M_MMAP_THRESHOLD, 128 << 10); curl_global_init(CURL_GLOBAL_DEFAULT); srandom((unsigned)now_ms()); mkdirs(fmts(site, sizeof site, "%s/web", dir_run()));
  snprintf(id, sizeof id, "%s", !strcmp(cmd, "shelf") ? "shelf" : argv[2]); if (!strcmp(cmd, "shelf") || !strcmp(cmd, "get")) { prctl(PR_SET_PDEATHSIG, SIGTERM); return *cmd == 's' ? shelf() : get(); }      // (they end with the screens: a game that starts gets the machine)
  if (!strcmp(cmd, "add")) return add(argv[2]); if (!strcmp(cmd, "scan")) return scan(argv[2]);
  snprintf(id, sizeof id, "%s", argv[2]); if (!game_load(&game, id)) { vlog("no game '%s' in the library", id); return 2; } snprintf(repo, sizeof repo, "%s", kv_get(&game, "repo", "")); snprintf(site, sizeof site, "%s", kv_get(&game, "url", "")); if (site[0] && site[strlen(site) - 1] != '/' && !strchr(strrchr(site, '/'), '.')) strcat(site, "/"); const char *h = strstr(site, "://"); h = h ? strchr(h + 3, '/') : NULL; snprintf(base, sizeof base, "%s", h ? h : "/"); if (base[strlen(base) - 1] != '/') { char *s = strrchr(base, '/'); s[1] = 0; }
  if (!strcmp(cmd, "drop")) return drop(); if (!strcmp(cmd, "keep")) return keep(); if (!strcmp(cmd, "renew")) return renew(); if (!strcmp(cmd, "back")) return back(); bool play = !strcmp(cmd, "play"); if (!play && strcmp(cmd, "serve")) return 2;

  int port = getenv("VV_PORT") ? atoi(getenv("VV_PORT")) : PORT, on = 1, l = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0); setsockopt(l, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on); struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons((uint16_t)port), .sin_addr.s_addr = htonl(INADDR_LOOPBACK)}; if (bind(l, (struct sockaddr *)&a, sizeof a) || listen(l, 32)) { vlog("port %d: %s", port, strerror(errno)); return 1; }
  step("Starting the Web Player"); phase("starting"); struct sigaction sa = {.sa_handler = on_term}; sigaction(SIGTERM, &sa, NULL); sigaction(SIGINT, &sa, NULL); pthread_t t; pthread_create(&t, NULL, listener, (void *)(intptr_t)l); char host[200]; fmts(host, sizeof host, "http://%s.localhost:%d", id, port); pid_t b = 0;
  if (play) { char u[260], prof[400], prog[400]; fmts(u, sizeof u, "%s/.vesper/boot", host); fmts(prof, sizeof prof, "%s/web/%s/browser", dir_data(), id); fmts(prog, sizeof prog, "%s/vesper-browser", dir_lib()); mkdirs(prof); b = fork(); if (!b) { prctl(PR_SET_PDEATHSIG, SIGTERM); setenv("VV_FPS", kv_get(&game, "fps", "0"), 1); setenv("VV_GRAPHICS", kv_get(&game, "graphics", "auto"), 1); execl(prog, prog, u, prof, (char *)NULL); _exit(127); } browser = b; }   // the browser takes its seconds to start; what is played is settled meanwhile

  if (*repo) step("Looking for a newer version"); int r = settle(); if (!r) { step("Reaching the game's site"); char f[500], ty[100]; if (!live_get(strcmp(base, h ? h : "/") && h ? strrchr(h, '/') + 1 : "", f, sizeof f, ty, sizeof ty)) r = -1; }
  if (r > 0) { step("Fetching the game"); warm(); } step("Opening the game"); malloc_trim(0); Kv st = {0}; char p[400]; kv_load(&st, fmts(p, sizeof p, "%s/settings.conf", dir_data())); const char *low = kv_get(&st, "low_memory", "auto"); low = kv_get(&game, "low_memory", low); bool lean = !strcmp(low, "on") || (strcmp(low, "off") && machine()->ram_mb && machine()->ram_mb < 1500); const char *q = kv_get(&game, "query", ""), *ql = lean ? kv_get(&game, "query_low", "") : "", *hh = h ? h : "/"; snprintf(go, sizeof go, "%s%s%s%s%s", hh, *q || *ql ? "?" : "", q, *q && *ql ? "&" : "", ql); kv_free(&st);
  pthread_mutex_lock(&mu); ready = r < 0 ? -1 : 1; if (r < 0) snprintf(failure, sizeof failure, "It needs the network the first time"); pthread_cond_broadcast(&cv); pthread_mutex_unlock(&mu); vlog("%s: %s", id, r > 0 ? "from this card, fetching what is missing" : r ? failure : "read through from its site"); if (P.phase[0] != 'p') phase(r < 0 ? "failed" : "opening"); if (!play) printf("%s%s\n", host, go), fflush(stdout);
  if (r < 0) { if (b) { kill(b, SIGTERM); waitpid(b, NULL, 0); } _exit(3); }   // (_exit: a request may still be being answered in another thread)
  if (!play) for (;;) pause(); int s = 0; while (waitpid(b, &s, 0) < 0 && errno == EINTR) { } vlog("the browser ended (%d)", s); _exit(WIFEXITED(s) ? WEXITSTATUS(s) : WTERMSIG(s) == SIGTERM ? 0 : 1);
}
