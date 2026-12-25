/* stage.h: what the engines of our own on the shelf have in common (SDL 2): a page of 854 x 480 that fills any screen, pictures off sheets handed over in bundles, letters, sounds, music, pads, a place for what is kept.
   Each of them includes it once, from its one source file; not everybody uses all of it. Built into a game it goes under that game's licence. */
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma once
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <SDL_ttf.h>
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <sys/stat.h>
using std::string; using std::vector; using std::max; using std::min;

static const int W = 854, H = 480; static const double PI = 3.14159265358979;      // the page every game draws on; Z: how many dots of the screen one of it is
static SDL_Window *win; static SDL_Renderer *R; static float Z = 1; static bool quit; static Uint32 now;

// ---- chance, words ----
static unsigned dice = 1;
static unsigned roll() { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return dice; }
static int rnd(int n) { return (int)(roll() % (unsigned)n); }
static double frac() { return (roll() & 0xffffff) / 16777216.0; }
static bool luck(double p) { return frac() < p; }
static string str(const char *f, ...) { char t[400]; va_list a; va_start(a, f); vsnprintf(t, sizeof t, f, a); va_end(a); return t; }
static double dist(double x, double y, double u, double v) { return hypot(u - x, v - y); }

// ---- drawing: pieces of a sheet gathered and handed over together ----
struct Art { short x, y, w, h; float ox, oy; };      // where a picture lies on its sheet, and its corner as seen from the middle it turns about: a game's bake.py writes them
struct Sheet { SDL_Texture *t = nullptr; float w = 1, h = 1; };
static Sheet *cur; static vector<SDL_Vertex> vert; static vector<int> nail;
static struct Eye { float x, y, k; } eye = {0, 0, 1};      // where the land's (or a page's) own corner lies on the screen, and how large a unit is
static void flush() { if (!nail.empty()) SDL_RenderGeometry(R, cur->t, vert.data(), (int)vert.size(), nail.data(), (int)nail.size()); vert.clear(); nail.clear(); }
static void use(Sheet &s) { if (cur != &s) flush(); cur = &s; }
static Uint8 byte(float v) { return (Uint8)(v <= 0 ? 0 : v >= 1 ? 255 : v * 255 + .5f); }
struct Ink { float r = 1, g = 1, b = 1, a = 1; };
static SDL_Vertex at(float x, float y, float u, float v, Ink c) { return {{eye.x + x * eye.k, eye.y + y * eye.k}, {byte(c.r), byte(c.g), byte(c.b), byte(c.a)}, {u, v}}; }
static void corners() { int n = (int)vert.size() - 4; for (int c : {0, 1, 2, 2, 1, 3}) nail.push_back(n + c); }
static void quad(SDL_FRect f, float ox, float oy, double x, double y, double ang, double scale, Ink c, bool turned = false) {      // f on the sheet; ox, oy: its corner as seen from the middle it turns about
  float sx = eye.x + (float)x * eye.k, sy = eye.y + (float)y * eye.k, far = (fabsf(ox) + fabsf(oy) + f.w + f.h) * (float)scale * eye.k; if (c.a <= 0 || sx < -far || sy < -far || sx > W * Z + far || sy > H * Z + far) return;
  float co = (float)(cos(ang * PI / 180) * scale), si = (float)(sin(ang * PI / 180) * scale);
  for (int i = 0; i < 4; i++) {
    float px = ox + (i & 1) * f.w, py = oy + (i >> 1) * f.h, wx = (float)x + px * co - py * si, wy = (float)y + px * si + py * co; 
    vert.push_back(at(wx, wy, (f.x + ((i & 1) != turned) * f.w) / cur->w, (f.y + (i >> 1) * f.h) / cur->h, c));
  }
  corners(); if (vert.size() > 12000) flush();
}
static void put(Sheet &s, const Art &a, double x, double y, double ang = 0, double scale = 1, Ink c = {}) { use(s); quad({(float)a.x, (float)a.y, (float)a.w, (float)a.h}, a.ox, a.oy, x, y, ang, scale, c); }
static Sheet *plain; static float WU, WV;      // a white spot on a sheet: all that is no picture is drawn with it, and stays in the same bundle
static void four(double x1, double y1, double x2, double y2, double x3, double y3, double x4, double y4, Ink a, Ink b) { use(*plain); vert.push_back(at((float)x1, (float)y1, WU, WV, a)); vert.push_back(at((float)x2, (float)y2, WU, WV, b)); vert.push_back(at((float)x3, (float)y3, WU, WV, a)); vert.push_back(at((float)x4, (float)y4, WU, WV, b)); corners(); }
static void line(double x, double y, double u, double v, double wide, Ink a, Ink b) { double d = dist(x, y, u, v); if (d < .01) return; double nx = (v - y) / d * wide / 2, ny = (x - u) / d * wide / 2; four(x + nx, y + ny, u + nx, v + ny, x - nx, y - ny, u - nx, v - ny, a, b); }
static void box(double x, double y, double w, double h, Ink a, Ink b) { four(x, y, x + w, y, x, y + h, x + w, y + h, a, b); }
static void ring(double x, double y, double r, double wide, Ink c) { for (int i = 0; i < 28; i++) { double a = i * PI / 14, b = (i + 1) * PI / 14, q = r + wide / 2, p = max(0., r - wide / 2); four(x + cos(a) * q, y + sin(a) * q, x + cos(b) * q, y + sin(b) * q, x + cos(a) * p, y + sin(a) * p, x + cos(b) * p, y + sin(b) * p, c, c); } }

