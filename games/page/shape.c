// Shapes beyond boxes, for canvas.c and chip.c: curves, lines with a width, gradients, soft shadows, and dots put through a filter.
#include "canvas.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define TAU 6.28318530718f

// ---- curves, as short straight pieces: as many as their size on the canvas needs ----
static void from(float *X, float *Y) { if (npath && path[npath - 1].shut) { int i = npath - 1; while (!path[i].first) i--; add(path[i].x, path[i].y, true); } *X = path[npath - 1].x; *Y = path[npath - 1].y; }
void sh_quad(const float *m, float x1, float y1, float x, float y) {
  float ax, ay, bx, by, cx, cy; at(m, x1, y1, &bx, &by); at(m, x, y, &cx, &cy); if (!npath) add(bx, by, true); from(&ax, &ay); float d = hypotf(ax - 2 * bx + cx, ay - 2 * by + cy); if (!isfinite(d + cx + cy)) return; int n = (int)ceilf(sqrtf(d) * .9f); n = n < 1 ? 1 : n > 40 ? 40 : n;
  for (int i = 1; i <= n; i++) { float t = (float)i / (float)n, u = 1 - t; add(u * u * ax + 2 * u * t * bx + t * t * cx, u * u * ay + 2 * u * t * by + t * t * cy, false); }
}
void sh_cubic(const float *m, float x1, float y1, float x2, float y2, float x, float y) {
  float ax, ay, bx, by, cx, cy, dx, dy; at(m, x1, y1, &bx, &by); at(m, x2, y2, &cx, &cy); at(m, x, y, &dx, &dy); if (!npath) add(bx, by, true); from(&ax, &ay); float d = fmaxf(hypotf(ax - 2 * bx + cx, ay - 2 * by + cy), hypotf(bx - 2 * cx + dx, by - 2 * cy + dy)); if (!isfinite(d + dx + dy)) return; int n = (int)ceilf(sqrtf(d) * 1.6f); n = n < 1 ? 1 : n > 60 ? 60 : n;
  for (int i = 1; i <= n; i++) { float t = (float)i / (float)n, u = 1 - t, A = u * u * u, B = 3 * u * u * t, C = 3 * u * t * t, D = t * t * t; add(A * ax + B * bx + C * cx + D * dx, A * ay + B * by + C * cy + D * dy, false); }
}
void sh_round(const float *m, float x, float y, float w, float h, const float *r) {      // r: its corners, from the upper left on, clockwise
  float R[4], k = 1, X, Y; for (int i = 0; i < 4; i++) R[i] = r[i] > 0 ? r[i] : 0; float aw = fabsf(w), ah = fabsf(h); const float s[4] = {R[0] + R[1], R[1] + R[2], R[2] + R[3], R[3] + R[0]}; for (int i = 0; i < 4; i++) { float l = i & 1 ? ah : aw; if (s[i] > l && s[i] > 0) k = fminf(k, l / s[i]); }
  if (w < 0) { x += w; w = -w; } if (h < 0) { y += h; h = -h; } const float cx[4] = {x, x + w, x + w, x}, cy[4] = {y, y, y + h, y + h}, sx[4] = {1, -1, -1, 1}, sy[4] = {1, 1, -1, -1}; bool first = true; float z = sqrtf(fabsf(m[0] * m[3] - m[1] * m[2]));
  for (int i = 0; i < 4; i++) { float q = R[i] * k; int n = q <= 0 ? 0 : (int)ceilf(sqrtf(q * z) * 1.7f) + 1; if (n > 16) n = 16; for (int j = 0; j <= n; j++) { float a = TAU / 2 + TAU / 4 * ((float)i + (n ? (float)j / (float)n : 0)); at(m, cx[i] + (n ? q * (sx[i] + cosf(a)) : 0), cy[i] + (n ? q * (sy[i] + sinf(a)) : 0), &X, &Y); add(X, Y, first); first = false; } } path[npath - 1].shut = true;
}

