// Switching on. The film is cut to its sound (share/sounds/start-up.wav, its beats in start-up.cues) and runs on the sound's own
// clock. The V V stands in cold iron while the console loads; the boom breaks it into light; the riser drags every piece of it
// into a whirlpool round a black hole; the impact slams them together in gold, and the black sun burns behind; the console
// is named; and the eye goes through the sun, into the background that was chosen, where home comes in under the last of the chord.
#include "ui.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define NP 1500
#define CY 432.0f
#define HOLE 262.0f
#define MK 440.0f
static struct { float hx, hy, vx, vy, vz, r, a, w; Col c; } P[NP]; static float low[440], high[440], tf = -1, t0, t1, slow; static float hit = 2.15f, shim = 2.36f; static int rows = 720; static bool skip, going; static float iris_t = -1;
static float rnd(void) { static unsigned s = 77; s = s * 1664525u + 1013904223u; return (float)(s >> 8) / 16777216.f; }
static float seg(float t, float a, float b) { t = (t - a) / (b - a); t = t < 0 ? 0 : t > 1 ? 1 : t; return t * t * (3 - 2 * t); }
static float beat(const float *e, float t) { int i = (int)(t * 60); return t < 0 || i >= 439 ? 0 : e[i] + (e[i + 1] - e[i]) * (t * 60 - (float)i); }
void boot_open(void) {
  if (machine()->gen == 3) rows = 432;                   // (a Pi 3: the whirlpool costs its chip 19 ms at 720 rows and 7 at 432; a frame has 16.7. The V V and the name are drawn over it, sharp)
  char p[400]; Kv k = {0}; if (kv_load(&k, fmts(p, sizeof p, "%s/sounds/start-up.cues", dir_share()))) { hit = (float)atof(kv_get(&k, "impact", "2.15")); shim = (float)atof(kv_get(&k, "shimmer", "2.36")); } kv_free(&k); sound_shape(S_BOOT, low, high, 440); scene_set(scene_find(kv_get(&set, "background", "castle")), ngames ? &games[0] : NULL); mark();
  // every piece of light has its place in the V V: taken from the picture of it
  int w, h; unsigned char *d = pic_dots(fmts(p, sizeof p, "%s/art/mark.png", dir_share()), &w, &h); for (int i = 0; i < NP; i++) { float u = .5f, v = .45f; Col c = GOLD; for (int j = 0; d && j < 200; j++) { u = rnd(); v = rnd(); const unsigned char *q = d + ((int)(v * (float)h) * w + (int)(u * (float)w)) * 4; if (q[3] > 150) { c = (Col)q[0] << 24 | (Col)q[1] << 16 | (Col)q[2] << 8 | 255; break; } }
    float a = rnd() * 6.2832f, z = rnd() * 2 - 1, f = 420 + 2500 * rnd() * rnd(); P[i].hx = (u - .5f) * MK; P[i].hy = (v - .459f) * MK; float q = sqrtf(1 - z * z); P[i].vx = cosf(a) * q * f + P[i].hx * 2.2f; P[i].vy = sinf(a) * q * f + P[i].hy * 2.2f; P[i].vz = z * f * 1.3f; P[i].r = HOLE * (1.28f + 2.5f * rnd() * rnd()); P[i].a = rnd() * 6.2832f; P[i].w = .75f + rnd() * .5f; P[i].c = c; } free(d);
}
static void where(int i, float t, float *x, float *y, float *z) {   // out with the blast, round and round, and home; one line through all three
  float far = (1 - expf(-3.1f * t)) / 3.1f, bx = P[i].hx + P[i].vx * far, by = P[i].hy + P[i].vy * far, bz = P[i].vz * far, e = 900 / (900 - fminf(bz, 780)); bx *= e; by *= e;
  float q = t / hit, k = seg(t, .22f, 1.25f), in = 1 - .52f * q * q * q, r = P[i].r * in, w = P[i].w * powf(HOLE / r, 1.5f), a = P[i].a + w * (3.2f * t + 5.5f * t * q * q), ox = cosf(a) * r, oy = sinf(a) * r / 3.3f, ex = ox * .966f - oy * .259f, ey = ox * .259f + oy * .966f, m = (t - hit + .52f) / .52f; m = m < 0 ? 0 : m > 1 ? 1 : m; m = m * m * m;
  *x = bx + (ex - bx) * k; *y = by + (ey - by) * k; *x += (P[i].hx - *x) * m; *y += (P[i].hy - *y) * m; *z = (1 - k) * e + k * (1 + .35f * sinf(a)); }