static void panel(double x, double y, double w, double h, Ink a, Ink b) {      // in pieces: SDL's own drawing, which the tests use, leaves out what is too large
  int n = (int)ceil(w / 160), m = (int)ceil(h / 60); auto c = [&](int i) { float v = i / (float)n; return Ink{a.r + (b.r - a.r) * v, a.g + (b.g - a.g) * v, a.b + (b.b - a.b) * v, a.a + (b.a - a.a) * v}; }; for (int j = 0; j < m; j++) for (int i = 0; i < n; i++) box(x + w * i / n, y + h * j / m, w / n, h / m, c(i), c(i + 1));
}
static void dim(float a, float r = 0, float g = 0, float b = 0) { flush(); SDL_FRect d = {0, 0, W * Z, H * Z}; SDL_SetRenderDrawColor(R, byte(r), byte(g), byte(b), byte(a)); SDL_RenderFillRectF(R, &d); }

struct Face { SDL_Texture *t = nullptr; SDL_Rect r[96]; int adv[96]; } face[4];      // 0 small, 1 for reading, 2 for what is chosen, 3 for heads
static void faces(const char *file, const int *size) {
  for (int f = 0; f < 4; f++) {
    TTF_Font *o = TTF_OpenFont(file, (int)(size[f] * Z + .5f)); if (!o) continue;
    int side = size[f] > 24 ? 1024 : 512; if (Z > 2.3f) side *= 2;
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1024, side, 32, SDL_PIXELFORMAT_ABGR8888); int x = 1, y = 1, h = TTF_FontHeight(o); Face &a = face[f];
    for (int c = 0; c < 95; c++) {
      a.r[c] = {0, 0, 0, 0}; TTF_GlyphMetrics(o, (Uint16)(c + 32), nullptr, nullptr, nullptr, nullptr, &a.adv[c]); SDL_Surface *g = TTF_RenderGlyph_Blended(o, (Uint16)(c + 32), {255, 255, 255, 255}); if (!g) continue;
      if (x + g->w + 1 > 1024) x = 1, y += h + 1;
      SDL_SetSurfaceBlendMode(g, SDL_BLENDMODE_NONE); SDL_Rect d = {x, y, g->w, g->h}; SDL_BlitSurface(g, nullptr, s, &d); a.r[c] = {x, y, g->w, g->h}; x += g->w + 1; SDL_FreeSurface(g);
    }
    a.t = SDL_CreateTextureFromSurface(R, s); SDL_SetTextureBlendMode(a.t, SDL_BLENDMODE_BLEND); SDL_FreeSurface(s); TTF_CloseFont(o);
  }
}
static const Ink WHITE, GOLD = {1, .82f, .35f}, DIM = {.72f, .72f, .76f}, RED = {1, .35f, .3f};
static float words(const string &s, float x, float y, int f = 1, int side = 0, Ink c = WHITE) {      // side: 0 from x on, 1 about x, 2 up to x, -1 only how long it is
  Face &a = face[f]; if (!a.t) return 0;
  float w = 0; for (char ch : s) if (ch >= 32 && ch < 127) w += a.adv[ch - 32] / Z;
  if (side < 0) return w;
  flush(); x -= side * w / 2; bool dark = c.r + c.g + c.b < 1.2f;
  for (int pass = dark ? 1 : 0; pass < 2; pass++) {
    float u = (x + (pass ? 0 : 1)) * Z, v = (y + (pass ? 0 : 1)) * Z; SDL_SetTextureColorMod(a.t, pass ? byte(c.r) : 0, pass ? byte(c.g) : 0, pass ? byte(c.b) : 0); SDL_SetTextureAlphaMod(a.t, byte(pass ? c.a : c.a * .75f));
    for (char ch : s) if (ch >= 32 && ch < 127) { SDL_Rect &r = a.r[ch - 32]; SDL_FRect d = {roundf(u), roundf(v), (float)r.w, (float)r.h}; SDL_RenderCopyF(R, a.t, &r, &d); u += (float)a.adv[ch - 32]; }
  }
  return w;
}

