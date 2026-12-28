// What Orphaxon has of its own in the player (games/page/): the rock of its big rooms, painted here instead of by its script (`paint` in its src/big.js), the dark over every picture with its lights, and its scripts, one file that shelf/orphaxon/build.sh makes of them.
#define _GNU_SOURCE
#include "../page/page.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
// A square of a room, 128 x 128 dots, the wall behind and what stands before it. The same dots as the script's, to the last (tests/orphaxon_test.py): so everything is reckoned in doubles, and nothing is fused (`EXACT`: an ARM would, and round once less).
enum { N = 128, SW = N + 16, SH = N + 48 };
#define EXACT __attribute__((optimize("fp-contract=off")))
enum { X0_, Y0_, W_, H_, OPEN, ROUGH, LEAN, BRIGHT, SNOW, BLADE, TOP, TOPAT, DRIP, FW, FH, KW, KH, PW, PH, NOUT, NPLAT, COL, LISTS = COL + 19 };      // (the order in own.js. From COL: lip 4, under 2, side 2, top 6, drip 5; then five for everything that stands about, three for every thin floor)
enum { LIP = COL, UNDER = LIP + 4, SIDE = UNDER + 2, TOPS = SIDE + 2, DRIPS = TOPS + 6 };
static double hash_(int x, int y, int s) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)s * 1442695041u; h = (h ^ (h >> 13)) * 1274126177u; return (h ^ (h >> 16)) / 4294967296.; }
static inline int lim(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
EXACT static double between(const float *m, int x, int y, int w, int h) {      // (what lies between four tiles)
  double u = (x - 8) / 16. + 1, v = (y - 8) / 16. + 1; int i = (int)floor(u), j = (int)floor(v); double a = u - i, c = v - j; const float *k = m + lim(j, 0, h) * (w + 2) + lim(i, 0, w); return (k[0] * (1 - a) + k[1] * a) * (1 - c) + (k[w + 2] * (1 - a) + k[w + 3] * a) * c;
}
typedef struct { const double *p; const uint8_t *g, *keep; const float *near_, *deep, *noi; const uint32_t *dn; const uint16_t *f, *k, *t; uint32_t *b, *o; } Rock;
static inline double noise(const Rock *q, int x, int y) { return q->noi[(y & 255) << 8 | (x & 255)]; }
static bool rock_at(const Rock *q, int x, int y) { int w = (int)q->p[W_], h = (int)q->p[H_]; if (x < 0 || x >= w || y >= h) return true; if (y < 0) return q->p[OPEN] == 0; int t = q->g[y * w + x]; return t == 1 || t == 4; }
EXACT static bool paint(const Rock *q, const uint16_t **prop, const int *pw, const int *ph) {
  static uint8_t sol[SW * SH]; static uint16_t B[N * N]; static const uint8_t BAY[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5}; const double *p = q->p; int X0 = (int)p[X0_], Y0 = (int)p[Y0_], w = (int)p[W_], h = (int)p[H_], fw = (int)p[FW], fh = (int)p[FH], kw = (int)p[KW], kh = (int)p[KH]; bool any = false, snow = p[SNOW] != 0, bright = p[BRIGHT] != 0, top = p[TOP] != 0; double rough = p[ROUGH] * 6.4, at = p[TOPAT];
  // what is rock, to the dot, with room round it to look for edges (8 each side, 40 above)
  for (int j = 0; j < SH; j++) { int y = Y0 + j - 40, ty = y >> 4, was = -99; bool t = false, air = false, L = false, R = false, U = false;
    for (int i = 0; i < SW; i++) { int x = X0 + i - 8, tx = x >> 4; if (tx != was) { was = tx; t = rock_at(q, tx, ty); air = !t && rough > 0 && tx >= 0 && tx < w && ty >= 0 && ty < h && !q->keep[ty * w + tx]; if (air) { L = rock_at(q, tx - 1, ty); R = rock_at(q, tx + 1, ty); U = rock_at(q, tx, ty - 1); air = L || R || U; } }
      bool v = t; if (air) { double k = noise(q, (int)(x * .8), (int)(y * .7)) * rough - .8; if (k > 0 && ((L && (x & 15) < k) || (R && 15 - (x & 15) < k) || (U && (y & 15) < k))) v = true; } sol[j * SW + i] = v; } }
  // the wall behind, and what is on it
  for (int y = 0; y < N; y++) { if (p[OPEN] != 0) { for (int x = 0; x < N; x++) B[y * N + x] = 1; continue; } const uint16_t *r = q->k + (Y0 + y) % kh * kw; int s = X0 + (int)((Y0 + y) * p[LEAN]); for (int x = 0; x < N; x++) B[y * N + x] = r[(s + x) % kw]; }
  const double *l = p + LISTS; for (int n = (int)p[NOUT]; n--; l += 5) { int i = (int)l[0], x0 = (int)l[1], y0 = (int)l[2], y1 = (int)l[3], x1 = x0 + pw[i]; bool tall = l[4] != 0; for (int y = y0 > Y0 ? y0 - Y0 : 0; y < N && y < y1 - Y0; y++) { const uint16_t *r = prop[i] + (tall ? (Y0 + y) % ph[i] : Y0 + y - y0) * pw[i]; for (int x = x0 > X0 ? x0 - X0 : 0; x < N && x < x1 - X0; x++) if (r[X0 + x - x0]) B[y * N + x] = r[X0 + x - x0]; } }
  double n = bright ? .5 : 1.05, wall = bright ? .7 : 1.15; memset(q->b, 0, N * N * 4); memset(q->o, 0, N * N * 4);
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { int X = X0 + x, Y = Y0 + y, i = y * N + x; const uint8_t *s = sol + (y + 40) * SW + x + 8; double by = (BAY[(Y & 3) << 2 | (X & 3)] + .5) / 16; uint32_t c = 0;
    if (*s) { any = true; int up = 1; while (up < 9 && s[-up * SW]) up++;
      if (up < 9) { int wob = p[ROUGH] != 0 ? (int)(noise(q, X, 3) * 3.4) : 0; if (top) { double v = noise(q, (int)(X * .6), (Y >> 4) * 37), d = snow ? 3 + v * 6 : (v - at) * 15 + noise(q, X * 2, Y) * 3; if (v > at && up <= d) c = (uint32_t)p[TOPS + lim(up / 2, 0, 5)]; } if (!c) c = up == 1 ? (uint32_t)p[LIP] : up <= 2 + (wob >> 1) ? (uint32_t)p[LIP + 1] : up <= 3 + wob ? (uint32_t)p[LIP + 2] : up == 4 + wob ? (uint32_t)p[LIP + 3] : 0; }
      else if (!s[SW]) c = (uint32_t)p[UNDER]; else if (!s[2 * SW]) c = (uint32_t)p[UNDER + 1]; else if (!s[-1] || !s[1]) c = (uint32_t)p[SIDE]; else if (!s[-2] || !s[2]) c = (uint32_t)p[SIDE + 1];
      if (!c) c = q->dn[q->f[Y % fh * fw + X % fw] * 6 + lim((int)floor((between(q->deep, X, Y, w, h) - 1) * n + by), 0, 5)]; q->o[i] = c; continue; }
    if (p[BLADE] != 0 && s[SW * 5]) { int k = 1; while (!s[k * SW]) k++; double v = noise(q, (int)(X * .6), ((Y + k) >> 4) * 37), g = hash_(X, 5, 0); if (v > at && g > .55 && k < 1 + g * 5) c = (uint32_t)p[TOPS + lim(5 - k, 0, 5)]; }
    if (p[DRIP] != 0) { int cc = X / 9; if (hash_(cc, 6, Y >> 9) > .68) { int mid = cc * 9 + 4, off = abs(X - mid); double len = 5 + hash_(cc, 9, 0) * p[DRIPS + 3], hw = p[DRIPS + 4] / 2; if (off <= hw) { int k = 1; while (k < len && k < 39 && !s[-k * SW]) k++; if (k < len && off <= hw * (1 - k / len) + .3) c = (uint32_t)p[DRIPS + (X < mid ? 2 : off < 1 ? 1 : 0)]; } } }
    if (c) { q->o[i] = c; any = true; } if (B[i] > 1) q->b[i] = q->dn[B[i] * 6 + lim((int)floor((2.1 - between(q->near_, X, Y, w, h)) * wall + by), 0, 4)]; }
  // thin floors
  int tw = (int)p[PW], th = (int)p[PH]; for (int m = (int)p[NPLAT]; m--; l += 3) { int px = (int)l[0], py = (int)l[1], len = (int)l[2]; for (int y = py > Y0 ? py - Y0 : 0; y < N && y < py + th - Y0; y++) for (int x = px > X0 ? px - X0 : 0; x < N && x < px + len - X0; x++) { int u = X0 + x - px, v = Y0 + y - py, sx = u < 16 ? u : u >= len - 16 ? tw - (len - u) : 16 + (u - 16) % (tw - 32); uint32_t c = sx >= 0 && sx < tw ? q->t[v * tw + sx] : 0; if (c && (v < 14 || !sol[(y + 40) * SW + x + 8])) { q->o[y * N + x] = q->dn[c * 6]; any = true; } } }
  return any;
}
static FN(h_rock) { UN;      // numbers (as above); tiles, `keep`, `near`, `deep`, noise, colours; rock, wall, thin floor; where to: behind, before; [width, height] of every prop, and their dots -> whether there is anything before
  if (n < 13) return none(); JSObjectRef o = JSValueToObject(c, a[0], NULL); size_t np = JSObjectGetTypedArrayLength(c, o, NULL); const double *p = np >= LISTS ? bytes(c, a[0], np * 8) : NULL; if (!p || np < LISTS + (size_t)p[NOUT] * 5 + (size_t)p[NPLAT] * 3) return none(); size_t t = (size_t)p[W_] * (size_t)p[H_], e = ((size_t)p[W_] + 2) * ((size_t)p[H_] + 2) * 4;
  Rock q = {p, bytes(c, a[1], t), bytes(c, a[2], t), bytes(c, a[3], e), bytes(c, a[4], e), bytes(c, a[5], 65536 * 4), bytes(c, a[6], 24), bytes(c, a[7], (size_t)(p[FW] * p[FH]) * 2), bytes(c, a[8], (size_t)(p[KW] * p[KH]) * 2), bytes(c, a[9], (size_t)(p[PW] * p[PH]) * 2), bytes(c, a[10], N * N * 4), bytes(c, a[11], N * N * 4)};
  enum { MOST = 32 }; const uint16_t *d[MOST]; int w[MOST], h[MOST]; size_t k = n - 13; const int32_t *z = k <= MOST ? bytes(c, a[12], k * 8) : NULL; if (!q.g || !q.keep || !q.near_ || !q.deep || !q.noi || !q.dn || !q.f || !q.k || !q.t || !q.b || !q.o || (k && !z)) return none();
  for (size_t i = 0; i < k; i++) { w[i] = z[i * 2]; h[i] = z[i * 2 + 1]; d[i] = bytes(c, a[13 + i], (size_t)w[i] * (size_t)h[i] * 2); if (!d[i]) return none(); } for (int i = 0; i < (int)p[NOUT]; i++) if ((size_t)p[LISTS + i * 5] >= k) return none(); return JSValueMakeBoolean(c, paint(&q, d, w, h));
}
// ---- the dark ----
// Over every picture lies the dark, with a hole for each light. The page draws it on a canvas of its own, takes the holes out of it one by one and lays it over the picture: that was half of all the drawing, and the player has no quick way of taking away.
// Here the script says where the holes are (h_dark) and gets a number; the drawing's threads work out how dark each dot is and darken it, sixteen rows at a time, when the order with that number comes to its turn (`dark`).
static void ring(uint8_t *o, int r, double top) {      // `glow` in its src/engine.js: rings of light, the edge of each broken up
  static const uint8_t BAY[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5}; for (int j = 0; j < r * 2; j++) for (int i = 0; i < r * 2; i++) { double v = 1 - hypot(i + .5 - r, j + .5 - r) / r, q; if (v < 0) v = 0; q = floor(v * v * .9 * 6 + v * 1.2 + (BAY[(j & 3) << 2 | (i & 3)] + .5) / 16) / 7; *o++ = (uint8_t)nearbyint((q > 1 ? 1 : q) * top); }
}
typedef struct { int deep, n; int l[][4]; } Dark; enum { DARKS = 64, RINGS = 96, BY = 16 }; static Dark *darks[DARKS]; static uint8_t *rings[RINGS];      // l: left, top, half its width, how strong
static FN(h_dark) { UN;      // how dark, 0 to 255; an Int32Array of the holes -> its number
  size_t m = n < 2 ? 0 : JSObjectGetTypedArrayLength(c, JSValueToObject(c, a[1], NULL), NULL) / 4; const int32_t *v = m && m < 4096 ? bytes(c, a[1], m * 16) : NULL; int k = 1; while (k < DARKS && __atomic_load_n(&darks[k], __ATOMIC_ACQUIRE)) k++; Dark *d = v && k < DARKS ? malloc(sizeof *d + m * 16) : NULL; if (!d) return num(0);
  d->deep = (int)ARG(0); d->n = (int)m; memcpy(d->l, v, m * 16); __atomic_store_n(&darks[k], d, __ATOMIC_RELEASE); return num(k);
}
typedef struct { uint8_t *px; int w, h; const Dark *d; } Night;
static inline unsigned m8(unsigned a, unsigned b) { unsigned t = a * b + 128; return (uint16_t)(t + (t >> 8)) >> 8; }
static void night(int b, void *u) {
  const Night *q = u; const Dark *d = q->d; int w = q->w; uint8_t a[4096], t[4096]; for (int y = b * BY; y < b * BY + BY && y < q->h; y++) { memset(a, d->deep, (size_t)w);
    for (int i = 0; i < d->n; i++) { const int *l = d->l[i]; int r = l[2], x0 = l[0] < 0 ? 0 : l[0], x1 = l[0] + r * 2 > w ? w : l[0] + r * 2, j = y - l[1]; if (j < 0 || j >= r * 2 || x0 >= x1 || !rings[r / 8]) continue; const uint8_t *s = rings[r / 8] + (size_t)j * (size_t)r * 2 + (x0 - l[0]); uint8_t *e = a + x0; unsigned k = (unsigned)l[3]; int m = x1 - x0; for (int x = 0; x < m; x++) t[x] = (uint8_t)(255 - m8(s[x], k)); for (int x = 0; x < m; x++) e[x] = (uint8_t)m8(e[x], t[x]); }
    uint8_t *restrict o = q->px + (size_t)y * (size_t)w * 4; for (int x = 0; x < w; x++) { unsigned v = a[x], k = 255 - v; o[x * 4] = (uint8_t)(m8(o[x * 4], k) + m8(6, v)); o[x * 4 + 1] = (uint8_t)(m8(o[x * 4 + 1], k) + m8(4, v)); o[x * 4 + 2] = (uint8_t)(m8(o[x * 4 + 2], k) + m8(16, v)); o[x * 4 + 3] = (uint8_t)(m8(o[x * 4 + 3], k) + v); } }
}
static void dark(int id, int job) {
  Dark *d = job > 0 && job < DARKS ? __atomic_load_n(&darks[job], __ATOMIC_ACQUIRE) : NULL; if (!d) return; Night q = {.d = d}; q.px = (uint8_t *)cv_dots(id, &q.w, &q.h);
  if (q.px && q.w <= 4096) { for (int i = 0; i < d->n; i++) { int r = d->l[i][2], k = r / 8; if (r < 8 || k >= RINGS) d->l[i][2] = 0; else if (!rings[k] && (rings[k] = malloc((size_t)r * (size_t)r * 4))) ring(rings[k], r, 255); } cv_share((q.h + BY - 1) / BY, night, &q); } __atomic_store_n(&darks[job], NULL, __ATOMIC_RELEASE); free(d);
}
static FN(h_glow) { UN;      // a light's own picture: where to, half its width, its colour, how strong at the most
  int r = (int)ARG(1); size_t z = (size_t)r * (size_t)r * 4; uint8_t *o = r > 0 && r < 2048 ? bytes(c, a[0], z * 4) : NULL, *t = o ? malloc(z) : NULL; if (!t) return none(); ring(t, r, ARG(5)); uint8_t R = (uint8_t)ARG(2), G = (uint8_t)ARG(3), B = (uint8_t)ARG(4); for (size_t i = 0; i < z; i++) { o[i * 4] = R; o[i * 4 + 1] = G; o[i * 4 + 2] = B; o[i * 4 + 3] = t[i]; } free(t); return none();
}
static void start(JSObjectRef on) { (void)on; cv_game = dark; }
static FN(h_makes) { UN;      // -> whose names the buttons of each player's pad bear (src/pads.h: x, s, p, n, j or -), as a number of four bytes; 0 where nobody says
  char p[300]; size_t l = 0; unsigned char *b = (unsigned char *)read_all(fmts(p, sizeof p, "%s/pads", dir_run()), &l); double v = b && l == 4 ? b[0] + b[1] * 256. + b[2] * 65536. + b[3] * 16777216. : 0; free(b); return num(v);
}
static const Hook hooks[] = {{"rock", h_rock}, {"dark", h_dark}, {"glow", h_glow}, {"makes", h_makes}, {NULL, NULL}};
static bool load(JSObjectRef on) { (void)on; char p[700], *t = read_all(file_("game.js", p, sizeof p), NULL); if (!t) { vlog("the game is not in %s", dir_); return false; } int n, was = faults; char *l = lists_plain(t, &n); eval(l ? l : t, "game.js"); free(l); free(t); return faults == was; }
extern const char game_js[];
const Game game = {.id = "orphaxon", .env = "OX", .title = "Orphaxon", .probe = "game.js", .script = game_js, .where = "globalThis.__O && __O.W.room || ''", .hooks = hooks, .start = start, .load = load};
