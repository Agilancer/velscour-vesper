/* vv.cpp: what a console needs of LBreakoutHD: the pads, chance, and files that are whole or not there */
#include <deque>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using std::string;
std::function<void()> vv_scene, vv_last;

enum { A = SDL_CONTROLLER_BUTTON_A, B = SDL_CONTROLLER_BUTTON_B, X = SDL_CONTROLLER_BUTTON_X, Y = SDL_CONTROLLER_BUTTON_Y, LB = SDL_CONTROLLER_BUTTON_LEFTSHOULDER, RB = SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, UP = SDL_CONTROLLER_BUTTON_DPAD_UP, DOWN = SDL_CONTROLLER_BUTTON_DPAD_DOWN, LEFT = SDL_CONTROLLER_BUTTON_DPAD_LEFT, RIGHT = SDL_CONTROLLER_BUTTON_DPAD_RIGHT, LT = 20, RT };
struct Pad { SDL_GameController *c; SDL_JoystickID id; unsigned now, hit, tap, asleep; double x, y; };
static Pad pad[4]; static bool gone; static unsigned way, way_asleep; static Uint32 again; static std::deque<SDL_Event> q;

static void look() {
  for (int j = 0; j < SDL_NumJoysticks(); j++) {
    SDL_JoystickID me = SDL_JoystickGetDeviceInstanceID(j); int i, none = -1;
    for (i = 0; i < 4; i++) { if (pad[i].c && pad[i].id == me) break; if (!pad[i].c && none < 0) none = i; }
    if (i == 4 && none >= 0 && SDL_IsGameController(j)) if (SDL_GameController *c = SDL_GameControllerOpen(j)) pad[none] = {c, me, 0, 0, 0, ~0u, 0, 0};
  }
  for (auto &p : pad) if (p.c) {
    if (!SDL_GameControllerGetAttached(p.c)) { SDL_GameControllerClose(p.c); p = {}; gone = true; continue; }
    p.now = 0; for (int b = 0; b < SDL_CONTROLLER_BUTTON_MAX; b++) if (SDL_GameControllerGetButton(p.c, (SDL_GameControllerButton)b)) p.now |= 1u << b;
    if (SDL_GameControllerGetAxis(p.c, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 9000) p.now |= 1u << LT;
    if (SDL_GameControllerGetAxis(p.c, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 9000) p.now |= 1u << RT;
    p.x = SDL_GameControllerGetAxis(p.c, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0; p.y = SDL_GameControllerGetAxis(p.c, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0; p.asleep &= p.now;
  }
}
static void key(int k, bool again) { SDL_Event e = {}; e.type = SDL_KEYDOWN; e.key.keysym.scancode = (SDL_Scancode)k; e.key.repeat = again; q.push_back(e); }

int vv_poll(SDL_Event *e) {
  static bool looked; if (!looked) {
    looked = true; SDL_Event r; for (auto &p : pad) p.tap = 0;
    while (SDL_PollEvent(&r)) {
      if (r.type == SDL_CONTROLLERBUTTONDOWN) {
        static const struct { int b, k; } K[] = {{A, SDL_SCANCODE_RETURN}, {B, SDL_SCANCODE_ESCAPE}, {X, SDL_SCANCODE_BACKSPACE}, {SDL_CONTROLLER_BUTTON_START, VV_START}, {SDL_CONTROLLER_BUTTON_BACK, VV_BACK}, {LB, SDL_SCANCODE_PAGEUP}, {RB, SDL_SCANCODE_PAGEDOWN}};
        for (auto &p : pad) if (p.c && p.id == r.cbutton.which) p.hit |= 1u << r.cbutton.button, p.tap |= 1u << r.cbutton.button;      // (however short it was: once for a page, once for the game)
        for (auto &k : K) if (k.b == r.cbutton.button) key(k.k, false);
      } else if (r.type == SDL_QUIT || r.type == SDL_KEYDOWN || r.type == SDL_KEYUP) q.push_back(r);
    }
    look(); unsigned w = 0; static const int D[] = {UP, DOWN, LEFT, RIGHT}, S[] = {SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT};
    for (auto &p : pad) if (p.c) {
      for (int d = 0; d < 4; d++) if ((p.now | p.tap) & 1u << D[d]) w |= 1u << d;
      if (fabs(p.y) > .5 && fabs(p.y) > fabs(p.x)) w |= p.y < 0 ? 1 : 2; else if (fabs(p.x) > .5) w |= p.x < 0 ? 4 : 8;
    }
    way_asleep &= w; Uint32 t = SDL_GetTicks(); bool rep = w == way && w && (int)(t - again) >= 0;
    for (int d = 0; d < 4; d++) if (w & ~way_asleep & 1u << d && (rep || !(way & 1u << d))) key(S[d], rep);
    if (w != way) again = t + 380; else if (rep) again = t + 90;
    way = w;
  }
  if (q.empty()) { looked = false; return 0; }
  *e = q.front(); q.pop_front(); return 1;
}
void vv_let_go() {
  SDL_PumpEvents(); SDL_FlushEvents(SDL_CONTROLLERBUTTONDOWN, SDL_CONTROLLERBUTTONUP); SDL_FlushEvents(SDL_KEYDOWN, SDL_KEYUP); look();
  for (auto &p : pad) p.asleep = p.now, p.hit = 0;
  way_asleep = 15; std::deque<SDL_Event> r; for (auto &e : q) if (e.type == SDL_QUIT) r.push_back(e);
  q.swap(r);
}
VvPlay vv_play(int player, int players) {
  int n = 0; for (auto &p : pad) n += p.c != nullptr;
  bool own = players > 1 && n > 1 && player >= 0 && player < 4 && pad[player].c; VvPlay a;
  for (int i = 0; i < 4; i++) if (pad[i].c) {
    Pad &p = pad[i]; unsigned b = (p.now | p.hit) & ~p.asleep, d = p.now | p.hit; p.hit = 0; if (own && i != player) continue;
    auto on = [&b](int x) { return b >> x & 1; }; double v = fabs(p.x); v = v > .18 ? (v > .97 ? 1 : (v - .18) / .79) : 0; v = v * (.35 + .65 * v); if (v > fabs(a.steer)) a.steer = p.x < 0 ? -v : v;      // (fine near the middle, all it has at the edge)
    a.left |= d >> LEFT & 1; a.right |= d >> RIGHT & 1; a.rfire |= on(A) | on(RB); a.lfire |= on(X) | on(LB); a.fast |= on(B); a.turbo |= on(RT); a.recall |= on(LT); a.warp |= on(Y);
  }
  if (a.left && a.right) a.left = a.right = 0;
  return a;
}
bool vv_gone() { bool g = gone; gone = false; return g; }

unsigned vv_chance() {      // (the console has no clock to begin from; under test every game is the same)
  unsigned n = 1; const char *d = getenv("OWN_DRIVE"); FILE *f = d && *d == '2' ? nullptr : fopen("/dev/urandom", "rb");
  if (f) { if (fread(&n, sizeof n, 1, f) != 1) n = 1; fclose(f); }
  return n;
}
void vv_kept(const string &file) { rename((file + ".new").c_str(), file.c_str()); }
string vv_name(const string &s) {
  static const char *const N[][2] = {{"!FREAKOUT!", "All Levels, Mixed"}, {"!JUMPING_JACK!", "Mini Game: Jumping Jack"}, {"!OUTBREAK!", "Mini Game: Outbreak"}, {"!BARRIER!", "Mini Game: Barrier"}, {"!SITTING_DUCKS!", "Mini Game: Sitting Ducks"}, {"!HUNTER!", "Mini Game: Hunter"}, {"!INVADERS!", "Mini Game: Defender"}};
  for (auto &n : N) if (s == n[0]) return n[1];
  return s;
}
