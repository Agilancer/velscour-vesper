// The game's canvases: what it asks of CanvasRenderingContext2D, as Chromium draws it, dot for dot. Its picture is 384 x 216, so the processor
// does this faster than it could explain it to the graphics chip, and on a core that would else be idle: page.js writes orders into blocks
// of words, `run` carries them out in the order they came. Dots are 0xAABBGGRR, multiplied by their alpha.
#define _GNU_SOURCE
#include "canvas.h"
#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif
static Cv *tab[4096], *on_; static size_t held_; Pt *path; int npath, cpath; unsigned cv_made; static Pt *spare; static int cspare; static struct { float x0, y0, x1, y1; } rects[64]; static int nrects; static bool only_rects;
static __thread uint32_t *tmp, *tmp2; static __thread int ntmp; static float *acc; static size_t nacc;

// ---- one row of dots onto another ----
static inline uint32_t addp(uint32_t a, uint32_t b) { uint32_t rb = (a & 0xff00ff) + (b & 0xff00ff), ag = (a >> 8 & 0xff00ff) + (b >> 8 & 0xff00ff); rb |= 0x1000100 - (rb >> 8 & 0xff00ff); ag |= 0x1000100 - (ag >> 8 & 0xff00ff); return (rb & 0xff00ff) | (ag & 0xff00ff) << 8; }
static inline uint32_t one(uint32_t d, uint32_t s, int comp) {
  switch (comp) { case OVER: return addp(s, mulp(d, 255 - (s >> 24))); case ADD: return addp(s, d); case IN: return mulp(s, d >> 24); case ATOP: return addp(mulp(s, d >> 24), mulp(d, 255 - (s >> 24))); case DEST_IN: return mulp(d, s >> 24); case DEST_OUT: return mulp(d, 255 - (s >> 24)); case DEST_OVER: return addp(d, mulp(s, 255 - (d >> 24))); case COPY: return s;
    case SATURATE: case TINT: { float sa = (float)(s >> 24) / 255, da = (float)(d >> 24) / 255, S_[3], D_[3], hi_ = 0, lo_ = 1, dh = 0, dl = 1; if (sa <= 0 || da <= 0) return addp(s, mulp(d, 255 - (s >> 24))); for (int i = 0; i < 3; i++) { S_[i] = (float)(s >> (8 * i) & 255) / 255 / sa; D_[i] = (float)(d >> (8 * i) & 255) / 255 / da; hi_ = fmaxf(hi_, S_[i]); lo_ = fminf(lo_, S_[i]); dh = fmaxf(dh, D_[i]); dl = fminf(dl, D_[i]); }      // the shade of what is there, as strongly coloured as what comes
      float sat = hi_ - lo_, L = .3f * D_[0] + .59f * D_[1] + .11f * D_[2], c[3], l; for (int i = 0; i < 3; i++) c[i] = comp == TINT ? S_[i] : dh > dl ? (D_[i] - dl) * sat / (dh - dl) : 0; l = L - (.3f * c[0] + .59f * c[1] + .11f * c[2]); float mn = 1, mx = 0; for (int i = 0; i < 3; i++) { c[i] += l; mn = fminf(mn, c[i]); mx = fmaxf(mx, c[i]); } uint32_t r = (uint32_t)((sa + da - sa * da) * 255 + .5f) << 24;
      for (int i = 0; i < 3; i++) { if (mn < 0) c[i] = L + (c[i] - L) * L / (L - mn); if (mx > 1) c[i] = L + (c[i] - L) * (1 - L) / (mx - L); float v = (1 - da) * sa * S_[i] + (1 - sa) * da * D_[i] + sa * da * c[i]; r |= (uint32_t)(fminf(1, fmaxf(0, v)) * 255 + .5f) << (8 * i); } return r; }
    case SCREEN: { uint32_t r = 0; for (int i = 0; i < 32; i += 8) { uint32_t a = s >> i & 255, b = d >> i & 255; r |= (a + b - m255(a, b)) << i; } return r; }
    default: { uint32_t r = 0, sa = s >> 24, da = d >> 24; for (int i = 0; i < 24; i += 8) { uint32_t a = s >> i & 255, b = d >> i & 255, v = m255(a, 255 - da) + m255(b, 255 - sa) + m255(a, b); r |= (v > 255 ? 255 : v) << i; } return r | (sa + da - m255(sa, da)) << 24; } }
}
static void row(uint32_t *d, const uint32_t *s, int n, uint32_t a, int comp) {      // a: 0 to 255, how strongly
  int i = 0; if (comp == OVER && a == 255) {
#ifdef __ARM_NEON
    for (; i + 8 <= n; i += 8) { uint32x4_t p = vld1q_u32(s + i), q = vld1q_u32(s + i + 4), y = vandq_u32(p, q), z = vorrq_u32(p, q); const uint64_t A = 0xff000000ff000000ull; if (!(vget_lane_u64(vreinterpret_u64_u32(vorr_u32(vget_low_u32(z), vget_high_u32(z))), 0) & A)) continue;      // eight dots of nothing, or of solid colour: mostly it is one or the other
      if ((vget_lane_u64(vreinterpret_u64_u32(vand_u32(vget_low_u32(y), vget_high_u32(y))), 0) & A) == A) { vst1q_u32(d + i, p); vst1q_u32(d + i + 4, q); continue; } uint8x8x4_t v = vld4_u8((const uint8_t *)(s + i));
      uint8x8x4_t e = vld4_u8((const uint8_t *)(d + i)); uint8x8_t k = vmvn_u8(v.val[3]); for (int c = 0; c < 4; c++) { uint16x8_t t = vmull_u8(e.val[c], k); e.val[c] = vqadd_u8(v.val[c], vraddhn_u16(t, vrshrq_n_u16(t, 8))); } vst4_u8((uint8_t *)(d + i), e); }
#endif
    for (; i < n; i++) { uint32_t p = s[i], k = p >> 24; if (k == 255) d[i] = p; else if (p) d[i] = addp(p, mulp(d[i], 255 - k)); } return; }
#ifdef __ARM_NEON
  if (comp == OVER || comp == ADD) { uint8x8_t m = vdup_n_u8((uint8_t)a); for (; i + 8 <= n; i += 8) { uint8x8x4_t v = vld4_u8((const uint8_t *)(s + i)); if (!vget_lane_u64(vreinterpret_u64_u8(vorr_u8(vorr_u8(v.val[0], v.val[1]), vorr_u8(v.val[2], v.val[3]))), 0)) continue; uint8x8x4_t e = vld4_u8((const uint8_t *)(d + i));
      if (a < 255) for (int c = 0; c < 4; c++) { uint16x8_t t = vmull_u8(v.val[c], m); v.val[c] = vraddhn_u16(t, vrshrq_n_u16(t, 8)); }
      if (comp == ADD) for (int c = 0; c < 4; c++) e.val[c] = vqadd_u8(v.val[c], e.val[c]); else { uint8x8_t k = vmvn_u8(v.val[3]); for (int c = 0; c < 4; c++) { uint16x8_t t = vmull_u8(e.val[c], k); e.val[c] = vqadd_u8(v.val[c], vraddhn_u16(t, vrshrq_n_u16(t, 8))); } } vst4_u8((uint8_t *)(d + i), e); } }
  if ((comp == DEST_IN || comp == DEST_OUT) && a == 255) for (; i + 8 <= n; i += 8) { uint8x8x4_t v = vld4_u8((const uint8_t *)(s + i)), e; uint8x8_t k = comp == DEST_IN ? v.val[3] : vmvn_u8(v.val[3]); uint64_t w = vget_lane_u64(vreinterpret_u64_u8(k), 0); if (w == ~0ull) continue; if (!w) { memset(d + i, 0, 32); continue; } e = vld4_u8((const uint8_t *)(d + i)); for (int c = 0; c < 4; c++) { uint16x8_t t = vmull_u8(e.val[c], k); e.val[c] = vraddhn_u16(t, vrshrq_n_u16(t, 8)); } vst4_u8((uint8_t *)(d + i), e); }      // (the dark, with its holes)
#endif
  if (comp == OVER || comp == ADD) { for (; i < n; i++) { uint32_t p = s[i]; if (!p) continue; if (a < 255) p = mulp(p, a); d[i] = comp == ADD ? addp(p, d[i]) : addp(p, mulp(d[i], 255 - (p >> 24))); } return; }
  for (; i < n; i++) d[i] = one(d[i], a < 255 ? mulp(s[i], a) : s[i], comp);
}
static void flat(uint32_t *d, uint32_t c, int n, int comp) {      // one colour
  int i = 0; if (comp == COPY || (comp == OVER && c >> 24 == 255)) { for (; i < n; i++) d[i] = c; return; } if (!c && (comp == OVER || comp == ADD)) return;
#ifdef __ARM_NEON
  if (comp == OVER || comp == ADD) { uint8x16_t v = vreinterpretq_u8_u32(vdupq_n_u32(c)); uint8x8_t k = vdup_n_u8((uint8_t)(255 - (c >> 24))); for (; i + 4 <= n; i += 4) { uint8x16_t e = vreinterpretq_u8_u32(vld1q_u32(d + i)); if (comp == OVER) { uint16x8_t a = vmull_u8(vget_low_u8(e), k), b = vmull_u8(vget_high_u8(e), k); e = vcombine_u8(vraddhn_u16(a, vrshrq_n_u16(a, 8)), vraddhn_u16(b, vrshrq_n_u16(b, 8))); } vst1q_u32(d + i, vreinterpretq_u32_u8(vqaddq_u8(e, v))); } }
  if (comp == IN) for (; i + 8 <= n; i += 8) { uint8x8x4_t e = vld4_u8((const uint8_t *)(d + i)); uint8x8_t k = e.val[3]; for (int j = 0; j < 4; j++) { uint16x8_t t = vmull_u8(k, vdup_n_u8((uint8_t)(c >> (8 * j)))); e.val[j] = vraddhn_u16(t, vrshrq_n_u16(t, 8)); } vst4_u8((uint8_t *)(d + i), e); }
  if (comp == MUL) { uint8x8_t k = vdup_n_u8((uint8_t)(255 - (c >> 24))); for (; i + 8 <= n; i += 8) { uint8x8x4_t e = vld4_u8((const uint8_t *)(d + i)); if (vget_lane_u64(vreinterpret_u64_u8(e.val[3]), 0) != ~0ull) { for (int j = 0; j < 8; j++) d[i + j] = one(d[i + j], c, comp); continue; }      // (the light of an evening, laid over everything)
      for (int j = 0; j < 3; j++) { uint16x8_t a = vmull_u8(e.val[j], k), b = vmull_u8(e.val[j], vdup_n_u8((uint8_t)(c >> (8 * j)))); e.val[j] = vqadd_u8(vraddhn_u16(a, vrshrq_n_u16(a, 8)), vraddhn_u16(b, vrshrq_n_u16(b, 8))); } vst4_u8((uint8_t *)(d + i), e); } }
#endif
  if (comp == MUL) { uint8_t T[3][256]; bool made = false; for (; i < n; i++) { uint32_t e = d[i]; if (e >> 24 != 255) { d[i] = one(e, c, comp); continue; } if (!made) { if (n - i < 96) { d[i] = one(e, c, comp); continue; } made = true; for (int j = 0; j < 3; j++) for (uint32_t b = 0; b < 256; b++) T[j][b] = (uint8_t)(one(0xff000000 | b << (8 * j), c, comp) >> (8 * j)); } d[i] = 0xff000000 | (uint32_t)T[2][e >> 16 & 255] << 16 | (uint32_t)T[1][e >> 8 & 255] << 8 | T[0][e & 255]; } return; }
  if (comp == OVER) { uint32_t k = 255 - (c >> 24); for (; i < n; i++) d[i] = addp(c, mulp(d[i], k)); } else if (comp == ADD) for (; i < n; i++) d[i] = addp(c, d[i]); else for (; i < n; i++) d[i] = one(d[i], c, comp);
}
static bool whole(int comp) { return comp == IN || comp == DEST_IN || comp == COPY; }      // these leave nothing standing where the shape is not

