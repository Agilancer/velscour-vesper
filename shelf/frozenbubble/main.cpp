/* Frozen Bubble on the Velscour Vesper. A new engine for its boards, with the rules, the times, the pictures and the sounds of the original by Guillaume Cottenceau and friends
   (bin/frozen-bubble 2.212, five thousand lines of Perl on SDL 1.2: too slow for this machine, and made for a keyboard and a net). One to four on one screen, each on a pad; pilots of
   the machine's own for whoever is alone. Copyright of the rules, pictures and sounds: the Frozen-Bubble team; this file is under the same licence, the GNU GPL version 2. */
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <SDL_ttf.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <sys/stat.h>
#include "art.h"
using std::string; using std::vector; using std::max; using std::min;

static const int W = 854, H = 480, STEP = 20, ROWS = 18, ALL = ROWS * 8;      // a step of the game is a fiftieth of a second; twelve rows count, the rest is room for what comes too low
static const double PI = 3.14159265358979, TURN = .03, SPEED = 10, RISE = 30, FALL = .5;
static SDL_Window *win; static SDL_Renderer *R; static float Z = 1; static bool quit; static Uint32 now;

// ---- chance, words ----
static unsigned dice = 1;
static unsigned roll() { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return dice; }
static int rnd(int n) { return (int)(roll() % (unsigned)n); }
static double frac() { return (roll() & 0xffffff) / 16777216.0; }
static string str(const char *f, ...) { char t[400]; va_list a; va_start(a, f); vsnprintf(t, sizeof t, f, a); va_end(a); return t; }