// ---- a line with a width: a piece for each stretch, each corner and each end, all turned the same way, so that they add up to one shape ----
static const float *out_; static float inv[4]; static bool own_;      // (when the canvas is not scaled evenly, the width is measured before it is, and the pieces are brought back at the end)
static void piece(const float *p, int n) { float a = 0; for (int i = 0; i < n; i++) { int j = i + 1 < n ? i + 1 : 0; a += p[i * 2] * p[j * 2 + 1] - p[j * 2] * p[i * 2 + 1]; } if (own_ && out_[0] * out_[3] - out_[1] * out_[2] < 0) a = -a; if (fabsf(a) < 1e-9f) return; for (int k = 0; k < n; k++) { int i = a > 0 ? k : n - 1 - k; float x = p[i * 2], y = p[i * 2 + 1]; if (own_) add(out_[0] * x + out_[2] * y, out_[1] * x + out_[3] * y, k == 0); else add(x, y, k == 0); } path[npath - 1].shut = true; }
static void round_(float x, float y, float h, float a0, float sweep, float z) { float p[2 * 28]; int n = (int)ceilf(sqrtf(h * z) * 1.4f * fabsf(sweep) / 3.2f) + 2; if (n > 26) n = 26; p[0] = x; p[1] = y; for (int i = 0; i <= n; i++) { float a = a0 + sweep * (float)i / (float)n; p[2 + i * 2] = x + cosf(a) * h; p[3 + i * 2] = y + sinf(a) * h; } piece(p, n + 2); }
typedef struct { float x, y; } V; static V *run_; static int nrun, crun;
static void put(float x, float y) { if (nrun && fabsf(run_[nrun - 1].x - x) + fabsf(run_[nrun - 1].y - y) < 1e-4f) return; if (nrun == crun) { crun = crun ? crun * 2 : 128; run_ = realloc(run_, (size_t)crun * sizeof *run_); if (!run_) abort(); } run_[nrun++] = (V){x, y}; }
static void end_(V a, V b, float h, int cap, float z) {      // the line ends in a, having come from b
  float dx = a.x - b.x, dy = a.y - b.y, l = hypotf(dx, dy); if (l < 1e-9f) return; dx *= h / l; dy *= h / l; if (cap == 1) round_(a.x, a.y, h, atan2f(dy, dx) - TAU / 4, TAU / 2, z); else if (cap == 2) { float p[8] = {a.x - dy, a.y + dx, a.x + dy, a.y - dx, a.x + dy + dx, a.y - dx + dy, a.x - dy + dx, a.y + dx + dy}; piece(p, 4); }
}
static void corner(V a, V b, V c, float h, int join, float miter, float z) {
  float ux = b.x - a.x, uy = b.y - a.y, vx = c.x - b.x, vy = c.y - b.y, lu = hypotf(ux, uy), lv = hypotf(vx, vy); if (lu < 1e-9f || lv < 1e-9f) return; ux /= lu; uy /= lu; vx /= lv; vy /= lv; float cr = ux * vy - uy * vx, d = ux * vx + uy * vy; if (fabsf(cr) < 1e-4f && d > 0) return; float s = cr > 0 ? -1 : 1;      // the side that gapes
  float ax = b.x - uy * h * s, ay = b.y + ux * h * s, cx = b.x - vy * h * s, cy = b.y + vx * h * s; if (join == 1) { float a0 = atan2f(ay - b.y, ax - b.x), a1 = atan2f(cy - b.y, cx - b.x), w = a1 - a0; while (w > TAU / 2) w -= TAU; while (w < -TAU / 2) w += TAU; round_(b.x, b.y, h, a0, w, z); return; }
  float half = sqrtf(fmaxf(0, (1 + d) / 2)); if (join == 0 && half > 1e-4f && 1 / half <= miter) { float mx = (ax + cx) / 2 - b.x, my = (ay + cy) / 2 - b.y, ml = hypotf(mx, my); if (ml > 1e-9f) { float k = h / half / ml, p[8] = {b.x, b.y, ax, ay, b.x + mx * k, b.y + my * k, cx, cy}; piece(p, 4); return; } } float p[6] = {b.x, b.y, ax, ay, cx, cy}; piece(p, 3);
}
static void drawn(const V *v, int n, bool loop, float h, int cap, int join, float miter, float z) {
  if (n < 2) { if (n == 1 && cap == 1) round_(v[0].x, v[0].y, h, 0, TAU, z); else if (n == 1 && cap == 2) { float p[8] = {v->x - h, v->y - h, v->x + h, v->y - h, v->x + h, v->y + h, v->x - h, v->y + h}; piece(p, 4); } return; }
  int e = loop ? n : n - 1; for (int i = 0; i < e; i++) { V a = v[i], b = v[(i + 1) % n]; float dx = b.x - a.x, dy = b.y - a.y, l = hypotf(dx, dy); if (l < 1e-9f) continue; dx *= h / l; dy *= h / l; float p[8] = {a.x - dy, a.y + dx, b.x - dy, b.y + dx, b.x + dy, b.y - dx, a.x + dy, a.y - dx}; piece(p, 4); if (loop || i + 2 < n) corner(a, b, v[(i + 2) % n], h, join, miter, z); }
  if (!loop) { end_(v[0], v[1], h, cap, z); end_(v[n - 1], v[n - 2], h, cap, z); }
}
void sh_stroke(const Pt *in, int n, const float *m, float width, int cap, int join, float miter, const float *dash, int nd, float off) {
  float det = m[0] * m[3] - m[1] * m[2], z = sqrtf(fabsf(det)); if (z < 1e-6f || width <= 0) return; own_ = fabsf(fabsf(m[0]) - fabsf(m[3])) + fabsf(fabsf(m[1]) - fabsf(m[2])) > .02f * z || fabsf(m[0] * m[2] + m[1] * m[3]) > .02f * z * z; out_ = m; if (own_) { inv[0] = m[3] / det; inv[1] = -m[1] / det; inv[2] = -m[2] / det; inv[3] = m[0] / det; }
  float h = width / 2 * (own_ ? 1 : z), u = own_ ? 1 : z, thin = own_ ? z : 1; if (h * thin < .02f) return; float all = 0; for (int i = 0; i < nd; i++) all += dash[i]; if (all <= 0) nd = 0;
  for (int i = 0; i < n;) { int j = i + 1; while (j < n && !in[j].first) j++; bool loop = in[j - 1].shut; nrun = 0; for (int k = i; k < j; k++) { float x = in[k].x, y = in[k].y; if (!isfinite(x + y)) continue; if (own_) put(inv[0] * x + inv[2] * y, inv[1] * x + inv[3] * y); else put(x, y); } i = j; if (loop && nrun > 1 && fabsf(run_[0].x - run_[nrun - 1].x) + fabsf(run_[0].y - run_[nrun - 1].y) < 1e-3f) nrun--; if (nrun < 3) loop = loop && nrun == 2 ? false : loop && nrun > 2;
    if (!nd) { drawn(run_, nrun, loop, h, cap, join, miter, own_ ? z : 1); continue; }
    int c = nrun; V *v = malloc((size_t)(c + 1) * sizeof *v); if (!v) return; memcpy(v, run_, (size_t)c * sizeof *v); if (loop) v[c++] = v[0]; int k = 0; float o = fmodf(off, all * (float)(nd & 1 ? 2 : 1)); if (o < 0) o += all * (float)(nd & 1 ? 2 : 1); while (o >= dash[k % nd]) { o -= dash[k % nd]; k++; if (k > 4 * nd) break; } float left = (dash[k % nd] - o) * u; bool on = !(k & 1); nrun = 0; if (on && c) put(v[0].x, v[0].y); int most = 0;
    for (int q = 0; q + 1 < c; q++) { V a = v[q], b = v[q + 1]; float l = hypotf(b.x - a.x, b.y - a.y), p = 0; while (l - p > left && most++ < 4000) { p += left; float t = p / l, x = a.x + (b.x - a.x) * t, y = a.y + (b.y - a.y) * t; if (on) { put(x, y); drawn(run_, nrun, false, h, cap, join, miter, own_ ? z : 1); } nrun = 0; on = !on; if (on) put(x, y); k++; left = fmaxf(dash[k % nd] * u, 1e-3f); } left -= l - p; if (on) put(b.x, b.y); } if (on) drawn(run_, nrun, false, h, cap, join, miter, own_ ? z : 1); free(v); }
}