// ---- canvases ----
Cv *cv(int id) { for (Cv *c = tab[id & 4095]; c; c = c->next) if (c->id == id) return c; return NULL; }
static void room(int n) { if (n > ntmp) { ntmp = n + 256; free(tmp); free(tmp2); tmp = malloc((size_t)ntmp * 4); tmp2 = malloc((size_t)ntmp * 4); if (!tmp || !tmp2) abort(); } }
static Mask *hold(Mask *m) { if (m) m->uses++; return m; }
// A clip of any shape is as large as its canvas: 900 KB at 720 lines, 2 MB at 1080, and a fight has seventeen a picture. Asked of the system each time, every page of it was given anew, blank, and taken back. Three are kept, and only what was written on is wiped
static Mask *idle_[3]; static void drop(Mask *m) { if (!m || --m->uses) return; for (int i = 0; i < 3; i++) if (!idle_[i]) { idle_[i] = m; return; } free(idle_[0]); idle_[0] = idle_[1]; idle_[1] = idle_[2]; idle_[2] = m; }
static Mask *blank_(int w, int h) { size_t n = (size_t)w * (size_t)h; for (int i = 2; i >= 0; i--) { Mask *m = idle_[i]; if (!m || m->n != n) continue; idle_[i] = NULL; if (m->x1 > w) memset(m->a, 0, n); else for (int y = m->y0; y < m->y1; y++) memset(m->a + (size_t)y * (size_t)w + m->x0, 0, (size_t)(m->x1 - m->x0)); *m = (Mask){.uses = 1, .n = n}; return m; } Mask *m = calloc(1, sizeof *m + n); if (m) { m->uses = 1; m->n = n; } return m; }
static void wrote(Mask *m, int x0, int y0, int x1, int y1) { if (x0 >= x1 || y0 >= y1) return; if (m->x0 >= m->x1) { m->x0 = x0; m->y0 = y0; m->x1 = x1; m->y1 = y1; return; } if (x0 < m->x0) m->x0 = x0; if (y0 < m->y0) m->y0 = y0; if (x1 > m->x1) m->x1 = x1; if (y1 > m->y1) m->y1 = y1; }
static Grad *keep(Grad *g) { if (g) g->uses++; return g; }
static void let(Grad *g) { if (g && !--g->uses) free(g); }
static void done(St *s) { drop(s->mask); if (s->poly && !--s->poly->uses) free(s->poly); let(s->grad); let(s->line); }
static void fresh(Cv *c) { for (int i = 0; i < c->nkept; i++) done(&c->kept[i]); c->nkept = 0; done(&c->s); c->s = (St){.m = {1, 0, 0, 1, 0, 0}, .alpha = 1, .col = 0xff000000, .smooth = 1, .x1 = c->w, .y1 = c->h}; }
static Patch patch;
static unsigned age, uses_;
// ---- what lies idle is packed: row by row, how many clear dots, how many others, and those; so that a part can be cut out without unpacking it all ----
static size_t zipped;      // of `held_`: what lies packed
static void unzip_(Cv *c) { if (c->zip) { zipped -= c->nzip * 4; __atomic_fetch_sub(&held_, c->nzip * 4, __ATOMIC_RELAXED); free(c->zip); c->zip = NULL; } c->nozip = false; }
static long ns_(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000000l + t.tv_nsec; }
static struct { int n; double ms, mb; } spent[3]; static void spend(int i, long t0, size_t n) { spent[i].n++; spent[i].ms += (double)(ns_() - t0) * 1e-6; spent[i].mb += (double)n * 4e-6; }      // files read, pictures packed, unpacked: `held` tells
static size_t dots(const Cv *c) { return (size_t)dn(c->w, c->low) * (size_t)dn(c->h, c->low); }
uint32_t *cv_pack(const uint32_t *px, size_t W, size_t H, size_t *words) {
  size_t n = H + 1; for (size_t y = 0; y < H; y++) { const uint32_t *p = px + y * W; for (size_t x = 0; x < W;) { size_t a = x; while (x < W && !p[x] && x - a < 65535) x++; a = x; while (x < W && x - a < 65535 && (p[x] || (x + 1 < W && p[x + 1]))) x++; n += 1 + x - a; } } if (n * 4 > W * H * 3) return NULL;
  uint32_t *z = malloc(n * 4); if (!z) return NULL; size_t o = H + 1; for (size_t y = 0; y < H; y++) { z[y] = (uint32_t)o; const uint32_t *p = px + y * W; for (size_t x = 0; x < W;) { size_t a = x; while (x < W && !p[x] && x - a < 65535) x++; size_t skip = x - a; a = x; while (x < W && x - a < 65535 && (p[x] || (x + 1 < W && p[x + 1]))) x++; z[o++] = (uint32_t)(skip << 16 | (x - a)); memcpy(z + o, p + a, (x - a) * 4); o += x - a; } } z[H] = (uint32_t)o; *words = n; return z;
}
static void zip_(Cv *c, uint32_t *z, size_t n) { c->zip = z; c->nzip = n; zipped += n * 4; __atomic_fetch_add(&held_, n * 4, __ATOMIC_RELAXED); }
static bool pack(Cv *c) {      // -> whether it was worth it (less than three quarters are left)
  long t0 = ns_(); size_t W = (size_t)dn(c->w, c->low), H = (size_t)dn(c->h, c->low), n; uint32_t *z = cv_pack(c->px, W, H, &n); if (!z) { c->nozip = true; return false; } zip_(c, z, n); spend(1, t0, W * H); return true;
}
bool cv_cut(const Cv *c, int x, int y, int w, int h, uint32_t *o) { if (!c->zip || x < 0 || y < 0 || x + w > dn(c->w, c->low) || y + h > dn(c->h, c->low)) return false; memset(o, 0, (size_t)w * (size_t)h * 4); for (int j = 0; j < h; j++) { const uint32_t *z = c->zip + c->zip[y + j], *end = c->zip + c->zip[y + j + 1]; uint32_t *q = o + (size_t)j * (size_t)w; for (int at_ = 0; z < end && at_ < x + w;) { int n = (int)(*z & 65535); at_ += (int)(*z++ >> 16); int a = at_ < x ? x : at_, b = at_ + n > x + w ? x + w : at_ + n; if (b > a) memcpy(q + (a - x), z + (a - at_), (size_t)(b - a) * 4); at_ += n; z += n; } } return true; }
static Cv *late_c; static int late_n; static unsigned batch = 1; static void late_go(void);      // (the strips, below)
static void let_go(Cv *c) { if (late_n && (c == late_c || c->late == batch)) late_go(); __atomic_fetch_sub(&held_, dots(c) * 4, __ATOMIC_RELAXED); free(c->px); c->px = NULL; }
static void take(Cv *c, uint32_t *px, int low) { if (c->px) let_go(c); c->low = (unsigned char)low; c->px = px; if (px) __atomic_fetch_add(&held_, dots(c) * 4, __ATOMIC_RELAXED); }
// What the chip only ever draws at half its size or less is kept at half its size: a quarter of the memory. Whoever wants its dots as they were (`real`) gets them from the file, or, where there is none, drawn larger again.
static void lower(Cv *c, int to) { while (c->low < to) { int w = dn(c->w, c->low), h = dn(c->h, c->low); uint32_t *o = malloc((size_t)dn(w, 1) * (size_t)dn(h, 1) * 4); if (!o) return; ld_half(o, c->px, w, h); take(c, o, c->low + 1); } }
static bool higher(Cv *c) {
  if (c->path && !c->coarse) { int w, h; uint32_t *px = ld_file(c->path, &w, &h, 0); if (px && w == c->w && h == c->h) { take(c, px, 0); return true; } free(px); }
  int W = c->w, H = c->h, w = dn(W, c->low), h = dn(H, c->low); uint32_t *o = malloc((size_t)W * (size_t)H * 4); if (!o) return false; float k = 1.f / (float)(1 << c->low);
  for (int y = 0; y < H; y++) { float v = fmaxf(((float)y + .5f) * k - .5f, 0); int a = (int)v, b = a + 1 < h ? a + 1 : a; uint32_t f = (uint32_t)((v - (float)a) * 255); const uint32_t *p = c->px + (size_t)a * (size_t)w, *q = c->px + (size_t)b * (size_t)w;
    for (int x = 0; x < W; x++) { float u = fmaxf(((float)x + .5f) * k - .5f, 0); int i = (int)u, j = i + 1 < w ? i + 1 : i; uint32_t e = (uint32_t)((u - (float)i) * 255), up = p[i] == p[j] ? p[i] : mulp(p[i], 255 - e) + mulp(p[j], e), lo_ = q[i] == q[j] ? q[i] : mulp(q[i], 255 - e) + mulp(q[j], e); o[(size_t)y * (size_t)W + (size_t)x] = up == lo_ ? up : mulp(up, 255 - f) + mulp(lo_, f); } }
  take(c, o, 0); return true;
}
void cv_sharp(Cv *c) { if (c->px) let_go(c); unzip_(c); c->low = 0; }      // a file whose dots are wanted as they are, after all: it is read again
static void files(void);
// How long a file that is not drawn keeps its dots, in pictures. A dungeon's walls, a fallen hero's things: sheets that others are cut from are wanted every few seconds, for one drawing each. They were let go after two to five, and read again in the middle of the fight, 50 to 150 ms
// here. Now one that had to be read again is kept twice as long each time; and a machine with memory to spare keeps them all for minutes, until a sixth of it is full.
static unsigned keeps(const Cv *c) { static size_t room_; if (!room_) room_ = cv_small() ? 1 : (size_t)machine()->ram_mb / 6 << 20; unsigned n = !chip_on ? 600 : c->least ? 900 : (size_t)c->w * (size_t)c->h > 1u << 20 ? 120 : 300; return __atomic_load_n(&held_, __ATOMIC_RELAXED) < room_ ? n * 20 : n << c->again; }
static void tidy(void) {      // now and then. A file that has not been drawn for long can be read again; where the chip draws (it needs the dots but once), the largest that has not been needed for a second or two is packed as well
  Cv *best[4] = {0}, *z = NULL; for (int i = 0; i < 4096; i++) for (Cv *c = tab[i]; c; c = c->next) { unsigned idle = age - c->seen; if (chip_on && !z && c->zip && c->least > c->low + 1) z = c; if (c->path && idle > keeps(c)) { if (c->px) { if (c->again && chip_on && !c->nozip && !c->zip) pack(c); let_go(c); } else if (c->zip && (idle > (cv_small() ? 1200u : 3600u) << c->again || (!c->least && !c->again))) unzip_(c); continue; }
    if (chip_on && c->px && !c->chip && !c->nozip && (!c->path || c->least) && idle > 60 && (size_t)c->w * (size_t)c->h > 4096) { Cv *in = c; for (int k = 0; k < 4 && in; k++) if (!best[k] || (size_t)in->w * (size_t)in->h > (size_t)best[k]->w * (size_t)best[k]->h) { Cv *out_ = best[k]; best[k] = in; in = out_; } } }
  if (z) { unsigned was = z->seen; if (any_(z)) { lower(z, z->least - 1); if (pack(z)) let_go(z); } z->seen = was; }      // (packed before the chip had said how small it draws it)
  size_t n = 0; for (int k = 0; k < 4 && best[k] && n < 1u << 20; k++) { n += dots(best[k]); if (best[k]->least > best[k]->low + 1) lower(best[k], best[k]->least - 1); if (pack(best[k])) let_go(best[k]); }
  if (cv_small() && zipped > 24u << 20) files();
}
// A level being made asks for a hundred large pictures between two pictures of the game's: more than so many bytes of them, and those that were used longest ago are packed at once
bool cv_small(void) { static int is = -1; if (is < 0) { long mb = sysconf(_SC_PHYS_PAGES) / 256 * (sysconf(_SC_PAGESIZE) / 1024) / 4; const char *v = getenv("VS_LINES"), *d = getenv("VD_LINES"); is = mb <= 1500 || (v && atoi(v)) || (d && atoi(d)); } return is; }      // a machine with 1 GB for everything
static size_t press_at(void) { return (size_t)(cv_small() ? 28 : 256) << 20; }
// What comes out of a file can be read again: past 24 MB of such in their packed form, what was used longest ago goes (the sheets of a castle that was left, 39 MB; a game's own caches never ask for them again, and hold on to them).
// Never what was drawn within the last two hundred pictures: a castle that is being made needs more than 24 MB of them at once, and would read each a dozen times
static void files(void) {
  static Cv *l[1024]; int n = 0; size_t sum = 0; for (int i = 0; i < 4096; i++) for (Cv *c = tab[i]; c; c = c->next) if (c->path && c->zip && !c->px) { sum += c->nzip * 4; if (age - c->seen < 200 || n == 1024) continue; int j = n++; while (j && l[j - 1]->last > c->last) { l[j] = l[j - 1]; j--; } l[j] = c; }
  for (int i = 0; i < n && sum > 24u << 20; i++) { sum -= l[i]->nzip * 4; unzip_(l[i]); }
}
static void press(const Cv *keep_) {
  static unsigned was; static size_t left; size_t now = held_ - zipped, stuck = 0; if (now < left) left = now; if (was == uses_ || (left > press_at() * 3 / 4 && now < left + (8u << 20))) return;      // (where all that is left is in use, it is not looked through again for every order: only once 8 MB more have come)
  was = uses_; static Cv *l[4096]; int n = 0; for (int i = 0; i < 4096; i++) for (Cv *c = tab[i]; c; c = c->next) if (c->px && !c->chip && c != keep_ && c->id != patch.id && dots(c) > 16384) { if (c->nozip && !c->path) { stuck += dots(c) * 4; continue; } if (n == 4096) continue; int j = n++; while (j && l[j - 1]->last > c->last) { l[j] = l[j - 1]; j--; } l[j] = c; }
  size_t to = press_at() * 3 / 4; if (to < stuck + press_at() / 2) to = stuck + press_at() / 2;      // (floors have no clear dots, so they cannot be packed. 35 MB of them, and what a fight draws was packed and unpacked again for every picture)
  for (int i = 0; i < n && held_ - zipped > to; i++) if (l[i]->nozip || pack(l[i]) || l[i]->path) let_go(l[i]);
  left = held_ - zipped; if (cv_small() && zipped > 24u << 20) files();
}
static Cv *size(int id, int w, int h) { if (id == patch.id) patch.n += 100;
  Cv *c = cv(id); if (!c) { c = calloc(1, sizeof *c); if (!c) abort(); c->id = id; c->next = tab[id & 4095]; tab[id & 4095] = c; } if (late_n && (c == late_c || c->late == batch)) late_go(); if (w < 0) w = 0; if (h < 0) h = 0; if (w > 16384) w = 16384; if (h > 16384) h = 16384; c->made = 0;
  if (c->path) ld_drop(id); free(c->path); c->path = NULL; c->coarse = false; c->was = false; c->again = 0; c->least = 0; unzip_(c); if (c->low && c->px) let_go(c); c->low = 0; if (c->px) { if (c->w == w && c->h == h) { if (c->solid) for (size_t i = 0; i < (size_t)w * (size_t)h; i++) c->px[i] = 0xff000000; else memset(c->px, 0, (size_t)w * (size_t)h * 4); } else { __atomic_fetch_sub(&held_, (size_t)c->w * (size_t)c->h * 4, __ATOMIC_RELAXED); free(c->px); c->px = NULL; } } c->w = w; c->h = h; fresh(c); if (c->chip) chip_size(c); return c;
}
      // in pictures
static void black(uint32_t *p, size_t n) { for (size_t i = 0; i < n; i++) p[i] = 0xff000000; }
bool real(Cv *c) { return any_(c) && (!c->low || higher(c)); }
bool any_(Cv *c) { if (!c) return false; if (c->chip) { static bool told; if (!told) vlog("a canvas of the chip's cannot be read (%d, %d x %d)", c->id, c->w, c->h); told = true; return false; } c->seen = age; c->last = ++uses_; if (!c->px && c->zip) { long t0 = ns_(); uint32_t *p = malloc(dots(c) * 4); if (!p) return false; cv_cut(c, 0, 0, dn(c->w, c->low), dn(c->h, c->low), p); unzip_(c); take(c, p, c->low); spend(2, t0, dots(c)); return true; } if (!c->px && c->path) { int w, h; int as = c->low; long t0 = ns_(); uint32_t *z = NULL; size_t nz = 0, n; uint32_t *px = ld_take(c->id, c->path, &w, &h, as > 0, &z, &nz); if (z) { c->low = as > 0; n = dots(c); if (w == c->w && h == c->h && (px = malloc(n * 4))) { zip_(c, z, nz); cv_cut(c, 0, 0, dn(w, c->low), dn(h, c->low), px); unzip_(c); } else free(z); } if (px && (w != c->w || h != c->h)) { free(px); px = NULL; } if (c->was && c->again < 4) c->again++; c->was = true; take(c, px, as > 0); if (px) lower(c, as); c->low = (unsigned char)as; spend(0, t0, dots(c)); if (!px) vlog("a picture that cannot be read: %s", c->path); return px != NULL; }
  if (!c->px && c->w && c->h) { c->px = calloc((size_t)c->w * (size_t)c->h, 4); if (!c->px) { vlog("no memory for a picture of %dx%d", c->w, c->h); return false; } if (c->solid) black(c->px, (size_t)c->w * (size_t)c->h); __atomic_fetch_add(&held_, (size_t)c->w * (size_t)c->h * 4, __ATOMIC_RELAXED); } return c->px; }
