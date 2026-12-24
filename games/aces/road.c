// The road through a land, its stops from left to right, and what waits at those that are no fight: the fire, the pedlar,
// the shrine; and what a won fight leaves behind.
#include "aces.h"
#include <stdio.h>
static const struct { const char *ic, *t, *text; } STOP[ND_N] = {[ND_FIGHT] = {"i_fight", "A fight", ""}, [ND_ELITE] = {"i_elite", "A champion", ""}, [ND_BOSS] = {"i_boss", "The lord", ""}, [ND_CAMP] = {"i_camp", "Campfire", "Whet your blade, harden yourself, or temper your armour."}, [ND_SHOP] = {"i_shop", "Pedlar", "Arms, charms, draughts and a forge."}, [ND_SHRINE] = {"i_shrine", "Wayside shrine", "A charm for the taking."}};
int stop_no(int i) { return J.r.chapter * 12 + i + 1; }
static void stop_at(int ch, int i, float *x, float *y) { static const float F[4] = {.2f, .5f, .8f, .5f}; float v = F[(i + ch) % 4] + .035f * sinf((float)i * 2.3f + (float)ch); *x = 140 + (float)i * 149; *y = 128 + (ch % 2 ? 1 - v : v) * 640; }
void top_line(const char *where) {
  char s[60]; box2(-400, 0, 2720, 62, 0, 0x0c0a08f0, 0x120e0ce0); box(-400, 61, 2720, 2, 0, 0x6a5b42ff); say(F_TITLE, 30, 40, 42, LEFT, GOLDC, where); put_in(spr("gold"), 1838, 31, 44, WHITE); fmts(s, sizeof s, "%d", J.r.gold); say(F_BOLD, 32, 1806, 42, RIGHT, GOLDC, s);
}
static float stat(const char *ic, Col c, int v, float x, float y) { char s[20]; put_in(spr("%s", ic), x + 14, y - 9, 30, c); return x + 36 + say(F_BOLD, 28, x + 34, y, LEFT, BONE, fmts(s, sizeof s, "%d", v)) + 22; }
void hero_strip(float x, float y) {
  const Run *r = &J.r; Totals t = totals(r); char s[80]; int nd = need(r); panel(x, y, 610, 212, 1); push(); figure(r->cls, x + 92, y + 196, 184, WHITE); pop(); say(F_TITLE, 31, x + 176, y + 58, LEFT, GOLDC, r->name); fmts(s, sizeof s, "Level %d", r->lvl); say(F_TEXT, 26, x + 566, y + 58, RIGHT, DIMC, s);
  fmts(s, sizeof s, "%d / %d to level %d", r->xp, nd, r->lvl + 1); bar(x + 178, y + 80, 388, 26, (float)r->xp / (float)nd, 0, 2, s); float q = stat("i_heart", BAD, t.max, x + 176, y + 150); q = stat("e0", BONE, t.atk, q, y + 150); if (t.armor) q = stat("i_shield", ICE, t.armor, q, y + 150); stat("i_flask", 0xe0564aff, r->potions, q, y + 150); prompt(x + 172, y + 180, B_X, "Kit", true);
}

