// The pictures that come as files, unpacked while the game goes on: two threads of low rank take them in the order they were asked for. What they
// have ready lies here until the page asks what has come (once a picture), so that it always comes between two pictures, never inside one.
#define _GNU_SOURCE
#include "canvas.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#include "../../vendor/stb_image.h"
#pragma GCC diagnostic pop
#include <libdeflate.h>
typedef struct Job { struct Job *next; int id, w, h; bool look; char path[]; } Job;
static Job *todo, *last, *done, *done_last; static int going; static bool open_; static pthread_t th[3]; static int nth; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t more = PTHREAD_COND_INITIALIZER, less = PTHREAD_COND_INITIALIZER;
static uint32_t be(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static bool head(const uint8_t *f, size_t n, int *w, int *h) { static const uint8_t M[8] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10}; if (n < 33 || memcmp(f, M, 8) || memcmp(f + 12, "IHDR", 4)) return false; uint32_t a = be(f + 16), b = be(f + 20); if (!a || !b || a > 16384 || b > 16384) return false; *w = (int)a; *h = (int)b; return true; }
static uint8_t *quick(const uint8_t *f, size_t n, int *w, int *h) {      // the kind these games are painted in (eight bits, four colours, in one go), three times as fast as any kind; NULL: another kind
  if (!head(f, n, w, h) || f[24] != 8 || f[25] != 6 || f[28]) return NULL; size_t W = (size_t)*w * 4, H = (size_t)*h, size = (W + 1) * H, part = 0, parts = 0; const uint8_t *z = NULL; uint8_t *all = NULL;
  for (int turn = 0; turn < 2; turn++) { size_t at = 0; for (size_t i = 8; i + 12 <= n;) { size_t l = be(f + i); if (l > n - i - 12) return free(all), NULL; if (!memcmp(f + i + 4, "IDAT", 4)) { if (turn) memcpy(all + at, f + i + 8, l); else { z = f + i + 8; parts++; } at += l; } i += l + 12; } part = at; if (parts < 2 || turn) break; all = malloc(at); if (!all) return NULL; z = all; } if (!parts) return NULL;
  uint8_t *o = malloc(size); struct libdeflate_decompressor *d = o ? libdeflate_alloc_decompressor() : NULL; bool ok = d && libdeflate_zlib_decompress(d, z, part, o, size, NULL) == LIBDEFLATE_SUCCESS; if (d) libdeflate_free_decompressor(d); free(all);
  for (size_t y = 0; ok && y < H; y++) { const uint8_t *s = o + y * (W + 1), k = *s++, *u = o + (y ? y - 1 : 0) * W; uint8_t *q = o + y * W; if (k > 4) ok = false;      // (each row is moved to where it belongs as it is worked out: it always lies further on)
    else if (k == 0 || (k == 2 && !y)) memmove(q, s, W); else if (k == 2) for (size_t x = 0; x < W; x++) q[x] = (uint8_t)(s[x] + u[x]);
    else if (k == 1 || (k == 4 && !y)) { for (size_t x = 0; x < 4; x++) q[x] = s[x]; for (size_t x = 4; x < W; x++) q[x] = (uint8_t)(s[x] + q[x - 4]); }
    else if (k == 3) for (size_t x = 0; x < W; x++) q[x] = (uint8_t)(s[x] + (((x < 4 ? 0 : q[x - 4]) + (y ? u[x] : 0)) >> 1));
    else { for (size_t x = 0; x < 4; x++) q[x] = (uint8_t)(s[x] + u[x]); for (size_t x = 4; x < W; x++) { int a = q[x - 4], b = u[x], c = u[x - 4], pa = b - c, pb = a - c, pc = pa + pb; pa = pa < 0 ? -pa : pa; pb = pb < 0 ? -pb : pb; pc = pc < 0 ? -pc : pc; q[x] = (uint8_t)(s[x] + (pa <= pb && pa <= pc ? a : pb <= pc ? b : c)); } } }
  if (!ok) { free(o); return NULL; } uint8_t *t = realloc(o, W * H); return t ? t : o;
}
uint8_t *(*ld_other)(const uint8_t *f, size_t n, int *w, int *h); bool (*ld_size)(const uint8_t *f, size_t n, int *w, int *h);
uint8_t *ld_png(const uint8_t *f, size_t n, int *w, int *h, int channels) { uint8_t *q = channels == 4 ? quick(f, n, w, h) : NULL; if (!q && channels == 4 && ld_other) q = ld_other(f, n, w, h); if (q) return q; int k; return stbi_load_from_memory(f, (int)n, w, h, &k, channels); }
static void steep(uint32_t *p, size_t n) {      // colours multiplied by their alpha, as the canvases hold them
  for (size_t i = 0; i < n; i++) { uint32_t v = p[i], a = v >> 24; if (a == 255) continue; if (!a) { p[i] = 0; continue; } uint32_t rb = (v & 0xff00ff) * a + 0x800080, g = (v >> 8 & 0xff) * a + 0x80; rb = (rb + (rb >> 8 & 0xff00ff)) >> 8 & 0xff00ff; g = (g + (g >> 8)) >> 8; p[i] = rb | g << 8 | a << 24; }
}
uint32_t *(*ld_low)(const uint8_t *f, size_t n, int *w, int *h); static char *rough, **rough_; static int nrough;
static int by_name(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }
void ld_rough(const char *list) { size_t n; if (!(rough = read_all(list, &n))) return; for (char *s = strtok(rough, "\n"); s; s = strtok(NULL, "\n")) { if (!(nrough & 63)) { char **r = realloc(rough_, (size_t)(nrough + 64) * sizeof *r); if (!r) return; rough_ = r; } rough_[nrough++] = s; } if (nrough) qsort(rough_, (size_t)nrough, sizeof *rough_, by_name); }
bool ld_coarse(const char *path) { size_t d = strlen(dir_); if (!nrough || strncmp(path, dir_, d) || path[d] != '/') return false; const char *k = path + d + 1; return bsearch(&k, rough_, (size_t)nrough, sizeof *rough_, by_name) != NULL; }
void ld_half(uint32_t *o, const uint32_t *s, int w, int h) {      // each dot the middle of four (as chip.c makes them smaller: `copy`)
  for (int y = 0; y < dn(h, 1); y++) { const uint32_t *a = s + (size_t)(2 * y) * (size_t)w, *b = 2 * y + 1 < h ? a + w : a; int x = 0; for (; 2 * x + 1 < w; x++) { uint32_t A = a[2 * x], B = a[2 * x + 1], C = b[2 * x], D = b[2 * x + 1], rb = (A & 0xff00ff) + (B & 0xff00ff) + (C & 0xff00ff) + (D & 0xff00ff) + 0x20002, ag = (A >> 8 & 0xff00ff) + (B >> 8 & 0xff00ff) + (C >> 8 & 0xff00ff) + (D >> 8 & 0xff00ff) + 0x20002; *o++ = (rb >> 2 & 0xff00ff) | (ag << 6 & 0xff00ff00); } if (x < dn(w, 1)) *o++ = a[2 * x]; }
}
uint32_t *ld_file(const char *path, int *w, int *h, bool low) {
  size_t n; char *f = *path ? read_all(path, &n) : NULL; if (!f) return NULL; uint32_t *px = low && ld_low ? ld_low((uint8_t *)f, n, w, h) : NULL; if (px) { free(f); return px; } px = (uint32_t *)(void *)ld_png((uint8_t *)f, n, w, h, 4); free(f); if (!px) return NULL; steep(px, (size_t)*w * (size_t)*h); if (!low) return px;
  uint32_t *o = malloc((size_t)dn(*w, 1) * (size_t)dn(*h, 1) * 4); if (o) ld_half(o, px, *w, *h); free(px); return o;
}
// Ahead of need. A picture out of a file is unpacked when it is first drawn: by the drawing's thread, while the script waits for what it has drawn. A castle being built asks for sixty large sheets at once, and five sixths of the time it took went there, on one core of four.
// So where a game says how many megabytes may lie waiting for it (`Game.ahead`; its pictures are drawn from the files themselves), what has been asked for is unpacked here at once, when there is nothing else to do, and packed again as canvas.c packs what lies idle (`cv_pack`:
// a quarter of it, and there again in no time). Whoever draws it first takes it from here (ld_take), waits for it if it is under way, and does it alone if it has not been begun. What was asked for with an earlier picture makes room for what is asked for now.
typedef struct Early { struct Early *next; int id, w, h, state; bool low, gone, held; uint32_t *px, *zip; size_t n, nzip; unsigned asked; char path[]; } Early; static Early *early; static size_t early_n, early_most;      // state: 0 to be done, 1 under way, 2 there; held: somebody waits for it (it must not make room for another between its being there and his waking: the soak fell over that, once in five minutes); n: how many bytes of the room it has
static void unearly(Early *e) { for (Early **p = &early; *p; p = &(*p)->next) if (*p == e) { *p = e->next; break; } early_n -= e->n; free(e->px); free(e->zip); free(e); }
static void soon(const Job *j) { if (!early_most || (size_t)j->w * (size_t)j->h < 65536) return; size_t l = strlen(j->path) + 1; Early *e = calloc(1, sizeof *e + l), **p = &early; if (!e) return; e->id = j->id; e->asked = cv_age(); e->w = j->w; e->h = j->h; e->low = ld_coarse(j->path); memcpy(e->path, j->path, l); while (*p) p = &(*p)->next; *p = e; }
static Early *next_early(void) { Early *e = NULL; for (Early *k = early; k; k = k->next) if (!k->state && (!e || k->asked != e->asked)) e = k; while (e && early_n > early_most) { Early *o = early; while (o && (o->state != 2 || o->held || (o->asked == e->asked && cv_age() - o->asked < 60))) o = o->next; if (!o) return NULL; unearly(o); } return e; }      // (the last place's first: who leaves a town for a castle has no more use for the town's people)
uint32_t *ld_take(int id, const char *path, int *w, int *h, bool low, uint32_t **zip, size_t *nzip) {      // (its dots; or NULL and, in `zip`, the same packed)
  *zip = NULL; pthread_mutex_lock(&mu); Early *e = early; while (e && e->id != id) e = e->next; if (e && e->low != low) { if (e->state == 1) e->gone = true; else unearly(e); e = NULL; } if (e && !e->state) { unearly(e); e = NULL; } if (!e) { pthread_mutex_unlock(&mu); return ld_file(path, w, h, low); }
  e->held = true; while (e->state == 1) pthread_cond_wait(&less, &mu); uint32_t *px = e->px; *zip = e->zip; *nzip = e->nzip; e->px = e->zip = NULL; *w = e->w; *h = e->h; unearly(e); pthread_cond_signal(&more); pthread_mutex_unlock(&mu); return px;
}
void ld_drop(int id) { if (!early_most) return; pthread_mutex_lock(&mu); for (Early *e = early; e; e = e->next) if (e->id == id) { if (e->state == 1) e->gone = true; else unearly(e); break; } pthread_mutex_unlock(&mu); }
static void *work(void *u) {
  (void)u; setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), 5); pthread_mutex_lock(&mu);
  for (;;) { Early *e = NULL; while (!todo && open_ && !(e = early_most ? next_early() : NULL)) pthread_cond_wait(&more, &mu); if (!open_) break;
    if (!todo) { e->state = 1; e->n = 4u << 20; early_n += e->n; pthread_mutex_unlock(&mu); int w, h; uint32_t *px = ld_file(e->path, &w, &h, e->low); if (px && (w != e->w || h != e->h)) { free(px); px = NULL; } size_t W = e->low ? (size_t)dn(w, 1) : (size_t)w, H = e->low ? (size_t)dn(h, 1) : (size_t)h, k = 0; uint32_t *z = px ? cv_pack(px, W, H, &k) : NULL; if (z) { free(px); px = NULL; } pthread_mutex_lock(&mu); early_n -= e->n; e->n = z ? k * 4 : px ? W * H * 4 : 0; early_n += e->n; e->zip = z; e->nzip = k; e->px = px; e->state = 2; if (e->gone) unearly(e); pthread_cond_broadcast(&less); continue; } Job *j = todo; todo = j->next; if (!todo) last = NULL; pthread_mutex_unlock(&mu);
    uint32_t *px = NULL; bool ok, low = false; if (j->look) { uint8_t b[64]; FILE *f = *j->path ? fopen(j->path, "rb") : NULL; size_t n = f ? fread(b, 1, sizeof b, f) : 0; ok = head(b, n, &j->w, &j->h) || (ld_size && n && ld_size(b, n, &j->w, &j->h)); if (f) fclose(f); } else { low = ld_coarse(j->path); px = ld_file(j->path, &j->w, &j->h, low); ok = px != NULL; }
    if (ok) cv_gift(j->id, j->w, j->h, px, px ? NULL : j->path, px && low); else { j->w = j->h = 0; vlog("a picture that is not there, or cannot be read: %s", j->path); }
    pthread_mutex_lock(&mu); j->next = NULL; if (done_last) done_last->next = j; else done = j; done_last = j; going--; if (ok && j->look && game.ahead) { soon(j); pthread_cond_signal(&more); } pthread_cond_broadcast(&less); }
  pthread_mutex_unlock(&mu); return NULL;
}
bool ld_open(void) { open_ = true; if (game.ahead) early_most = (size_t)(cv_small() ? game.ahead : machine()->ram_mb / 24) << 20; nth = game.ahead && !cv_small() ? 3 : 2; for (int i = 0; i < nth; i++) if (pthread_create(&th[i], NULL, work, NULL)) { nth = i; return false; } return true; }      // (two where there is 1 GB for everything: with three, a castle of Velscour's held 590 to 609 MB in four runs, with two 575 to 591)
void ld_close(void) { pthread_mutex_lock(&mu); open_ = false; pthread_cond_broadcast(&more); pthread_mutex_unlock(&mu); for (int i = 0; i < nth; i++) pthread_join(th[i], NULL); }
void ld_ask(int id, const char *path, bool look) { size_t n = strlen(path) + 1; Job *j = calloc(1, sizeof *j + n); if (!j) return; j->id = id; j->look = look; memcpy(j->path, path, n); pthread_mutex_lock(&mu); if (last) last->next = j; else todo = j; last = j; going++; pthread_cond_signal(&more); pthread_mutex_unlock(&mu); }
int ld_come(int32_t *o, int most) { int n = 0; pthread_mutex_lock(&mu); while (done && n < most) { Job *j = done; done = j->next; if (!done) done_last = NULL; *o++ = j->id; *o++ = j->w; *o++ = j->h; n++; free(j); } pthread_mutex_unlock(&mu); return n; }
void ld_wait(void) { pthread_mutex_lock(&mu); while (going) pthread_cond_wait(&less, &mu); pthread_mutex_unlock(&mu); }