static void gone(int id) { for (Cv **p = &tab[id & 4095]; *p; p = &(*p)->next) if ((*p)->id == id) { Cv *c = *p; if (late_n && (c == late_c || c->late == batch)) late_go(); if (c == late_c) late_c = NULL; *p = c->next; if (c->chip) chip_gone(id); if (on_ == c) on_ = NULL; if (c->px) let_go(c); if (c->path) ld_drop(id); fresh(c); free(c->kept); free(c->path); unzip_(c); free(c); return; } }

// dots that were made elsewhere (load.c): they lie here until the script's orders come to them
typedef struct Gift { struct Gift *next; int id, w, h; uint32_t *px; char *path; bool low; } Gift; static Gift *gifts; static pthread_mutex_t g_mu = PTHREAD_MUTEX_INITIALIZER;
void cv_gift(int id, int w, int h, uint32_t *px, const char *path, bool low) { Gift *g = malloc(sizeof *g); if (!g) { free(px); return; } *g = (Gift){NULL, id, w, h, px, path ? strdup(path) : NULL, low}; pthread_mutex_lock(&g_mu); g->next = gifts; gifts = g; pthread_mutex_unlock(&g_mu); }
static void unwrap(int id) {
  Gift *g = NULL; pthread_mutex_lock(&g_mu); for (Gift **p = &gifts; *p; p = &(*p)->next) if ((*p)->id == id) { g = *p; *p = g->next; break; } pthread_mutex_unlock(&g_mu); if (!g) return;
  Cv *c = size(id, 0, 0); if (c->px) let_go(c); c->w = g->w; c->h = g->h; c->path = g->path; c->coarse = g->low || (c->path && ld_coarse(c->path)); fresh(c); take(c, g->px, c->coarse); free(g);
}

// ---- filling ----
static uint32_t ink(const St *s) { float a = (float)(s->col >> 24) * s->alpha; uint32_t A = (uint32_t)(a + .5f); float k = a / 255; if (A > 255) A = 255; return A << 24 | (uint32_t)((float)(s->col >> 16 & 255) * k + .5f) << 16 | (uint32_t)((float)(s->col >> 8 & 255) * k + .5f) << 8 | (uint32_t)((float)(s->col & 255) * k + .5f); }
static void span(Cv *c, int y, int x0, int x1, uint32_t col, const Cv *pat) {
  if (x0 >= x1) return; uint32_t *d = c->px + (size_t)y * (size_t)c->w; const St *s = &c->s; const uint32_t *src = NULL;
  if (pat) { room(c->w); int ox = (int)floorf(-s->m[4] + .5f) % pat->w + pat->w, oy = (int)floorf(-s->m[5] + .5f) % pat->h + pat->h; const uint32_t *p = pat->px + (size_t)((y + oy) % pat->h) * (size_t)pat->w; for (int x = x0; x < x1; x++) tmp[x] = p[(x + ox) % pat->w]; src = tmp; }      // (a pattern moves with the canvas; it is never turned or drawn larger here)
  if (s->mask) { const uint8_t *m = s->mask->a + (size_t)y * (size_t)c->w; room(c->w); for (int x = x0; x < x1; x++) tmp[x] = m[x] ? mulp(src ? src[x] : col, m[x]) : 0; src = tmp; }
  if (src) row(d + x0, src + x0, x1 - x0, pat ? (uint32_t)(s->alpha * 255 + .5f) : 255, s->comp); else flat(d + x0, col, x1 - x0, s->comp);
}
static bool fancy(const St *s) { return s->grad || s->tiled; }      // its colour is not the same all over
static uint32_t *inks; static int cinks; static const uint32_t *dye(Cv *c, int y, int x0, int x1) {      // the colours of dots x0 to x1 of row y, from x0 on; the picture's alpha is in them
  const St *s = &c->s; if (x1 - x0 > cinks) { cinks = x1 - x0 + 256; free(inks); inks = malloc((size_t)cinks * 4); if (!inks) abort(); } int n = x1 - x0; if (s->grad) sh_ink(s->grad, s->m, y, x0, x1, inks);
  else { Cv *p = cv(s->pat); if (p && (!p->px || p->low)) real(p); const float *m = s->m, *e = s->pm, q[6] = {m[0] * e[0] + m[2] * e[1], m[1] * e[0] + m[3] * e[1], m[0] * e[2] + m[2] * e[3], m[1] * e[2] + m[3] * e[3], m[0] * e[4] + m[2] * e[5] + m[4], m[1] * e[4] + m[3] * e[5] + m[5]}; float k = q[0] * q[3] - q[1] * q[2]; if (!p || !p->px || !p->w || !p->h || fabsf(k) < 1e-9f) memset(inks, 0, (size_t)n * 4); else { float u = (q[3] * ((float)x0 + .5f - q[4]) - q[2] * ((float)y + .5f - q[5])) / k, v = (q[0] * ((float)y + .5f - q[5]) - q[1] * ((float)x0 + .5f - q[4])) / k, du = q[3] / k, dv = -q[1] / k; bool soft = s->smooth && (fabsf(du - 1) > 1e-3f || fabsf(dv) > 1e-3f);
      if (soft) { u -= .5f; v -= .5f; } for (int i = 0; i < n; i++, u += du, v += dv) { float fu = floorf(u), fv = floorf(v); int a = (int)fu % p->w, b = (int)fv % p->h; if (a < 0) a += p->w; if (b < 0) b += p->h; const uint32_t *r = p->px + (size_t)b * (size_t)p->w; if (!soft) { inks[i] = r[a]; continue; }
        int a1 = a + 1 < p->w ? a + 1 : 0; const uint32_t *r1 = p->px + (size_t)(b + 1 < p->h ? b + 1 : 0) * (size_t)p->w; uint32_t kx = (uint32_t)((u - fu) * 255), ky = (uint32_t)((v - fv) * 255); inks[i] = addp(mulp(addp(mulp(r[a], 255 - kx), mulp(r[a1], kx)), 255 - ky), mulp(addp(mulp(r1[a], 255 - kx), mulp(r1[a1], kx)), ky)); } } }
  uint32_t a = (uint32_t)(s->alpha * 255 + .5f); if (a < 255) for (int i = 0; i < n; i++) inks[i] = mulp(inks[i], a); return inks;
}
static void bare(Cv *c, int x0, int y0, int x1, int y1) {          // all of the clip but this
  const St *s = &c->s; if (x0 < s->x0) x0 = s->x0; if (x1 > s->x1) x1 = s->x1; if (x0 >= x1 || y0 >= y1) { x0 = x1 = s->x0; y0 = y1 = s->y0; } for (int y = s->y0; y < s->y1; y++) { uint32_t *d = c->px + (size_t)y * (size_t)c->w; if (y < y0 || y >= y1) memset(d + s->x0, 0, (size_t)(s->x1 - s->x0) * 4); else { if (x0 > s->x0) memset(d + s->x0, 0, (size_t)(x0 - s->x0) * 4); if (s->x1 > x1) memset(d + x1, 0, (size_t)(s->x1 - x1) * 4); } }
}
static int lo(float v, int a) { return v <= (float)a ? a : v > 1e6f ? 1000000 : (int)floorf(v); }
static int hi(float v, int b) { return v >= (float)b ? b : v < -1e6f ? -1000000 : (int)ceilf(v); }
static bool even(float v) { return fabsf(v - roundf(v)) < 1.f / 512; }
// ---- in strips ----
// On a large canvas (640 x 360: the game's picture) most of the time goes into a few dozen pictures and boxes laid one over the other. They are not drawn at once but written down (`later`), and then carried out
// strip by strip, 32 rows high, by as many threads as there are idle cores (`late_go`): within a strip the order is kept, and strips have nothing to do with one another. A Pi 3's cores share 512 KB of fast memory:
// a strip fits into it, the whole picture does not, so it is faster even alone. Whatever cannot be written down, reads the canvas, or changes a picture that is still to be drawn from, has the strips carried out first.
// VS_HANDS: how many threads help (by itself: two where there are four cores, for the script has one of them); -1: nothing is put off.
enum { ROWS = 32, STRIPS = 64, JOBS = 4096, WHOLES = 64 };
typedef struct { const uint32_t *src; int step; uint32_t col; short x0, x1, y0, y1; uint8_t kind, comp, a, whole; } Job; enum { FLAT, BLIT, WHOLE };      // whole: which of `wholes`, a picture to be drawn in all its particulars (larger, turned, under a mask)
static struct { St s; Cv im; float v[8]; } wholes[WHOLES]; static int nwholes; static Job jobs[JOBS]; static uint16_t in_strip[STRIPS][JOBS]; static int nin[STRIPS]; static long late_dots; static int hands = -2; static bool putting_off;
static void hands_on(void) { const char *v = getenv("VS_HANDS"); long n = sysconf(_SC_NPROCESSORS_ONLN); hands = v ? atoi(v) : n >= 4 ? 2 : n == 3 ? 1 : 0; if (hands > 3) hands = 3; putting_off = hands >= 0; if (hands < 0) hands = 0; }
static bool big(const Cv *c) { if (hands == -2) hands_on(); return putting_off && !chip_on && (size_t)c->w * (size_t)c->h >= 100000 && c->h <= ROWS * STRIPS && c->w < 32768; }
static Job *later(Cv *c, int kind, int x0, int y0, int x1, int y1) {      // c is large, and there is something to be drawn
  if (late_n && (late_c != c || late_n == JOBS)) late_go(); late_c = c; Job *j = &jobs[late_n]; *j = (Job){.kind = (uint8_t)kind, .comp = c->s.comp, .x0 = (short)x0, .x1 = (short)x1, .y0 = (short)y0, .y1 = (short)y1}; for (int b = y0 / ROWS; b <= (y1 - 1) / ROWS; b++) in_strip[b][nin[b]++] = (uint16_t)late_n; late_n++; late_dots += (long)(x1 - x0) * (y1 - y0); return j;
}
static void now(const Cv *c) { if (late_n && (c == late_c || c->s.pat)) late_go(); }      // before something is drawn at once
static void piece(Cv *c, int x0, int y0, int x1, int y1, uint32_t col, const Cv *pat) {      // a box of one colour or pattern, whole dots
  if (x0 >= x1 || y0 >= y1) return; if (!pat && !c->s.mask && big(c)) { if (col || c->s.comp > ADD) later(c, FLAT, x0, y0, x1, y1)->col = col; return; } now(c); for (int y = y0; y < y1; y++) span(c, y, x0, x1, col, pat);
}
static void rect(Cv *c, float x0, float y0, float x1, float y1) {      // in dots
  if (x0 > x1) { float t = x0; x0 = x1; x1 = t; } if (y0 > y1) { float t = y0; y0 = y1; y1 = t; } const St *s = &c->s; const Cv *pat = s->pat && !s->tiled ? cv(s->pat) : NULL; if (pat && !pat->px) return; uint32_t col = ink(s);
  if (whole(s->comp) || fancy(s)) now(c); if (fancy(s)) { int a = lo(x0, s->x0), b = lo(y0, s->y0), e = hi(x1, s->x1), f = hi(y1, s->y1); if (a < e && b < f) { room(c->w); for (int y = b; y < f; y++) { const uint32_t *d = dye(c, y, a, e); float v = fminf(y1, (float)(y + 1)) - fmaxf(y0, (float)y); const uint8_t *m = s->mask ? s->mask->a + (size_t)y * (size_t)c->w : NULL;
        for (int x = a; x < e; x++) { float h = x > a && x < e - 1 ? v : v * (fminf(x1, (float)(x + 1)) - fmaxf(x0, (float)x)); uint32_t k = h > .998f ? 255 : (uint32_t)(h * 255 + .5f); if (m) k = m255(k, m[x]); tmp[x] = k == 255 ? d[x - a] : mulp(d[x - a], k); } row(c->px + (size_t)y * (size_t)c->w + a, tmp + a, e - a, 255, s->comp); } } if (whole(s->comp)) bare(c, a, b, a < e ? e : a, b < f ? f : b); return; }
  if (even(x0) && even(y0) && even(x1) && even(y1)) { int a = lo(roundf(x0), s->x0), b = lo(roundf(y0), s->y0), e = hi(roundf(x1), s->x1), f = hi(roundf(y1), s->y1); piece(c, a, b, e, f, col, pat); if (whole(s->comp)) { now(c); bare(c, a, b, e, f); } return; }
  int a = lo(x0, s->x0), b = lo(y0, s->y0), e = hi(x1, s->x1), f = hi(y1, s->y1); if (a >= e || b >= f) { if (whole(s->comp)) bare(c, 0, 0, 0, 0); return; }      // edges between dots: they cover a dot in part
  #define PART(y) (fminf(y1, (float)((y) + 1)) - fmaxf(y0, (float)(y)))
  for (int y = b, z; y < f; y = z) { float v = PART(y); for (z = y + 1; z < f && PART(z) == v;) z++; int l = a, r = e; float cl = fminf(x1, (float)(l + 1)) - fmaxf(x0, (float)l), cr = fminf(x1, (float)r) - fmaxf(x0, (float)(r - 1));
    if (cl < .999f) { piece(c, l, y, l + 1, z, mulp(col, (uint32_t)(cl * v * 255 + .5f)), pat); l++; } if (cr < .999f && r > l) { r--; piece(c, r, y, r + 1, z, mulp(col, (uint32_t)(cr * v * 255 + .5f)), pat); } piece(c, l, y, r, z, v < .999f ? mulp(col, (uint32_t)(v * 255 + .5f)) : col, pat); }
  if (whole(s->comp)) { now(c); bare(c, a, b, e, f); }
}
static bool square(const float *m) { return fabsf(m[1]) + fabsf(m[2]) < 1e-4f || fabsf(m[0]) + fabsf(m[3]) < 1e-4f; }      // not turned, or by quarters
static void edge1(float x0, float y0, float x1, float y1, int w, int h) {      // how much of each dot lies to the right of this edge, added up; exact
  if (y0 == y1) return; float dir = 1; if (y0 > y1) { float t = x0; x0 = x1; x1 = t; t = y0; y0 = y1; y1 = t; dir = -1; } float k = (x1 - x0) / (y1 - y0), x = x0; if (y0 < 0) x -= y0 * k;
  for (int y = y0 > 0 ? (int)y0 : 0, e = (int)fminf((float)h, ceilf(y1)); y < e; y++) { float *a = acc + (size_t)y * (size_t)(w + 2), dy = fminf((float)(y + 1), y1) - fmaxf((float)y, y0), xn = x + k * dy, d = dy * dir, l = fminf(x, xn), r = fmaxf(x, xn); l = l < 0 ? 0 : l > (float)w ? (float)w : l; r = r < 0 ? 0 : r > (float)w ? (float)w : r;
    float lf = floorf(l), rc = ceilf(r); int li = (int)lf, ri = (int)rc; if (ri <= li + 1) { float m = .5f * (l + r) - lf; a[li] += d - d * m; a[li + 1] += d * m; } else { float s = 1 / (r - l), f = l - lf, a0 = .5f * s * (1 - f) * (1 - f), g = r - rc + 1, am = .5f * s * g * g; a[li] += d * a0; if (ri == li + 2) a[li + 1] += d * (1 - a0 - am); else { float a1 = s * (1.5f - f); a[li + 1] += d * (a1 - a0); for (int i = li + 2; i < ri - 1; i++) a[i] += d * s; float a2 = a1 + (float)(ri - li - 3) * s; a[ri - 1] += d * (1 - a2 - am); } a[ri] += d * am; } x = xn; }
}
static int bx, by, bw, bh;      // where the path lies: only these dots are looked at
static bool cover(int w, int y0, int y1, bool odd) {      // the path as covering, dot by dot, in that box; w: the canvas's width, y0 to y1 its rows that matter
  float ax = 1e9f, ay = 1e9f, zx = -1e9f, zy = -1e9f; for (int i = 0; i < npath; i++) { Pt q = path[i]; if (!isfinite(q.x + q.y)) return false; ax = fminf(ax, q.x); zx = fmaxf(zx, q.x); ay = fminf(ay, q.y); zy = fmaxf(zy, q.y); }
  bx = lo(ax, 0); by = lo(ay, y0); bw = hi(zx, w) - bx; bh = hi(zy, y1) - by; if (bw <= 0 || bh <= 0) return false;
  size_t n = (size_t)(bw + 2) * (size_t)bh; if (n > nacc) { free(acc); acc = malloc(n * sizeof *acc); nacc = acc ? n : 0; if (!acc) return false; } memset(acc, 0, n * sizeof *acc); float ox = (float)bx, oy = (float)by;
  for (int i = 0; i < npath;) { int j = i + 1; while (j < npath && !path[j].first) j++; for (int k = i; k < j; k++) { Pt a = path[k], b = path[k + 1 < j ? k + 1 : i]; edge1(a.x - ox, a.y - oy, b.x - ox, b.y - oy, bw, bh); } i = j; }
  for (int y = 0; y < bh; y++) { float *a = acc + (size_t)y * (size_t)(bw + 2), s = 0; for (int x = 0; x < bw; x++) { s += a[x]; float v = odd ? fabsf(s - 2 * roundf(s / 2)) : fabsf(s); a[x] = v > 1 ? 1 : v; } } return true;
}
static void solid(Cv *c, bool odd) {      // the path, filled
  now(c); const St *s = &c->s; bool fan = fancy(s), all = whole(s->comp); if (npath < 2 || (s->pat && !s->tiled) || !cover(c->w, s->y0, s->y1, odd)) { if (all) bare(c, 0, 0, 0, 0); return; } uint32_t col = ink(s); room(c->w); if (all) bare(c, bx, by, bx + bw, by + bh);
  for (int y = by; y < by + bh; y++) { const float *a = acc + (size_t)(y - by) * (size_t)(bw + 2) - bx; int x0 = bx > s->x0 ? bx : s->x0, x1 = bx + bw < s->x1 ? bx + bw : s->x1; if (!all) { while (x0 < x1 && a[x0] < .002f) x0++; while (x1 > x0 && a[x1 - 1] < .002f) x1--; } const uint8_t *m = s->mask ? s->mask->a + (size_t)y * (size_t)c->w : NULL; if (x0 >= x1) continue; const uint32_t *d = fan ? dye(c, y, x0, x1) : NULL;
    for (int x = x0; x < x1; x++) { uint32_t v = (uint32_t)(a[x] * 255 + .5f), k = d ? d[x - x0] : col; if (m) v = m255(v, m[x]); tmp[x] = v == 255 ? k : mulp(k, v); } row(c->px + (size_t)y * (size_t)c->w + x0, tmp + x0, x1 - x0, 255, s->comp); }
}
static void fill(Cv *c, bool odd) { if (only_rects && !(odd && nrects > 1)) { for (int i = 0; i < nrects; i++) rect(c, rects[i].x0, rects[i].y0, rects[i].x1, rects[i].y1); return; } solid(c, odd); }
uint8_t *cv_covering(int *x, int *y, int *w, int *h) {      // the path on its own, wherever it lies
  float ax = 1e9f, ay = 1e9f, zx = -1e9f, zy = -1e9f; for (int i = 0; i < npath; i++) { ax = fminf(ax, path[i].x); zx = fmaxf(zx, path[i].x); ay = fminf(ay, path[i].y); zy = fmaxf(zy, path[i].y); } int X = (int)floorf(ax), Y = (int)floorf(ay), W = (int)ceilf(zx) - X, H = (int)ceilf(zy) - Y; if (W < 1 || H < 1 || W > 4000 || H > 4000) return NULL; for (int i = 0; i < npath; i++) { path[i].x -= (float)X; path[i].y -= (float)Y; }
  uint8_t *o = calloc((size_t)W, (size_t)H); if (!o || !cover(W, 0, H, false)) { free(o); return NULL; } for (int j = 0; j < bh; j++) for (int i = 0; i < bw; i++) o[(size_t)(j + by) * (size_t)W + (size_t)(i + bx)] = (uint8_t)(acc[(size_t)j * (size_t)(bw + 2) + (size_t)i] * 255 + .5f); *x = X; *y = Y; *w = W; *h = H; return o;
}
static void aside_path(void) { Pt *p = path; int n = cpath; path = spare; cpath = cspare; spare = p; cspare = n; }
static void stroke(Cv *c, const float *v, uint32_t col, const float *dash, int nd) {      // width cap join miter offset
  int n = npath; bool ko = only_rects; St *s = &c->s; if (n < 1) return; aside_path(); npath = 0; sh_stroke(spare, n, s->m, v[0], (int)v[1], (int)v[2], v[3], dash, nd, v[4]);
  uint32_t kc = s->col; int kp = s->pat; Grad *kg = s->grad; bool kt = s->tiled; s->col = col; s->pat = 0; s->tiled = false; s->grad = s->line; only_rects = false; solid(c, false); s->col = kc; s->pat = kp; s->grad = kg; s->tiled = kt; only_rects = ko; aside_path(); npath = n;
}
static void clip(Cv *c, bool odd) {
  St *s = &c->s; if (only_rects && nrects == 1 && !odd) { float x0 = fminf(rects[0].x0, rects[0].x1), x1 = fmaxf(rects[0].x0, rects[0].x1), y0 = fminf(rects[0].y0, rects[0].y1), y1 = fmaxf(rects[0].y0, rects[0].y1); s->x0 = lo(roundf(x0), s->x0); s->y0 = lo(roundf(y0), s->y0); s->x1 = hi(roundf(x1), s->x1); s->y1 = hi(roundf(y1), s->y1); if (s->x1 < s->x0) s->x1 = s->x0; if (s->y1 < s->y0) s->y1 = s->y0; return; }
  if (only_rects && !nrects) { s->x1 = s->x0; return; } Mask *m = blank_(c->w, c->h); if (!m) return;
  if (only_rects) for (int i = 0; i < nrects; i++) { int x0 = lo(roundf(fminf(rects[i].x0, rects[i].x1)), 0), x1 = hi(roundf(fmaxf(rects[i].x0, rects[i].x1)), c->w), y0 = lo(roundf(fminf(rects[i].y0, rects[i].y1)), 0), y1 = hi(roundf(fmaxf(rects[i].y0, rects[i].y1)), c->h); wrote(m, x0, y0, x1, y1); for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) { uint8_t *a = &m->a[(size_t)y * (size_t)c->w + (size_t)x]; *a = odd ? (uint8_t)~*a : 255; } }
  else if (npath >= 3 && cover(c->w, s->y0, s->y1, odd)) { wrote(m, bx, by, bx + bw, by + bh); for (int y = 0; y < bh; y++) { const float *a = acc + (size_t)y * (size_t)(bw + 2); uint8_t *o = m->a + (size_t)(y + by) * (size_t)c->w + bx; for (int x = 0; x < bw; x++) o[x] = (uint8_t)(a[x] * 255 + .5f); } if (bx > s->x0) s->x0 = bx; if (by > s->y0) s->y0 = by; if (bx + bw < s->x1) s->x1 = bx + bw; if (by + bh < s->y1) s->y1 = by + bh; if (s->x1 < s->x0) s->x1 = s->x0; if (s->y1 < s->y0) s->y1 = s->y0; } else s->x1 = s->x0;
  if (s->mask) for (int y = s->y0; y < s->y1; y++) for (size_t i = (size_t)y * (size_t)c->w + (size_t)s->x0, e = (size_t)y * (size_t)c->w + (size_t)s->x1; i < e; i++) m->a[i] = (uint8_t)m255(m->a[i], s->mask->a[i]); drop(s->mask); s->mask = m;
}
void cv_shift(float dx, float dy) { for (int i = 0; i < npath; i++) { path[i].x += dx; path[i].y += dy; } for (int i = 0; i < nrects; i++) { rects[i].x0 += dx; rects[i].x1 += dx; rects[i].y0 += dy; rects[i].y1 += dy; } }
bool cv_box(void) { return only_rects && nrects == 1; }
void add(float x, float y, bool first) { if (npath == cpath) { cpath = cpath ? cpath * 2 : 256; path = realloc(path, (size_t)cpath * sizeof *path); if (!path) abort(); } path[npath++] = (Pt){x, y, first, false}; }

