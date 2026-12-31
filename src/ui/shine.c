// The shine on the interface: the light that runs round what is in hand, the sparks it throws, names that arrive a letter at a time, the band of light as one page
// follows another, the dust that hangs in it. All of it is a few dozen small glows a picture, drawn in one go; with "Effects: calm" (Settings, Screen) none of it is there.
// It comes in two forms. A Pi 3's chip fills a screen a few times over in a frame and no more: it gets the plain one. A Pi 5's fills it several times as often: rich() says so, and
// whoever asks it draws more of the same (longer tails, three sparks for one, dust that is out of focus near the eye) and at the screen's own pace.
#include "ui.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
static float rnd(float a, float b) { static unsigned s = 77; s = s * 1664525u + 1013904223u; return a + (b - a) * (float)(s >> 8 & 0xffff) / 65535; }
bool calm(void) { return !strcmp(kv_get(&set, "effects", "full"), "calm") || !strcmp(kv_get(&set, "motion", "on"), "off"); }
bool rich(void) { static int r = -1; if (r < 0) r = machine()->gen >= 5; return r; }      // the machine is asked once: a Pi 5 or what comes after it (VV_MODEL names a file to pretend with)

static void edge(float x, float y, float w, float h, float r, float u, float *px, float *py) {      // u along the edge of a box with round corners, from its top left corner on and the way of a clock
  float a = w - 2 * r, b = h - 2 * r, q = r * 1.5708f, all = 2 * (a + b) + 4 * q; u = fmodf(u, all); if (u < 0) u += all; float cx, cy, t;
  if (u < a) { *px = x + r + u; *py = y; return; } u -= a; if (u < q) { cx = x + w - r; cy = y + r; t = -1.5708f; goto bend; } u -= q; if (u < b) { *px = x + w; *py = y + r + u; return; } u -= b; if (u < q) { cx = x + w - r; cy = y + h - r; t = 0; goto bend; } u -= q;
  if (u < a) { *px = x + w - r - u; *py = y + h; return; } u -= a; if (u < q) { cx = x + r; cy = y + h - r; t = 1.5708f; goto bend; } u -= q; if (u < b) { *px = x; *py = y + h - r - u; return; } u -= b; cx = x + r; cy = y + r; t = 3.14159f;
bend: t += u / r; *px = cx + cosf(t) * r; *py = cy + sinf(t) * r;
}
void comet(float x, float y, float w, float h, float r, int n, float len, float k) {      // n lights run round it, each with a tail
  if (k < .05f || calm() || page == &MENU) return; float all = 2 * (w + h) - 1.72f * r, at = T * (240 + all * .10f); const int TAIL = rich() ? 72 : 34; const float one = 34.0f / (float)TAIL;      // (twice as many steps in a tail of the same length and light: no beads in it)
  for (int j = 0; j < n; j++) for (int i = TAIL; i >= 0; i--) { float f = 1 - (float)i / (float)TAIL, px, py; edge(x, y, w, h, r, at + all * (float)j / (float)n - (1 - f) * len, &px, &py); float s = 1 + 1.8f * f; soft(px - s, py - s, s * 2, s * 2, s, 5 + 8 * f, glow(mix(0xd8641cff, 0xffe9b0ff, f * f), k * f * f * .42f * one)); if (!i) { soft(px - 1, py - 1, 2, 2, 1, 46, glow(0xf0a040ff, k * .55f)); if (rich()) light_line(px, py, 60, 4, glow(0xffe9b0ff, k * .5f)); } }
}

