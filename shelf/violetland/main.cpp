/* Violetland on the Velscour Vesper. The game's rules, numbers, pictures and sounds are those of the original by Nikita Makarov, Sergey Fedoseev and others (github.com/ooxi/violetland, nine thousand
   lines on SDL 1.2, old OpenGL and Boost, made for one player with a mouse); the engine under them is new: everything that moves comes off one sheet in one go, the light is reckoned here, and up to four
   heroines stand on one screen, each on a pad. Code under the original's licence, the GNU GPL version 3; its pictures and sounds CC BY-SA 3.0. */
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
#include "art.h"
using std::string; using std::vector; using std::max; using std::min;

static const int W = 854, H = 480, TILE = 512; static const double PI = 3.14159265358979, FULL = 1760;      // FULL: so much of the land is as wide as the screen for one alone
static SDL_Window *win; static SDL_Renderer *R; static float Z = 1; static bool quit; static Uint32 now;

// ---- chance, words, angles (degrees, 0 is up, as the original has them) ----
static unsigned dice = 1;
static unsigned roll() { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return dice; }
static int rnd(int n) { return (int)(roll() % (unsigned)n); }
static double frac() { return (roll() & 0xffffff) / 16777216.0; }
static bool luck(double p) { return frac() < p; }
static string str(const char *f, ...) { char t[400]; va_list a; va_start(a, f); vsnprintf(t, sizeof t, f, a); va_end(a); return t; }
static double fix(double a) { a = fmod(a, 360); return a > 180 ? a - 360 : a < -180 ? a + 360 : a; }
static double angle(double x, double y, double tx, double ty) { return atan2(tx - x, y - ty) * 180 / PI; }
static double dist(double x, double y, double u, double v) { return hypot(u - x, v - y); }
static double turned(double a, double to, double by) { double d = fix(to - a); return fix(fabs(d) <= by ? to : a + (d > 0 ? by : -by)); }

// ---- drawing: pieces of a sheet gathered and handed over together ----
struct Sheet { SDL_Texture *t = nullptr; float w = 1, h = 1; };
static Sheet sheet, ground, title_[2], *cur; static vector<SDL_Vertex> vert; static vector<int> nail;
static struct { float x, y, k; } eye = {0, 0, 1};      // where the land's (or a page's) own corner lies on the screen, and how large a unit is
static struct Light { float x, y, r, g, b, k0, k2; } light[8]; static int lights; static float amb[3] = {1, 1, 1};
static void flush() { if (!nail.empty()) SDL_RenderGeometry(R, cur->t, vert.data(), (int)vert.size(), nail.data(), (int)nail.size()); vert.clear(); nail.clear(); }
static void use(Sheet &s) { if (cur != &s) flush(); cur = &s; }
static void lit(float x, float y, float *c) { c[0] = amb[0]; c[1] = amb[1]; c[2] = amb[2]; for (int i = 0; i < lights; i++) { const Light &l = light[i]; float dx = x - l.x, dy = y - l.y, f = 1 / (l.k0 + l.k2 * (dx * dx + dy * dy)); c[0] += l.r * f; c[1] += l.g * f; c[2] += l.b * f; } }
static Uint8 byte(float v) { return (Uint8)(v <= 0 ? 0 : v >= 1 ? 255 : v * 255 + .5f); }
struct Ink { float r = 1, g = 1, b = 1, a = 1; };
static SDL_Vertex at(float x, float y, float u, float v, Ink c) { return {{eye.x + x * eye.k, eye.y + y * eye.k}, {byte(c.r), byte(c.g), byte(c.b), byte(c.a)}, {u, v}}; }
static void corners() { int n = (int)vert.size() - 4; for (int c : {0, 1, 2, 2, 1, 3}) nail.push_back(n + c); }
static void quad(SDL_FRect f, float ox, float oy, double x, double y, double ang, double scale, Ink c, bool shine) {      // f on the sheet; ox, oy: its corner as seen from the middle it turns about
  float sx = eye.x + (float)x * eye.k, sy = eye.y + (float)y * eye.k, far = (fabsf(ox) + fabsf(oy) + f.w + f.h) * (float)scale * eye.k; if (c.a <= 0 || sx < -far || sy < -far || sx > W * Z + far || sy > H * Z + far) return;
  float co = (float)(cos(ang * PI / 180) * scale), si = (float)(sin(ang * PI / 180) * scale);
  for (int i = 0; i < 4; i++) {
    float px = ox + (i & 1) * f.w, py = oy + (i >> 1) * f.h, wx = (float)x + px * co - py * si, wy = (float)y + px * si + py * co; Ink q = c; if (shine) { float l[3]; lit(wx, wy, l); q.r *= l[0]; q.g *= l[1]; q.b *= l[2]; }
    vert.push_back(at(wx, wy, (f.x + (i & 1) * f.w) / cur->w, (f.y + (i >> 1) * f.h) / cur->h, q));
  }
  corners(); if (vert.size() > 12000) flush();
}
static void put(int p, double x, double y, double ang = 0, double scale = 1, Ink c = {}, bool shine = false) { use(sheet); const Art &a = ART[p]; quad({(float)a.x, (float)a.y, (float)a.w, (float)a.h}, a.ox, a.oy, x, y, ang, scale, c, shine); }
static float WU, WV;      // a white spot on the sheet: all that is no picture is drawn with it, and stays in the same bundle
static void four(double x1, double y1, double x2, double y2, double x3, double y3, double x4, double y4, Ink a, Ink b) { use(sheet); vert.push_back(at((float)x1, (float)y1, WU, WV, a)); vert.push_back(at((float)x2, (float)y2, WU, WV, b)); vert.push_back(at((float)x3, (float)y3, WU, WV, a)); vert.push_back(at((float)x4, (float)y4, WU, WV, b)); corners(); }
static void line(double x, double y, double u, double v, double wide, Ink a, Ink b) { double d = dist(x, y, u, v); if (d < .01) return; double nx = (v - y) / d * wide / 2, ny = (x - u) / d * wide / 2; four(x + nx, y + ny, u + nx, v + ny, x - nx, y - ny, u - nx, v - ny, a, b); }
static void box(double x, double y, double w, double h, Ink a, Ink b) { four(x, y, x + w, y, x, y + h, x + w, y + h, a, b); }
static void ring(double x, double y, double r, double wide, Ink c) { for (int i = 0; i < 28; i++) { double a = i * PI / 14, b = (i + 1) * PI / 14, q = r + wide / 2, p = max(0., r - wide / 2); four(x + cos(a) * q, y + sin(a) * q, x + cos(b) * q, y + sin(b) * q, x + cos(a) * p, y + sin(a) * p, x + cos(b) * p, y + sin(b) * p, c, c); } }