// ---- pictures: decoded one after the other by a thread of their own while the title is up, handed to the graphics chip when they are first drawn ----
enum { T_MENU = S_halts + 1, T_ONE, T_TWO, T_HALT, T_SCORES, T_FOUR, T_BOARD, T_PING = T_BOARD + 4, T_ALL = T_PING + 4 };
static const char *const FILES[T_ALL] = {"things.png", "panels.png", "menu.png", "halts.png", "menu.jpg", "one.jpg", "two.jpg", "halt.jpg", "scores.jpg", "four.jpg", "board_g.jpg", "board_p.jpg", "board_y.jpg", "board_b.jpg", "ping_g.png", "ping_p.png", "ping_y.png", "ping_b.png"};
static const int ORDER[T_ALL] = {T_MENU, S_menu, S_things, S_panels, T_PING + 1, T_ONE, T_PING, T_TWO, T_FOUR, T_BOARD, T_BOARD + 1, T_BOARD + 2, T_BOARD + 3, T_PING + 2, T_PING + 3, T_HALT, S_halts, T_SCORES};
static SDL_Texture *tex[T_ALL]; static SDL_Surface *surf[T_ALL]; static SDL_sem *ready[T_ALL];
static int decode(void *) {
  for (int t : ORDER) {
    SDL_Surface *s = IMG_Load((string("art/") + FILES[t]).c_str()); if (s) { SDL_Surface *c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0); SDL_FreeSurface(s); surf[t] = c; } SDL_SemPost(ready[t]);
  }
  return 0;
}
static SDL_Texture *pic(int t) {
  if (!tex[t] && ready[t]) {
    SDL_SemWait(ready[t]); SDL_DestroySemaphore(ready[t]); ready[t] = nullptr; if (!surf[t]) return nullptr;
    tex[t] = SDL_CreateTextureFromSurface(R, surf[t]); SDL_FreeSurface(surf[t]); surf[t] = nullptr; if (tex[t]) SDL_SetTextureBlendMode(tex[t], strstr(FILES[t], ".jpg") ? SDL_BLENDMODE_NONE : SDL_BLENDMODE_BLEND);
  }
  return tex[t];
}
static float ox, oy, ok = 1;      // where what is drawn next stands, and how large
static void at(float x, float y, float k) { ox = x; oy = y; ok = k; }
static SDL_FRect place(float x, float y, float w, float h) { return {(ox + x * ok) * Z, (oy + y * ok) * Z, w * ok * Z, h * ok * Z}; }
static float wide_of(int p) { return ART[p].w / (float)ART[p].k; }
static float high_of(int p) { return ART[p].h / (float)ART[p].k; }
static void put(int p, float x, float y, int a = 255, float s = 1, double turn = 0) {      // a picture by its left upper corner
  const Art &r = ART[p]; SDL_Texture *t = pic(r.sheet); if (!t || a <= 0) return;
  SDL_Rect f = {r.x, r.y, r.w, r.h}; SDL_FRect d = place(x, y, wide_of(p) * s, high_of(p) * s); SDL_SetTextureAlphaMod(t, (Uint8)a);
  if (turn != 0) SDL_RenderCopyExF(R, t, &f, &d, turn, nullptr, SDL_FLIP_NONE); else SDL_RenderCopyF(R, t, &f, &d);
  if (a != 255) SDL_SetTextureAlphaMod(t, 255);
}
static void back(int t) { SDL_RenderCopy(R, pic(t), nullptr, nullptr); }
static void shade(float x, float y, float w, float h, int a, int r = 0, int g = 0, int b = 0) { SDL_SetRenderDrawColor(R, (Uint8)r, (Uint8)g, (Uint8)b, (Uint8)a); SDL_FRect d = place(x, y, w, h); SDL_RenderFillRectF(R, &d); }
static const SDL_Color WHITE = {255, 255, 255, 255}, GOLD = {255, 205, 90, 255}, DIM = {190, 180, 200, 255}, PLUM = {120, 30, 100, 255};
static float letters(const string &s, float x, float y, float k = 1, int side = 0, SDL_Color c = WHITE) {      // in the game's own letters: capitals only; side: 0 from x on, 1 about x, 2 up to x
  const Art &r = ART[P_letters]; SDL_Texture *t = pic(r.sheet); float w = 0; auto wd = [&](char ch) { int i = toupper(ch) - '!'; return i < 0 || i >= (int)(sizeof LETTER / sizeof *LETTER) ? 9.f : LETTER[i][1] - LETTER[i][0] + 1.f; };
  for (char ch : s) w += wd(ch) * k;
  if (side < 0) return w;
  x -= side * w / 2;
  for (int pass = 0; pass < 2; pass++) {
    float u = x + (pass ? 0 : 1.2f), v = y + (pass ? 0 : 1.6f); if (pass) SDL_SetTextureColorMod(t, c.r, c.g, c.b); else SDL_SetTextureColorMod(t, 0, 0, 0); SDL_SetTextureAlphaMod(t, pass ? 255 : 150);
    for (char ch : s) {
      int i = toupper(ch) - '!'; if (i >= 0 && i < (int)(sizeof LETTER / sizeof *LETTER)) { SDL_Rect f = {r.x + LETTER[i][0] * r.k, r.y + 2 * r.k, (LETTER[i][1] - LETTER[i][0]) * r.k, 25 * r.k}; SDL_FRect d = place(u, v, f.w * k / r.k, f.h * k / r.k); SDL_RenderCopyF(R, t, &f, &d); }
      u += wd(ch) * k;
    }
  }
  SDL_SetTextureColorMod(t, 255, 255, 255); return w;
}
struct Face { SDL_Texture *t = nullptr; SDL_Rect r[96]; int adv[96]; float k; } face[3];      // Barlow, for what is read: 0 small, 1 middle, 2 large, drawn at the screen's own fineness
static void faces() {
  static const int SIZE[] = {13, 16, 21};
  for (int f = 0; f < 3; f++) {
    TTF_Font *o = TTF_OpenFont("art/letters.ttf", (int)(SIZE[f] * Z + .5f)); if (!o) continue;
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1024, 512, 32, SDL_PIXELFORMAT_ABGR8888); int x = 1, y = 1, h = TTF_FontHeight(o); Face &a = face[f]; a.k = 1 / Z;
    for (int c = 0; c < 95; c++) {
      a.r[c] = {0, 0, 0, 0}; TTF_GlyphMetrics(o, (Uint16)(c + 32), nullptr, nullptr, nullptr, nullptr, &a.adv[c]); SDL_Surface *g = TTF_RenderGlyph_Blended(o, (Uint16)(c + 32), {255, 255, 255, 255}); if (!g) continue;
      if (x + g->w + 1 > 1024) x = 1, y += h + 1;
      SDL_SetSurfaceBlendMode(g, SDL_BLENDMODE_NONE); SDL_Rect d = {x, y, g->w, g->h}; SDL_BlitSurface(g, nullptr, s, &d); a.r[c] = {x, y, g->w, g->h}; x += g->w + 1; SDL_FreeSurface(g);
    }
    a.t = SDL_CreateTextureFromSurface(R, s); SDL_SetTextureBlendMode(a.t, SDL_BLENDMODE_BLEND); SDL_FreeSurface(s); TTF_CloseFont(o);
  }
}
static float words(const string &s, float x, float y, int f = 1, int side = 0, SDL_Color c = WHITE) {
  Face &a = face[f]; if (!a.t) return 0;
  float w = 0; for (char ch : s) if (ch >= 32 && ch < 127) w += a.adv[ch - 32] * a.k;
  if (side < 0) return w;
  x -= side * w / 2;
  for (int pass = 0; pass < 2; pass++) {
    float u = x + (pass ? 0 : 1), v = y + (pass ? 0 : 1); if (pass) SDL_SetTextureColorMod(a.t, c.r, c.g, c.b); else SDL_SetTextureColorMod(a.t, 0, 0, 0); SDL_SetTextureAlphaMod(a.t, pass ? 255 : 190);
    for (char ch : s) if (ch >= 32 && ch < 127) { SDL_Rect &r = a.r[ch - 32]; SDL_FRect d = place(u, v, r.w * a.k, r.h * a.k); SDL_RenderCopyF(R, a.t, &r, &d); u += a.adv[ch - 32] * a.k; }
  }
  return w;
}

// ---- sounds ----
enum { STICK, BURST, ROW, ROW1, LOSE, HURRY, PAUSE, MOVE, PICK, BOUNCE, LAUNCH, MALUS, NOH, CANCEL, TYPE, CLAP, SOUNDS };
static const char *const SOUND[SOUNDS] = {"stick", "destroy_group", "newroot", "newroot_solo", "lose", "hurry", "pause", "menu_change", "menu_selected", "rebound", "launch", "malus", "noh", "cancel", "typewriter", "applause"};
static Mix_Chunk *sound[SOUNDS]; static Mix_Music *song; static string playing; static bool mute;
static struct { int music = 7, sound = 8, wins = 3, chain = 0, hurry = 1, signs = 0, machine = 1, reached = 1; string name = "PLAYER"; } set;
static void snd(int s) { if (!mute && sound[s] && set.sound) Mix_PlayChannel(-1, sound[s], 0); }
static void loud() { Mix_VolumeMusic(set.music * 10); Mix_Volume(-1, set.sound * 12); }
static void music(const string &n) {
  if (playing == n) return;
  playing = n; if (song) { Mix_HaltMusic(); Mix_FreeMusic(song); }
  song = Mix_LoadMUS(("snd/" + n + ".ogg").c_str()); if (song) Mix_FadeInMusic(song, -1, 600);
}