static struct { float x, y, vx, vy, t, life, w; Col c; } P[288]; static int np;
void spark(float x, float y, float vx, float vy, float life, float w, Col c) { int most = rich() ? 288 : 96, i = np < most ? np++ : (int)rnd(0, (float)most - .1f); P[i].x = x; P[i].y = y; P[i].vx = vx; P[i].vy = vy; P[i].t = 0; P[i].life = life; P[i].w = w; P[i].c = c; }
void sparks_off(float x, float y, float w, float h, float r, int n, float push_, Col c) {      // off the edge of something, outwards
  if (calm()) return; if (rich()) n *= 3; float all = 2 * (w + h) - 1.72f * r, cx = x + w / 2, cy = y + h / 2; for (int i = 0; i < n; i++) { float px, py; edge(x, y, w, h, r, rnd(0, all), &px, &py); float dx = (px - cx) / w * 2, dy = (py - cy) / h * 2, l = sqrtf(dx * dx + dy * dy) + .01f, v = push_ * rnd(.35f, 1.2f); spark(px, py, dx / l * v + rnd(-40, 40), dy / l * v + rnd(-50, 10), rnd(.35f, .95f), rnd(1.6f, 3.4f), i & 1 ? 0xffd080ff : c); }
}
void sparks_by(float x, float y, float h, float dir, int n, Col c) { if (calm()) return; if (rich()) n *= 3; for (int i = 0; i < n; i++) spark(x, y + rnd(0, h), dir * rnd(120, 520), rnd(-60, 30), rnd(.25f, .7f), rnd(1.2f, 2.6f), i & 1 ? 0xffd080ff : c); }      // out of an upright edge, sideways
void sparks_draw(void) {
  for (int i = 0; i < np; i++) { P[i].t += DT; if (P[i].t >= P[i].life) { P[i] = P[--np]; i--; continue; } float f = P[i].t / P[i].life, d = expf(-2.6f * DT); P[i].vx *= d; P[i].vy = P[i].vy * d + 150 * DT; P[i].x += P[i].vx * DT; P[i].y += P[i].vy * DT; float a = (1 - f) * (1 - f) * (f < .08f ? f / .08f : 1); light_dart(P[i].x - P[i].vx * .030f, P[i].y - P[i].vy * .030f, P[i].x, P[i].y, P[i].w * 1.7f, glow(P[i].c, a)); if (rich()) soft(P[i].x - 1, P[i].y - 1, 2, 2, 1, P[i].w * 7, glow(P[i].c, a * .30f)); } if (np) moving = true;
}

float light_of(const Tex *t) {                           // the picture in hand is to light the place round it: its colours are made ready (gfx.h, wash); returns how far they have come up
  static unsigned of; static float k; if (calm() || !t || !t->id) { of = 0; k = 0; return 0; } if (t->id != of) { of = t->id; wash_of(t); k = 0; return 0; } return ease(&k, 1, 5);
}
// Dust in the light, between the background and what stands before it. What is near is larger, quicker and swept further; a step along the row sends all of it the other way, and it settles again.
// It asks for no picture of its own (`moving` stays as it is, unless a step has just swept it): it moves in those the background is drawn for anyway.
static struct { float x, y, z, vx, ph; } M[110]; static bool sown;
void motes(int layer, float kick, float a) {             // layer 0: behind the tiles; 1: the few that are nearer than they are (a Pi 5 alone has those)
  if (calm() || a <= .01f) return; int n = rich() ? 110 : 30; if (!sown) { sown = true; for (int i = 0; i < 110; i++) { M[i].x = rnd(-40, SW + 40); M[i].y = rnd(0, 1100); M[i].z = rnd(.25f, 1); M[i].z *= sqrtf(M[i].z); M[i].vx = 0; M[i].ph = rnd(0, 6.28f); } }
  for (int i = 0; i < n; i++) { float z = M[i].z, ph = M[i].ph; bool near = rich() && i % 9 == 0; if (near != (layer == 1)) continue; if (near) z = 1.5f + .5f * z;
    if (kick != 0) M[i].vx -= kick * z * (210 + 30 * ph); M[i].vx *= expf(-1.9f * DT); M[i].x += (M[i].vx + (5 + 12 * z) * sinf(T * .23f + ph)) * DT; M[i].y -= (4 + 15 * z) * DT; if (M[i].y < -30) { M[i].y = 1110; M[i].x = rnd(-40, SW + 40); } if (M[i].x < -60) M[i].x += SW + 120; else if (M[i].x > SW + 60) M[i].x -= SW + 120; if (fabsf(M[i].vx) > 30) moving = true;
    float x = M[i].x, y = M[i].y + 7 * sinf(T * .4f + ph * 3), tw = .55f + .45f * sinf(T * (.7f + ph * .2f) + ph * 5), low = seg_((y - 150) / 500), k = a * tw * low; Col c = mix(0xff8a38ff, 0xffe8b8ff, ph / 6.28f);
    if (near) { float r = 9 + 9 * (z - 1.5f) * 2; soft(x - r, y - r, r * 2, r * 2, r, 5, glow(c, k * .085f)); rule(x - r, y - r, r * 2, r * 2, r, 1.2f, glow(c, k * .07f)); continue; }      // (out of focus: a pale disc with a rim)
    float s = 1.1f + 2.6f * z; if (fabsf(M[i].vx) > 40) light_dart(x - M[i].vx * .05f, y, x, y, s * 1.4f, glow(c, k * (.25f + .5f * z))); soft(x - s, y - s, s * 2, s * 2, s, s * 3.2f, glow(c, k * (.30f + .60f * z))); }
}