// ---- gradients ----
Grad *sh_grad(int kind, const float *c, int n, const uint32_t *w, bool pre) {
  Grad *g = malloc(sizeof *g); if (!g) return NULL; g->uses = 1; g->kind = kind; g->n = n; memcpy(g->c, c, sizeof g->c); const float *f = (const float *)(const void *)w; int k = 0;
  for (int i = 0; i < 256; i++) { float t = (float)i / 255; while (k < n && f[k * 2] <= t) k++; float v[4]; uint32_t a = w[(k ? k - 1 : 0) * 2 + 1], b = w[(k < n ? k : n - 1) * 2 + 1]; float q0 = k ? f[(k - 1) * 2] : 0, q1 = k < n ? f[k * 2] : 1, s = k && k < n && q1 > q0 ? (t - q0) / (q1 - q0) : 0; float aa = (float)(a >> 24), ba = (float)(b >> 24);
    for (int j = 0; j < 3; j++) { float x = (float)(a >> (8 * j) & 255), y = (float)(b >> (8 * j) & 255); if (pre) { x *= aa / 255; y *= ba / 255; } v[j] = x + (y - x) * s; } v[3] = aa + (ba - aa) * s; if (!pre) for (int j = 0; j < 3; j++) v[j] *= v[3] / 255; g->lut[i] = (uint32_t)(v[0] + .5f) | (uint32_t)(v[1] + .5f) << 8 | (uint32_t)(v[2] + .5f) << 16 | (uint32_t)(v[3] + .5f) << 24; } return g;
}
void sh_ink(const Grad *g, const float *m, int y, int x0, int x1, uint32_t *o) {
  float d = m[0] * m[3] - m[1] * m[2]; int n = x1 - x0; if (fabsf(d) < 1e-9f) { memset(o, 0, (size_t)n * 4); return; } float px = (float)x0 + .5f - m[4], py = (float)y + .5f - m[5], u = (m[3] * px - m[2] * py) / d, v = (m[0] * py - m[1] * px) / d, du = m[3] / d, dv = -m[1] / d; const float *c = g->c;
  if (g->kind == 0) { float ex = c[2] - c[0], ey = c[3] - c[1], l = ex * ex + ey * ey; if (l < 1e-12f) { memset(o, 0, (size_t)n * 4); return; } float t = ((u - c[0]) * ex + (v - c[1]) * ey) / l * 255 + .5f, dt = (du * ex + dv * ey) / l * 255; if (fabsf(dt) < 1e-7f) { uint32_t k = g->lut[t <= 0 ? 0 : t >= 255 ? 255 : (int)t]; for (int i = 0; i < n; i++) o[i] = k; return; } for (int i = 0; i < n; i++, t += dt) o[i] = g->lut[t <= 0 ? 0 : t >= 255 ? 255 : (int)t]; return; }
  if (g->kind == 2) { for (int i = 0; i < n; i++, u += du, v += dv) { float t = (atan2f(v - c[1], u - c[0]) - c[2]) / TAU; t -= floorf(t); o[i] = g->lut[(int)(t * 255 + .5f)]; } return; }
  float ax = c[0], ay = c[1], r0 = c[2], ex = c[3] - ax, ey = c[4] - ay, dr = c[5] - r0; if (fabsf(ex) + fabsf(ey) < 1e-5f) { if (fabsf(dr) < 1e-9f) { memset(o, 0, (size_t)n * 4); return; } float k = 255 / dr; for (int i = 0; i < n; i++, u += du, v += dv) { float qx = u - ax, qy = v - ay, t = (sqrtf(qx * qx + qy * qy) - r0) * k + .5f; o[i] = g->lut[t <= 0 ? 0 : t >= 255 ? 255 : (int)t]; } return; }
  float A = ex * ex + ey * ey - dr * dr; for (int i = 0; i < n; i++, u += du, v += dv) { float qx = u - ax, qy = v - ay, B = qx * ex + qy * ey + r0 * dr, C = qx * qx + qy * qy - r0 * r0, t = -1e9f; if (fabsf(A) < 1e-6f) { if (fabsf(B) > 1e-9f) t = C / (2 * B); } else { float D = B * B - A * C; if (D >= 0) { D = sqrtf(D); float t1 = (B + D) / A, t2 = (B - D) / A; if (t1 < t2) { float q = t1; t1 = t2; t2 = q; } t = r0 + t1 * dr >= 0 ? t1 : r0 + t2 * dr >= 0 ? t2 : -1e9f; } } o[i] = t < -1e8f ? 0 : g->lut[t <= 0 ? 0 : t >= 1 ? 255 : (int)(t * 255 + .5f)]; }
}