// ---- pictures ----
static void lay(Cv *c, int y, int x0, int x1, uint32_t *p, uint32_t a) {      // dots x0 to x1 of row y, from p (which may be written over when there is a mask)
  const St *s = &c->s; if (s->mask) { const uint8_t *m = s->mask->a + (size_t)y * (size_t)c->w; for (int x = x0; x < x1; x++) p[x - x0] = m[x] == 255 ? p[x - x0] : mulp(p[x - x0], m[x]); } row(c->px + (size_t)y * (size_t)c->w + x0, p, x1 - x0, a, s->comp);
}
// Between four dots, 256 steps each way: a turned or larger picture is nothing but this, and it was a third of all the drawing of a fight. Four colours at a time where the processor can, two where it cannot; the same number to the last
#ifdef __ARM_NEON
static inline uint32_t four(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t kx, uint32_t ky) { uint16x8_t k = vcombine_u16(vdup_n_u16((uint16_t)(256 - kx)), vdup_n_u16((uint16_t)kx)), t = vmulq_u16(vmovl_u8(vcreate_u8((uint64_t)b << 32 | a)), k), u = vmulq_u16(vmovl_u8(vcreate_u8((uint64_t)d << 32 | c)), k);
  uint32x4_t g = vmlal_n_u16(vmull_n_u16(vadd_u16(vget_low_u16(t), vget_high_u16(t)), (uint16_t)(256 - ky)), vadd_u16(vget_low_u16(u), vget_high_u16(u)), (uint16_t)ky); uint16x4_t r = vrshrn_n_u32(g, 16); return vget_lane_u32(vreinterpret_u32_u8(vmovn_u16(vcombine_u16(r, r))), 0); }