static void shards(float cx, float cy, float t) {
  float heat = expf(-t * 1.25f), pull = seg(t, hit - 1, hit), d = .024f; for (int i = 0; i < NP; i++) { float x0, y0, x1, y1, z, z0; where(i, t, &x1, &y1, &z); where(i, t > d ? t - d : 0, &x0, &y0, &z0); if (fabsf(x1) > 1500 || fabsf(y1) > 1000) continue;
    float back = y1 < 0 && t > .7f && hypotf(x1, y1) < HOLE * .97f ? 1 - seg(t, .7f, 1.1f) * (1 - seg(t, hit - .3f, hit - .1f)) : 1, b = (.40f + .75f * heat + .55f * pull) * back * fminf(1, .55f + z * .45f); Col c = mix(mix(P[i].c, 0xe04a20ff, .55f * (1 - heat) * (1 - pull)), 0xfff2d8ff, fminf(1, heat * .8f + pull * pull * .6f)); if (b > .02f) light_dart(cx + x0, cy + y0, cx + x1, cy + y1, (2.3f + (i % 7 ? 0 : 2.8f) + 1.3f * heat) * fminf(z, 3.4f), glow(c, fminf(1, b))); }
}
static void sparks(float cx, float cy, float s) {        // thrown off by the blow, and falling
  if (s < 0 || s > 2.3f) return; for (int i = 0; i < 150; i++) { float a = (float)i * 2.39996f, v = 380 + 1150 * fabsf(sinf((float)i * 12.9898f)), l = .7f + 1.5f * fabsf(sinf((float)i * 78.233f)), q = s / l; if (q > 1) continue; float f = (1 - expf(-2.4f * s)) / 2.4f, p = s > .022f ? s - .022f : 0, g = (1 - expf(-2.4f * p)) / 2.4f; float x0 = cx + cosf(a) * v * g, y0 = cy + sinf(a) * v * g * .8f + 330 * p * p, x1 = cx + cosf(a) * v * f, y1 = cy + sinf(a) * v * f * .8f + 330 * s * s; light_dart(x0, y0, x1, y1, 2.6f * (1 - q * .6f), glow(mix(0xfff0d0ff, 0xd03a18ff, q), (1 - q) * .9f)); }
}
static void the_name(float t, float y, float out) {          // each letter struck in turn
  static const char N_[] = "VELSCOUR VESPER"; float size = 66, gap = 25, w = -gap; char b[2] = {0}; for (int i = 0; N_[i]; i++) { b[0] = N_[i]; w += (*b == ' ' ? 26 : textw(F_TITLE, size, b)) + gap; } float x = (SW - w) / 2, sweep = (t - shim - .95f) / .75f * (w + 500) + x - 250;
  for (int i = 0; N_[i]; i++) { b[0] = N_[i]; float lw = *b == ' ' ? 26 : textw(F_TITLE, size, b), k = seg(t, shim + (float)i * .052f, shim + .34f + (float)i * .052f), lx = x + lw / 2, d = (lx - sweep) / 90, sh = expf(-d * d), born = k * (1 - seg(t, shim + .3f + (float)i * .052f, shim + 1.0f + (float)i * .052f)); if (*b != ' ' && k > 0) { push(); fade(k * out); float z = 1 + (1 - k) * .9f; zoom(z, lx, y - 22); soft(lx - 6, y - 28, 12, 12, 6, 70, glow(0xffa850ff, born * .55f + sh * .30f)); text(F_TITLE, size, lx, y, CENTER, mix(0xe9d3a4ff, 0xffffffff, fminf(1, born + sh)), b); pop(); } x += lw + gap; }
  float r = seg(t, shim + .5f, shim + 1.5f) * out; box2(SW / 2 - 330 * r, y + 34, 660 * r, 1.6f, .8f, alpha(PALE, .85f * out), alpha(BRONZE, .85f * out));
}
static void iron(float cx, float cy, float z, float heat, float gold, float line, float a) { float s = MK * z; forged(mark(), cx - s / 2, cy - .459f * s, s, s, 0, 1, line, 260 * z, heat, gold, alpha(0xffffffff, a)); }
static void starlight(float x, float y, float k, float t) {  // the point of the V V, too bright to look at
  if (k < .01f) return; Col w = 0xfff4deff; soft(x - 2, y - 2, 4, 4, 2, 200 * k + 20, glow(0xffb060ff, .75f * k)); soft(x - 3, y - 3, 6, 6, 3, 46 * k + 6, glow(w, fminf(1, k * 1.4f))); light_line(x, y, 1150 * k, 7 + 5 * k, glow(0x9a8cffff, .8f * k)); light_line(x, y, 620 * k, 5, glow(w, k)); light_line(x, y, 5, 240 * k, glow(w, .8f * k));
  push(); turn(.6f + t * .22f, x, y); light_line(x, y, 260 * k, 4, glow(0xffd090ff, .5f * k)); light_line(x, y, 4, 260 * k, glow(0xffd090ff, .5f * k)); pop(); for (int i = 0; i < 5; i++) { static const float at[] = {.45f, .8f, 1.35f, 1.75f, 2.3f}, sz[] = {24, 60, 17, 92, 40}; static const Col c[] = {0x4a2a80ff, 0x702018ff, 0x806030ff, 0x281848ff, 0x601828ff}; float gx = x + (SW / 2 - x) * at[i] * 2.4f, gy = y + (CY + 120 - y) * at[i] * 1.5f; box(gx - sz[i], gy - sz[i], sz[i] * 2, sz[i] * 2, sz[i], glow(c[i], .30f * k * k)); }
}
static void warm(int k) {                               // each kind of drawing is done once now, under the dark: the graphics chip's driver readies it the first time, and that must not fall on the boom
  float cx = SW / 2; if (k == 2 || k == 3) { back_begin(rows, 1080, false); if (k == 2) sun(cx, CY, HOLE, 0, 1, 1); else whirl(CY, HOLE, 0, 1, 1); light_dart(0, 0, 9, 9, 2, GOLD); iron(cx, CY, 1, 1, 1, 0, 1); back_end(); film_lay(cx, CY, (Film){.width = .1f, .reach = .8f}); if (k == 3) back_keep(); }
  else if (k == 4) { iris(cx, CY, HOLE, HOLE, 40, GOLD); the_name(9, 922, 1); } else if (k == 5) { scene_draw(.5f, 1, .5f, .4f); glass(0, 0, 99, 99, 9, 0x00000080); }
}
static const char *stage; static float share_, shown_;    // what is being fetched, in words, and how much of it all is there
static bool loaded(void) {   // everything home will show is fetched here, one picture at a time, while nothing moves
  bool sc = scene_warm(), ok = sc; int n = ngames < 6 ? ngames : 6, got = 0; for (int i = 0; i < n; i++) { game_tex(&games[i]); game_face(&games[i]); got += (games[i].tried & 3) == 3; } ok &= got == n; extern bool home_warm(void); bool hm = home_warm(); share_ = (float)(sc + got + hm) / (float)(n + 2); stage = !sc ? "Painting the background" : got < n || !hm ? "Loading your games" : NULL; return ok & hm;
}
static void leave_it(void) { going = true; back_keep(); iris_t = 0; go(&HOME); }
void boot_draw(void) {
  float cx = SW / 2, cy = CY; moving = true; if (!t0) t0 = T;
  if (tf < 0) {   // the iron, and something alive in its foot
    float w = T - t0, k = seg(w, .2f, 1.6f), b = .5f + .5f * sinf(w * 2.6f - 1.2f); bool ok = loaded(); static int seen; warm(++seen); if (seen > 5 && w / (float)seen > .2f) skip = true; ok &= seen > 5; if (gfx_lame()) skip = true; if (!stage && seen <= 5) stage = "Lighting the effects"; share_ = (share_ * 4 + fminf(1, (float)seen / 5)) / 5; if (ok && skip) { box(0, 0, SW, 1080, 0, 0x000000ff); leave_it(); return; } if (ok && w > 1.9f && (sound_awake() || w > 5)) { tf = 0; t1 = T; sound(S_BOOT); }
    box(0, 0, SW, 1080, 0, 0x000000ff); soft(cx - 90, cy + 190, 180, 20, 10, 330, glow(0x70140cff, k * (.35f + .3f * b))); for (int i = 0; i < 16; i++) { float q = fmodf(w * .24f + (float)i * .137f, 1), x = cx + sinf((float)i * 7.3f) * 130 + sinf(w * 1.3f + (float)i) * 14; box(x, cy + 215 - q * 330, 3, 3, 1.5f, glow(0xff7a30ff, k * sinf(q * 3.1416f) * .6f)); } iron(cx, cy, 1, k * (.45f + .3f * b), 0, MK * (.46f - .10f * k - .05f * b), 1);
    ease(&shown_, share_, 9); float sg = 1 - seg(w, 1.45f, 1.85f) * (ok ? 1 : 0); text(F_TEXT, 34, cx, 932, CENTER, alpha(0xd8d0e4ff, sg), stage ? stage : sound_awake() ? "Ready" : "Listening for the sound"); box(cx - 160, 962, 320, 3, 1.5f, alpha(0xffffff1a, sg)); box2(cx - 160, 962, 320 * shown_, 3, 1.5f, alpha(BRONZE, sg), alpha(PALE, sg)); if (low_power() > 0) text(F_TEXT, 26, cx, 1046, CENTER, 0xf0a840ff, "Low power: the console runs slowly. It wants 5 V and 2.5 A, and a short cable"); if (tf < 0) return;
  }
  // the track's own time: ours, drawn gently to where the ear is
  float ear = sound_heard(); tf += DT; if (ear >= 0) { float d = ear - tf; if (fabsf(d) > .2f) tf = ear > 0 ? ear : 0; else tf += d * fminf(1, DT * 5); } if (tf < 0) tf = 0; float t = tf, s = t - hit, lo = beat(low, t), hi = beat(high, t); slow += (DT - slow) * .06f; if (t > .3f && slow > .024f && rows > 324) { rows -= rows > 540 ? 180 : 108; slow = .017f; }
  float wave[3] = {t, t - .33f, t - .665f}, strong[3] = {1, .5f, .3f}, shake = 13 * expf(-t * 2.4f) * lo + (s > 0 ? 11 * expf(-s * 6) : 2.5f * seg(t, 1.2f, hit)), sx = sinf(t * 61) * shake, sy = cosf(t * 53) * shake, push_ = 1 + .035f * seg(t, hit, hit + 3.2f), pull = seg(t, 1, hit);
  back_begin(rows, 1080, false); float hole = HOLE * (1 - .16f * pull * (s < 0)); if (s < 0) { float k = seg(t, .22f, 1.2f) * (1 - seg(t, hit - .05f, hit)); whirl(cy, hole, t * (1.1f + 1.5f * pull * pull), 1.55f - .85f * pull, k * (.55f + .75f * pull + .5f * hi)); } else sun(cx, cy, HOLE * push_, t, seg(s, 0, .5f) * (.95f + 1.5f * expf(-s * 3) + .35f * lo), seg(s, .3f, 1.8f));
  push(); move(sx, sy); for (int i = 0; i < 4; i++) { float q = i < 3 ? wave[i] : s, st = i < 3 ? strong[i] : .9f; if (q <= 0 || q > 1.4f) continue; float r = 1080 * (i < 3 ? 1.5f * (1 - expf(-q * 2.6f)) : 1.35f * (1 - expf(-q * 1.9f))), al = st * expf(-q * 3.2f); for (int j = 0; j < 5; j++) { float th = 2.2f + (float)(j * j) * 3.4f, o = r + th / 2; rule(cx - o, cy - o, o * 2, o * 2, o, th, glow(j ? i < 3 ? 0xff7a30ff : 0xffb060ff : 0xfff0d8ff, al * (j ? .20f : .85f))); } } if (s < 0) { shards(cx, cy, t); float b = expf(-t * 5.5f); soft(cx - 4, cy - 4, 8, 8, 4, 620 * b + 5, glow(0xffd8a0ff, b)); soft(cx - 4, cy - 4, 8, 8, 4, 210 * b + 5, glow(0xffffffff, b)); } else { zoom(push_, cx, cy); iron(cx, cy, 1, expf(-s * 1.25f), 1, -400, 1); sparks(cx, cy, s); starlight(cx + .095f * MK, cy - .32f * MK, .16f + .20f * hi + .95f * expf(-powf((t - shim) * 4.2f, 2)) + .18f * expf(-s * .8f), t); } pop(); back_end();
  Film f = {.width = .10f, .part = .010f + .02f * pull * (s < 0), .bulge = -.05f * pull * (s < 0), .light = .55f + .5f * lo * expf(-t * .8f) + (s > 0 ? .75f * expf(-s * 1.3f) + .25f * hi : .5f * pull), .reach = .85f, .t = t, .flash = .85f * expf(-t * 13) + (s > 0 ? .9f * expf(-s * 9) : 0)};
  if (s > 0) { f.ring = 1.35f * (1 - expf(-s * 1.9f)); f.force = .10f * expf(-s * 2.1f); f.width = .09f; } else { int k = wave[2] > 0 ? 2 : wave[1] > 0 ? 1 : 0; f.ring = 1.5f * (1 - expf(-wave[k] * 2.6f)); f.force = .13f * strong[k] * expf(-wave[k] * 2.3f); } film_lay(cx, cy, f);
  if (s > .28f) { push(); zoom(push_, cx, cy); iron(cx, cy, 1, expf(-s * 1.25f), 1, -400, seg(s, .28f, .6f)); starlight(cx + .095f * MK, cy - .32f * MK, .10f + .12f * hi + .8f * expf(-powf((t - shim) * 4.2f, 2)), t); pop(); } the_name(t, 922, 1); if (t > hit + 2.35f || (skip && loaded()) || T - t1 > t + 2.5f) leave_it();
}
void boot_key(int k, bool again) { (void)k; if (!again && T > .4f) skip = true; }
void boot_over(void) {                                   // through the sun
  if (iris_t < 0) return; iris_t += DT; float u = iris_t / 1.05f; if (u >= 1) { iris_t = -1; back_zoom = 1; return; } moving = true; float k = u * u * (.35f + .65f * u), z = expf(k * logf(1500 / HOLE)); if (tf < 0) { box(0, 0, SW, 1080, 0, alpha(0x000000ff, 1 - u)); return; }
  back_zoom = 1 + .55f * (1 - u) * (1 - u); box(0, 0, SW, 1080, 0, alpha(0x000000ff, 1 - seg(u, .05f, .62f))); iris(SW / 2, CY, HOLE * 1.08f * z, HOLE * 1.08f, 40 + 90 * u, glow(0xff9a48ff, .9f * (1 - u * .6f))); for (int i = 0; i < 130; i++) { float a = (float)i * 2.39996f, q = fmodf(fabsf(sinf((float)i * 12.99f)) + iris_t * 1.7f, 1), r0 = HOLE * z * (.92f + q * q * 1.5f), r1 = r0 * (1.02f + .22f * u); light_dart(SW / 2 + cosf(a) * r0, CY + sinf(a) * r0, SW / 2 + cosf(a) * r1, CY + sinf(a) * r1, 2 + 3 * u, glow(i % 3 ? 0xffb060ff : 0xc090ffff, .7f * (1 - u))); }
  float o = 1 - seg(u, 0, .42f); if (o > 0) { iron(SW / 2, CY, 1.04f * (1 + 1.5f * k * 4), .2f * u, 1, -4000, o); push(); zoom(1 + k * 1.4f, SW / 2, CY); the_name(tf + iris_t, 922, o); pop(); }
}
bool booting(void) { return iris_t >= 0; }
const Page BOOT = {boot_open, boot_draw, boot_key, NULL, -1, 0, 1, 1, 1, false, true};
