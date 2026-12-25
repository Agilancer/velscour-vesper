// The shine on the interface: the light that runs round what is in hand, the sparks it throws, names that arrive a letter at a time, the band of light as one page
// follows another. All of it is a few dozen small glows a picture, drawn in one go; with "Effects: calm" (Settings, Screen) none of it is there.
#include "ui.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
static float rnd(float a, float b) { static unsigned s = 77; s = s * 1664525u + 1013904223u; return a + (b - a) * (float)(s >> 8 & 0xffff) / 65535; }
bool calm(void) { return !strcmp(kv_get(&set, "effects", "full"), "calm") || !strcmp(kv_get(&set, "motion", "on"), "off"); }

static void edge(float x, float y, float w, float h, float r, float u, float *px, float *py) {      // u along the edge of a box with round corners, from its top left corner on and the way of a clock
  float a = w - 2 * r, b = h - 2 * r, q = r * 1.5708f, all = 2 * (a + b) + 4 * q; u = fmodf(u, all); if (u < 0) u += all; float cx, cy, t;
  if (u < a) { *px = x + r + u; *py = y; return; } u -= a; if (u < q) { cx = x + w - r; cy = y + r; t = -1.5708f; goto bend; } u -= q; if (u < b) { *px = x + w; *py = y + r + u; return; } u -= b; if (u < q) { cx = x + w - r; cy = y + h - r; t = 0; goto bend; } u -= q;
  if (u < a) { *px = x + w - r - u; *py = y + h; return; } u -= a; if (u < q) { cx = x + r; cy = y + h - r; t = 1.5708f; goto bend; } u -= q; if (u < b) { *px = x; *py = y + h - r - u; return; } u -= b; cx = x + r; cy = y + r; t = 3.14159f;
bend: t += u / r; *px = cx + cosf(t) * r; *py = cy + sinf(t) * r;
}
void comet(float x, float y, float w, float h, float r, int n, float len, float k) {      // n lights run round it, each with a tail
  if (k < .05f || calm() || page == &MENU) return; float all = 2 * (w + h) - 1.72f * r, at = T * (240 + all * .10f); enum { TAIL = 34 };
  for (int j = 0; j < n; j++) for (int i = TAIL; i >= 0; i--) { float f = 1 - (float)i / TAIL, px, py; edge(x, y, w, h, r, at + all * (float)j / (float)n - (1 - f) * len, &px, &py); float s = 1 + 1.8f * f; soft(px - s, py - s, s * 2, s * 2, s, 5 + 8 * f, glow(mix(0xd8641cff, 0xffe9b0ff, f * f), k * f * f * .42f)); if (!i) soft(px - 1, py - 1, 2, 2, 1, 46, glow(0xf0a040ff, k * .55f)); }
}

static struct { float x, y, vx, vy, t, life, w; Col c; } P[96]; static int np;
void spark(float x, float y, float vx, float vy, float life, float w, Col c) { int i = np < 96 ? np++ : (int)rnd(0, 95.9f); P[i].x = x; P[i].y = y; P[i].vx = vx; P[i].vy = vy; P[i].t = 0; P[i].life = life; P[i].w = w; P[i].c = c; }
void sparks_off(float x, float y, float w, float h, float r, int n, float push_, Col c) {      // off the edge of something, outwards
  if (calm()) return; float all = 2 * (w + h) - 1.72f * r, cx = x + w / 2, cy = y + h / 2; for (int i = 0; i < n; i++) { float px, py; edge(x, y, w, h, r, rnd(0, all), &px, &py); float dx = (px - cx) / w * 2, dy = (py - cy) / h * 2, l = sqrtf(dx * dx + dy * dy) + .01f, v = push_ * rnd(.35f, 1.2f); spark(px, py, dx / l * v + rnd(-40, 40), dy / l * v + rnd(-50, 10), rnd(.35f, .95f), rnd(1.6f, 3.4f), i & 1 ? 0xffd080ff : c); }
}
void sparks_by(float x, float y, float h, float dir, int n, Col c) { if (calm()) return; for (int i = 0; i < n; i++) spark(x, y + rnd(0, h), dir * rnd(120, 520), rnd(-60, 30), rnd(.25f, .7f), rnd(1.2f, 2.6f), i & 1 ? 0xffd080ff : c); }      // out of an upright edge, sideways
void sparks_draw(void) {
  for (int i = 0; i < np; i++) { P[i].t += DT; if (P[i].t >= P[i].life) { P[i] = P[--np]; i--; continue; } float f = P[i].t / P[i].life, d = expf(-2.6f * DT); P[i].vx *= d; P[i].vy = P[i].vy * d + 150 * DT; P[i].x += P[i].vx * DT; P[i].y += P[i].vy * DT; float a = (1 - f) * (1 - f) * (f < .08f ? f / .08f : 1); light_dart(P[i].x - P[i].vx * .030f, P[i].y - P[i].vy * .030f, P[i].x, P[i].y, P[i].w * 1.7f, glow(P[i].c, a)); } if (np) moving = true;
}

void name_in_(int f, float size, float x, float y, float w, float t, const char *s) {      // a name arrives: letter after letter comes up, and a gleam of gold goes over them. t: seconds since it was called for
  float all = textw(f, size, s); if (all > w) { size *= w / all; all = w; } float end = .62f + all * .00042f; if (t > end || calm()) { text(f, size, x + 1, y + 4, LEFT, 0x00000090, s); text(f, size, x, y, LEFT, IVORY, s); return; }
  moving = true; char b[200]; size_t n = strlen(s), i = 0; if (n > sizeof b - 1) n = sizeof b - 1; while (i < n) { size_t j = i + 1; while (j < n && ((unsigned char)s[j] & 0xC0) == 0x80) j++; memcpy(b, s, i); b[i] = 0; float at = i ? textw(f, size, b) : 0; char one[8]; memcpy(one, s + i, j - i < 7 ? j - i : 7); one[j - i < 7 ? j - i : 7] = 0; i = j; if (*one == ' ') continue;
    float q = seg_((t - at * .00030f) / .26f), g = (t - .10f) * 2600 - at, k = expf(-g * g / 26000); if (q <= 0) continue; push(); fade(q); move((1 - q) * 26, (1 - q) * 30); text(f, size, x + at + 1, y + 4, LEFT, 0x00000090, one); text2(f, size, x + at, y, LEFT, mix(IVORY, 0xffc850ff, k), mix(IVORY, 0xff9028ff, k * .8f), one); pop(); }
}
void sweep(float k, float dir) {      // k 0..1: a band of light, at the slope of the V, crosses as one page gives way to the next
  if (k <= 0 || k >= 1 || calm()) return; float e = 1 - (1 - k) * (1 - k), x = dir > 0 ? SW + 200 - (SW + 400) * e : -200 + (SW + 400) * e, a = sinf(k * 3.14159f); push(); lean(-.16f, 540); soft(x, -40, 3, 1160, 1, 110, glow(0xc87830ff, .20f * a)); soft(x, -40, 2, 1160, 1, 14, glow(0xffe0a0ff, .50f * a)); pop();
}