// ---- sounds ----
static vector<Mix_Chunk *> sound; static Mix_Music *song; static string playing; static int vol_music = 7, vol_sound = 8;      // 0 to 10
static void sounds(const char *const *name, int n) { if (Mix_OpenAudio(44100, AUDIO_S16SYS, 2, 1024)) return; Mix_AllocateChannels(24); for (int i = 0; i < n; i++) sound.push_back(Mix_LoadWAV((string("snd/") + name[i]).c_str())); }
static void snd(int s, int ch = -1, double side = 0, double loud_ = 1) {      // side: -1 on the left to 1 on the right
  if (s >= (int)sound.size() || !sound[(size_t)s] || !vol_sound || (ch = Mix_PlayChannel(ch, sound[(size_t)s], 0)) < 0) return;
  double p = max(-1., min(1., side)); Mix_SetPanning(ch, (Uint8)(255 - max(0., p) * 150), (Uint8)(255 + min(0., p) * 150)); Mix_Volume(ch, (int)(vol_sound * 11 * loud_));
}
static void loud() { Mix_VolumeMusic(vol_music * 10); }
static void music(const string &n) { if (playing == n) return; playing = n; if (song) { Mix_HaltMusic(); Mix_FreeMusic(song); song = nullptr; } if (n.empty()) return; song = Mix_LoadMUS(("snd/" + n).c_str()); if (song) Mix_FadeInMusic(song, -1, 500); }