// ---- pads: `now` is held, `hit` waits for the game's next step, `tap` is there for one look of a page ----
enum { A = SDL_CONTROLLER_BUTTON_A, B = SDL_CONTROLLER_BUTTON_B, X = SDL_CONTROLLER_BUTTON_X, Y = SDL_CONTROLLER_BUTTON_Y, BACK = SDL_CONTROLLER_BUTTON_BACK, START = SDL_CONTROLLER_BUTTON_START, LB = SDL_CONTROLLER_BUTTON_LEFTSHOULDER, RB = SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, UP = SDL_CONTROLLER_BUTTON_DPAD_UP, DOWN = SDL_CONTROLLER_BUTTON_DPAD_DOWN, LEFT = SDL_CONTROLLER_BUTTON_DPAD_LEFT, RIGHT = SDL_CONTROLLER_BUTTON_DPAD_RIGHT, LT = 25, RT };
#define BIT(b) (1u << (b))
struct Pad { SDL_GameController *c; SDL_JoystickID id; unsigned now, hit, tap, asleep; double x, y, rx, ry; };
static Pad pad[4]; static bool gone; static unsigned key, way; static Uint32 again;      // key: what a page is told, whichever pad it comes from; the cross and the stick again and again while they are held
static bool on(int b) { return key >> b & 1; }
static void look() {
  SDL_Event r; for (auto &p : pad) p.tap = 0;
  while (SDL_PollEvent(&r)) {
    if (r.type == SDL_QUIT) quit = true;
    if (r.type == SDL_CONTROLLERBUTTONDOWN) for (auto &p : pad) if (p.c && p.id == r.cbutton.which) p.hit |= BIT(r.cbutton.button), p.tap |= BIT(r.cbutton.button);
  }
  for (int j = 0; j < SDL_NumJoysticks(); j++) {
    SDL_JoystickID me = SDL_JoystickGetDeviceInstanceID(j); int i, none = -1;
    for (i = 0; i < 4; i++) { if (pad[i].c && pad[i].id == me) break; if (!pad[i].c && none < 0) none = i; }
    if (i == 4 && none >= 0 && SDL_IsGameController(j)) if (SDL_GameController *c = SDL_GameControllerOpen(j)) { pad[none] = {}; pad[none].c = c; pad[none].id = me; pad[none].asleep = ~0u; }
  }
  unsigned w = 0; key = 0;
  for (auto &p : pad) if (p.c) {
    if (!SDL_GameControllerGetAttached(p.c)) { SDL_GameControllerClose(p.c); p = {}; gone = true; continue; }
    auto ax = [&](SDL_GameControllerAxis a) { return SDL_GameControllerGetAxis(p.c, a) / 32767.0; }; unsigned was = p.now;
    p.now = 0; for (int b = 0; b < SDL_CONTROLLER_BUTTON_MAX; b++) if (SDL_GameControllerGetButton(p.c, (SDL_GameControllerButton)b)) p.now |= BIT(b);
    if (ax(SDL_CONTROLLER_AXIS_TRIGGERLEFT) > .3) p.now |= BIT(LT); if (ax(SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > .3) p.now |= BIT(RT);
    p.hit |= p.now & ~was & (BIT(LT) | BIT(RT)); p.x = ax(SDL_CONTROLLER_AXIS_LEFTX); p.y = ax(SDL_CONTROLLER_AXIS_LEFTY); p.rx = ax(SDL_CONTROLLER_AXIS_RIGHTX); p.ry = ax(SDL_CONTROLLER_AXIS_RIGHTY); p.asleep &= p.now;
    key |= p.tap; w |= (p.now | p.tap) & (BIT(UP) | BIT(DOWN) | BIT(LEFT) | BIT(RIGHT));
    if (fabs(p.y) > .5 && fabs(p.y) > fabs(p.x)) w |= p.y < 0 ? BIT(UP) : BIT(DOWN); else if (fabs(p.x) > .5) w |= p.x < 0 ? BIT(LEFT) : BIT(RIGHT);
  }
  key &= ~(BIT(UP) | BIT(DOWN) | BIT(LEFT) | BIT(RIGHT)); static unsigned old; static bool held;
  if (w != old) { key |= w & ~old; again = now + 380; held = false; } else if (w && (int)(now - again) >= 0) { key |= w; again = now + 90; held = true; }
  way = held ? w : 0; old = w;
}
static void let_go() { key = 0; for (auto &p : pad) p.asleep = p.now, p.hit = p.tap = 0; }      // what is held now counts only once it has been let go

// ---- the boards ----
struct Bubble { int col = 0; double x = 0, y = 0, px = 0, py = 0, vx = 0, vy = 0; };
struct Fall : Bubble { int cell = 0, wait = 0, goal = 0; bool chain = false, up = false; double gx = 0, gy = 0; vector<int> takes; };      // chain: it leaps back up to `goal`; takes: what will go when it gets there
struct Rise : Bubble { int cx = 0, row = 0; };
enum Pose { NORMAL, ACTION, LEFT_TO, LEFT_AT, LEFT_FROM, RIGHT_TO, RIGHT_AT, RIGHT_FROM, WAIT_TO, WAIT_AT, WIN_AT, LOSE_TO, LOSE_AT };
static const struct { short from, step, n; } POSE[] = {{20, 0, 1}, {21, 1, 30}, {19, -1, 18}, {1, 0, 1}, {2, 1, 18}, {51, 1, 20}, {71, 0, 1}, {71, -1, 21}, {298, 1, 74}, {372, 1, 23}, {72, 1, 68}, {140, 1, 64}, {204, 1, 94}};      // the original's lists of pictures, numbered as bake.py lays them (from 1)
struct Try { int cell, n; double dir, v; };
struct Board {
  int seat = 0, pad = 0, strong = -1, wins = 0, score = 0;      // strong: how good a pilot of the machine's is, or -1 for a person
  bool live = true; int cell[ALL] = {}; bool ice[ALL] = {}; bool odd = false; int root = 0;      // cell: 0 or 1..8; root: the row everything hangs from
  double angle = PI / 2, was = PI / 2, dir = 0; int loaded = 1, next = 1; bool flies = false, want = false; Bubble shot;
  int shots = 0, light = 0, light_at = 0, hurry = 0, glow = -1, glow_at = 0; bool sign = false;
  vector<int> malus, order; vector<Rise> rises; vector<Fall> falls; vector<Bubble> bursts;
  Pose pose = NORMAL; int img = 0, idle = 0; int wait = 0, look = 0; double plan = 0; vector<Try> tries;      // the machine's pilot
};
enum Mode { LEVELS, RANDOM, TRAIN, VERSUS };
enum Over { NOT, WON, LOST, DRAW };
static Mode mode; static vector<Board> bd; static Over over; static int winner, frame, level, first, rows_after, warn, most; static bool chain, demo; static double played;
static float TOP = 44;
static vector<vector<int>> LEVEL;      // a hundred of them: seventy-odd numbers, 0 for none
static int wide(const Board &b, int cy) { return 8 - ((cy + b.odd) & 1); }
static double cell_x(const Board &b, int c) { return (c & 7) * 32 + (((c >> 3) + b.odd) & 1) * 16; }
static double cell_y(int c) { return (c >> 3) * 28; }
static int around(const Board &b, int c, int *n) {
  int x = c & 7, y = c >> 3, o = (y + b.odd) & 1, k = 0; const int t[6][2] = {{x - 1, y}, {x + 1, y}, {x - 1 + o, y - 1}, {x - 1 + o, y + 1}, {x + o, y - 1}, {x + o, y + 1}};
  for (auto &p : t) if (p[1] >= b.root && p[1] < ROWS && p[0] >= 0 && p[0] < wide(b, p[1])) n[k++] = p[1] * 8 + p[0];
  return k;
}
static vector<int> group(const Board &b, int c, int col) {      // everything of one colour that touches c and hangs together, c itself first
  vector<int> g{c}; bool in[ALL] = {}; in[c] = true;
  for (size_t i = 0; i < g.size(); i++) { int n[6], k = around(b, g[i], n); while (k--) if (!in[n[k]] && b.cell[n[k]] == col) in[n[k]] = true, g.push_back(n[k]); }
  return g;
}
static void hang(const Board &b, const bool *without, int *far) {      // how far each bubble hangs from the top, 0: it does not
  vector<int> g; for (int c = 0; c < ALL; c++) far[c] = 0;
  for (int c = b.root * 8; c < b.root * 8 + 8; c++) if (b.cell[c] && !(without && without[c])) far[c] = 1, g.push_back(c);
  for (size_t i = 0; i < g.size(); i++) { int n[6], k = around(b, g[i], n); while (k--) if (!far[n[k]] && b.cell[n[k]] && !(without && without[n[k]])) far[n[k]] = far[g[i]] + 1, g.push_back(n[k]); }
}
static int nearest(const Board &b, double x, double y) {      // the place a bubble comes to rest in
  int cy = max(b.root, min(ROWS - 1, (int)((y + 14) / 28))), cx = max(0, min(wide(b, cy) - 1, (int)((x + 16 - ((cy + b.odd) & 1) * 16) / 32))), c = cy * 8 + cx; if (!b.cell[c]) return c;
  int n[6], k = around(b, c, n), to = -1; double d = 1e9; while (k--) if (!b.cell[n[k]]) { double q = hypot(cell_x(b, n[k]) - x, cell_y(n[k]) - y); if (q < d) d = q, to = n[k]; }
  return to;
}
static int fly(const Board &b, Bubble &s, double &dir, bool &bounce) {      // one step of a shot: the place it sticks in, or -1
  s.px = s.x; s.py = s.y; s.x += SPEED * cos(dir); s.y -= SPEED * sin(dir); bounce = false;
  if (s.x < 0) s.x = -s.x, dir = PI - dir, bounce = true;
  if (s.x > 224) s.x = 448 - s.x, dir = PI - dir, bounce = true;
  if (s.y <= b.root * 28) return nearest(b, s.x, s.y);
  int r = (int)(s.y / 28); static const double NEAR = 32 * .82 * 32 * .82;
  for (int c = max(0, r - 1) * 8; c < min(ROWS, r + 3) * 8; c++) if (b.cell[c]) { double u = cell_x(b, c) - s.x, v = cell_y(c) - s.y; if (u * u + v * v < NEAR) return nearest(b, (s.x + s.px) / 2, (s.y + s.py) / 2); }
  return -1;
}
static void burst(Board &b, double x, double y, int col) { Bubble u; u.col = col; u.x = u.px = x; u.y = u.py = y; u.vx = frac() * 3 - 1.5; u.vy = -frac() * 4 - 2; b.bursts.push_back(u); }
static void give(Board &from, int n) {      // what a player bursts beyond three comes to the others
  if (n <= 0) return;
  if (mode == TRAIN) from.score += n;
  if (mode != VERSUS) return;
  int living = 0; for (auto &b : bd) living += b.live;
  if (bd.size() > 2) n = living > 1 ? (int)(n / (double)(living - 1) + .99) : 0;
  for (auto &b : bd) if (&b != &from && b.live) b.malus.insert(b.malus.end(), (size_t)n, frame);
}
static void chains(Board &b, vector<Fall> &drop, const int *far) {      // which of the falling ones leap up again to a group of their colour that will still be there
  bool full[ALL], wants[9] = {}; for (int c = 0; c < ALL; c++) full[c] = b.cell[c] != 0;
  for (auto &f : b.falls) if (f.chain) full[f.goal] = true;
  for (auto &f : drop) wants[f.col] = true;
  auto taken = [&](int c) { for (auto *v : {&b.falls, &drop}) for (auto &f : *v) if (f.chain && std::find(f.takes.begin(), f.takes.end(), c) != f.takes.end()) return true; return false; };
  vector<int> pairs; int n[6], k;
  for (int c = 0; c < ALL; c++) if (b.cell[c] && wants[b.cell[c]]) { bool two = false; k = around(b, c, n); while (k--) two |= b.cell[n[k]] == b.cell[c]; if (two) pairs.push_back(c); }
  std::stable_sort(pairs.begin(), pairs.end(), [&](int p, int q) { return far[p] < far[q]; });
  for (int c : pairs) {
    k = around(b, c, n);
    for (int i = 0; i < k && !taken(c); i++) if (!full[n[i]] && n[i] < 12 * 8) for (auto &f : drop) if (!f.chain && f.col == b.cell[c]) {
      f.chain = true; f.goal = n[i]; f.gx = cell_x(b, f.goal); f.gy = cell_y(f.goal); full[f.goal] = true;
      bool out[ALL] = {}; int left[ALL]; for (int g : group(b, f.goal, f.col)) out[g] = true; hang(b, out, left); f.takes.clear(); for (int g = 0; g < ALL; g++) if (b.cell[g] && !left[g]) f.takes.push_back(g);
      break;
    }
  }
  vector<Fall *> low; for (auto &f : drop) if (f.chain) low.push_back(&f);
  std::stable_sort(low.begin(), low.end(), [](Fall *p, Fall *q) { return p->cell >> 3 > q->cell >> 3; });
  for (Fall *f : low) {
    bool out[ALL] = {}; int left[ALL], there = 0; for (Fall *o : low) if (o != f && o->chain) for (int g : group(b, o->goal, o->col)) out[g] = true;
    hang(b, out, left); for (int g : group(b, f->goal, f->col)) there += b.cell[g] && left[g]; if (there < 2) f->chain = false;
  }
}
static void down(Board &b) {      // everything one row lower: under the press, or under a new row
  memmove(b.cell + 8, b.cell, sizeof b.cell - 8 * sizeof *b.cell); memset(b.cell, 0, 8 * sizeof *b.cell); b.odd = !b.odd; if (b.glow >= 0) b.glow = min(ALL - 1, b.glow + 8);
  for (auto &f : b.falls) if (f.chain) { f.goal = min(ALL - 1, f.goal + 8); f.gy += 28; for (int &c : f.takes) c = min(ALL - 1, c + 8); }
  if (mode == LEVELS || mode == RANDOM) b.root++; else for (int i = 0; i < wide(b, 0); i++) b.cell[i] = 1 + rnd(8);
}
static void stick(Board &b, int col, int c, bool shot) {
  int n[6], k = around(b, c, n), touches = 0; while (k--) touches += b.cell[n[k]] != 0;
  if (!shot && (!touches || b.cell[c])) return;      // (what it leapt to went before it came)
  vector<int> g = group(b, c, col); int points = 0;
  if (g.size() < 3) { snd(STICK); b.cell[c] = col; b.glow = c; b.glow_at = 0; }
  else {
    snd(BURST); for (int i : g) burst(b, cell_x(b, i), cell_y(i), col), b.cell[i] = 0;
    int far[ALL]; hang(b, nullptr, far); vector<Fall> drop; int low = 0, line = -1, side = 0;
    for (int i = ALL - 1; i >= 0; i--) if (b.cell[i] && !far[i]) { Fall f; f.col = b.cell[i]; f.cell = i; f.x = f.px = cell_x(b, i); f.y = f.py = cell_y(i); drop.push_back(f); low = max(low, i >> 3); }
    for (auto &f : drop) b.cell[f.cell] = 0;
    for (auto &f : drop) { if (f.cell >> 3 != line) side = 0, line = f.cell >> 3; f.wait = (low - line) * 5 + side++; }      // from below upwards, from right to left
    if (chain) chains(b, drop, far);
    points = (int)(g.size() + drop.size()) - 3; b.falls.insert(b.falls.end(), drop.begin(), drop.end());
  }
  if (shot) {
    b.shots++; if (b.shots == rows_after - 1) b.light = 2, b.light_at = 0; if (b.shots == rows_after) b.light = 1, b.light_at = 0;
    if (b.shots > rows_after) { b.light = 0; b.shots = 0; snd(mode == LEVELS || mode == RANDOM ? ROW1 : ROW); down(b); }
  }
  give(b, points);
}
static bool leaping(const Board &b) { for (auto &f : b.falls) if (f.chain) return true; return false; }
static int colour(const Board &b) {      // the next bubble: alone, only of a colour that is still there
  bool any = false, has[9] = {}; for (int c : b.cell) has[c] = true, any |= c != 0;
  int n; do n = 1 + rnd(8); while (mode != VERSUS && any && !has[n]);
  return n;
}
static void lost(Board &b) {
  b.live = false; b.pose = LOSE_TO; b.img = 0; b.rises.clear(); b.sign = false; b.light = 0; b.glow = -1; snd(LOSE); if (b.flies) burst(b, b.shot.x, b.shot.y, 9);
  b.flies = false; b.loaded = b.next = 9; b.falls.erase(std::remove_if(b.falls.begin(), b.falls.end(), [](Fall &f) { return f.chain; }), b.falls.end()); b.order.clear(); for (int c = 0; c < ALL; c++) if (b.cell[c]) b.order.push_back(c);
}
static void won(Board &b) {
  b.pose = WIN_AT; b.img = 0; b.rises.clear(); b.sign = false; b.light = 0; b.glow = -1; if (b.flies) burst(b, b.shot.x, b.shot.y, b.shot.col);
  b.flies = false; b.falls.erase(std::remove_if(b.falls.begin(), b.falls.end(), [](Fall &f) { return f.chain; }), b.falls.end()); b.order.clear(); for (int c = 0; c < ALL; c++) if (b.cell[c]) b.order.push_back(c);
}

// ---- the machine's pilots: they try every direction in their heads, a few with each step, think of the bubble after this one too, then turn no faster than anybody ----
static const struct { int from, more, ahead; double blind, miss; } PILOT[] = {{80, 80, 0, .6, .04}, {45, 45, 4, .2, .012}, {14, 16, 10, 0, 0}};
static int comes_to(const Board &b, double dir) { Bubble s; s.x = 112; s.y = 390 - TOP; bool hop; int c = -1; for (int i = 0; i < 120 && c < 0; i++) c = fly(b, s, dir, hop); return c; }
static double worth(const Board &b, int c, int col, Board *then) {      // what it is worth to have a bubble of this colour come to rest there
  if (c < 0 || c >= 12 * 8) return -500;
  vector<int> g = group(b, c, col); int row = c >> 3, n[6], k = around(b, c, n); double v;
  if (g.size() < 3) {
    v = g.size() == 2 ? 9 : 0; v -= pow(row - b.root, .84) * .17; if (row >= 11) v -= 40;
    while (k--) if (b.cell[n[k]] && b.cell[n[k]] != col) v -= group(b, n[k], b.cell[n[k]]).size() > 1 ? 4 : 1; else if (!b.cell[n[k]]) v -= .42;      // (nothing good is built over)
    if (then) { *then = b; then->cell[c] = col; } return v;
  }
  bool out[ALL] = {}; int far[ALL]; v = 4.6; for (int i : g) out[i] = true, v += 2.4 + (i >> 3) * .19; hang(b, out, far); if (then) *then = b;
  for (int i = 0; i < ALL; i++) { if (b.cell[i] && !out[i] && !far[i]) out[i] = true, v += 4.6 + (i >> 3) * .19; if (then && out[i]) then->cell[i] = 0; }
  return v;
}
static double machine(Board &b) {      // how it turns; sets b.want when it lets go
  auto &p = PILOT[b.strong]; enum { DIRS = 120 };
  if (b.look == 0) { b.tries.clear(); b.wait = p.from + rnd(p.more); }
  if (b.look < 24) {
    for (int i = 0; i < 5; i++) { double d = .1 + (PI - .2) * (b.look * 5 + i + .5) / DIRS; int c = comes_to(b, d); bool new_ = true; for (auto &t : b.tries) if (t.cell == c) { new_ = false; t.n++; if (t.n <= 3) t.dir = d; } if (new_ && c >= 0) b.tries.push_back({c, 1, d, worth(b, c, b.loaded, nullptr) * (1 - p.blind * frac())}); }      // (not by the skin of its teeth: the second or third direction that leads there)
    if (++b.look == 24) std::stable_sort(b.tries.begin(), b.tries.end(), [](const Try &q, const Try &r) { return q.v > r.v; });
    return 0;
  }
  int k = b.look - 24;
  if (k < p.ahead && k < (int)b.tries.size()) {
    Board then; Try &t = b.tries[(size_t)k]; worth(b, t.cell, b.loaded, &then); double best = -500; int last = -1; for (int i = 0; i < 48; i++) { int c = comes_to(then, .1 + (PI - .2) * (i + .5) / 48); if (c != last) best = max(best, worth(then, c, b.next, nullptr)), last = c; }
    t.v += best * .44; b.look++; return 0;
  }
  if (b.look < 100) { b.look = 100; b.plan = PI / 2; if (!b.tries.empty()) { const Try *t = &b.tries[0]; for (int i = 1; i < (int)b.tries.size() && i < max(1, p.ahead); i++) if (b.tries[(size_t)i].v > t->v) t = &b.tries[(size_t)i]; b.plan = max(.1, min(PI - .1, t->dir + (frac() * 2 - 1) * p.miss)); } }
  if (b.wait > 0) b.wait--;
  double d = b.plan - b.angle; if (fabs(d) < .002) { if (!b.wait) b.want = true; return 0; }
  return max(-1., min(1., d / TURN));
}

static void play(Board &b) {
  double turn = 0; bool centre = false;
  if (b.strong >= 0) turn = machine(b);
  else {
    Pad &p = pad[b.pad]; unsigned h = (p.now | p.hit) & ~p.asleep, cross = p.now | p.hit; const unsigned FIRE = BIT(A) | BIT(X) | BIT(RB) | BIT(RT) | BIT(UP); if (p.hit & FIRE & ~p.asleep) b.want = true; else if (!(h & FIRE)) b.want = false;
    if (cross & BIT(LEFT)) turn += 1;
    if (cross & BIT(RIGHT)) turn -= 1;
    double v = fabs(p.x); if (v > .2 && v > fabs(p.y) * .6) { v = min(1., (v - .2) / .72); turn = (p.x < 0 ? 1 : -1) * v * (.25 + .75 * v); }      // (a little: slowly, for the fine aim)
    if (hypot(p.rx, p.ry) > .6) { double to = atan2(-p.ry, p.rx); if (to < -PI / 2) to = PI; to = max(.1, min(PI - .1, to)); turn = max(-1., min(1., (to - b.angle) / TURN)); }      // the right stick points
    centre = h & (BIT(B) | BIT(LB) | BIT(DOWN) | BIT(LT)); p.hit = 0;
  }
  if (centre && turn == 0) turn = max(-1., min(1., (PI / 2 - b.angle) / TURN));
  b.angle = max(.1, min(PI - .1, b.angle + turn * TURN)); if (!leaping(b)) b.hurry++;
  bool fired = false, late = set.hurry || mode == VERSUS;
  if (late && b.hurry > warn) { bool s = !(((b.hurry - warn) / 25) & 1); if (s && !b.sign) snd(HURRY); b.sign = s; }
  if ((b.want || (late && b.hurry >= most)) && !b.flies && !leaping(b) && b.rises.empty()) {
    snd(LAUNCH); b.shot = Bubble(); b.shot.col = b.loaded; b.shot.x = b.shot.px = 112; b.shot.y = b.shot.py = 390 - TOP; b.dir = b.angle; b.flies = true; b.want = false; b.hurry = 0; b.sign = false; fired = true; b.loaded = b.next; b.next = colour(b); b.look = 0;
  }
  if (b.flies) {
    bool hop; int c = fly(b, b.shot, b.dir, hop); if (hop) snd(BOUNCE);
    if (c >= 0) {
      bool top = b.shot.y <= b.root * 28; b.flies = false; stick(b, b.shot.col, c, true);
      if (!top && !leaping(b) && !b.malus.empty() && frame > b.malus[0] + 20) {
        snd(MALUS); bool col[7] = {};
        while (!b.malus.empty() && frame > b.malus[0] + 20 && b.rises.size() < 7) {
          Rise r; r.col = 1 + rnd(8); do r.cx = rnd(7); while (col[r.cx]); col[r.cx] = true; r.row = b.root;
          for (int i = 0; i < ALL; i++) if (b.cell[i] && ((i & 7) == r.cx || ((((i >> 3) + b.odd) & 1) && (i & 7) + 1 == r.cx))) r.row = max(r.row, (i >> 3) + 1);
          r.row = min(r.row, ROWS - 1); b.rises.push_back(r); b.malus.erase(b.malus.begin());
        }
        std::sort(b.rises.begin(), b.rises.end(), [](const Rise &p, const Rise &q) { return p.cx < q.cx; }); int k = 0;
        for (auto &r : b.rises) { r.x = r.px = r.cx * 32 + ((12 + b.odd) & 1) * 16; r.y = r.py = 12 * 28 + (k += 7) + rnd(20); }
      }
    }
  }
  int dir = turn > .05 ? 1 : turn < -.05 ? -1 : 0; if (dir || fired) b.idle = 0; else b.idle++;      // the penguin at the crank
  if (b.idle > 200 && b.pose != WAIT_TO && b.pose != WAIT_AT) b.pose = WAIT_TO, b.img = 0; else if (b.idle <= 200 && (b.pose == WAIT_TO || b.pose == WAIT_AT)) b.pose = NORMAL, b.img = 0;
  for (int s = 0; s < 2; s++) {
    Pose to = s ? RIGHT_TO : LEFT_TO, there = s ? RIGHT_AT : LEFT_AT, from = s ? RIGHT_FROM : LEFT_FROM; bool d = dir == (s ? -1 : 1);
    if (!d && b.pose == to) b.img = max(0, POSE[from].n - b.img - 1), b.pose = from; else if (!d && b.pose == there) b.pose = from, b.img = 0;
    if (d) { if (b.pose == from) b.pose = there, b.img = 0; else if (b.pose != to && b.pose != there) b.pose = to, b.img = 0; }
  }
  if (fired) b.pose = ACTION, b.img = 0;
}
static bool settled() { for (auto &b : bd) if (!b.order.empty() || (over == WON && !b.bursts.empty())) return false; return true; }
static void step() {
  frame++; for (auto &b : bd) b.was = b.angle;
  if (over == NOT) {
    if (mode == TRAIN && bd[0].rises.empty() && bd[0].malus.empty() && !rnd(1500)) bd[0].malus.assign((size_t)(1 + rnd(6)), frame);
    for (auto &b : bd) if (b.live) play(b);
    int living = 0; for (auto &b : bd) if (b.live) { bool low = false; for (int c = 12 * 8; c < ALL; c++) low |= b.cell[c] != 0; if (low) lost(b); else living++, winner = (int)(&b - &bd[0]); }
    if (mode == VERSUS) { if (living == 1) { over = WON; bd[(size_t)winner].wins++; won(bd[(size_t)winner]); } else if (!living) over = DRAW; }
    else if (!living) over = LOST;
    else if (mode != TRAIN) { bool any = false; for (int c : bd[0].cell) any |= c != 0; if (!any) { over = WON; won(bd[0]); bd[0].order.clear(); } }
  }
  float out = 480 - TOP + (bd.size() > 3 ? 70 : 0);      // where what falls has left the picture
  for (auto &b : bd) {
    if (!(frame & 1) && !b.order.empty()) {
      if (b.live) { int c = b.order.back(); b.order.pop_back(); if (b.cell[c]) burst(b, cell_x(b, c), cell_y(c), b.cell[c]), b.cell[c] = 0; }
      else { b.ice[b.order.back()] = true; b.order.pop_back(); if (b.order.empty() && mode != VERSUS) snd(NOH); }
    }
    if (b.light && b.light_at++ > 30 * b.light) b.light_at = 0;
    if (b.glow >= 0 && ++b.glow_at >= 14) b.glow = -1;
    for (size_t i = 0; i < b.rises.size();) {
      Rise &r = b.rises[i]; r.py = r.y; r.px = r.x; r.y -= RISE;
      if ((int)((r.y + 14) / 28) <= r.row) { int c = r.row * 8 + r.cx; while (b.cell[c] && c + 8 < ALL) c += 8; b.cell[c] = r.col; b.rises.erase(b.rises.begin() + (long)i); } else i++;
    }
    vector<Fall> home;
    for (size_t i = 0; i < b.falls.size();) {
      Fall &f = b.falls[i]; f.px = f.x; f.py = f.y; bool end = false;
      if (f.wait) f.wait--;
      else if (f.chain && (f.y > 380 - TOP || f.up)) {
        const double acc = FALL * 3; if (!f.up) { double t0 = f.vy / acc, d0 = f.vy * (f.vy / acc + 1) / 2, q = 1 + 8 / acc * (f.y - f.gy + d0), t = q < 0 ? 0 : t0 + (-1 + sqrt(q)) / 2; f.vx = t > 0 ? (f.gx - f.x) / t : 0; f.up = true; }
        f.vy -= acc; f.x += f.vx; if (fabs(f.x - f.gx) < fabs(f.vx)) f.x = f.gx, f.vx = 0;
        f.y += f.vy; end = f.y < f.gy;
      } else { f.y += f.vy; f.vy += FALL; end = !f.chain && f.y > out; }
      if (end) { if (f.chain) home.push_back(f); b.falls.erase(b.falls.begin() + (long)i); } else i++;
    }
    for (auto &f : home) stick(b, f.col, f.goal, false);
    for (size_t i = 0; i < b.bursts.size();) { Bubble &u = b.bursts[i]; u.px = u.x; u.py = u.y; u.x += u.vx; u.y += u.vy; u.vy += FALL; if (u.y > out) b.bursts.erase(b.bursts.begin() + (long)i); else i++; }
    if (POSE[b.pose].n > 1 && ++b.img >= POSE[b.pose].n) { b.img = 0; b.pose = b.pose == RIGHT_TO ? RIGHT_AT : b.pose == LEFT_TO ? LEFT_AT : b.pose == WAIT_TO ? WAIT_AT : b.pose == LOSE_TO ? LOSE_AT : b.pose == WAIT_AT || b.pose == WIN_AT || b.pose == LOSE_AT ? b.pose : NORMAL; }
  }
}
static void deal() {      // a new board for everybody: the same one
  over = NOT; frame = 0; TOP = mode == VERSUS && bd.size() == 2 ? 40 : mode == VERSUS ? 40 : 44; bool solo = mode == LEVELS || mode == RANDOM; rows_after = solo ? 8 : 11; warn = solo ? 400 : 250; most = solo ? 525 : 375;
  chain = mode == LEVELS ? false : set.chain; vector<int> c(ALL, 0); if (mode == LEVELS) std::copy(LEVEL[(size_t)level - 1].begin(), LEVEL[(size_t)level - 1].end(), c.begin()); else for (int y = 0; y < 5; y++) for (int x = 0; x < 8 - (y & 1); x++) c[(size_t)(y * 8 + x)] = 1 + rnd(8);
  int a = 0, n = 0;
  for (auto &b : bd) {
    Board f; f.seat = b.seat; f.pad = b.pad; f.strong = b.strong; f.wins = b.wins; std::copy(c.begin(), c.end(), f.cell); if (!a) a = colour(f), n = colour(f);
    f.loaded = a; f.next = n; f.want = false; b = f;
  }
  for (auto &p : pad) p.hit = 0, p.asleep |= p.now & ~(BIT(LEFT) | BIT(RIGHT));
}
#include "pages.h"
