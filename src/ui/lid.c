// The case, on the screen. The console's lid is seen from above, at dusk: two crescents over a violet deck, and in a ring of
// gold an eclipse with the V upon it (art: tools/make_case_art.py, made from the case's own parts). On home the crescents stand
// close and the eclipse shows what is in hand; on every other page they draw back and leave the deck to it.
#include "ui.h"
#include <math.h>
#include <string.h>
static Tex T_[A_N]; static const char *const NAME[A_N] = {"lid.jpg", "crescent_l.png", "crescent_r.png", "ring.png", "grille.png", "v.png", "mark.png", "name.png", "e_web.png", "e_gear.png", "e_power.png"};
Tex *art(int i) { Tex *t = &T_[i]; if (!t->id && t->w >= 0) { char p[400]; *t = tex_load_full(fmts(p, sizeof p, "%s/art/case/%s", dir_share(), NAME[i])); if (!t->id) t->w = -1; } return t; }
static float apart = 0, v_at = 0;                        // how far the crescents have drawn back; the V: 1 in the ring, 0 small in the corner
Col tint_col(const float t[3], float a) { Col c = 255; for (int i = 0; i < 3; i++) c |= (Col)(fminf(1, sqrtf(t[i])) * 255) << (24 - 8 * i); return glow(c, a); }

void lid_back(float to) {                                // what lies under everything
  extern float tint_now[3]; ease(&apart, to, 7.5f); float w = SW > 1920 ? SW : 1920, h = w * 9 / 16;
  if (apart < .998f) { pic(art(A_LID), (SW - w) / 2, (1080 - h) / 2, w, h, 0, 0xffffffff); if (apart > .002f) gfx_sky(T, tint_now, apart); } else gfx_sky(T, tint_now, 1);
}
void lid_front(float off) {                              // the crescents; off: how much further back they stand, for a page that moves them itself
  float o = apart * 560 + off, cx = SW / 2; pic(art(A_LEFT), cx - 808 - o, 65, 484, 989, 0, 0xffffffff); pic(art(A_RIGHT), cx + 323 + o, 65, 484, 989, 0, 0xffffffff);
}
void lid_v(float to) { ease(&v_at, to, 6.5f); float e = v_at * v_at * (3 - 2 * v_at), s = 82 + (720 - 82) * e, x = 62 + (SW / 2 - 360 - 62) * e, y = 28 + (ECL_Y - 360 - 28) * e; pic(art(s > 200 ? A_V : A_MARK), x, y, s, s, 0, 0xffffffff); }
void lid_v_set(float v) { v_at = v; }
void lid_grille(float cx, float cy, float r, Col c) { push(); turn(T * .045f, cx, cy); float s = 720 * r / 304; pic(art(A_GRILLE), cx - s / 2, cy - s / 2, s, s, 0, c); pop(); }
void lid_ring(float cx, float cy, float k, Col c) { float s = 720 * k; pic(art(A_RING), cx - s / 2, cy - s / 2, s, s, 0, c); }

// a dark moon, all but its limb out of sight: what every slab at the side of a screen is. x: where its limb stands furthest out
void panel(float x, bool right, float in) {
  const float k = 1.46f, r = 480 * k, cy = 540; float off = (1 - in) * 1000 * (right ? 1 : -1), cx = right ? x + r + off : x - r + off; if (in < .004f) return;
  soft(cx - r, cy - r, r * 2, r * 2, r, 110, 0x000000c0); box2(cx - r + 3, cy - r, r * 2 - 6, r * 2, r - 3, 0x25123eff, 0x120825ff);
  if (right) box2(cx, cy - r, SW + 400, r * 2, 0, 0x25123eff, 0x120825ff); else box2(cx - SW - 400, cy - r, SW + 400, r * 2, 0, 0x25123eff, 0x120825ff);
  { float gx = right ? x + off + 420 : x + off - 420; soft(gx - 60, -40, 120, 120, 60, 420, glow(0x7a4ab8ff, .22f)); }
  if (right) pic(art(A_RIGHT), x + off - 40 * k, cy - 489 * k, 484 * k, 989 * k, 0, 0xffffffff); else pic(art(A_LEFT), x + off - 444 * k, cy - 489 * k, 484 * k, 989 * k, 0, 0xffffffff);
}

void face(int kind, Game *g, float cx, float cy, float r, float lit) {
  Col c = alpha(0xffffffff, lit); if (g) { Tex *t = game_face(g); if (t->id) { box(cx - r, cy - r, r * 2, r * 2, r, 0x0a0514ff); pic_fill(t, cx - r, cy - r, r * 2, r * 2, r, c); return; } }
  box(cx - r, cy - r, r * 2, r * 2, r, 0x1a0409ff); lid_grille(cx, cy, r * 1.03f, c); float q = r * .555f; box(cx - q, cy - q, q * 2, q * 2, q, 0x1c0508c0); if (!g) { float s = r * 1.16f; pic(art(kind), cx - s / 2, cy - s / 2, s, s, 0, c); } else { char a[5] = ""; size_t n = 1; while ((g->title[n] & 0xC0) == 0x80) n++; memcpy(a, g->title, n < 4 ? n : 4); gold(r * .9f, cx, cy + r * .33f, r * 2, CENTER, a); }
}
