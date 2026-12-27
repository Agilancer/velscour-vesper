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
static Job *todo, *last, *done, *done_last; static int going; static bool open_; static pthread_t th[2]; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t more = PTHREAD_COND_INITIALIZER, less = PTHREAD_COND_INITIALIZER;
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
static void *work(void *u) {
  (void)u; setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), 5); pthread_mutex_lock(&mu);
  for (;;) { while (!todo && open_) pthread_cond_wait(&more, &mu); if (!open_) break; Job *j = todo; todo = j->next; if (!todo) last = NULL; pthread_mutex_unlock(&mu);
    uint32_t *px = NULL; bool ok, low = false; if (j->look) { uint8_t b[64]; FILE *f = *j->path ? fopen(j->path, "rb") : NULL; size_t n = f ? fread(b, 1, sizeof b, f) : 0; ok = head(b, n, &j->w, &j->h) || (ld_size && n && ld_size(b, n, &j->w, &j->h)); if (f) fclose(f); } else { low = ld_coarse(j->path); px = ld_file(j->path, &j->w, &j->h, low); ok = px != NULL; }
    if (ok) cv_gift(j->id, j->w, j->h, px, px ? NULL : j->path, px && low); else { j->w = j->h = 0; vlog("a picture that is not there, or cannot be read: %s", j->path); }
    pthread_mutex_lock(&mu); j->next = NULL; if (done_last) done_last->next = j; else done = j; done_last = j; going--; pthread_cond_broadcast(&less); }
  pthread_mutex_unlock(&mu); return NULL;
}
bool ld_open(void) { open_ = true; for (int i = 0; i < 2; i++) if (pthread_create(&th[i], NULL, work, NULL)) return false; return true; }
void ld_close(void) { pthread_mutex_lock(&mu); open_ = false; pthread_cond_broadcast(&more); pthread_mutex_unlock(&mu); for (int i = 0; i < 2; i++) pthread_join(th[i], NULL); }
void ld_ask(int id, const char *path, bool look) { size_t n = strlen(path) + 1; Job *j = calloc(1, sizeof *j + n); if (!j) return; j->id = id; j->look = look; memcpy(j->path, path, n); pthread_mutex_lock(&mu); if (last) last->next = j; else todo = j; last = j; going++; pthread_cond_signal(&more); pthread_mutex_unlock(&mu); }
int ld_come(int32_t *o, int most) { int n = 0; pthread_mutex_lock(&mu); while (done && n < most) { Job *j = done; done = j->next; if (!done) done_last = NULL; *o++ = j->id; *o++ = j->w; *o++ = j->h; n++; free(j); } pthread_mutex_unlock(&mu); return n; }
void ld_wait(void) { pthread_mutex_lock(&mu); while (going) pthread_cond_wait(&less, &mu); pthread_mutex_unlock(&mu); }