// ---- softening: three boxes in a row are nearly a bell ----
static void box1(const uint8_t *s, uint8_t *d, int n, int step, int r) { int w = 2 * r + 1, sum = 0; for (int i = 0; i < r && i < n; i++) sum += s[i * step]; for (int i = 0; i < n; i++) { if (i + r < n) sum += s[(i + r) * step]; if (i - r - 1 >= 0) sum -= s[(i - r - 1) * step]; d[i * step] = (uint8_t)((sum + w / 2) / w); } }
void sh_blur(uint8_t *a, int w, int h, float sigma) {
  if (sigma < .2f || w < 1 || h < 1) return; float k = sqrtf(4 * sigma * sigma + 1); int r = (int)((k - 1) / 2 + .5f); if (r < 1) r = 1; uint8_t *t = malloc((size_t)w * (size_t)h); if (!t) return; for (int p = 0; p < 3; p++) { for (int y = 0; y < h; y++) box1(a + (size_t)y * (size_t)w, t + (size_t)y * (size_t)w, w, 1, r); for (int x = 0; x < w; x++) box1(t + x, a + x, h, w, r); } free(t);
}
void sh_blur4(uint32_t *p, int w, int h, float sigma) { if (sigma < .2f || w < 1 || h < 1) return; size_t n = (size_t)w * (size_t)h; uint8_t *t = malloc(n); if (!t) return; for (int c = 0; c < 32; c += 8) { for (size_t i = 0; i < n; i++) t[i] = (uint8_t)(p[i] >> c); sh_blur(t, w, h, sigma); for (size_t i = 0; i < n; i++) p[i] = (p[i] & ~(255u << c)) | (uint32_t)t[i] << c; } free(t); }
void sh_fx(Cv *c, const float *m, float blur) {
  size_t n = (size_t)c->w * (size_t)c->h; bool same = true; for (int i = 0; i < 12; i++) if (fabsf(m[i] - (i == 0 || i == 5 || i == 10 ? 1.f : 0)) > 1e-4f) same = false;
  if (!same) { uint32_t last = 0, lv = 0; for (size_t i = 0; i < n; i++) { uint32_t p = c->px[i]; if (!p) continue; if (p == last) { c->px[i] = lv; continue; } float r = (float)(p & 255), g = (float)(p >> 8 & 255), b = (float)(p >> 16 & 255), a = (float)(p >> 24); uint32_t o = p & 0xff000000; for (int j = 0; j < 3; j++) { float v = m[j * 4] * r + m[j * 4 + 1] * g + m[j * 4 + 2] * b + m[j * 4 + 3] * a; v = v < 0 ? 0 : v > a ? a : v; o |= (uint32_t)(v + .5f) << (8 * j); } last = p; c->px[i] = lv = o; } }
  if (blur > 0) sh_blur4(c->px, c->w, c->h, blur);
}