// ---- the land: ground, pools and woods scattered clear of the road, and the road itself through every stop ----
static float path_[240][2]; static int npath;
static bool clear_of(float x, float y, float r) { for (int i = 0; i < npath; i++) { float dx = path_[i][0] - x, dy = path_[i][1] - y; if (dx * dx + dy * dy < r * r) return false; } return true; }
static void disc(float x, float y, float r, Col c) { box(x - r, y - r, r * 2, r * 2, r, c); }
static void g_road(void) {
  const Run *r = &J.r; const Chapter *c = &CHAPTERS[r->chapter]; Col c0 = c->land[0] << 8 | 255, c1 = c->land[1] << 8 | 255, c2 = c->land[2] << 8 | 255, c3 = c->land[3] << 8 | 255; Rng R = {(uint32_t)(r->seed + r->chapter * 131)}; float off = (SW - 1920) / 2;
  box2(0, 0, SW, 1080, 0, mix(c0, c1, .55f), mix(c1, BLACK, .25f)); fx_cell(C_GLOW, SW / 2, 430, SW * .62f, 640, 0, alpha(c0, .8f)); for (int i = 0; i < 90; i++) { float x = (float)rnd(&R) * SW, y = (float)rnd(&R) * 1000, s = 60 + (float)rnd(&R) * 190; fx_cell(C_PUFF0 + i % 4, x, y, s * 1.5f, s, (float)rnd(&R) * 6, alpha(i % 3 ? mix(c1, BLACK, .35f) : mix(c0, 0xfff0c0ff, .25f), .16f)); }
  for (int i = 0; i < 1500; i++) { float x = (float)rnd(&R) * SW, y = (float)rnd(&R) * 1080, s = 1.4f + (float)rnd(&R) * 2; box(x, y, s * 2.4f, s, 0, alpha(i & 1 ? 0x000000ff : mix(c0, WHITE, .4f), .16f)); }
  if (SW < 1920) { float k = SW / 1920; move(0, (1080 - 1080 * k) / 2); zoom(k, 0, 0); } else move(off, 0); npath = 0; float P[14][2]; for (int i = 0; i < 12; i++) stop_at(r->chapter, i, &P[i + 1][0], &P[i + 1][1]); P[0][0] = -160 - off; P[0][1] = P[1][1] + (P[1][1] > 450 ? -120 : 120); P[13][0] = 2080 + off; P[13][1] = P[12][1] + (P[12][1] > 450 ? -90 : 90);
  for (int i = 0; i < 13; i++) { const float *p0 = P[i ? i - 1 : 0], *p1 = P[i], *p2 = P[i + 1], *p3 = P[i < 12 ? i + 2 : 13]; for (int j = 0; j < 18; j++) { float t = (float)j / 18, u = 1 - t; for (int k = 0; k < 2; k++) { float b1 = p1[k] + (p2[k] - p0[k]) / 6, b2 = p2[k] - (p3[k] - p1[k]) / 6; path_[npath][k] = u * u * u * p1[k] + 3 * u * u * t * b1 + 3 * u * t * t * b2 + t * t * t * p2[k]; } npath++; } }
  for (int n = 0, tries = 0; n < 4 && tries < 300; tries++) { float x = (float)rnd(&R) * 1920, y = 90 + (float)rnd(&R) * 700, rx = 60 + (float)rnd(&R) * 60, ry = rx * (.5f + (float)rnd(&R) * .25f); if (!clear_of(x, y, rx + 74)) continue; n++; push(); squash(1, ry / rx, x, y); disc(x, y, rx + 14, mix(c1, BLACK, .25f)); disc(x, y, rx + 6, mix(c2, c1, .5f)); disc(x, y, rx, mix(c3, c1, .62f)); disc(x, y - 4, rx * .84f, mix(c3, c1, .35f)); fx_cell(C_GLOW, x - rx * .3f, y - rx * .35f, rx * .6f, rx * .42f, 0, glow(mix(c3, WHITE, .5f), .55f)); pop(); }
  Col mud = mix(c2, BLACK, .72f), way = mix(c2, BLACK, .12f); for (int l = 0; l < 4; l++) for (int i = 0; i < npath; i++) for (int j = 0; j < 3; j++) { float t = (float)j / 3, *a = path_[i], *b = path_[i + 1 < npath ? i + 1 : i], x = lerp(a[0], b[0], t), y = lerp(a[1], b[1], t), w = 1 + .1f * sinf((float)(i * 3 + j) * .7f); if (l == 0) disc(x, y + 7, 38 * w, mix(c1, BLACK, .6f)); else if (l == 1) disc(x, y, 34 * w, mud); else if (l == 2) disc(x, y - 1, 30 * w, way); else if (j == 0) disc(x + 9 * sinf((float)i * 5), y - 8 + 9 * cosf((float)i * 3), 12, mix(way, WHITE, .13f)); }
  for (int i = 2; i < npath - 1; i += 2) for (int s = -1; s < 2; s += 2) { float dx = path_[i + 1][0] - path_[i][0], dy = path_[i + 1][1] - path_[i][1], l = sqrtf(dx * dx + dy * dy) + .01f, nx = -dy / l * 11 * (float)s, ny = dx / l * 11 * (float)s; fx_line(path_[i][0] + nx, path_[i][1] + ny, path_[i + 1][0] + nx, path_[i + 1][1] + ny, 2.4f, false, alpha(BLACK, .2f), alpha(BLACK, .2f)); }   // ruts
  static float tr[190][3]; int n = 0; for (int tries = 0; n < 190 && tries < 2600; tries++) { float x = -off - 40 + (float)rnd(&R) * (2000 + off * 2), y = 66 + (float)rnd(&R) * 960, s = 24 + (float)rnd(&R) * 30; if (clear_of(x, y, s + 56)) { tr[n][0] = x; tr[n][1] = y; tr[n++][2] = s; } }
  for (int i = 1; i < n; i++) for (int j = i; j && tr[j][1] < tr[j - 1][1]; j--) for (int k = 0; k < 3; k++) { float t = tr[j][k]; tr[j][k] = tr[j - 1][k]; tr[j - 1][k] = t; }
  for (int i = 0; i < n; i++) { float x = tr[i][0], y = tr[i][1], s = tr[i][2], h = (float)rnd(&R); fx_cell(C_GLOW, x + 6, y + s * .62f, s * 1.5f, s * .85f, 0, alpha(BLACK, .75f)); Col leaf = mix(mix(c0, c1, .2f + .6f * h), WHITE, .16f); fx_cell(C_BALL, x, y, s, s * .94f, 0, leaf); for (int k = 0; k < 5; k++) { float a = (float)rnd(&R) * 6.3f, d = s * (.25f + .4f * (float)rnd(&R)); fx_cell(C_BALL, x + cosf(a) * d, y + sinf(a) * d - s * .12f, s * .46f, s * .42f, 0, mix(leaf, k & 1 ? c0 : BLACK, .16f)); } }
  if (SW >= 1920) { move(-off, 0); shade_edges(.42f); }
}