#else
static inline uint64_t wide_(uint32_t p) { return (p & 255) | (uint64_t)(p & 0xff0000) << 16; }
static inline uint32_t four(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t kx, uint32_t ky) { uint64_t p = (256 - kx) * (256 - ky), q = kx * (256 - ky), r = (256 - kx) * ky, s = kx * ky, x = wide_(a) * p + wide_(b) * q + wide_(c) * r + wide_(d) * s + 0x800000008000ull, y = wide_(a >> 8) * p + wide_(b >> 8) * q + wide_(c >> 8) * r + wide_(d >> 8) * s + 0x800000008000ull; return (uint32_t)(x >> 16 & 255) | (uint32_t)(x >> 32 & 0xff0000) | (uint32_t)(y >> 8 & 0xff00) | (uint32_t)(y >> 24 & 0xff000000); }
#endif
static __thread float *sum_; static __thread int csum; static void smaller(Cv *c, const uint32_t *px, int iw, int ih, float l, float t, float r, float b, float sx, float sy, float sw, float sh, bool fx, bool fy, uint32_t a) {      // each dot is the mean of those it covers; l t r b: where it lies, fx fy: turned about
  const St *s = &c->s; int x0 = lo(l, s->x0), x1 = hi(r, s->x1), y0 = lo(t, s->y0), y1 = hi(b, s->y1); if (x0 >= x1 || y0 >= y1) return; int n = x1 - x0; if (n * 4 > csum) { csum = n * 4 + 1024; free(sum_); sum_ = malloc((size_t)csum * sizeof *sum_); if (!sum_) abort(); } float kx = sw / (r - l), ky = sh / (b - t);
  for (int y = y0; y < y1; y++) { float v0 = (fmaxf((float)y, t) - t) * ky, v1 = (fminf((float)(y + 1), b) - t) * ky; if (fy) { float q = sh - v0; v0 = sh - v1; v1 = q; } v0 += sy; v1 += sy; float cy = fminf((float)(y + 1), b) - fmaxf((float)y, t); memset(sum_, 0, (size_t)n * 4 * sizeof *sum_); float wy = v1 - v0; if (wy <= 0) continue; if (wy < 1) { float mid = (v0 + v1) / 2; v0 = mid - .5f; v1 = mid + .5f; wy = 1; }
    for (int j = (int)floorf(v0); (float)j < v1; j++) { float k = fminf((float)(j + 1), v1) - fmaxf((float)j, v0); if (k <= 0) continue; int jj = j < 0 ? 0 : j >= ih ? ih - 1 : j; const uint32_t *p = px + (size_t)jj * (size_t)iw;
      for (int x = x0; x < x1; x++) { float u0 = (fmaxf((float)x, l) - l) * kx, u1 = (fminf((float)(x + 1), r) - l) * kx; if (fx) { float q = sw - u0; u0 = sw - u1; u1 = q; } u0 += sx; u1 += sx; float w = u1 - u0; if (w <= 0) continue; if (w < 1) { float mid = (u0 + u1) / 2; u0 = mid - .5f; u1 = mid + .5f; w = 1; } float A[4] = {0}; for (int i = (int)floorf(u0); (float)i < u1; i++) { float q = fminf((float)(i + 1), u1) - fmaxf((float)i, u0); if (q <= 0) continue; uint32_t e = p[i < 0 ? 0 : i >= iw ? iw - 1 : i]; if (!e) continue; A[0] += q * (float)(e & 255); A[1] += q * (float)(e >> 8 & 255); A[2] += q * (float)(e >> 16 & 255); A[3] += q * (float)(e >> 24); } float *o = sum_ + (x - x0) * 4; w = k / w; for (int i = 0; i < 4; i++) o[i] += A[i] * w; } }
    room(c->w + 8); for (int x = x0; x < x1; x++) { float *o = sum_ + (x - x0) * 4, q = cy * (fminf((float)(x + 1), r) - fmaxf((float)x, l)) / wy; tmp[x - x0] = (uint32_t)(o[0] * q + .5f) | (uint32_t)(o[1] * q + .5f) << 8 | (uint32_t)(o[2] * q + .5f) << 16 | (uint32_t)(o[3] * q + .5f) << 24; } lay(c, y, x0, x1, tmp, a); }
}
static void draw(Cv *c, Cv *im, const float *v, bool late) {      // late: it may be written down for the strips
  float sx = v[0], sy = v[1], sw = v[2], sh = v[3], dx = v[4], dy = v[5], dw = v[6], dh = v[7]; if (!im->px || sw == 0 || sh == 0) return; if (sw < 0) { sx += sw; sw = -sw; } if (sh < 0) { sy += sh; sh = -sh; }
  St *s = &c->s; const float *m = s->m; uint32_t a = (uint32_t)(s->alpha * 255 + .5f); if (!a && !whole(s->comp)) return; uint32_t *px = im->px, *copy = NULL; int iw = im->w, ih = im->h; if (im == c) { copy = malloc((size_t)iw * (size_t)ih * 4); if (!copy) return; memcpy(copy, px, (size_t)iw * (size_t)ih * 4); px = copy; }
  if (dw < 0) { dx += dw; dw = -dw; } if (dh < 0) { dy += dh; dh = -dh; } room(c->w + 8);      // (a canvas turns a picture by its transform only, never by a negative size)
  // the picture's own dots under the canvas's: x = (X - e) / a and so on; nearest, or between four when smooth
  float ax = m[0] * dw / sw, bx = m[1] * dw / sw, cx = m[2] * dh / sh, dy_ = m[3] * dh / sh, ox, oy; at(m, dx, dy, &ox, &oy); ox -= ax * sx + cx * sy; oy -= bx * sx + dy_ * sy; float det = ax * dy_ - bx * cx; if (fabsf(det) < 1e-9f) { free(copy); return; }
  float X[4], Y[4]; at(m, dx, dy, &X[0], &Y[0]); at(m, dx + dw, dy, &X[1], &Y[1]); at(m, dx, dy + dh, &X[2], &Y[2]); at(m, dx + dw, dy + dh, &X[3], &Y[3]); float l = X[0], r = X[0], t = Y[0], b = Y[0]; for (int i = 1; i < 4; i++) { l = fminf(l, X[i]); r = fmaxf(r, X[i]); t = fminf(t, Y[i]); b = fmaxf(b, Y[i]); }
  bool plain = fabsf(bx) + fabsf(cx) < 1e-5f, soft = s->smooth && !(plain && fabsf(fabsf(ax) - 1) < 1e-4f && fabsf(fabsf(dy_) - 1) < 1e-4f && even(l) && even(t));
  int x0 = lo(floorf(l + .5f), s->x0), x1 = hi(floorf(r + .5f), s->x1), y0 = lo(floorf(t + .5f), s->y0), y1 = hi(floorf(b + .5f), s->y1); if (soft) { x0 = lo(l, s->x0); x1 = hi(r, s->x1); y0 = lo(t, s->y0); y1 = hi(b, s->y1); }
  bool dot = plain && !soft && fabsf(ax - 1) < 1e-4f && fabsf(fabsf(dy_) - 1) < 1e-4f; if (late && (!dot || s->mask || whole(s->comp))) { int a_ = whole(s->comp) ? s->y0 : y0, b_ = whole(s->comp) ? s->y1 : y1; if (a_ >= b_ || (x0 >= x1 && !whole(s->comp))) return; if (late_n && (late_c != c || late_n == JOBS || nwholes == WHOLES)) late_go(); int k = nwholes++; wholes[k].s = *s; hold(s->mask); wholes[k].im = *im; memcpy(wholes[k].v, v, 32); later(c, WHOLE, 0, a_, c->w, b_)->whole = (uint8_t)k; im->late = batch; return; }
  if (soft && plain && s->smooth > 1 && !whole(s->comp) && (fabsf(ax) < .9f || fabsf(dy_) < .9f)) { smaller(c, px, iw, ih, l, t, r, b, sx, sy, sw, sh, ax < 0, dy_ < 0, a); free(copy); return; }
  if (x0 < x1 && y0 < y1) {
    float minx = fmaxf(0, sx), miny = fmaxf(0, sy), maxx = fminf((float)iw, sx + sw), maxy = fminf((float)ih, sy + sh); if (minx >= maxx || miny >= maxy) { if (whole(s->comp)) bare(c, 0, 0, 0, 0); free(copy); return; }      // (a part of the picture that lies beside it)
    if (dot) {           // dot for dot: nearly all of them
      int sh_ = (int)floorf((float)x0 + .5f - ox) - x0, a0 = x0, a1 = x1; if (a0 + sh_ < (int)ceilf(minx - .5f)) a0 = (int)ceilf(minx - .5f) - sh_; if (a1 + sh_ > (int)ceilf(maxx - .5f)) a1 = (int)ceilf(maxx - .5f) - sh_;
      if (whole(s->comp)) { int yy0 = y0, yy1 = y1; while (yy0 < yy1 && ((float)yy0 + .5f - oy) / dy_ < miny && dy_ > 0) yy0++; while (yy1 > yy0 && ((float)yy1 - .5f - oy) / dy_ >= maxy && dy_ > 0) yy1--; bare(c, a0, yy0, a1, yy1); }
      #define ROW_(y) (((float)(y) + .5f - oy) / dy_)
      if (late && a0 < a1) { int b0 = y0, b1 = y1; while (b0 < b1 && !(ROW_(b0) >= miny && ROW_(b0) < maxy)) b0++; while (b1 > b0 && !(ROW_(b1 - 1) >= miny && ROW_(b1 - 1) < maxy)) b1--; if (b0 >= b1) return; int from = (int)ROW_(b0), to = (int)ROW_(b1 - 1), way = dy_ < 0 ? -1 : 1;
        if (to - from == way * (b1 - b0 - 1)) { Job *j = later(c, BLIT, a0, b0, a1, b1); j->src = px + (size_t)from * (size_t)iw + a0 + sh_; j->step = way * iw; j->a = (uint8_t)a; im->late = batch; return; } now(c); }
      if (a0 < a1) for (int y = y0; y < y1; y++) { float vy = ROW_(y); if (vy < miny || vy >= maxy) continue; uint32_t *p = px + (size_t)(int)vy * (size_t)iw + a0 + sh_; if (s->mask) { memcpy(tmp, p, (size_t)(a1 - a0) * 4); p = tmp; } lay(c, y, a0, a1, p, a); }
    } else if (plain && !soft) {      // drawn larger, smaller or the other way round
      int last = -1; int *u = (int *)(void *)tmp2; int a0 = x1, a1 = x0; for (int x = x0; x < x1; x++) { float f = ((float)x + .5f - ox) / ax; if (f < minx || f >= maxx) u[x] = -1; else { u[x] = (int)f; if (x < a0) a0 = x; a1 = x + 1; } } if (whole(s->comp)) bare(c, a0, y0, a1, y1);
      if (a0 < a1) for (int y = y0; y < y1; y++) { float vy = ((float)y + .5f - oy) / dy_; if (vy < miny || vy >= maxy) continue; int k = (int)vy; if (k != last || s->mask) { const uint32_t *p = px + (size_t)k * (size_t)iw; for (int x = a0; x < a1; x++) tmp[x - a0] = u[x] < 0 ? 0 : p[u[x]]; last = k; } lay(c, y, a0, a1, tmp, a); }
    } else {
      float ia = dy_ / det, ib = -bx / det, ic = -cx / det, id = ax / det, xa = minx - .5f * fabsf(ia), xb = maxx + .5f * fabsf(ia), ya = miny - .5f * fabsf(id), yb = maxy + .5f * fabsf(id); int L0 = (int)minx, L1 = (int)ceilf(maxx) - 1, T0 = (int)miny, T1 = (int)ceilf(maxy) - 1; if (whole(s->comp)) bare(c, x0, y0, x1, y1);
      for (int y = y0; y < y1; y++) { float fx = (float)x0 + .5f - ox, fy = (float)y + .5f - oy, U = ia * fx + ic * fy, V = ib * fx + id * fy; bool any = false;
        for (int x = x0; x < x1; x++, U += ia, V += ib) { uint32_t q = 0; if (!soft) { if (U >= minx && U < maxx && V >= miny && V < maxy) q = px[(size_t)(int)V * (size_t)iw + (size_t)(int)U]; }
          else if (U > xa && U < xb && V > ya && V < yb) { float gx = U - .5f, gy = V - .5f; int i = (int)gx, j = (int)gy; i -= gx < (float)i; j -= gy < (float)j; int i0 = i < L0 ? L0 : i > L1 ? L1 : i, i1 = i + 1 < L0 ? L0 : i + 1 > L1 ? L1 : i + 1, j0 = j < T0 ? T0 : j > T1 ? T1 : j, j1 = j + 1 < T0 ? T0 : j + 1 > T1 ? T1 : j + 1; const uint32_t *p = px + (size_t)j0 * (size_t)iw, *o = px + (size_t)j1 * (size_t)iw; uint32_t a_ = p[i0], b_ = p[i1], c_ = o[i0], d_ = o[i1];
            if (a_ | b_ | c_ | d_) q = a_ == b_ && a_ == c_ && a_ == d_ ? a_ : four(a_, b_, c_, d_, (uint32_t)((gx - (float)i) * 256), (uint32_t)((gy - (float)j) * 256));
            if (plain) { float ex = fminf((float)(x + 1), r) - fmaxf((float)x, l), ey = fminf((float)(y + 1), b) - fmaxf((float)y, t); if (ex * ey < .999f) q = mulp(q, (uint32_t)(ex * ey * 255 + .5f)); } }
          if (q) any = true; tmp[x - x0] = q; } if (any || whole(s->comp)) lay(c, y, x0, x1, tmp, a); }
    } } else if (whole(s->comp)) bare(c, 0, 0, 0, 0); free(copy);
}
// The strips' other half: they are carried out
static struct Mates { pthread_mutex_t mu; pthread_cond_t go, idle; unsigned round; int inside, n; } mates = {.mu = PTHREAD_MUTEX_INITIALIZER, .go = PTHREAD_COND_INITIALIZER, .idle = PTHREAD_COND_INITIALIZER}; enum { NONE = 1 << 20 }; static int next_strip = NONE, last_strip;
static void (*share_f)(int, void *); static void *share_u;
static void strips(void) {      // one after the other, whichever is next
  for (int b; (b = __atomic_fetch_add(&next_strip, 1, __ATOMIC_ACQ_REL)) < __atomic_load_n(&last_strip, __ATOMIC_RELAXED);) share_f(b, share_u);
}
static void strip(int b, void *u) {
    (void)u; Cv *c = late_c; int Y0 = b * ROWS, Y1 = Y0 + ROWS; size_t w = (size_t)c->w;
    for (int i = 0; i < nin[b]; i++) { const Job *j = &jobs[in_strip[b][i]]; int y0 = j->y0 > Y0 ? j->y0 : Y0, y1 = j->y1 < Y1 ? j->y1 : Y1, n = j->x1 - j->x0; uint32_t *d = c->px + (size_t)y0 * w + j->x0;
      if (j->kind == FLAT) for (int y = y0; y < y1; y++, d += w) flat(d, j->col, n, j->comp); else if (j->kind == BLIT) { const uint32_t *p = j->src + (ptrdiff_t)(y0 - j->y0) * j->step; for (int y = y0; y < y1; y++, d += w, p += j->step) row(d, p, n, j->a, j->comp); }
      else { Cv t = {.id = c->id, .w = c->w, .h = c->h, .px = c->px, .s = wholes[j->whole].s}; if (t.s.y0 < y0) t.s.y0 = y0; if (t.s.y1 > y1) t.s.y1 = y1; draw(&t, &wholes[j->whole].im, wholes[j->whole].v, false); } }
}
static void *mate(void *u) { (void)u; unsigned seen = 0; pthread_mutex_lock(&mates.mu); for (;;) { while (mates.round == seen) pthread_cond_wait(&mates.go, &mates.mu); seen = mates.round; mates.inside++; pthread_mutex_unlock(&mates.mu); strips(); pthread_mutex_lock(&mates.mu); if (!--mates.inside) pthread_cond_signal(&mates.idle); } return NULL; }
void cv_share(int n, void (*f)(int i, void *u), void *u) {      // f(0) to f(n - 1), by all hands, in any order; only from the drawing's thread (or while it rests)
  if (hands == -2) hands_on(); while (mates.n < hands) { pthread_t t; if (pthread_create(&t, NULL, mate, NULL)) { hands = mates.n; break; } pthread_detach(t); mates.n++; }
  share_f = f; share_u = u; __atomic_store_n(&last_strip, n, __ATOMIC_RELAXED); __atomic_store_n(&next_strip, 0, __ATOMIC_RELEASE); if (mates.n && n > 1) { pthread_mutex_lock(&mates.mu); mates.round++; pthread_cond_broadcast(&mates.go); pthread_mutex_unlock(&mates.mu); }
  strips(); __atomic_store_n(&next_strip, NONE, __ATOMIC_RELEASE); if (mates.n) { pthread_mutex_lock(&mates.mu); while (mates.inside) pthread_cond_wait(&mates.idle, &mates.mu); pthread_mutex_unlock(&mates.mu); }      // (a mate that wakes too late finds nothing left)
}
static struct { long n, jobs, dots, ns; } late_all;      // (`toll` tells)
static void late_go(void) {
  if (!late_n) return; long t0 = ns_(); if (late_dots > 24000) cv_share((late_c->h + ROWS - 1) / ROWS, strip, NULL); else for (int b = 0, e = (late_c->h + ROWS - 1) / ROWS; b < e; b++) if (nin[b]) strip(b, NULL);
  for (int i = 0; i < nwholes; i++) drop(wholes[i].s.mask); long d = ns_() - t0; late_all.n++; late_all.jobs += late_n; late_all.dots += late_dots; late_all.ns += d; nwholes = 0; late_n = 0; late_dots = 0; memset(nin, 0, sizeof nin); if (!++batch) batch = 1;
}
// One picture that is not put off (the page's own, where the chip draws the game: a button of 500 x 140 with its glow), by all hands if it is large: each does some rows of it
typedef struct { Cv *c, *im; const float *v; int y0, y1; } Wide; enum { MANY = 16000 }; static void some(int b, void *u) { const Wide *q = u; Cv t = {.id = q->c->id, .w = q->c->w, .h = q->c->h, .px = q->c->px, .s = q->c->s}; int a = q->y0 + b * ROWS / 2, e = a + ROWS / 2; if (e > q->y1) e = q->y1; t.s.y0 = a; t.s.y1 = e; draw(&t, q->im, q->v, false); }
static void by_all(Cv *c, Cv *im, const float *v) {
  const St *s = &c->s; const float *m = s->m; if (im == c || !(fabsf(v[6] * v[7] * (m[0] * m[3] - m[1] * m[2])) > MANY)) { draw(c, im, v, false); return; } if (hands == -2) hands_on(); float t = 1e9f, b = -1e9f; for (int i = 0; i < 4; i++) { float X, Y; at(m, v[4] + (i & 1 ? v[6] : 0), v[5] + (i & 2 ? v[7] : 0), &X, &Y); t = fminf(t, Y); b = fmaxf(b, Y); }
  Wide q = {c, im, v, whole(s->comp) ? s->y0 : lo(t - 1, s->y0), whole(s->comp) ? s->y1 : hi(b + 1, s->y1)}; if (q.y0 >= q.y1) return; if (!hands || (long)(q.y1 - q.y0) * (s->x1 - s->x0) < MANY) draw(c, im, v, false); else cv_share((q.y1 - q.y0 + ROWS / 2 - 1) / (ROWS / 2), some, &q);
}
// A picture out of a file made smaller, each dot the mean of all it covers: dear, and the page asks for the very same again and again (the nine parts of a button's frame, for every button, each time something on it stirs). What was made lies here, 4 MB of it at most; the one that was not wanted for longest goes
typedef struct { float k[8]; int id, w, h, x0, y0, fx, fy; unsigned at; uint32_t *px; } Less; enum { LESSER = 128 }; static Less less_[LESSER]; static size_t less_n;
static bool lesser(Cv *c, Cv *im, const float *v) {
  const St *s = &c->s; const float *m = s->m; if (s->smooth < 2 || !im->path || whole(s->comp) || fabsf(m[1]) + fabsf(m[2]) > 1e-6f || v[2] <= 0 || v[3] <= 0 || v[6] * m[0] <= 0 || v[7] * m[3] <= 0) return false; float l = m[0] * v[4] + m[4], t = m[3] * v[5] + m[5], W = m[0] * v[6], H = m[3] * v[7]; if (!(W < v[2] * .9f || H < v[3] * .9f) || W * H > 60000 || W < .5f || H < .5f || fabsf(l) > 1e5f || fabsf(t) > 1e5f) return false;
  int L_ = (int)floorf(l), T = (int)floorf(t), w = (int)ceilf(l + W) - L_, h = (int)ceilf(t + H) - T; float k[8] = {v[0], v[1], v[2], v[3], W, H, roundf((l - (float)L_) * 64) / 64, roundf((t - (float)T) * 64) / 64}; static unsigned turn; turn++; Less *e = NULL, *o = &less_[0]; for (int i = 0; i < LESSER; i++) { Less *q = &less_[i]; if (q->px && q->id == im->id && q->fx == im->w && q->fy == im->h && q->w == w && q->h == h && !memcmp(q->k, k, sizeof k)) { e = q; break; } if (!q->px || (o->px && q->at < o->at)) o = q; }
  if (!e) { uint32_t *px = calloc((size_t)w * (size_t)h, 4); if (!px) return false; Cv on = {.w = w, .h = h, .px = px, .s = {.m = {1, 0, 0, 1, 0, 0}, .alpha = 1, .smooth = 2, .x1 = w, .y1 = h}}; float q[8] = {v[0], v[1], v[2], v[3], k[6], k[7], W, H}; draw(&on, im, q, false); size_t n = (size_t)w * (size_t)h * 4; for (;;) { if (o->px) { less_n -= (size_t)o->w * (size_t)o->h * 4; free(o->px); o->px = NULL; } if (less_n + n <= 4u << 20) break; o = NULL; for (int i = 0; i < LESSER; i++) if (less_[i].px && (!o || less_[i].at < o->at)) o = &less_[i]; if (!o) break; } if (!o) o = &less_[0]; e = o; *e = (Less){.id = im->id, .w = w, .h = h, .fx = im->w, .fy = im->h, .px = px}; memcpy(e->k, k, sizeof k); less_n += n; }
  e->at = turn; int x0 = L_ > s->x0 ? L_ : s->x0, x1 = L_ + w < s->x1 ? L_ + w : s->x1, y0 = T > s->y0 ? T : s->y0, y1 = T + h < s->y1 ? T + h : s->y1; uint32_t a = (uint32_t)(s->alpha * 255 + .5f); if (x0 >= x1 || !a) return true; room(c->w + 8); for (int y = y0; y < y1; y++) { uint32_t *p = e->px + (size_t)(y - T) * (size_t)w + (x0 - L_); if (s->mask) { memcpy(tmp, p, (size_t)(x1 - x0) * 4); p = tmp; } lay(c, y, x0, x1, p, a); } return true;
}
static void lay_on(Cv *c, Cv *im, const float *v) { bool l = im != c && big(c); if (l) { draw(c, im, v, l); return; } now(c); if (im == c || !lesser(c, im, v)) by_all(c, im, v); }
// covering, dot by dot, in the colour that is set: what a letter or a blurred word is
static void mask(Cv *c, const uint8_t *a, int stride, int x, int y, int w, int h, uint32_t col, bool own) {
  const St *s = &c->s; int x0 = x > s->x0 ? x : s->x0, x1 = x + w < s->x1 ? x + w : s->x1, y0 = y > s->y0 ? y : s->y0, y1 = y + h < s->y1 ? y + h : s->y1; if (x0 >= x1) return; bool fan = !own && fancy(s); room(c->w);
  for (int j = y0; j < y1; j++) { const uint8_t *q = a + (size_t)(j - y) * (size_t)stride - x, *m = s->mask ? s->mask->a + (size_t)j * (size_t)c->w : NULL; const uint32_t *d = fan ? dye(c, j, x0, x1) : NULL; for (int i = x0; i < x1; i++) { uint32_t v = q[i], k = d ? d[i - x0] : col; if (m) v = m255(v, m[i]); tmp[i] = v ? v == 255 ? k : mulp(k, v) : 0; } row(c->px + (size_t)j * (size_t)c->w + x0, tmp + x0, x1 - x0, 255, s->comp); }
}
// The soft shadow of a box with round corners: x y w h, how round, moved by x y, blur, how much larger, whether it falls inwards. Row by row of the box, softened across: each row's own width counts
static float boxed(float x, float y, float cx, float cy, float hw, float hh, float r) { float qx = fabsf(x - cx) - hw + r, qy = fabsf(y - cy) - hh + r, d = hypotf(fmaxf(qx, 0), fmaxf(qy, 0)) + fminf(fmaxf(qx, qy), 0) - r; return d < -.5f ? 1 : d > .5f ? 0 : .5f - d; }
void sh_shade(Cv *c, const float *p, uint32_t col) {
  const St *s = &c->s; const float *m = s->m; float z = sqrtf(fabsf(m[0] * m[3] - m[1] * m[2])), X, Y; at(m, p[0], p[1], &X, &Y); float w = p[2] * fabsf(m[0]), h = p[3] * fabsf(m[3]), r = fminf(p[4] * z, fminf(w, h) / 2), dx = p[5] * m[0], dy = p[6] * m[3], sg = p[7] * z / 2, sp = p[8] * z; bool in = p[9] != 0; if (w <= 0 || h <= 0 || z <= 0) return;
  float cx = X + w / 2, cy = Y + h / 2, hw = w / 2 + (in ? -sp : sp), hh = h / 2 + (in ? -sp : sp), rr = fmaxf(0, r + (r > 0 ? in ? -sp : sp : 0)), sx = cx + dx, sy = cy + dy, reach = sg * 2.6f + 1; if ((hw <= 0 || hh <= 0) && !in) return; hw = fmaxf(hw, 0); hh = fmaxf(hh, 0); rr = fminf(rr, fminf(hw, hh));
  int x0 = lo(in ? X : sx - hw - reach, s->x0), x1 = hi(in ? X + w : sx + hw + reach, s->x1), y0 = lo(in ? Y : sy - hh - reach, s->y0), y1 = hi(in ? Y + h : sy + hh + reach, s->y1); if (x0 >= x1 || y0 >= y1) return; uint32_t kc = c->s.col; c->s.col = col; uint32_t k = ink(&c->s); c->s.col = kc; room(c->w);
  static uint8_t *a; static float *sum; static int ca; int n = x1 - x0; if (n > ca) { ca = n + 512; free(a); free(sum); a = malloc((size_t)ca); sum = malloc((size_t)ca * sizeof *sum); if (!a || !sum) abort(); } float iq = sg > .1f ? 1 / (sg * 1.41421356f) : 0;
  for (int y = y0; y < y1; y++) { float py = (float)y + .5f; if (sg <= .1f) for (int i = 0; i < n; i++) sum[i] = boxed((float)(x0 + i) + .5f, py, sx, sy, hw, hh, rr);
    else { enum { N = 9 }; memset(sum, 0, (size_t)n * sizeof *sum); float a0 = fmaxf(sy - hh, py - 2.6f * sg), a1 = fminf(sy + hh, py + 2.6f * sg), last = -1, wt = 0; if (a1 > a0) for (int q = 0; q <= N; q++) {      // (stretches of rows whose width is the same are taken together)
          float half = -1, share = 0; if (q < N) { float t0 = a0 + (a1 - a0) * (float)q / N, t1 = a0 + (a1 - a0) * (float)(q + 1) / N, mid = (t0 + t1) / 2, dd = fabsf(mid - sy) - (hh - rr); half = hw - (dd > 0 ? rr - sqrtf(fmaxf(0, rr * rr - dd * dd)) : 0); share = .5f * (erff((t1 - py) * iq) - erff((t0 - py) * iq)); } if (q < N && fabsf(half - last) < .02f) { wt += share; continue; }
          if (wt > 1e-4f) for (int i = 0; i < n; i++) { float x = (float)(x0 + i) + .5f - sx, d = last - fabsf(x); if (d > 2.6f * sg && last > 2.6f * sg) { sum[i] += wt; continue; } if (d < -2.6f * sg) continue; sum[i] += wt * .5f * (erff((x + last) * iq) - erff((x - last) * iq)); } last = half; wt = share; } }
    for (int i = 0; i < n; i++) { float v = sum[i], e = boxed((float)(x0 + i) + .5f, py, cx, cy, w / 2, h / 2, r); v = in ? (1 - v) * e : v * (1 - e); a[i] = (uint8_t)(v <= 0 ? 0 : v >= 1 ? 255 : v * 255 + .5f); } mask(c, a, n, x0, y, n, 1, k, true); }
}
static uint8_t *word; static size_t cword;
static void letters(Cv *c, const float *v, uint32_t col, bool own, const uint32_t *s, int n) {      // font, size, gap between letters, x, y, how thick its outline (0: filled), blur, -
  St *S = &c->s; const float *m = S->m; int font = (int)v[0]; float px = v[1], gap = v[2], x = v[3], y = v[4], line = v[5], blur = v[6], X, Y; uint32_t kc = S->col; if (own) S->col = col; uint32_t k = ink(S); S->col = kc; bool flat_ = fabsf(m[1]) + fabsf(m[2]) < 1e-4f && m[0] > 0 && fabsf(m[0] - m[3]) < m[0] * .02f;
  if (!flat_) { aside_path(); int keep_ = npath; bool ko = only_rects; Grad *kg = S->grad; bool kt = S->tiled; int kp = S->pat; if (own) { S->grad = NULL; S->tiled = false; S->pat = 0; S->col = col; } for (int i = 0; i < n; i++) { npath = 0; only_rects = false; tx_outline(font, px, s[i], x, y, m); if (npath && line > 0) { Pt *in = malloc((size_t)npath * sizeof *in); int q = npath; if (in) { memcpy(in, path, (size_t)q * sizeof *in); npath = 0; sh_stroke(in, q, m, line, 1, 1, 10, NULL, 0, 0); free(in); } } if (npath) solid(c, false); const Glyph *g = tx_glyph(font, px, s[i], -1, 0); x += (g ? g->adv : 0) + gap + (i + 1 < n ? tx_kern(font, s[i], s[i + 1]) * px : 0); }
    S->grad = kg; S->tiled = kt; S->pat = kp; S->col = kc; aside_path(); npath = keep_; only_rects = ko; return; }
  at(m, x, y, &X, &Y); float z = m[0]; int by_ = (int)floorf(Y + .5f); px *= z; gap *= z; line *= z; blur *= z;
  if (blur < .3f) { for (int i = 0; i < n; i++) { float fx = floorf(X), sub = floorf((X - fx) * 4) / 4; const Glyph *g = tx_glyph(font, px, s[i], line, sub); if (!g) continue; if (g->a) mask(c, g->a, g->w, (int)fx + g->ox, by_ + g->oy, g->w, g->h, k, own); X += g->adv + gap + (i + 1 < n ? tx_kern(font, s[i], s[i + 1]) * px : 0); } return; }
  // a word's soft shadow: all of its letters at once, then softened
  int pad = (int)ceilf(blur * 1.6f) + 2; float w = 0; for (int i = 0; i < n; i++) { const Glyph *g = tx_glyph(font, px, s[i], line, 0); if (g) w += g->adv + gap + (i + 1 < n ? tx_kern(font, s[i], s[i + 1]) * px : 0); } int bw_ = (int)ceilf(w) + 2 * pad + (int)px, up = (int)ceilf(px * 1.1f) + pad, bh_ = up + (int)ceilf(px * .5f) + pad, x0 = (int)floorf(X) - pad; if (bw_ < 1 || bw_ > 4096 || bh_ > 1024) return;
  size_t need = (size_t)bw_ * (size_t)bh_; if (need > cword) { free(word); word = malloc(need); cword = word ? need : 0; if (!word) return; } memset(word, 0, need); for (int i = 0; i < n; i++) { float fx = floorf(X); const Glyph *g = tx_glyph(font, px, s[i], line, floorf((X - fx) * 4) / 4); if (!g) continue; if (g->a) for (int j = 0; j < g->h; j++) { int yy = j + g->oy + up; if (yy < 0 || yy >= bh_) continue; for (int e = 0; e < g->w; e++) { int xx = (int)fx + g->ox + e - x0; if (xx < 0 || xx >= bw_) continue; uint8_t *q = &word[(size_t)yy * (size_t)bw_ + (size_t)xx], a = g->a[j * g->w + e]; if (a > *q) *q = a; } } X += g->adv + gap + (i + 1 < n ? tx_kern(font, s[i], s[i + 1]) * px : 0); }
  sh_blur(word, bw_, bh_, blur / 2); mask(c, word, bw_, x0, by_ - up, bw_, bh_, k, own);
}
static void put(Cv *c, const uint32_t *p, int w, int h, int x, int y) {      // putImageData: neither transform, clip nor blending
  for (int j = 0; j < h; j++, p += w) { if (y + j < 0 || y + j >= c->h) continue; uint32_t *d = c->px + (size_t)(y + j) * (size_t)c->w; for (int i = x < 0 ? -x : 0; i < w && x + i < c->w; i++) { uint32_t v = p[i], a = v >> 24; d[x + i] = a == 255 ? v : a ? (mulp(v | 0xff000000, a) & 0xffffff) | a << 24 : 0; } }
}

