/* vv.cc: what a console needs of Tower Toppler: the pads, the towers he has reached, chance, and the parts of its picture that made new pictures for every line */
#include "vv.h"
#include "decl.h"
#include "keyb.h"
#include <map>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int vv_held;
static SDL_GameController *pad[4]; static SDL_JoystickID who[4];

void vv_pads_begin() { SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER); }
void vv_look() {
  SDL_GameControllerUpdate(); vv_held = 0;
  for (int i = 0; i < 4; i++) if (pad[i] && !SDL_GameControllerGetAttached(pad[i])) { SDL_GameControllerClose(pad[i]); pad[i] = nullptr; }
  for (int j = 0; j < SDL_NumJoysticks(); j++) {
    SDL_JoystickID me = SDL_JoystickGetDeviceInstanceID(j); int i, none = -1;
    for (i = 0; i < 4; i++) { if (pad[i] && who[i] == me) break; if (!pad[i] && none < 0) none = i; }
    if (i == 4 && none >= 0 && SDL_IsGameController(j) && (pad[none] = SDL_GameControllerOpen(j))) who[none] = me;
  }
  for (auto p : pad) if (p) {
    auto b = [p](SDL_GameControllerButton n) { return SDL_GameControllerGetButton(p, n) != 0; }; auto a = [p](SDL_GameControllerAxis n) { return (int)SDL_GameControllerGetAxis(p, n); };
    int x = a(SDL_CONTROLLER_AXIS_LEFTX), y = a(SDL_CONTROLLER_AXIS_LEFTY);
    if (b(SDL_CONTROLLER_BUTTON_A) || b(SDL_CONTROLLER_BUTTON_B) || b(SDL_CONTROLLER_BUTTON_X) || b(SDL_CONTROLLER_BUTTON_Y) || b(SDL_CONTROLLER_BUTTON_LEFTSHOULDER) || b(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)
        || a(SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 9000 || a(SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 9000) vv_held |= fire_key;
    if (b(SDL_CONTROLLER_BUTTON_DPAD_UP)) vv_held |= up_key;
    if (b(SDL_CONTROLLER_BUTTON_DPAD_DOWN)) vv_held |= down_key;
    if (b(SDL_CONTROLLER_BUTTON_DPAD_LEFT)) vv_held |= left_key;
    if (b(SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) vv_held |= right_key;
    if (abs(y) > abs(x) && abs(y) > 13000) vv_held |= y < 0 ? up_key : down_key;      // four ways: he walks, or he takes a lift or a door
    else if (abs(x) > 10000) vv_held |= x < 0 ? left_key : right_key;
  }
}
int vv_button(int button, SDL_Keycode &s) {
  s = SDLK_UNKNOWN;
  switch (button) {
    case SDL_CONTROLLER_BUTTON_A: s = SDLK_RETURN; return fire_key;
    case SDL_CONTROLLER_BUTTON_B: s = SDLK_ESCAPE; return fire_key;
    case SDL_CONTROLLER_BUTTON_X: case SDL_CONTROLLER_BUTTON_Y: case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return fire_key;
    case SDL_CONTROLLER_BUTTON_START: s = VV_START; return break_key;
    case SDL_CONTROLLER_BUTTON_BACK: s = SDLK_ESCAPE; return break_key;
    case SDL_CONTROLLER_BUTTON_DPAD_UP: s = SDLK_UP; return up_key;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: s = SDLK_DOWN; return down_key;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: s = SDLK_LEFT; return left_key;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: s = SDLK_RIGHT; return right_key;
  }
  return 0;
}

unsigned vv_chance() {      // (the console has no clock to begin from; under test every game is the same)
  unsigned n = 1; const char *d = getenv("OWN_DRIVE"); FILE *f = d && *d == '2' ? nullptr : fopen("/dev/urandom", "rb");
  if (f) { if (fread(&n, sizeof n, 1, f) != 1) n = 1; fclose(f); }
  return n;
}

std::string vv_letter(char c, int by) {
  static const std::string all = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.!?"; int n = all.size(), at = all.find(c) == all.npos ? (by > 0 ? -1 : 0) : (int)all.find(c);
  return std::string(1, all[(at + by + n) % n]);
}

// The towers he has stood on: he may begin there again. A line a mission: how many, and its name
static std::map<std::string, int> reached; static bool read_;
static void read_them() {
  if (read_) return;
  read_ = true; FILE *f = open_local_config_file("towers"); if (!f) return;
  char l[200]; int n, at; while (fgets(l, sizeof l, f)) { l[strcspn(l, "\r\n")] = 0; if (sscanf(l, "%d %n", &n, &at) == 1 && n > 0 && n < 256 && l[at]) reached[l + at] = n; }
  fclose(f);
}
int vv_reached(const std::string &mission) { read_them(); auto i = reached.find(mission); return i == reached.end() ? 0 : i->second; }
void vv_reach(const std::string &mission, int tower) {
  if (tower <= vv_reached(mission)) return;
  reached[mission] = tower; FILE *f = create_local_config_file("towers"); if (!f) return;
  for (auto &i : reached) fprintf(f, "%d %s\n", i.second, i.first.c_str());
  fclose(f);
}

// A bar of one colour, let through as much as a says (255: nothing)
__attribute__((optimize("O3"))) static void blend(Uint32 *p, int n, Uint32 rb, Uint32 g, Uint32 keep) { for (int i = 0; i < n; i++) p[i] = 0xff000000 | ((((p[i] & 0xff00ff) * keep + rb) >> 8) & 0xff00ff) | ((((p[i] & 0xff00) * keep + g) >> 8) & 0xff00); }
void vv_bar(SDL_Surface *d, int x, int y, int w, int h, int r, int g, int b, int a) {
  SDL_Rect c = {x, y, w, h}, v; if (a <= 0 || !SDL_IntersectRect(&c, &d->clip_rect, &v)) return;
  Uint32 A = a + (a >> 7), rb = ((Uint32)r << 16 | b) * A, gg = ((Uint32)g << 8) * A;
  for (int j = 0; j < v.h; j++) blend((Uint32 *)((Uint8 *)d->pixels + (v.y + j) * d->pitch) + v.x, v.w, rb, gg, 256 - A);
}

// The water: every line of it is the line as far above its edge, bent by waves, half as bright and bluer the nearer it is. The waves repeat every 128 dots, so where a line looks is worked out once for those
void vv_water(SDL_Surface *d, int top, const Sint8 *waves, int t) {
  int W = d->w, H = d->h, pitch = d->pitch / 4; Uint32 *px = (Uint32 *)d->pixels;
  for (int y = 0, from = top - 1; y < H - top; y++, from--) {
    int dx[128], dy[128], off[128]; Uint32 blue = y >> 1, *to = px + (top + y) * pitch;
    for (int x = 0; x < 128; x++) {
      dx[x] = (waves[(x + y + 12 * t) & 0x7f] + waves[(2 * x - y + 11 * t) & 0x7f]) * y / (H / 2); dy[x] = (waves[(x - y + 13 * t) & 0x7f] + waves[(2 * x - 3 * y - 14 * t) & 0x7f]) * y / (H / 2); off[x] = dx[x] + dy[x] * pitch;
    }
    auto edge = [&](int x) { int sx = x + dx[x & 127], sy = from + dy[x & 127]; Uint32 s = sx < 0 || sx >= W || sy < 0 || sy >= H ? 0 : px[sy * pitch + sx]; to[x] = 0xff000000 | (((s >> 1) & 0x7f7f7f) + blue); };
    if (from < 34) { for (int x = 0; x < W; x++) edge(x); continue; }
    const Uint32 *s = px + from * pitch;
    for (int x = 0; x < 34; x++) edge(x);
    for (int x = 34; x < W - 34; x++) to[x] = 0xff000000 | (((s[x + off[x & 127]] >> 1) & 0x7f7f7f) + blue);
    for (int x = W - 34; x < W; x++) edge(x);
  }
}