// ---- the map ----
static int cur; static float hx, hy, land_t; static bool landing;
static void row_stats(const Foe *f, float x, float y) { x = stat("i_heart", BAD, f->hp, x, y); x = stat("e0", BONE, f->atk, x, y); if (f->armor) x = stat("i_shield", ICE, f->armor, x, y); x += 6; x += chip(x, y - 25, STYLES[f->style].name, 1) + 10; for (int i = 0; i < f->ntraits; i++) x += chip(x, y - 25, TRAITS[f->traits[i]].name, 0) + 10; }
static void d_road(void) {
  const Run *r = &J.r; const Chapter *c = &CHAPTERS[r->chapter]; int next = r->row + 1; char s[300], w[80]; if (T > land_t) { land_t = T + .7f; air(r->chapter == 4 ? 0 : 1, 0, 100, 1920, 700); }
  for (int i = 0; i < 12; i++) {
    const Node *n = &r->map[i]; float x, y; stop_at(r->chapter, i, &x, &y); bool past = i < next, nowd = i == next, on = i == cur; float z = n->type == ND_BOSS ? 138 : n->type == ND_ELITE ? 112 : 94; fx_cell(C_GLOW, x, y + z * .4f, z * .72f, z * .3f, 0, 0x000000c0);
    if (nowd) { float p = .5f + .5f * sinf(T * 3); fx_cell(C_GLOW, x, y, z * 1.15f, z * 1.15f, 0, glow(0xffa040ff, .35f + .3f * p)); moving = true; } if (on) { fx_cell(C_RING, x, y, z * (.74f + .02f * sinf(T * 5)), z * (.74f + .02f * sinf(T * 5)), 0, glow(GOLDC, .95f)); }
    put_in(spr(nowd || on ? "boss_on" : "boss"), x, y, z, past ? 0x8a8684ff : WHITE); Col ic = past ? 0x6f6757ff : nowd ? 0xfff0c8ff : 0xd8c49aff; if (n->type <= ND_BOSS) { fmts(s, sizeof s, "%d", stop_no(i)); say(F_TITLE, z * .34f, x, y + z * .12f, CENTER, ic, s); if (n->type != ND_FIGHT) put_in(spr("%s", STOP[n->type].ic), x, y - z * .56f, z * .36f, past ? 0x6f6757ff : n->type == ND_BOSS ? 0xff6a50ff : AMBER); } else put_in(spr("%s", STOP[n->type].ic), x, y, z * .46f, past ? 0x6f6757ff : AMBER); if (n->stars) stars(x, y + z * .62f, 24, n->stars); }
  float gx, gy; stop_at(r->chapter, next > 11 ? 11 : next, &gx, &gy); ease(&hx, gx, 6); ease(&hy, gy, 6); float side = gx > 1700 ? -78 : 78; figure(r->cls, hx + side, hy + 42 - fabsf(sinf((hx - gx) * .05f)) * 14, 134, WHITE);
  fmts(w, sizeof w, "%s · %s", ((const char *const[]){"I", "II", "III", "IV", "V"})[r->chapter], c->name); top_line(w); hero_strip(36, 844);
  const Node *n = &r->map[cur]; panel(664, 844, 1220, 212, 1); float x = 706; if (n->type <= ND_BOSS) {
    const Foe *f = &n->foe; const Style *y = &STYLES[f->style]; const Tex *t = foe_pic(f->beast); float k = fminf(210.f / (float)t->w, 176.f / (float)t->h); pic(t, 790 - (float)t->w * k / 2, 1036 - (float)t->h * k, (float)t->w * k, (float)t->h * k, 0, WHITE); x = 912; fmts(s, sizeof s, "%d · %s", stop_no(cur), BEASTS[f->beast].name); say(F_TITLE, 32, x, 898, LEFT, f->kind == ND_BOSS ? 0xff8a70ff : f->kind == ND_ELITE ? AMBER : GOLDC, s); row_stats(f, x, 942); rich(24, x, 980, 690, 30, PARCH, y->plan, true);
    int q = 0; *s = 0; for (int i = 0; i < y->nskills; i++) q += snprintf(s + q, sizeof s - (size_t)q, "%s*%s*", i ? ", " : "", FOE_SKILLS[y->skills[i]].name); q += snprintf(s + q, sizeof s - (size_t)q, " ~every %d turns~", y->every); if (n->falls) snprintf(s + q, sizeof s - (size_t)q, " · bruised %d%%", (int)roundf((1 - (float)f->max / (float)(f->max0 ? f->max0 : f->max)) * 100)); rich(24, x, 1036, 690, 30, PARCH, s, true);
  } else { put_in(spr("boss_on"), 790, 950, 150, WHITE); put_in(spr("%s", STOP[n->type].ic), 790, 950, 70, AMBER); x = 912; fmts(s, sizeof s, "%d · %s", stop_no(cur), STOP[n->type].t); say(F_TITLE, 34, x, 926, LEFT, GOLDC, s); rich(27, x, 972, 640, 34, PARCH, STOP[n->type].text, true); }
  if (cur == next) { button_at(1626, 896, 226, 84, n->type <= ND_BOSS ? "Fight" : "Enter", true, false, false); prompt(1656, 1016, B_A, "", true); say(F_TEXT, 24, 1700, 1024, LEFT, DIMC, n->type <= ND_BOSS ? "to begin" : "to go in"); } else if (cur < next) { if (n->stars) stars(1740, 946, 40, n->stars); else say(F_TEXT, 27, 1740, 956, CENTER, DIMC, "Behind you"); } else say(F_TEXT, 27, 1740, 956, CENTER, DIMC, "Ahead");
}
static float card_t;
static void chapter(void) {
  const Run *r = &J.r; float q = T - card_t; if (q > 3 || !landing) return; moving = true; push(); fade(clampf(q * 3, 0, 1) * clampf((2.9f - q) * 3, 0, 1)); box2(-400, 300, 2720, 340, 0, 0x000000d8, 0x000000d8); box(-400, 300, 2720, 2, 0, GOLDC); box(-400, 638, 2720, 2, 0, GOLDC); char s[60]; fmts(s, sizeof s, "Chapter %d of 5", r->chapter + 1); say(F_TEXT, 32, 960, 372, CENTER, DIMC, s); heading(CHAPTERS[r->chapter].name, 960, 470, 88, 860); say(F_TEXT, 36, 960, 576, CENTER, PARCH, CHAPTERS[r->chapter].sub); pop();
}
int road(bool intro) {
  const Run *r = &J.r; music(r->chapter >= 3 ? "deep" : "road"); int next = r->row + 1; cur = next > 11 ? 11 : next; float x, y; stop_at(r->chapter, cur ? cur - 1 : 0, &x, &y); if (!intro && fabsf(hx - x) > 400) { stop_at(r->chapter, cur, &hx, &hy); } else if (intro) { hx = x - 120; hy = y; } landing = intro; card_t = T; scene(d_road, chapter, g_road); if (intro) sfx("bell", 1, 1);
  if (intro && !r->chapter) { wait_ms(2600 / pace()); help_once(); }
  for (;;) { frame(); if (landing && (hit(B_B) || T - card_t > 3)) landing = false; int s = (hit(B_RIGHT) | hit(B_RB)) - (hit(B_LEFT) | hit(B_LB)); if (s && cur + s >= 0 && cur + s < 12) { cur += s; sfx("ui_click", .6f, 1.1f); } if (hit(B_X)) kit(); if (hit(B_UP) | hit(B_DOWN)) { }
    if (hit(B_A)) { landing = false; sfx("ui_click", 1, 1); if (cur != next) { cur = next; continue; } if (J.at != next) memset(&J.stop, 0, sizeof J.stop); J.at = next; return GO_ENTER; } }
}