// ---- pads ----
enum { A = SDL_CONTROLLER_BUTTON_A, B = SDL_CONTROLLER_BUTTON_B, X = SDL_CONTROLLER_BUTTON_X, Y = SDL_CONTROLLER_BUTTON_Y, BACK = SDL_CONTROLLER_BUTTON_BACK, START = SDL_CONTROLLER_BUTTON_START, LB = SDL_CONTROLLER_BUTTON_LEFTSHOULDER, RB = SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, UP = SDL_CONTROLLER_BUTTON_DPAD_UP, DOWN = SDL_CONTROLLER_BUTTON_DPAD_DOWN, LEFT = SDL_CONTROLLER_BUTTON_DPAD_LEFT, RIGHT = SDL_CONTROLLER_BUTTON_DPAD_RIGHT, LT = 25, RT };
#define BIT(b) (1u << (b))
struct Pad { SDL_GameController *c; SDL_JoystickID id; unsigned now, tap, asleep, way, old; Uint32 again; double x, y, rx, ry; };      // tap: pressed since the look before; way: the cross or the stick, again and again while it is held
static Pad pad[4]; static bool gone; static unsigned key, way; static int only = -1;      // key: what a page is told, by every pad or by one alone
static bool on(int b) { return (key | way) >> b & 1; }
static void look() {
  SDL_Event r; for (auto &p : pad) p.tap = p.way = 0;
  while (SDL_PollEvent(&r)) {
    if (r.type == SDL_QUIT) quit = true;
    if (r.type == SDL_CONTROLLERBUTTONDOWN) for (auto &p : pad) if (p.c && p.id == r.cbutton.which) p.tap |= BIT(r.cbutton.button);
  }
  for (int j = 0; j < SDL_NumJoysticks(); j++) {
    SDL_JoystickID me = SDL_JoystickGetDeviceInstanceID(j); int i, none = -1;
    for (i = 0; i < 4; i++) { if (pad[i].c && pad[i].id == me) break; if (!pad[i].c && none < 0) none = i; }
    if (i == 4 && none >= 0 && SDL_IsGameController(j)) if (SDL_GameController *c = SDL_GameControllerOpen(j)) { pad[none] = {}; pad[none].c = c; pad[none].id = me; pad[none].asleep = ~0u; }
  }
  key = way = 0; const unsigned CROSS = BIT(UP) | BIT(DOWN) | BIT(LEFT) | BIT(RIGHT);
  for (int i = 0; i < 4; i++) if (pad[i].c) {
    Pad &p = pad[i]; if (!SDL_GameControllerGetAttached(p.c)) { SDL_GameControllerClose(p.c); p = {}; gone = true; continue; }
    auto ax = [&](SDL_GameControllerAxis a) { return SDL_GameControllerGetAxis(p.c, a) / 32767.0; }; unsigned was = p.now;
    p.now = 0; for (int b = 0; b < SDL_CONTROLLER_BUTTON_MAX; b++) if (SDL_GameControllerGetButton(p.c, (SDL_GameControllerButton)b)) p.now |= BIT(b);
    if (ax(SDL_CONTROLLER_AXIS_TRIGGERLEFT) > .3) p.now |= BIT(LT); if (ax(SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > .3) p.now |= BIT(RT);
    p.tap |= p.now & ~was & (BIT(LT) | BIT(RT)); p.x = ax(SDL_CONTROLLER_AXIS_LEFTX); p.y = ax(SDL_CONTROLLER_AXIS_LEFTY); p.rx = ax(SDL_CONTROLLER_AXIS_RIGHTX); p.ry = ax(SDL_CONTROLLER_AXIS_RIGHTY); p.asleep &= p.now;
    unsigned w = (p.now | p.tap) & CROSS; if (fabs(p.y) > .5 && fabs(p.y) > fabs(p.x)) w |= p.y < 0 ? BIT(UP) : BIT(DOWN); else if (fabs(p.x) > .5) w |= p.x < 0 ? BIT(LEFT) : BIT(RIGHT);
    if (w != p.old) p.way = w & ~p.old, p.again = now + 380; else if (w && (int)(now - p.again) >= 0) p.way = w, p.again = now + 90;
    p.old = w; if (only < 0 || only == i) key |= p.tap & ~CROSS, way |= p.way;
  }
}
static void let_go() { key = way = 0; for (auto &p : pad) p.asleep = p.now, p.tap = p.way = 0; }      // what is held now counts only once it has been let go

// ---- a name that is written into a file and read back; the machine around a game ----
static string home;      // where it keeps what it keeps
static string safe(string s) { for (char &c : s) if (c < 33 || c > 90) c = c == ' ' ? '_' : '*'; return s.empty() ? "_" : s.substr(0, 10); }
static string shown(string s) { for (char &c : s) if (c == '_') c = ' '; return s; }
static bool picture(const char *f, Sheet &s, bool see) {
  SDL_Surface *a = IMG_Load(f); if (!a) return false;
  SDL_Surface *b = SDL_ConvertSurfaceFormat(a, SDL_PIXELFORMAT_ABGR8888, 0); SDL_FreeSurface(a); if (!b) return false;
  s.w = (float)b->w; s.h = (float)b->h; s.t = SDL_CreateTextureFromSurface(R, b); SDL_FreeSurface(b); if (s.t) SDL_SetTextureBlendMode(s.t, see ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE); return s.t;
}
static void plain_is(Sheet &s, const Art &a) { plain = &s; WU = (a.x + a.w / 2.f) / s.w; WV = (a.y + a.h / 2.f) / s.h; }
static bool curtain_up(const char *name, const char *folder) {      // a window, a renderer, pads, letters
  const char *d = getenv("OWN_DRIVE"), *h = getenv("HOME"); FILE *f = d && *d == '2' ? nullptr : fopen("/dev/urandom", "rb"); if (f) { if (fread(&dice, sizeof dice, 1, f) != 1 || !dice) dice = 1; fclose(f); }      // (the console has no clock to begin from; under test every game is the same)
  home = string(h ? h : ".") + "/" + folder; mkdir(home.c_str(), 0755);
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1"); if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER)) return false;
  win = SDL_CreateWindow(name, 0, 0, W, H, 0); R = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_TARGETTEXTURE); if (!R) return false;
  int w, hi; SDL_GetRendererOutputSize(R, &w, &hi); Z = min(w / (float)W, hi / (float)H); if (w / (float)W < hi / (float)H * 1.002f && w / (float)W > hi / (float)H * .998f) Z = max(w / (float)W, hi / (float)H);
  SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG); TTF_Init(); if (Z < hi / (float)H - .02f || Z < w / (float)W - .02f) { SDL_Rect v = {(int)((w - W * Z) / 2), (int)((hi - H * Z) / 2), (int)(W * Z), (int)(H * Z)}; SDL_RenderSetViewport(R, &v); }
  return true;
}
template <class Tick, class Draw> static void play(Tick tick, Draw draw) {      // (while the console's own menu is up, no time goes by here)
  look(); let_go(); Uint32 last = SDL_GetTicks(); while (!quit) { Uint32 t = SDL_GetTicks(), ms = min(t - last, 100u); last = t; now += ms; look(); tick(ms); draw(); SDL_RenderPresent(R); }
}
static void curtain_down() { Mix_HaltMusic(); if (song) Mix_FreeMusic(song); Mix_HaltChannel(-1); for (auto *c : sound) if (c) Mix_FreeChunk(c); Mix_CloseAudio(); for (auto &p : pad) if (p.c) SDL_GameControllerClose(p.c); TTF_Quit(); IMG_Quit(); SDL_DestroyRenderer(R); SDL_DestroyWindow(win); SDL_Quit(); }