// A picture that lies here at half its size, laid whole on a canvas of its size that has nothing on it: that canvas has it at half its size too
static bool same(Cv *c, const Cv *im, const float *v) {
  const St *s = &c->s; const float *m = s->m; if (c->px || c->zip || c->path || c->chip || c->solid || c->w != im->w || c->h != im->h || v[0] != 0 || v[1] != 0 || v[4] != 0 || v[5] != 0 || v[2] != (float)c->w || v[6] != v[2] || v[3] != (float)c->h || v[7] != v[3]) return false;
  if (m[0] != 1 || m[1] != 0 || m[2] != 0 || m[3] != 1 || m[4] != 0 || m[5] != 0 || s->alpha != 1 || (s->comp != OVER && s->comp != COPY) || s->mask || s->x0 > 0 || s->y0 > 0 || s->x1 < c->w || s->y1 < c->h) return false;
  uint32_t *p = malloc(dots(im) * 4); if (!p) return false; memcpy(p, im->px, dots(im) * 4); take(c, p, im->low); c->seen = age; return true;
}

// A small part of a picture that lies packed: only that part is unpacked
static bool scrap(Cv *c, Cv *im, const float *v) {
  if (im->px || !im->zip || im == c || v[2] <= 0 || v[3] <= 0) return false; float k = 1.f / (float)(1 << im->low); int W = dn(im->w, im->low), H = dn(im->h, im->low), x0 = (int)fmaxf(0, floorf(v[0] * k)), y0 = (int)fmaxf(0, floorf(v[1] * k)), x1 = (int)fminf((float)W, ceilf((v[0] + v[2]) * k)), y1 = (int)fminf((float)H, ceilf((v[1] + v[3]) * k));
  if (x1 <= x0 || y1 <= y0) return true; if ((size_t)(x1 - x0) * (size_t)(y1 - y0) > dots(im) / 4) return false; static uint32_t *o; static size_t cap; size_t n = (size_t)(x1 - x0) * (size_t)(y1 - y0); if (n > cap) { free(o); cap = 0; if (!(o = malloc(n * 4))) return false; cap = n; } if (!cv_cut(im, x0, y0, x1 - x0, y1 - y0, o)) return false;
  im->seen = age; Cv t = {.w = x1 - x0, .h = y1 - y0, .px = o}; float r[8]; for (int i = 0; i < 8; i++) r[i] = i < 4 ? v[i] * k : v[i]; r[0] -= (float)x0; r[1] -= (float)y0; if (real(c)) { now(c); draw(c, &t, r, false); } if (cap > 1u << 20) { free(o); o = NULL; cap = 0; } return true;
}