// ---- a new charm where three are worn ----
static bool acquire(int it) {
  Run *r = &J.r; int rep = -1; if (ITEMS[it].slot == CHARM && r->ncharms >= 3) { char s[160]; fmts(s, sizeof s, "Which one makes way for *%s*?", ITEMS[it].name); Dlg d = {.title = "Three charms worn", .body = s, .o = {{r->charms[0], 0, 0, "Replace", 0, 0}, {r->charms[1], 0, 0, "Replace", 0, 0}, {r->charms[2], 0, 0, "Replace", 0, 0}, {-1, "Never mind", 0, 0, 0, 0}}, .n = 4, .cancel = 3, .w = 1180}; rep = ask(&d); if (rep > 2) return false; }
  take(r, it, rep); sfx("equip", 1, 1); return true;
}

// ---- the fire ----
static int kc; static Opt ko[3];
static void g_fire(void) { wall(J.r.chapter, 0x090706d0); fx_cell(C_GLOW, SW / 2 - 360, 700, 900, 620, 0, glow(0xb0561cff, .75f)); shade_edges(.7f); }
static void d_fire(void) {
  fx_cell(C_GLOW, 600, 640, 420 + 14 * sinf(T * 9), 330, 0, glow(0xff8a30ff, .4f + .05f * sinf(T * 13))); fx_cell(C_GLOW, 600, 742, 260, 40, 0, 0x000000d0); for (int i = 0; i < 9; i++) { float a = (float)i * 2 * PI / 9; fx_cell(C_BALL, 600 + cosf(a) * 176, 742 + sinf(a) * 34, 32, 24, 0, mix(0x6a6058ff, 0xc07a40ff, .35f + .2f * sinf(a))); } for (int i = -1; i < 2; i++) fx_line(600 - 110 * (float)(i ? i : 1), 748, 600 + 86 * (float)(i ? i : 1), 700 + 20 * fabsf((float)i), 15, false, 0x3a2412ff, 0x6a3a18ff); fx_fire(600, 716, 78);
  figure(J.r.cls, 300, 812, 420, 0xffe0c0ff); top_line("Campfire"); hero_strip(36, 844); panel(980, 200, 860, 640, 2); heading("Campfire", 1410, 286, 46, 560); rich(28, 1036, 356, 750, 37, PARCH, "The fire is small and the dark is wide. There is time for one thing before it burns down.", true); for (int i = 0; i < 3; i++) item_row(-1, 1026, 450 + (float)i * 118, 768, 104, i == kc, ko[i].off, ko[i].t, ko[i].sub, NULL); prompt(1330, 896, B_A, "Choose", true);
}
int camp(void) {
  Run *r = &J.r; bool full = r->potions >= MAX_POTIONS; kc = 0; ko[0] = (Opt){-1, "Whet the blade", "*+1 Attack*, for good.", 0, 0, 0}; ko[1] = (Opt){-1, "Harden yourself", "*+8 Life*, for good.", 0, 0, 0}; ko[2] = !r->temper ? (Opt){-1, "Temper armour", "*+1 Armour*, for good. ~Armour is tempered once a journey.~", 0, 0, 0} : (Opt){-1, "Brew a Red Draught", full ? "Your belt is full." : "It mends 35% of your life in a fight.", 0, full, 0}; music("camp"); save(); scene(d_fire, NULL, g_fire);
  for (;;) { frame(); int s = hit(B_DOWN) - hit(B_UP); if (s) { int c = kc + s; if (c >= 0 && c < 3 && !ko[c].off) { kc = c; sfx("ui_click", .5f, 1.2f); } } if (hit(B_X)) kit(); if (!hit(B_A)) continue; const char *t = "+1 Attack"; if (kc == 0) { hone(r); sfx("equip", 1, 1); } else if (kc == 1) { toughen(r); sfx("heal", 1, 1); t = "+8 Life"; } else if (!r->temper) { temper(r); sfx("equip", 1, 1); t = "+1 Armour"; } else { r->potions++; sfx("potion", 1, 1); t = "A Red Draught"; } toast("%s", t); wait_ms(700); return GO_LEAVE; }
}

