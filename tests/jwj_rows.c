// tests/jwj_rows.c: the canvas's fast ways of laying dots (eight at a time on the Pi) against the slow way that does one after another: every blending, every strength.
// gcc -O2 tests/jwj_rows.c games/page/shape.c games/page/text.c build/common.o $(pkg-config --cflags javascriptcoregtk-4.1) -lm -lpthread
#include "../games/page/canvas.c"
#include <stdio.h>
uint32_t *ld_file(const char *path, int *w, int *h) { (void)path; (void)w; (void)h; return NULL; }      // (load.c's: no picture here comes out of a file)
bool chip_on; bool chip_take(Cv *c) { (void)c; return false; } bool chip_do(Cv *c, int op, const uint32_t *p, const uint32_t *next) { (void)c; (void)op; (void)p; (void)next; return false; } void chip_gone(int id) { (void)id; } void chip_size(Cv *c) { (void)c; } unsigned chip_now(void) { return 0; } int chip_end(int id, int *w, int *h) { (void)id; (void)w; (void)h; return 0; } void chip_done(void) {} void chip_held(void) {} void chip_say(double n) { (void)n; }      // (chip.c's: there is none)
static uint32_t rnd(void) { static uint32_t a = 9; a ^= a << 13; a ^= a >> 17; a ^= a << 5; return a; }
static uint32_t dot(void) { uint32_t r = rnd(), k = r & 7, a = k < 3 ? 255 : k < 5 ? 0 : rnd() & 255; return a << 24 | m255(rnd() & 255, a) << 16 | m255(rnd() & 255, a) << 8 | m255(rnd() & 255, a); }
int main(void) {
  int bad = 0; for (int t = 0; t < 60000; t++) { uint32_t s[64], d[64], e[64], w[64]; int n = 1 + (int)(rnd() % 40), o = (int)(rnd() % 8), comp = (int)(rnd() % 9), run = 0; uint32_t a = rnd() & 1 ? 255 : rnd() & 255, c = dot(), keep = 0; for (int i = 0; i < 64; i++) { if (!run) { run = 1 + (int)(rnd() % 20); keep = rnd() & 3; } run--; s[i] = keep == 0 ? 0 : keep == 1 ? dot() | 0xff000000 : dot(); d[i] = rnd() & 3 ? dot() | 0xff000000 : dot(); } if (a == 0) a = 1;
    memcpy(e, d, sizeof d); memcpy(w, d, sizeof d); bool col = t & 1; if (col) flat(e + o, c, n, comp); else row(e + o, s + o, n, a, comp); for (int i = 0; i < n; i++) w[o + i] = one(w[o + i], col ? c : a < 255 ? mulp(s[o + i], a) : s[o + i], comp);
    if (memcmp(e, w, sizeof e)) { if (bad++ < 5) for (int i = 0; i < 64; i++) if (e[i] != w[i]) { printf("%s, blending %d, strength %u, dot %d of %d: %08x instead of %08x (%08x on %08x)\n", col ? "one colour" : "a row", comp, a, i - o, n, e[i], w[i], col ? c : s[i], d[i]); break; } } }
  // and the shapes: a path that lies half outside must not touch what is beyond its canvas
  if (!cv_open()) return 1; uint32_t *b = cv_block(0); float *f = (float *)(void *)b; int p = 0; const float L[] = {1, 1, 2, 1, 40, 30, 14, 15, -20, -5, 16, 60, 12, 16, 10, 50, 17, 20, 0, 14, 19, 20, 15, 300, 300, 0, 0, 6.2832f, 21, 0, 3, -9, -9, 99, 99}; for (size_t i = 0; i < sizeof L / sizeof *L; i++) f[p++] = L[i]; cv_go(p); cv_wait(); int W, H; const uint32_t *px = cv_look(1, &W, &H); int full = 0; for (int i = 0; px && i < W * H; i++) full += px[i] == 0xff000000; if (full != 1200) { printf("a clip larger than its canvas: %d of 1200 dots\n", full); bad++; } cv_close();
  printf("%d faults\n", bad); return bad != 0;
}