// ---- carrying out ----
// what each kind of order costs, and on which canvas (the drive command `toll`: once to begin, once more to be told)
void (*cv_game)(int id, int job); static void run(const uint32_t *u, int n);
static bool tolls; static struct { int id, w, h; long n[O_LAST], ns[O_LAST]; } toll_[256]; static int ntoll; static long toll_at; static int toll_c = -1, toll_op;
static void toll(int op, const Cv *c) { long t = ns_(); if (toll_c >= 0) toll_[toll_c].ns[toll_op] += t - toll_at; int id = c ? c->id : 0, i = 0; while (i < ntoll && toll_[i].id != id) i++; if (i == ntoll) { if (ntoll == 256) i = 255; else { ntoll++; memset(&toll_[i], 0, sizeof toll_[i]); toll_[i].id = id; } } if (c) { toll_[i].w = c->w; toll_[i].h = c->h; } toll_[i].n[op]++; toll_c = i; toll_op = op; toll_at = t; }
void cv_toll(int pictures) {
  if (chip_on) { cv_wait(); chip_say(tolls ? pictures : 0); }
  cv_wait(); if (!tolls) { tolls = true; ntoll = 0; toll_c = -1; memset(&late_all, 0, sizeof late_all); return; } tolls = false; double p = pictures > 0 ? pictures * 1e6 : 1e6;
  if (late_all.n) printf("strips, %d threads: %.1f times a picture, %.0f drawings and %.2f million dots, %.2f ms\n", 1 + mates.n, (double)late_all.n * 1e6 / p, (double)late_all.jobs * 1e6 / p, (double)late_all.dots / p, (double)late_all.ns / p); for (int k = 0; k < 10; k++) { int b = -1; long most = 0; for (int i = 0; i < ntoll; i++) { long s = 0; for (int o = 0; o < O_LAST; o++) s += toll_[i].ns[o]; if (s > most) { most = s; b = i; } } if (b < 0) break; printf("canvas %d (%dx%d) %.2f ms:", toll_[b].id, toll_[b].w, toll_[b].h, (double)most / p); for (int o = 0; o < O_LAST; o++) if (toll_[b].ns[o] > most / 40) printf(" %d x%.0f %.2f", o, toll_[b].n[o] * 1e6 / p, (double)toll_[b].ns[o] / p); puts(""); memset(toll_[b].ns, 0, sizeof toll_[b].ns); }
}
static void run(const uint32_t *u, int n) {
#define f(i) (((const float *)(const void *)p)[i])
  Cv *c = on_; for (const uint32_t *p = u, *end = u + n; p < end;) { int op = (int)*(const float *)(const void *)p++; if (chip_on && held_ - zipped > press_at()) press(c); if (tolls && op > 0 && op < O_LAST) toll(op, c); if (op == O_ON) { c = on_ = cv((int)f(0)); p++; continue; } if (op == O_SIZE) { size((int)f(0), (int)f(1), (int)f(2)); c = on_ = cv((int)f(0)); p += 3; continue; } if (op == O_GIFT) { unwrap((int)f(0)); c = on_; p++; continue; }      // (what was being drawn on stays so)
    static const uint8_t len[] = {0, 1, 3, 4, 4, 1, 1, 1, 0, 0, 2, 2, 1, 6, 0, 2, 2, 0, 4, 7, 1, 1, 6, 9, 4, 1, 1, 1, 1, 4, 6, 8, 9, 8, 8, 11, 11, 4, 1, 13, 14, 1, 5, 15}; if (op < 1 || op >= O_LAST) { vlog("an order that is none (%d)", op); return; } const uint32_t *next = p + len[op]; if (op == O_PUT) next += (size_t)f(0) * (size_t)f(1); else if (op == O_GRAD) next += (size_t)f(8) * 2; else if (op == O_STROKE) next += (size_t)f(7); else if (op == O_TEXT) next += (size_t)f(10); if (!c) { p = next; continue; } static const bool alters[O_LAST] = {[O_FILLRECT] = 1, [O_CLEAR] = 1, [O_FILL] = 1, [O_DRAW] = 1, [O_PUT] = 1, [O_SOLID] = 1, [O_STROKE] = 1, [O_TEXT] = 1, [O_SHADE] = 1, [O_FX] = 1, [O_RECOLOR] = 1, [O_GAME] = 1, [O_GLOW] = 1}; if (op == O_CHIP) { if (f(0) != 0 && chip_take(c)) { if (c->px) let_go(c); unzip_(c); } p = next; continue; } if (c->chip) { if (chip_do(c, op, p, next)) { p = next; continue; } } else if (alters[op] && chip_on) { c->made = ++cv_made; c->moved = chip_now(); c->nozip = false; } static const uint8_t writes[O_LAST] = {[O_FILLRECT] = 1, [O_CLEAR] = 1, [O_FILL] = 1, [O_DRAW] = 1, [O_FRAME] = 1, [O_PUT] = 2, [O_SOLID] = 2, [O_STROKE] = 2, [O_TEXT] = 2, [O_SHADE] = 2, [O_FX] = 2, [O_RECOLOR] = 2, [O_GAME] = 2, [O_GLOW] = 2}; if (late_n && writes[op] && (c->late == batch || (writes[op] == 2 && (c == late_c || c->s.pat || op == O_GAME)))) late_go();      // (a picture that is still to be drawn from is about to change; or an order that is not for the strips)
    St *s = &c->s; float *m = s->m; float X, Y, X1, Y1;
    switch (op) {
      case O_FILLRECT: case O_RECT: { float x = f(0), y = f(1), w = f(2), h = f(3); if (!isfinite(x + y + w + h)) break; at(m, x, y, &X, &Y); at(m, x + w, y + h, &X1, &Y1); bool sq = square(m); if (op == O_FILLRECT && sq) { if (w != 0 && h != 0 && real(c)) rect(c, X, Y, X1, Y1); break; }
        int keep = npath, kr = nrects; bool ko = only_rects; if (op == O_FILLRECT) npath = 0; if (op == O_RECT && sq && only_rects && nrects < 64) { rects[nrects].x0 = X; rects[nrects].y0 = Y; rects[nrects].x1 = X1; rects[nrects++].y1 = Y1; } else only_rects = false;
        if (op == O_FILLRECT) { Pt *old = path; int oc = cpath; path = NULL; cpath = 0; add(X, Y, true); at(m, x + w, y, &X, &Y); add(X, Y, false); add(X1, Y1, false); at(m, x, y + h, &X, &Y); add(X, Y, false); if (real(c)) solid(c, false); free(path); path = old; cpath = oc; npath = keep; nrects = kr; only_rects = ko; }
        else { add(X, Y, true); at(m, x + w, y, &X, &Y); add(X, Y, false); add(X1, Y1, false); at(m, x, y + h, &X, &Y); add(X, Y, false); path[npath - 1].shut = true; } break; }
      case O_CLEAR: { if (!real(c)) break; at(m, f(0), f(1), &X, &Y); at(m, f(0) + f(2), f(1) + f(3), &X1, &Y1); int x0 = lo(roundf(fminf(X, X1)), s->x0), x1 = hi(roundf(fmaxf(X, X1)), s->x1), y0 = lo(roundf(fminf(Y, Y1)), s->y0), y1 = hi(roundf(fmaxf(Y, Y1)), s->y1); if (x0 < x1 && y0 < y1 && big(c)) { Job *j = later(c, FLAT, x0, y0, x1, y1); j->col = c->solid ? 0xff000000 : 0; j->comp = COPY; break; } now(c); for (int y = y0; y < y1 && x0 < x1; y++) if (c->solid) black(c->px + (size_t)y * (size_t)c->w + x0, (size_t)(x1 - x0)); else memset(c->px + (size_t)y * (size_t)c->w + x0, 0, (size_t)(x1 - x0) * 4); break; }
      case O_SOLID: c->solid = f(0) != 0; if (c->px && c->solid) black(c->px, (size_t)c->w * (size_t)c->h); break;
      case O_COLOR: s->col = p[0]; s->pat = 0; s->tiled = false; if (s->grad) { let(s->grad); s->grad = NULL; } break; case O_ALPHA: s->alpha = f(0); break; case O_COMP: s->comp = (uint8_t)f(0); break; case O_SMOOTH: s->smooth = (uint8_t)f(0); break; case O_PATTERN: s->pat = (int)f(0); s->tiled = false; break;
      case O_SAVE: if (c->nkept == c->cap) { c->cap = c->cap ? c->cap * 2 : 4; c->kept = realloc(c->kept, (size_t)c->cap * sizeof *c->kept); if (!c->kept) abort(); } c->kept[c->nkept++] = *s; hold(s->mask); if (s->poly) s->poly->uses++; keep(s->grad); keep(s->line); break;
      case O_RESTORE: if (c->nkept) { done(s); *s = c->kept[--c->nkept]; } break;
      case O_MOVE: m[4] += m[0] * f(0) + m[2] * f(1); m[5] += m[1] * f(0) + m[3] * f(1); break; case O_SCALE: m[0] *= f(0); m[1] *= f(0); m[2] *= f(1); m[3] *= f(1); break; case O_SET: for (int i = 0; i < 6; i++) m[i] = f(i); break;
      case O_TURN: { float k = cosf(f(0)), q = sinf(f(0)), a = m[0], b = m[1]; m[0] = a * k + m[2] * q; m[1] = b * k + m[3] * q; m[2] = m[2] * k - a * q; m[3] = m[3] * k - b * q; for (int i = 0; i < 4; i++) if (fabsf(m[i]) < 1e-6f) m[i] = 0; break; }
      case O_BEGIN: npath = nrects = 0; only_rects = true; break; case O_TO: case O_LINE: only_rects = false; at(m, f(0), f(1), &X, &Y); if (op == O_LINE && npath && path[npath - 1].shut) { int i = npath - 1; while (!path[i].first) i--; add(path[i].x, path[i].y, true); } add(X, Y, op == O_TO || !npath); break; case O_CLOSE: if (npath) path[npath - 1].shut = true; break;
      case O_ELLIPSE: { only_rects = false; int k = 64; float a0 = f(5), a1 = f(6), cr = cosf(f(4)), sr = sinf(f(4)); if (npath && path[npath - 1].shut) { int j = npath - 1; while (!path[j].first) j--; add(path[j].x, path[j].y, true); } for (int i = 0; i <= k; i++) { float t = a0 + (a1 - a0) * (float)i / (float)k, ex = f(2) * cosf(t), ey = f(3) * sinf(t); at(m, f(0) + ex * cr - ey * sr, f(1) + ex * sr + ey * cr, &X, &Y); add(X, Y, !npath); } break; }
      case O_FILL: if (real(c)) fill(c, f(0) != 0); break; case O_CLIP: clip(c, f(0) != 0); break;
      case O_FRAME: { if (!real(c) || !square(m)) break; float x = f(0), y = f(1), w = f(2), h = f(3), k = f(4) / 2; uint32_t col = s->col; int pt = s->pat; s->col = p[5]; s->pat = 0; float R[4][4] = {{x - k, y - k, x + w + k, y + k}, {x - k, y + h - k, x + w + k, y + h + k}, {x - k, y + k, x + k, y + h - k}, {x + w - k, y + k, x + w + k, y + h - k}}; for (int i = 0; i < 4; i++) { at(m, R[i][0], R[i][1], &X, &Y); at(m, R[i][2], R[i][3], &X1, &Y1); rect(c, X, Y, X1, Y1); } s->col = col; s->pat = pt; break; }
      case O_DRAW: { Cv *im = cv((int)f(0)); if (late_n && im == late_c) late_go(); float v[8], sum = 0; for (int i = 0; i < 8; i++) sum += v[i] = f(i + 1); if (im && isfinite(sum) && scrap(c, im, v)) break; if (im && isfinite(sum) && any_(im)) { if (im->low && im != c) { if (same(c, im, v)) break; Cv t = *im; float k = 1.f / (float)(1 << im->low); t.w = dn(im->w, im->low); t.h = dn(im->h, im->low); t.low = 0; for (int i = 0; i < 4; i++) v[i] *= k; if (real(c)) { now(c); if (!lesser(c, &t, v)) by_all(c, &t, v); } } else if (real(im) && real(c)) lay_on(c, im, v); } break; }
      case O_QUAD: only_rects = false; sh_quad(m, f(0), f(1), f(2), f(3)); break; case O_CUBIC: only_rects = false; sh_cubic(m, f(0), f(1), f(2), f(3), f(4), f(5)); break; case O_ROUND: only_rects = false; sh_round(m, f(0), f(1), f(2), f(3), &f(4)); break;
      case O_GRAD: { bool line = (int)f(0) & 1; Grad **g = line ? &s->line : &s->grad; let(*g); *g = f(8) > 0 ? sh_grad((int)f(1), &f(2), (int)f(8), p + 9, (int)f(0) & 2) : NULL; if (!line) { s->tiled = false; s->pat = 0; } break; }      // which (1: for lines, 2: multiplied by alpha), kind, six numbers, how many colours, [where, colour] each
      case O_STROKE: if (real(c)) stroke(c, &f(0), p[5], &f(8), (int)f(7)); break;      // width cap join miter offset colour - how many dashes, dashes
      case O_TILE: s->pat = (int)f(0); s->tiled = true; if (s->grad) { let(s->grad); s->grad = NULL; } if (f(1) != 0) for (int i = 0; i < 6; i++) s->pm[i] = f(i + 2); break;      // (its dots are asked for when it is painted with: the chip has no need of them)
      case O_TEXT: if (real(c)) letters(c, &f(0), p[9], f(8) != 0, p + 11, (int)f(10)); break;
      case O_SHADE: if (real(c)) sh_shade(c, &f(0), p[10]); break; case O_DIRTY: if (real(c)) { if (patch.id != c->id) { patch.id = c->id; patch.n += 100; } int *r = patch.r[patch.n++ % CV_SPOTS]; r[0] = lo(f(0), 0); r[1] = lo(f(1), 0); r[2] = hi(f(0) + f(2), c->w); r[3] = hi(f(1) + f(3), c->h); } break;
      case O_FX: if (real(c)) sh_fx(c, &f(0), f(12)); break; case O_GLOW: { Cv *im = cv((int)f(0)); if (im && im != c && real(im) && real(c)) { if (late_n && im == late_c) late_go(); sh_glow(c, im, f(1), f(2), f(3), p[4]); } break; } case O_RECOLOR: if (any_(c)) sh_recolor(c, &f(0)); break; case O_GAME: if (cv_game) cv_game(c->id, (int)f(0)); break;
      case O_PUT: if (real(c)) put(c, p + 4, (int)f(0), (int)f(1), (int)f(2), (int)f(3)); break; }
    p = next; }
#undef f
}
void cv_one(Cv *c, const uint32_t *p, int n) { Cv *was = on_; on_ = c; run(p, n); if (late_n && c == late_c) late_go(); on_ = was; }