// ---- the pedlar ----
static int sc; static Opt so[12]; static int sn; static char sr[12][24];
static void g_shop(void) { wall(J.r.chapter, 0x0a0807b8); fx_cell(C_GLOW, SW / 2 - 600, 420, 700, 620, 0, glow(0x9a6a34ff, .7f)); shade_edges(.7f); }
static void d_shop(void) {
  const Stop *s = &J.stop; const Spr *p = spr(s->sold ? "pedlar0" : fmodf(T, 9) > 7 ? "pedlar2" : "pedlar1"); if (s->sold) p = spr("pedlar2"); else p = spr(fmodf(T, 11) < 8 ? "pedlar0" : "pedlar1"); fx_cell(C_GLOW, 330, 806, 190, 30, 0, 0x000000d0); float br = 1 + .006f * sinf(T * 1.7f), h = (float)p->h * 1.62f; push(); squash(1, br, 330, 808); put(p, 330 - (float)p->w * .81f, 808 - h, (float)p->w * 1.62f, h, WHITE); pop();
  nine("paper", 60, 36, 96, 612, 132, 40, WHITE); rich(27, 82, 152, 520, 34, 0x3a2a18ff, s->sold ? "A fine choice. It will outlive you, with luck." : "Steel, charms, a draught for the road. Coin first, traveller.", true); top_line("The Pedlar"); hero_strip(36, 844);
  float rh = fminf(100, 900.f / (float)sn); panel(676, 84, 1208, (float)sn * rh + 50, 2); for (int i = 0; i < sn; i++) item_row(so[i].it, 716, 110 + (float)i * rh, 1128, rh - 8, i == sc, so[i].off, so[i].t, so[i].sub, so[i].right); float px = prompt(720, 1050, B_A, "Buy", true); px = prompt(px, 1050, B_B, "To the road", true); (void)px;
}
static int price(int it) { return ITEMS[it].price; } static int reroll(void) { return 15 + 15 * J.stop.rolls; }
static void wares(void) {
  Run *r = &J.r; Stop *s = &J.stop; sn = 0; static char forgea[60], forgeb[60], pot[90];
#define R_(...) fmts(sr[sn], sizeof sr[sn], __VA_ARGS__)
  for (int i = 0; i < s->stock.n; i++) { int it = s->stock.items[i]; bool gone = s->sold >> i & 1; so[sn] = (Opt){it, 0, 0, gone ? R_("Sold") : R_("%d g", price(it)), gone || r->gold < price(it), 0}; sn++; }
  fmts(forgea, sizeof forgea, "%s", s->forged ? "The coals are spent for this visit." : "*+1 Attack*. ~Once a visit.~"); fmts(forgeb, sizeof forgeb, "%s", s->forged ? "The coals are spent for this visit." : "*+8 Life*. ~Once a visit.~"); fmts(pot, sizeof pot, "Mends 35%% of your life in a fight. You carry %d of 3.", r->potions);
  for (int i = 0; i < 2; i++) { so[sn] = (Opt){-1, i ? "The Forge: harden yourself" : "The Forge: hone your blade", i ? forgeb : forgea, R_("%d g", s->stock.forge), s->forged || r->gold < s->stock.forge, 0}; sn++; } bool full = r->potions >= MAX_POTIONS;
  so[sn] = (Opt){-1, "Red Draught", pot, full ? R_("Belt full") : R_("%d g", s->stock.potion), full || r->gold < s->stock.potion, 0}; sn++; so[sn] = (Opt){-1, "Fresh wares", "He opens another pack.", R_("%d g", reroll()), r->gold < reroll(), 0}; sn++; so[sn] = (Opt){-1, "To the road", NULL, 0, 0, 0}; sn++;
}
int shop(void) {
  Run *r = &J.r; Stop *s = &J.stop; if (!s->stocked) { s->stock = shop_stock(r); s->stocked = true; } sc = 0; wares(); while (sc < sn - 1 && so[sc].off) sc++; music("camp"); save(); scene(d_shop, NULL, g_shop);
  for (;;) { frame(); int d = hit(B_DOWN) - hit(B_UP); if (d && sc + d >= 0 && sc + d < sn) { sc += d; sfx("ui_click", .5f, 1.2f); } if (hit(B_X)) kit(); if (hit(B_B)) return GO_LEAVE; if (!hit(B_A)) continue; int k = sc - s->stock.n; if (so[sc].off) { sfx("ui_close", .8f, .8f); if (r->gold < 400 && k < 2) toast(k < 0 && s->sold >> sc & 1 ? "Sold" : k >= 0 && s->forged ? "The coals are spent" : "Not enough gold"); continue; }
    if (k < 0) { int it = s->stock.items[sc]; if (acquire(it)) { r->gold -= price(it); s->sold |= 1u << sc; sfx("coin", 1, 1); } } else if (k < 2) { r->gold -= s->stock.forge; s->forged = true; forge(r, k == 0); sfx("equip", 1, 1); toast(k ? "+8 Life" : "+1 Attack"); } else if (k == 2) { r->gold -= s->stock.potion; r->potions++; sfx("coin", 1, 1); } else if (k == 3) { r->gold -= reroll(); s->rolls++; Stock f = shop_stock(r); f.potion = s->stock.potion; f.forge = s->stock.forge; s->stock = f; s->sold = 0; sfx("ui_open", 1, 1); } else return GO_LEAVE;
    save(); wares(); if (sc >= sn) sc = sn - 1; }
}

