// What stands on home, and the folder of the ports: the games of other makers that run here by themselves (Game.port) lie in one tile of home, right after the owner's own games, and on a page of
// their own behind it, the last played first. Settings, Screen, "The ports in a folder of their own" (`ports_folder=off`) lays them out on home again.
#define _GNU_SOURCE
#include "ui.h"
#include <math.h>
#include <string.h>

Game *home[SHELF + 1]; int nhome; extern bool own_first; static Game box_ = {.id = "/ports", .title = "Ports", .tint = {.20f, .10f, .36f}, .tried = 15}; static Game *in[GAMES]; static int nin, sel;      // (no game can be called that: an id has no slash)
bool is_folder(const Game *g) { return g == &box_; }
void home_list(void) {
  char on[104]; snprintf(on, sizeof on, "%s", sel < nin ? in[sel]->id : ""); bool folder = strcmp(kv_get(&set, "ports_folder", "on"), "off"); nhome = nin = 0; long long top = -1; for (int i = 0; i < ngames; i++) if (games[i].port) { in[nin++] = &games[i]; if (games[i].played > top) top = games[i].played; }
  bool laid = !folder || !nin; for (int i = 0; i < ngames && nhome < SHELF; i++) { Game *g = &games[i]; if (folder && g->port) continue; if (!laid && (own_first ? !g->own : g->played <= top)) { home[nhome++] = &box_; laid = true; } if (nhome < SHELF) home[nhome++] = g; } if (!laid) home[nhome++] = &box_;
  snprintf(box_.line, sizeof box_.line, nin == 1 ? "1 game by others, free and at home on this console" : "%d games by others, free and at home on this console", nin); for (int i = 0; *on && i < nin; i++) if (!strcmp(in[i]->id, on)) sel = i; if (sel > nin) sel = nin;
}
bool home_is(const char *id, int *at) { for (int i = 0; i < nhome; i++) if (!strcmp(home[i]->id, id)) { *at = i; return true; } for (int i = 0; i < nin; i++) if (!strcmp(in[i]->id, id)) for (int k = 0; k < nhome; k++) if (is_folder(home[k])) *at = k; return false; }
const Page *page_of(const char *id) { int at = -1; if (roms_for(id)) return &ROMS; return !home_is(id, &at) && at >= 0 ? &PORTS : &HOME; }

// ---- its tile: the games' own faces in two rows, which go by while it is in hand ----
void folder_tile(float x, float y, float w, float h, float r, float wide) {
  for (int i = 2; i; i--) { float d = (float)i * 9, k = (float)i * 13; box2(x + k, y - d, w - k * 2, 60, r, alpha(0x3a2658ff, i == 1 ? .95f : .6f), 0x1a1028ff); rule(x + k, y - d, w - k * 2, 60, r, 1.1f, 0xffffff24); }      // (more of them behind it)
  box2(x, y, w, h, r, 0x2a1a42ff, 0x0f0919ff); const float c = 114, p = 15, step = c + p; static float drift, pace; ease(&pace, wide > .5f && !calm() && nin > 8 ? 1 : 0, 2.5f); if (wide > .5f && pace > .001f) { drift += pace * 26 * DT; moving = true; } else if (wide < .5f && drift != 0) { float whole = ceilf(drift / step - .02f) * step; ease(&drift, whole, 6); } int n = nin < 16 ? nin : 16, cols = (n + 1) / 2; if (cols < 1) return; if (nin <= 8) drift = 0;
  clip(x + 1, y, w - 2, h); for (int k = 0; k <= (int)(w / step) + 1; k++) { int col = k + (int)floorf(drift / step); if (nin <= 8 && col >= cols) break; float cx = x + p + (float)col * step - drift; for (int row_ = 0; row_ < 2; row_++) { int g = (col % cols) * 2 + row_; if (g >= n) continue; float cy = y + p + (float)row_ * step; soft(cx, cy + 5, c, c, 14, 16, 0x00000090); Tex *t = game_face(in[g]); if (t->id) pic_fill(t, cx, cy, c, c, 14, 0xffffffff); else box(cx, cy, c, c, 14, 0x140e18ff); rule(cx, cy, c, c, 14, 1, 0xffffff22); } } unclip();
  float a = 1 - fminf(1, fmaxf(0, wide) * 1.4f); if (a > .01f) { push(); fade(a); box2(x, y + h - 120, w, 120, r, 0x00000000, 0x000000d0); for (int i = 0; i < 4; i++) box(x + 22 + (float)(i & 1) * 15, y + h - 50 + (float)(i >> 1) * 15, 12, 12, 3, GOLD); text(F_BOLD, 26, x + 66, y + h - 28, LEFT, IVORY, "Ports"); pop(); }
}