struct Face { SDL_Texture *t = nullptr; SDL_Rect r[96]; int adv[96]; } face[4];      // Xolonium: 0 small, 1 for reading, 2 for what is chosen, 3 for heads
static const int SIZE[] = {11, 14, 20, 30};
static void faces() {
  for (int f = 0; f < 4; f++) {
    TTF_Font *o = TTF_OpenFont("art/Xolonium-Regular.ttf", (int)(SIZE[f] * Z + .5f)); if (!o) continue;
    int side = f > 2 ? 1024 : 512; if (Z > 2.3f) side *= 2;
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1024, side, 32, SDL_PIXELFORMAT_ABGR8888); int x = 1, y = 1, h = TTF_FontHeight(o); Face &a = face[f];
    for (int c = 0; c < 95; c++) {
      a.r[c] = {0, 0, 0, 0}; TTF_GlyphMetrics(o, (Uint16)(c + 32), nullptr, nullptr, nullptr, nullptr, &a.adv[c]); SDL_Surface *g = TTF_RenderGlyph_Blended(o, (Uint16)(c + 32), {255, 255, 255, 255}); if (!g) continue;
      if (x + g->w + 1 > 1024) x = 1, y += h + 1;
      SDL_SetSurfaceBlendMode(g, SDL_BLENDMODE_NONE); SDL_Rect d = {x, y, g->w, g->h}; SDL_BlitSurface(g, nullptr, s, &d); a.r[c] = {x, y, g->w, g->h}; x += g->w + 1; SDL_FreeSurface(g);
    }
    a.t = SDL_CreateTextureFromSurface(R, s); SDL_SetTextureBlendMode(a.t, SDL_BLENDMODE_BLEND); SDL_FreeSurface(s); TTF_CloseFont(o);
  }
}
static const Ink WHITE, GOLD = {1, .82f, .35f}, DIM = {.72f, .7f, .78f}, DARK = {.22f, .1f, .32f}, RED = {1, .35f, .3f};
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
enum { SHOT, RELOAD = SHOT + 8, BOOM = RELOAD + 8, HURT = BOOM + 2, KILLED = HURT + 3, GROWL, SOUNDS = GROWL + 5 };
static const char *const SOUND[SOUNDS] = {"AK-47-shot", "Flamethrower-shot", "Laser-shot", "M-32-shot", "Remington-870-shot", "SawedOff-Shotgun-shot", "UZI-shot", "PM-shot", "AK-47-reload", "Flamethrower-reload", "Laser-reload", "M-32-reload", "Remington-870-reload", "SawedOff-Shotgun-reload", "UZI-reload", "PM-reload", "explode-0", "explode-1", "player_hit_0", "player_hit_1", "player_hit_2", "player_killed", "runner0", "spider0", "spider1", "spider2", "zombie0"};
static Mix_Chunk *sound[SOUNDS]; static Mix_Music *song; static int playing;
static struct { int music = 5, sound = 6, reload = 1, take = 1, friends = 0, help = 1, stick = 0, lamp = 1; string name = "VIOLET"; } set;
static double view = FULL, camx, camy;
static void snd(int s, int ch, double x = 1e9) {      // on a channel of its own kind, so that a sound ends the one of its kind before it
  if (!sound[s] || !set.sound || Mix_PlayChannel(ch, sound[s], 0) < 0) return;
  double p = x > 1e8 ? 0 : max(-1., min(1., (x - camx) / view)); Mix_SetPanning(ch, (Uint8)(255 - max(0., p) * 150), (Uint8)(255 + min(0., p) * 150));
}
static void loud() { Mix_VolumeMusic(set.music * 10); Mix_Volume(-1, set.sound * 10); }
static void music(int n) { if (playing == n) return; playing = n; if (song) { Mix_HaltMusic(); Mix_FreeMusic(song); } song = Mix_LoadMUS(str("snd/0%d.ogg", n).c_str()); if (song) Mix_FadeInMusic(song, -1, 500); }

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