// ---- the shrine, and the spoils of a fight ----
static void h_chest(float cx, float y) { fx_cell(C_GLOW, cx, y + 60, 200, 110, 0, glow(0xd0902eff, .5f + .08f * sinf(T * 3))); put_in(spr("chest_open"), cx, y + 62, 150, WHITE); }
static void g_shrine(void) { wall(J.r.chapter, 0x090807c0); fx_cell(C_GLOW, SW / 2, 500, 900, 600, 0, glow(0x5a6a8aff, .5f)); shade_edges(.8f); }
static void d_shrine(void) { static float t; if (T > t) { t = T + .4f; air(1, 300, 200, 1320, 800); } top_line("Wayside shrine"); }
int shrine(void) {
  Run *r = &J.r; Stop *s = &J.stop; if (!s->picked) { Rng R = {(uint32_t)(r->seed + r->n++ * 31)}; s->npicks = offers(r, &R, 3, 0, 1 << CHARM, false, s->picks); s->picked = true; } music("camp"); save(); scene(d_shrine, NULL, g_shrine);
  for (;;) { Dlg d = {.title = "A wayside shrine", .body = "Three offerings lie in a chest by the stone, left by travellers who did not come back for them. Take one.", .head = h_chest, .headh = 140, .cancel = -1, .w = 1240}; for (int i = 0; i < s->npicks; i++) d.o[d.n++] = (Opt){s->picks[i], 0, 0, "Take", 0, 0}; d.o[d.n++] = (Opt){-1, "20 gold instead", 0, 0, 0, 0}; int k = ask(&d); if (k < s->npicks) { if (!acquire(s->picks[k])) continue; } else { r->gold += 20; sfx("coin", 1, 1); } return GO_LEAVE; }
}
static void d_aside(void) { d_shrine(); top_line("By the roadside"); } void aside(void) { scene(d_aside, NULL, g_shrine); }      // spoils come back to from the title: there is no table to stand before
static void h_spoils(float cx, float y) {
  const Spoils *s = &J.sp; char t[80]; fx_cell(C_GLOW, cx, y + 66, 260, 130, 0, glow(0xe0a03aff, .55f + .08f * sinf(T * 3))); put_in(spr(s->npicks > 0 ? "chest_rare_open" : "chest_open"), cx - (s->potion ? 310 : 230), y + 70, 160, WHITE); stars(cx + 40, y + 36, 62, s->stars); fmts(t, sizeof t, "+ %d gold%s", s->gold, s->potion ? "  ·  a Red Draught" : ""); say(F_BOLD, 38, cx + 40, y + 122, CENTER, GOLDC, t); moving = true;
}
int spoils(void) {
  Run *r = &J.r; Spoils *s = &J.sp; sfx(s->ups ? "levelup" : "loot", 1, 1); char b[600]; int n = 0; *b = 0;
  if (s->full_belt) n += snprintf(b + n, sizeof b - (size_t)n, "~Your belt holds 3 draughts; the spare one is sold.~\n"); if (s->capped) n += snprintf(b + n, sizeof b - (size_t)n, "~You fell here once: two stars at most.~\n"); for (int i = 0; i < s->ups; i++) { int l = r->lvl - s->ups + 1 + i; n += snprintf(b + n, sizeof b - (size_t)n, "*Level %d.* +6 Life%s.\n", l, l % 2 ? ", +1 Attack" : ""); }
  if (s->npicks > 0 && !J.taken) n += snprintf(b + n, sizeof b - (size_t)n, "%s Take one:", s->fine ? "Three stars: *the finer spoils*." : "Among the spoils."); while (n > 0 && b[n - 1] == '\n') b[--n] = 0;
  for (;;) { Dlg d = {.title = "Victory", .body = n ? b : NULL, .head = h_spoils, .headh = 156, .cancel = -1, .w = s->npicks > 0 ? 1240 : 900}; bool pick = s->npicks > 0 && !J.taken; if (pick) for (int i = 0; i < s->npicks; i++) d.o[d.n++] = (Opt){s->picks[i], 0, 0, "Take", 0, 0}; d.o[d.n++] = (Opt){-1, pick ? "Take nothing" : "Onward", 0, 0, 0, 0}; int k = ask(&d); if (pick && k < s->npicks && !acquire(s->picks[k])) continue; J.taken = true; return GO_LEAVE; }
}