void name_in_(int f, float size, float x, float y, float w, float t, const char *s) {      // a name arrives: letter after letter comes up, and a gleam of gold goes over them. t: seconds since it was called for
  float all = textw(f, size, s); if (all > w) { size *= w / all; all = w; } float end = .62f + all * .00042f; if (t > end || calm()) { text(f, size, x + 1, y + 4, LEFT, 0x00000090, s); text(f, size, x, y, LEFT, IVORY, s); return; }
  { float gx = (t - .10f) * 2600; if (gx > -60 && gx < all + 60) soft(x + gx - 26, y - size * .50f, 52, size * .36f, 18, size * (rich() ? 1.2f : .8f), glow(0xff9030ff, (rich() ? .20f : .13f) * fminf(1, (all + 60 - gx) / 120))); }      // (the gleam throws its light before it)
  moving = true; char b[200]; size_t n = strlen(s), i = 0; if (n > sizeof b - 1) n = sizeof b - 1; while (i < n) { size_t j = i + 1; while (j < n && ((unsigned char)s[j] & 0xC0) == 0x80) j++; memcpy(b, s, i); b[i] = 0; float at = i ? textw(f, size, b) : 0; char one[8]; memcpy(one, s + i, j - i < 7 ? j - i : 7); one[j - i < 7 ? j - i : 7] = 0; i = j; if (*one == ' ') continue;
    float q = seg_((t - at * .00030f) / .26f), g = (t - .10f) * 2600 - at, k = expf(-g * g / 26000); if (q <= 0) continue; push(); fade(q); move((1 - q) * 26, (1 - q) * 30); text(f, size, x + at + 1, y + 4, LEFT, 0x00000090, one); text2(f, size, x + at, y, LEFT, mix(IVORY, 0xffc850ff, k), mix(IVORY, 0xff9028ff, k * .8f), one); pop(); }
}
void sweep(float k, float dir) {      // k 0..1: a band of light, at the slope of the V, crosses as one page gives way to the next
  if (k <= 0 || k >= 1 || calm()) return; float e = 1 - (1 - k) * (1 - k), x = dir > 0 ? SW + 200 - (SW + 400) * e : -200 + (SW + 400) * e, a = sinf(k * 3.14159f); push(); lean(-.16f, 540); soft(x, -40, 3, 1160, 1, 110, glow(0xc87830ff, .20f * a)); soft(x, -40, 2, 1160, 1, 14, glow(0xffe0a0ff, .50f * a)); soft(x + dir * 54, -40, 1, 1160, .5f, 5, glow(0xffd890ff, .22f * a)); if (rich()) soft(x + dir * 150, -40, 120, 1160, 1, 260, glow(0x7a3a1cff, .16f * a)); pop();      // (and a hairline after it, as a rule is drawn twice in an old book)
  if (rich()) { int i = (int)rnd(0, 1.99f); float y = rnd(-20, 1100); spark(x - (y - 540) * .16f, y, dir * rnd(60, 380), rnd(-40, 40), rnd(.3f, .7f), rnd(1.1f, 2.2f), i ? 0xffd080ff : 0xe07028ff); }
}
