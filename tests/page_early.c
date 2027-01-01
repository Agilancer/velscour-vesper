// tests/page_early.c: games/page/load.c by itself: pictures asked for, unpacked ahead of need by three threads in a room that is far too small, taken, let go of and asked for again by luck, as a level's building does. Whoever takes one must get its dots, whichever way they come. Under the sanitizers:
// gcc -g -O1 -w -fsanitize=thread tests/page_early.c games/page/load.c src/common.c $(pkg-config --cflags javascriptcoregtk-4.1) -l:libdeflate.a -lm -lpthread -o build/page-early && build/page-early      (and with -fsanitize=address,undefined)
#include "../games/page/canvas.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
char dir_[300] = "/tmp", over_[300]; const Game game = {.id = "x", .ahead = 1}; static unsigned age_; static _Atomic int made; bool cv_small(void) { return true; } unsigned cv_age(void) { return __atomic_load_n(&age_, __ATOMIC_RELAXED); } void cv_gift(int id, int w, int h, uint32_t *px, const char *p, bool low) { (void)id; (void)w; (void)h; (void)p; (void)low; free(px); made++; }
uint32_t *cv_pack(const uint32_t *px, size_t w, size_t h, size_t *n) { if (px[0] >> 16 & 1) return NULL; uint32_t *z = malloc(w * h * 4); memcpy(z, px, w * h * 4); *n = w * h; return z; }      // (half of them are not worth it)
enum { W = 300, H = 260, KINDS = 24 }; static bool size_(const uint8_t *f, size_t n, int *w, int *h) { (void)f; *w = W; *h = H; return n > 0; } static uint8_t *read_(const uint8_t *f, size_t n, int *w, int *h) { (void)n; *w = W; *h = H; uint32_t *o = malloc(W * H * 4); for (int i = 0; i < W * H; i++) o[i] = 0xff000000u | (uint32_t)f[0] << 16 | (uint32_t)(i & 0xffff); return (uint8_t *)o; }
int main(void) {
  char p[KINDS][64]; for (int i = 0; i < KINDS; i++) { snprintf(p[i], 64, "/tmp/page-early-%d-%d", (int)getpid(), i); FILE *f = fopen(p[i], "wb"); for (int k = 0; k < 70; k++) fputc(i, f); fclose(f); } ld_other = read_; ld_size = size_; if (!ld_open()) return 1; unsigned r = 5; int id = 1, bad = 0, took = 0, live[40], kind[40], n = 0; int32_t come[96];
  for (int t = 0; t < 6000; t++) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; if (r % 7 == 0) __atomic_fetch_add(&age_, 1 + r % 90, __ATOMIC_RELAXED); if (r % 3 && n < 40) { kind[n] = (int)(r >> 8) % KINDS; live[n++] = id; ld_ask(id++, p[kind[n - 1]], true); } else if (n) { int i = (int)(r >> 9) % n; if (r % 5) { uint32_t *z = NULL, *px; size_t nz = 0; int w = 0, h = 0; px = ld_take(live[i], p[kind[i]], &w, &h, false, &z, &nz); uint32_t *q = z ? z : px; if (!q || w != W || h != H || (q[77] >> 16 & 255) != (uint32_t)kind[i] || (q[77] & 0xffff) != 77) bad++; took++; free(px); free(z); } else ld_drop(live[i]); live[i] = live[--n]; kind[i] = kind[n]; } if (r % 11 == 0) ld_come(come, 32); if (r % 13 == 0) usleep(200); }
  ld_wait(); ld_close(); for (int i = 0; i < KINDS; i++) unlink(p[i]); printf("%d pictures asked for, %d taken, %d faults\n", id - 1, took, bad); return bad != 0;
}