// ---- the other core ----
// Blocks of orders are counted as they are sent and as they are carried out. A picture is `due` once every block sent before it was asked for has been: then it is copied aside, so that the
// next one may be drawn over it while it is still on its way to the screen.
static uint32_t *block[CV_BLOCKS]; static int count[CV_BLOCKS], head, tail, filled; static bool busy, open_, due; static unsigned long sent, ran, due_at; static pthread_t th; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t more = PTHREAD_COND_INITIALIZER, less; static int *young, nyoung, cyoung;
static struct Lost { int id; unsigned long at; } *lost; static int nlost, clost; static float asked[8 * CV_LAYERS]; static Shown shown[3]; static size_t cap_[3][CV_LAYERS]; static int newest = -1, held = -1;
static unsigned have[3];      // which state of the patched canvas each copy holds
static void copy(Shown *o, int k, int l, const Cv *c, bool again) {      // only where it has changed, if it says where
  size_t w = (size_t)c->w; if (c->id == patch.id && again && have[k] <= patch.n && patch.n - have[k] <= CV_SPOTS) { for (unsigned i = have[k]; i != patch.n; i++) { const int *r = patch.r[i % CV_SPOTS]; for (int y = r[1]; y < r[3] && y < c->h; y++) if (r[2] > r[0]) memcpy(o->buf[l] + (size_t)y * w + r[0], c->px + (size_t)y * w + r[0], (size_t)(r[2] - r[0]) * 4); } } else memcpy(o->buf[l], c->px, w * (size_t)c->h * 4); if (c->id == patch.id) have[k] = patch.n;
}
static void aside(void) {                                                      // (on the drawing thread)
  late_go();  int k = 0; while (k == newest || k == held) k++; Shown *o = &shown[k]; for (int l = 0; l < CV_LAYERS; l++) { const float *a = asked + l * 8; memcpy(o->at[l], a, 32); o->px[l] = NULL; o->chip[l] = -1; Cv *c = l && a[5] == 0 ? NULL : cv((int)a[0]); if (c && c->chip) { o->chip[l] = chip_end(c->id, &o->w[l], &o->h[l]); continue; } if (!real(c)) continue; size_t n = (size_t)c->w * (size_t)c->h; bool again = o->buf[l] && o->w[l] == c->w && o->h[l] == c->h && o->patch.id == c->id; if (n > cap_[k][l]) { again = false; free(o->buf[l]); o->buf[l] = malloc(n * 4); cap_[k][l] = o->buf[l] ? n : 0; if (!o->buf[l]) continue; } copy(o, k, l, c, again); o->px[l] = o->buf[l]; o->w[l] = c->w; o->h[l] = c->h; } o->patch = patch;
  if (chip_on) chip_done(); if (!(++age & 3)) tidy(); newest = k;
}
static long worked; static void *work(void *u) {
  (void)u; pthread_mutex_lock(&mu); for (;;) { if (!filled && !due && late_dots > 200000) { busy = true; pthread_mutex_unlock(&mu); late_go(); pthread_mutex_lock(&mu); busy = false; pthread_cond_broadcast(&less); } while (!filled && open_ && !(due && ran >= due_at)) pthread_cond_wait(&more, &mu);
    if (due && ran >= due_at) { busy = true; pthread_mutex_unlock(&mu); long t0 = ns_(); aside(); __atomic_fetch_add(&worked, ns_() - t0, __ATOMIC_RELAXED); pthread_mutex_lock(&mu); due = busy = false; pthread_cond_broadcast(&less); continue; } if (!filled) break;
    int i = tail, n = count[i]; busy = true; pthread_mutex_unlock(&mu); long t0 = ns_(); run(block[i], n); __atomic_fetch_add(&worked, ns_() - t0, __ATOMIC_RELAXED); pthread_mutex_lock(&mu); tail = (tail + 1) % CV_BLOCKS; filled--; ran++;
    for (;;) { int k = 0, l[64]; while (k < nlost && k < 64 && lost[k].at <= ran) { l[k] = lost[k].id; k++; } if (!k) break; nlost -= k; memmove(lost, lost + k, (size_t)nlost * sizeof *lost); pthread_mutex_unlock(&mu); for (int j = 0; j < k; j++) gone(l[j]); pthread_mutex_lock(&mu); }
    busy = false; pthread_cond_broadcast(&less); } pthread_mutex_unlock(&mu); return NULL;      // (what the script has let go of may still stand in the block it was writing: it goes once that has been carried out)
}
bool cv_open(void) { pthread_condattr_t ca; pthread_condattr_init(&ca); pthread_condattr_setclock(&ca, CLOCK_MONOTONIC); pthread_cond_init(&less, &ca); for (int i = 0; i < CV_BLOCKS; i++) if (!(block[i] = aligned_alloc(64, CV_WORDS * 4))) return false; open_ = true; return !pthread_create(&th, NULL, work, NULL); }
void cv_close(void) { if (!open_) return; pthread_mutex_lock(&mu); open_ = false; pthread_cond_broadcast(&more); pthread_mutex_unlock(&mu); pthread_join(th, NULL); }
uint32_t *cv_block(int i) { return block[i]; }
double cv_worked(void) { return (double)__atomic_exchange_n(&worked, 0, __ATOMIC_RELAXED) * 1e-6; }      // how long the drawing's thread has been at it since it was last asked, in ms
int cv_waits(void) { return filled; }      // (how many blocks have not been painted yet, about)
int cv_go(int n) { pthread_mutex_lock(&mu); if (n > 0) { count[head] = n; head = (head + 1) % CV_BLOCKS; filled++; sent++; if (nyoung) { if (nlost + nyoung > clost) { int c = (nlost + nyoung) * 2; struct Lost *l = realloc(lost, (size_t)c * sizeof *l); if (l) { lost = l; clost = c; } } if (nlost + nyoung <= clost) { for (int i = 0; i < nyoung; i++) lost[nlost++] = (struct Lost){young[i], sent}; nyoung = 0; } } pthread_cond_signal(&more); while (filled >= CV_BLOCKS - 1) pthread_cond_wait(&less, &mu); } int h = head; pthread_mutex_unlock(&mu); return h; }
void cv_wait(void) { pthread_mutex_lock(&mu); while (filled || busy || due) pthread_cond_wait(&less, &mu); pthread_mutex_unlock(&mu); }
void cv_forget(int id) { pthread_mutex_lock(&mu); if (nyoung == cyoung) { int c = cyoung ? cyoung * 2 : 64, *l = realloc(young, (size_t)c * sizeof *l); if (!l) { pthread_mutex_unlock(&mu); return; } young = l; cyoung = c; } young[nyoung++] = id; pthread_mutex_unlock(&mu); }
void cv_tick(void) { late_go(); if (!(++age & 3)) tidy(); }
void cv_show(const float *layers) { pthread_mutex_lock(&mu); while (due) pthread_cond_wait(&less, &mu); memcpy(asked, layers, sizeof asked); due = true; due_at = sent; pthread_cond_signal(&more); pthread_mutex_unlock(&mu); }
bool cv_shown(double ms_) { pthread_mutex_lock(&mu); if (ms_ < 0) while (due) pthread_cond_wait(&less, &mu); else { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); long ns = t.tv_nsec + (long)(ms_ * 1e6); t.tv_sec += ns / 1000000000; t.tv_nsec = ns % 1000000000; while (due && !pthread_cond_timedwait(&less, &mu, &t)) { } } bool ok = !due; pthread_mutex_unlock(&mu); return ok; }
const Shown *cv_newest(void) { pthread_mutex_lock(&mu); held = newest; pthread_mutex_unlock(&mu); return held < 0 ? NULL : &shown[held]; }
uint32_t *cv_dots(int id, int *w, int *h) { late_go(); Cv *c = cv(id); if (!real(c)) return NULL; *w = c->w; *h = c->h; return c->px; }      // to be written on (cv_game)
const uint32_t *cv_look(int id, int *w, int *h) { late_go(); Cv *c = cv(id); if (!real(c)) return NULL; *w = c->w; *h = c->h; return c->px; }
void cv_read(int id, int x, int y, int w, int h, uint8_t *o) { late_go(); Cv *c = cv(id); memset(o, 0, (size_t)w * (size_t)h * 4); uint32_t *cut = NULL; if (c && !c->px && c->zip && !c->low && (size_t)w * (size_t)h < dots(c) / 4 && (cut = malloc((size_t)w * (size_t)h * 4)) && !cv_cut(c, x, y, w, h, cut)) { free(cut); cut = NULL; } if (cut) c->seen = age; else if (!real(c)) return; for (int j = 0; j < h; j++) for (int i = 0; i < w; i++, o += 4) { if (x + i < 0 || y + j < 0 || x + i >= c->w || y + j >= c->h) continue; uint32_t p = cut ? cut[(size_t)j * (size_t)w + (size_t)i] : c->px[(size_t)(y + j) * (size_t)c->w + (size_t)(x + i)], a = p >> 24; if (!a) continue; for (int k = 0; k < 3; k++) { uint32_t v = p >> (k * 8) & 255; o[k] = (uint8_t)(a == 255 ? v : (v * 255 + a / 2) / a); } o[3] = (uint8_t)a; } free(cut); }
bool cv_make(int id, int w, int h, const uint8_t *rgba) { Cv *c = size(id, w, h); if (!real(c)) return false; uint32_t *p = malloc((size_t)w * 4); if (!p) return false; for (int y = 0; y < h; y++) { memcpy(p, rgba + (size_t)y * (size_t)w * 4, (size_t)w * 4); put(c, p, w, 1, 0, y); } free(p); return true; }
static int larger(const void *a, const void *b) { const Cv *x = *(Cv *const *)a, *y = *(Cv *const *)b; size_t i = (size_t)x->w * (size_t)x->h, j = (size_t)y->w * (size_t)y->h; return i < j ? 1 : i > j ? -1 : 0; }
void cv_list(int most) {      // (the tests) what is held, the largest first
  cv_wait(); if (chip_on) chip_held(); printf("since last asked: read %d, %.0f MB, %.0f ms; packed %d, %.0f MB, %.0f ms; unpacked %d, %.0f MB, %.0f ms\n", spent[0].n, spent[0].mb, spent[0].ms, spent[1].n, spent[1].mb, spent[1].ms, spent[2].n, spent[2].mb, spent[2].ms); memset(spent, 0, sizeof spent); static Cv *l[20000]; int n = 0; size_t files = 0, drawn = 0, zips = 0, whole_ = 0; for (int i = 0; i < 4096; i++) for (Cv *c = tab[i]; c && n < 20000; c = c->next) if (c->px) { l[n++] = c; *(c->path ? &files : &drawn) += dots(c) * 4; } else if (c->zip) { zips += c->nzip * 4; whole_ += (size_t)c->w * (size_t)c->h * 4; } qsort(l, (size_t)n, sizeof *l, larger); long rss = 0; FILE *st = fopen("/proc/self/statm", "r"); if (st) { if (fscanf(st, "%*d %ld", &rss) != 1) rss = 0; fclose(st); } printf("%d held: files %.1f MB, drawn %.1f MB, packed %.1f MB (that would be %.1f); the whole program %.1f MB\n", n, (double)files / 1e6, (double)drawn / 1e6, (double)zips / 1e6, (double)whole_ / 1e6, (double)rss * 4096 / 1e6); if (most > 99) for (int i = 0; i < 4096; i++) for (Cv *c = tab[i]; c; c = c->next) if (!c->px && c->zip) printf("packed %7.2f MB of %6.2f, %d x %d halved %d times, %u pictures ago, at most 1/%d, no. %d %s\n", (double)c->nzip * 4e-6, c->w * c->h * 4e-6, c->w, c->h, c->low, age - c->seen, 1 << c->least, c->id, c->path ? c->path : "(drawn)"); for (int i = 0; i < n && i < most; i++) printf("%7.2f MB %d x %d halved %d times, %u pictures ago, at most 1/%d, no. %d %s\n", (double)dots(l[i]) * 4e-6, l[i]->w, l[i]->h, l[i]->low, age - l[i]->seen, 1 << l[i]->least, l[i]->id, l[i]->path ? l[i]->path : "(drawn)");
}
unsigned cv_age(void) { return __atomic_load_n(&age, __ATOMIC_RELAXED); }
size_t cv_bytes(void) { return __atomic_load_n(&held_, __ATOMIC_RELAXED); }