#include "game.h"
#include "pages.h"
static bool picture(const char *f, Sheet &s, bool see) {
  SDL_Surface *a = IMG_Load(f); if (!a) return false;
  SDL_Surface *b = SDL_ConvertSurfaceFormat(a, SDL_PIXELFORMAT_ABGR8888, 0); SDL_FreeSurface(a); if (!b) return false;
  s.w = (float)b->w; s.h = (float)b->h; s.t = SDL_CreateTextureFromSurface(R, b); SDL_FreeSurface(b); if (s.t) SDL_SetTextureBlendMode(s.t, see ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE); return s.t;
}
int main(int, char **) {
  const char *d = getenv("OWN_DRIVE"), *h = getenv("HOME"); FILE *f = d && *d == '2' ? nullptr : fopen("/dev/urandom", "rb"); if (f) { if (fread(&dice, sizeof dice, 1, f) != 1 || !dice) dice = 1; fclose(f); }      // (the console has no clock to begin from; under test every game is the same)
  home = string(h ? h : ".") + "/.violetland"; mkdir(home.c_str(), 0755); load();
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1"); if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER)) return 1;
  win = SDL_CreateWindow("Violetland", 0, 0, W, H, 0); R = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_TARGETTEXTURE); if (!R) return 1;
  int w, hi; SDL_GetRendererOutputSize(R, &w, &hi); Z = min(w / (float)W, hi / (float)H); if (w / (float)W < hi / (float)H * 1.002f && w / (float)W > hi / (float)H * .998f) Z = max(w / (float)W, hi / (float)H);
  SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG); TTF_Init(); if (Z < hi / (float)H - .02f || Z < w / (float)W - .02f) { SDL_Rect v = {(int)((w - W * Z) / 2), (int)((hi - H * Z) / 2), (int)(W * Z), (int)(H * Z)}; SDL_RenderSetViewport(R, &v); }
  if (!picture("art/sheet.png", sheet, true) || !picture("art/ground.png", ground, true) || !picture("art/title0.jpg", title_[0], false) || !picture("art/title1.jpg", title_[1], false)) return 1;
  WU = (ART[WHITE_].x + 4) / sheet.w; WV = (ART[WHITE_].y + 4) / sheet.h; faces();
  if (!Mix_OpenAudio(44100, AUDIO_S16SYS, 2, 1024)) { Mix_AllocateChannels(20); for (int i = 0; i < SOUNDS; i++) sound[i] = Mix_LoadWAV((string("snd/") + SOUND[i] + ".ogg").c_str()); }
  loud(); now = SDL_GetTicks(); go(TITLE); look(); let_go();
  Uint32 last = now; while (!quit) {
    Uint32 t = SDL_GetTicks(), ms = min(t - last, 100u); last = t; now += ms;      // (while the console's own menu is up, no time goes by here)
    look(); tick(ms); draw(); SDL_RenderPresent(R);
  }
  save(); Mix_HaltMusic(); if (song) Mix_FreeMusic(song); Mix_CloseAudio(); SDL_Quit(); return 0;
}