// ---- the game's own change of colours (src/core/util.js, `recolor`), dot for dot: hue sat light contrast, tint r g b how much, what is set (1 tint, 2 colorize, 4 livery), colorize h s, livery h s dark ----
static float rgb1(float p, float q, float t) { if (t < 0) t += 1; if (t > 1) t -= 1; if (t < 1.f / 6) return p + (q - p) * 6 * t; if (t < .5f) return q; if (t < 2.f / 3) return p + (q - p) * (2.f / 3 - t) * 6; return p; }
static float c01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
void sh_recolor(Cv *c, const float *p) {
  int32_t *lut = malloc(sizeof *lut << 18); if (!lut) return; memset(lut, 255, sizeof *lut << 18); int set = (int)p[8]; size_t n = (size_t)dn(c->w, c->low) * (size_t)dn(c->h, c->low);
  for (size_t i = 0; i < n; i++) { uint32_t e = c->px[i], A = e >> 24; if (!A) continue; uint32_t R = e & 255, G = e >> 8 & 255, B = e >> 16 & 255; if (A < 255) { R = (R * 255 + A / 2) / A; G = (G * 255 + A / 2) / A; B = (B * 255 + A / 2) / A; if (R > 255) R = 255; if (G > 255) G = 255; if (B > 255) B = 255; } uint32_t q = (R >> 2) << 12 | (G >> 2) << 6 | B >> 2; int32_t v = lut[q];
    if (v < 0) { float r = (float)R / 255, g = (float)G / 255, b = (float)B / 255, hi = fmaxf(r, fmaxf(g, b)), lo = fminf(r, fminf(g, b)), h = 0, s = 0, l = (hi + lo) / 2; if (hi != lo) { float d = hi - lo; s = l > .5f ? d / (2 - hi - lo) : d / (hi + lo); h = hi == r ? (g - b) / d + (g < b ? 6 : 0) : hi == g ? (b - r) / d + 2 : (r - g) / d + 4; h /= 6; }
      if (set & 2) { h = p[9] / 360; s = p[10] * (.4f + s * .6f); } if (set & 4) { if (p[13] != 0) { if (s > .42f && l > .2f) { h = p[11] / 360; s = c01(s * p[12]); l = c01(l + .03f); } else { s *= .2f; l = c01(l * .86f - .02f); } } else if (s > .2f && l > .07f && !(h > .085f && h < .17f && s > .38f && l > .3f)) { h = p[11] / 360; s = c01(s * p[12]); } }
      h = fmodf(h + p[0] / 360 + 1, 1); s = c01(s * p[1]); l = c01((l - .5f) * p[3] + .5f + p[2]); if (s == 0) r = g = b = l * 255; else { float Q = l < .5f ? l * (1 + s) : l + s - l * s, P = 2 * l - Q; r = rgb1(P, Q, h + 1.f / 3) * 255; g = rgb1(P, Q, h) * 255; b = rgb1(P, Q, h - 1.f / 3) * 255; } if (set & 1) { float t = p[7]; r += (p[4] - r) * t * l * 1.4f; g += (p[5] - g) * t * l * 1.4f; b += (p[6] - b) * t * l * 1.4f; }
      float w[3] = {r, g, b}; v = 0; for (int k = 0; k < 3; k++) { float x = floorf(w[k] + .5f); v |= (int32_t)(x < 0 ? 0 : x > 255 ? 255 : x) << (8 * k); } lut[q] = v; }
    c->px[i] = A == 255 ? 0xff000000 | (uint32_t)v : (mulp((uint32_t)v | 0xff000000, A) & 0xffffff) | A << 24; } free(lut);
}