// ---- the page ----
enum { COLS = 5 }; static float ly, name_in, back = 1; static Spr lp[GAMES + 1]; static const char *came; static char came_[104];
#define W ((SW - 192 - 26 * (COLS - 1)) / COLS)
#define H 186.0f
#define Y0 330.0f
static void ports_open(void) {
  games_load(); extern const char *just_played(void); const char *l = just_played(); int at; if (l && !home_is(l, &at)) for (int i = 0; i < nin; i++) if (!strcmp(in[i]->id, l)) { sel = i; Game *g = in[i]; if (!g->tex.id && *g->cover) { g->tex = tex_load(g->cover); g->tried |= 5; } snprintf(came_, sizeof came_, "%s", l); came = came_; back = 0; }
  for (int i = 0; i <= nin; i++) lp[i].v = i == sel; ly = 1e6f; name_in = 0;
}
static void ports_draw(void) {
  int n = nin + 1; if (sel >= n) sel = n - 1; Game *g = sel < nin ? in[sel] : NULL; float lk = light_of(g ? &g->tex : NULL); topbar("Ports"); static int was = -1; if (was != sel) { was = sel; name_in = 0; } ease(&name_in, 1, 9); if (g) scene_set(scene_find(kv_get(&set, "background", "castle")), g); scene_cam((float)(sel % COLS) * 24, (float)(sel / COLS) * -14);
  char by[260]; if (g && *g->by) snprintf(by, sizeof by, "%s   \xc2\xb7   %s", g->by, g->line); else snprintf(by, sizeof by, "%s", g ? g->line : "Free ones, to be fetched"); push(); fade(name_in); move((1 - name_in) * 30, 0); name_in_(F_TITLE, 78, 93, 226, 1400, page_t, g ? g->title : "More games"); text_fit(F_TEXT, 28, 97, 274, SW - 500, LEFT, 0xf3eef0d8, by); pop(); { char t[40]; text(F_TEXT, 26, SW - 96, 274, RIGHT, FAINT, fmts(t, sizeof t, nin == 1 ? "1 game" : "%d games", nin)); }
  float pitch = H + 26, to = (float)(sel / COLS) * pitch - pitch, all = (float)((n + COLS - 1) / COLS) * pitch - 660; if (to > all) to = all; if (to < 0) to = 0; if (ly > 9e5f) ly = to; ease(&ly, to, 12); static int nh = 0; float bx = 0, by_ = 0; clip(-300, Y0 - 34, SW + 600, 1080 - (Y0 - 34) - 92); push(); move(0, Y0 - ly); nh = n;
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < nh; i++) { bool s = i == sel; if (s != pass) continue; float p = spr(&lp[i], s, 420, .62f), x = 96 + (float)(i % COLS) * (W + 26), y = (float)(i / COLS) * pitch, q = page_t < .9f ? fminf(1, fmaxf(0, (page_t - .04f * (float)(i % COLS + i / COLS)) / .34f)) : 1; if (y - ly > 760 || y - ly < -260 || q <= 0) continue; Game *o = i < nin ? in[i] : NULL;
      float pk = p < 0 ? 0 : p > 1 ? 1 : p; push(); fade(q); move(0, (1 - q) * (1 - q) * 60); zoom(1 + .06f * p, x + W / 2, y + H / 2); soft(x, y + 12 + 12 * pk, W, H, 14, 38 + 30 * pk, alpha(0x000000ff, .66f + .16f * pk)); if (p > .02f) soft(x, y, W, H, 14, 84, glow(o ? tint_col(o->tint, 1) : 0xa04028ff, (.85f - .35f * lk) * fminf(1, p))); if (s && o) wash(x, y, W, H, 14, 170, 1.15f * lk * pk); if (o) draw_cover(o, x, y, W, H, 14, 0xffffffff); else { glass(x, y, W, H, 14, 0x0e0918a8); box2(x, y, W, H, 14, 0xffffff18, 0xffffff06); icon(I_PLUS, x + W / 2 - 34, y + H / 2 - 52, 68, s ? PALE : DIM); text(F_TEXT, 26, x + W / 2, y + H - 34, CENTER, s ? IVORY : DIM, "More games"); }      // (the game in hand throws its own colours round itself, and its shadow falls further)
      rule(x, y, W, H, 14, 1.2f, 0xffffff26); if (p > .02f) rule2(x - 5, y - 5, W + 10, H + 10, 19, 4, alpha(PALE, fminf(1, p)), alpha(0xd89a3cff, fminf(1, p))); if (s) { comet(x - 5, y - 5, W + 10, H + 10, 19, 2, 300, p < .6f ? 0 : fminf(1, (p - .6f) * 2.5f)); bx = x; by_ = y + Y0 - ly; } pop(); }
  pop(); unclip(); from_at(bx, by_, W, H, 14); static const char *const h[] = {"A", "Play", "Y", "Options", "X", "More games", "B", "Home", NULL}, *const o[] = {"A", "Open", "B", "Home", NULL}; hints(g ? h : o);
  if (back < 1) { back += DT / .55f; moving = true; if (back < 1 && g && came && !strcmp(g->id, came)) { float u = back, e = 1 - (1 - u) * (1 - u) * (1 - u); draw_cover(g, bx * e, by_ * e, SW + (W - SW) * e, 1080 + (H - 1080) * e, 14 * e, alpha(0xffffffff, 1 - (u < .72f ? 0 : (u - .72f) / .28f))); } }      // (the game goes back to its place)
}
static void ports_key(int k, bool again) {
  int n = nin + 1, was = sel; if (k == K_LEFT && sel % COLS) sel--; else if (k == K_RIGHT && sel % COLS < COLS - 1 && sel + 1 < n) sel++; else if (k == K_UP && sel >= COLS) sel -= COLS; else if (k == K_DOWN && sel / COLS < (n - 1) / COLS) { sel += COLS; if (sel >= n) sel = n - 1; } else if (k == K_LB) { sel -= COLS * 3; if (sel < 0) sel = 0; } else if (k == K_RB) { sel += COLS * 3; if (sel >= n) sel = n - 1; }
  if (sel != was) { sound(S_MOVE); return; } if (again) return; if (k == K_B) { int at; sound(S_BACK); extern void home_at(int i); if (nin && !home_is(in[0]->id, &at)) home_at(at); go(&HOME); }
  else if (k == K_X || ((k == K_A || k == K_START) && sel >= nin)) { sound(S_OPEN); shop_from(&PORTS); go(&SHOP); } else if (k == K_A || k == K_START) start(in[sel]); else if (k == K_Y && sel < nin) sheet_open(in[sel]);
}
const Page PORTS = {ports_open, ports_draw, ports_key, NULL, 1, .85f, .66f, .5f, .3f, true, false};
