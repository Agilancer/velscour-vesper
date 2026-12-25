// What every game of the shelf that is written for SDL 2 has of the console, whatever it is (tools/shelf.sh links it in): the whole screen and no pointer, the console told when the first picture is there, pads for a game
// that knows only keys (`keys.h` in its folder), and a test's hand on it. Its own files are changed as little as can be (shelf/<game>/console.patch).
#include "../src/common.h"
#include <SDL.h>
extern int SDL_SendKeyboardKey(Uint8 state, SDL_Scancode k);      // (SDL's own, inside: a key as if it had been pressed)
#include <SDL_opengles2.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#ifdef KEYS
#include KEYS                                            // static const SDL_Scancode keys[][16] = {{a, b, x, y, back, left trigger, start, left stick, right stick, lb, rb, up, down, left, right, right trigger}, player two's ...}; with ALSO defined, also[][16] of the same: a second key of the same button
#else
static const SDL_Scancode keys[1][16];
#endif
#define KP ((int)(sizeof keys / sizeof *keys))
static int drive, asked_w, asked_h; static bool gl; static SDL_Window *win; static SDL_Renderer *ren;

// ---- before it begins ----
__attribute__((constructor)) static void first(void) {
  drive = getenv("OWN_DRIVE") ? atoi(getenv("OWN_DRIVE")) : 0; setenv("SDL_VIDEODRIVER", drive ? "offscreen" : "wayland", 0); setenv("SDL_AUDIODRIVER", drive ? "dummy" : "alsa", 0); if (!drive) setenv("SDL_RENDER_DRIVER", "opengles2", 0); else setenv("SDL_RENDER_DRIVER", "software", 0);
  SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1"); SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "1"); SDL_SetHint(SDL_HINT_RENDER_BATCHING, "1"); SDL_SetHint(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS, "0"); if (drive) SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0"); if (drive == 1) fcntl(0, F_SETFL, fcntl(0, F_GETFL) | O_NONBLOCK); }

// ---- pads, for a game that knows only keys ----
static bool by_keys; typedef struct { SDL_GameController *c; SDL_JoystickID id; int dir; } Pad; static Pad pad[4];
static void press(SDL_Scancode k, bool down) { static Uint8 n[SDL_NUM_SCANCODES]; if (!k || (!down && !n[k])) return; n[k] += down ? 1 : -1; if (n[k] == down) SDL_SendKeyboardKey(down ? SDL_PRESSED : SDL_RELEASED, k); }      // (two buttons may be the same key: it is up when both are)
static void key(int p, int b, bool down) {
  if (!by_keys || b < 0 || b > 15 || (KP > 1 && p >= KP)) return;
  press(keys[p % KP][b], down);
#ifdef ALSO
  press(also[p % KP][b], down);
#endif
}
static void toward(int p, int now) { int was = pad[p].dir; pad[p].dir = now; for (int i = 0; i < 4; i++) if ((was ^ now) & 1 << i) key(p, SDL_CONTROLLER_BUTTON_DPAD_UP + i, now >> i & 1); }      // the left stick as four keys
static int SDLCALL heard(void *u, SDL_Event *e) {
  (void)u; if (e->type == SDL_CONTROLLERDEVICEADDED) { SDL_GameController *c = SDL_GameControllerOpen(e->cdevice.which); if (!c) return 0; SDL_JoystickID id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(c)); for (int i = 0; i < 4; i++) if (pad[i].c && pad[i].id == id) { SDL_GameControllerClose(c); return 0; } for (int i = 0; i < 4; i++) if (!pad[i].c) { pad[i] = (Pad){c, id, 0}; return 0; } SDL_GameControllerClose(c); return 0; }
  int p = -1; SDL_JoystickID id = e->type == SDL_CONTROLLERAXISMOTION ? e->caxis.which : e->type == SDL_CONTROLLERBUTTONDOWN || e->type == SDL_CONTROLLERBUTTONUP ? e->cbutton.which : e->type == SDL_CONTROLLERDEVICEREMOVED ? e->cdevice.which : -1; if (id < 0) return 0; for (int i = 0; i < 4; i++) if (pad[i].c && pad[i].id == id) p = i; if (p < 0) return 0;
  if (e->type == SDL_CONTROLLERDEVICEREMOVED) { toward(p, 0); for (int b = 0; b < 16; b++) key(p, b, false); SDL_GameControllerClose(pad[p].c); pad[p] = (Pad){0}; return 0; } if (e->type != SDL_CONTROLLERAXISMOTION) { key(p, e->cbutton.button, e->type == SDL_CONTROLLERBUTTONDOWN); return 0; }
  int v = e->caxis.value, d = pad[p].dir; if (e->caxis.axis == SDL_CONTROLLER_AXIS_LEFTY) toward(p, (d & 12) | (v < -14000 ? 1 : 0) | (v > 14000 ? 2 : 0)); else if (e->caxis.axis == SDL_CONTROLLER_AXIS_LEFTX) toward(p, (d & 3) | (v < -14000 ? 4 : 0) | (v > 14000 ? 8 : 0)); else if (e->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) { static bool was[4]; if ((v > 9000) != was[p]) key(p, 15, was[p] = v > 9000); } else if (e->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT) { static bool was[4]; if ((v > 9000) != was[p]) key(p, 5, was[p] = v > 9000); }
  return 0; }
int own_pads(void); int own_pads(void) { int n = 0; for (int i = 0; i < 4; i++) n += pad[i].c != NULL; return n; }      // (how many pads there are: a game may ask)
int __real_SDL_NumJoysticks(void), __wrap_SDL_NumJoysticks(void); int __wrap_SDL_NumJoysticks(void) { return by_keys ? 0 : __real_SDL_NumJoysticks(); }      // (a game that is played by keys is not to hear of the pads as well)
static void pads_on(void) {                              // (each pad is opened as it comes, for a game that only looks for them when it begins)
  static bool on; if (on) return; on = true;
#ifdef KEYS
  by_keys = true;
#endif
  SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER); SDL_AddEventWatch(heard, NULL); }

// ---- the test's hand: OWN_DRIVE=1 by the real clock, OWN_DRIVE=2 by one of its own, which goes a sixtieth of a second a picture and as far as the game waits. A line a command on its input ----
//   pads N | gone P | pad P <button, lx, ly, rx, ry, lt or rt> V | key <its name> V | wait N (pictures) | shot file.bmp | state | quit
static double now_ = 1000; static long pics, asks; static int waits, idle; static Uint32 told; static SDL_Joystick *vp[4];
Uint32 __real_SDL_GetTicks(void), __wrap_SDL_GetTicks(void); Uint64 __real_SDL_GetTicks64(void), __wrap_SDL_GetTicks64(void), __real_SDL_GetPerformanceCounter(void), __wrap_SDL_GetPerformanceCounter(void); void __real_SDL_Delay(Uint32), __wrap_SDL_Delay(Uint32);
static double tick(void) { if (++asks > 2000) { asks = 0; now_ += 1; } return now_; }                      // (one that only looks at the clock until it is time gets there too. `told`: when it heard that it is to end)
Uint32 __wrap_SDL_GetTicks(void) { return drive == 2 ? (Uint32)tick() : __real_SDL_GetTicks(); }
Uint64 __wrap_SDL_GetTicks64(void) { return drive == 2 ? (Uint64)tick() : __real_SDL_GetTicks64(); }
Uint64 __wrap_SDL_GetPerformanceCounter(void) { return drive == 2 ? (Uint64)(tick() / 1000 * (double)SDL_GetPerformanceFrequency()) : __real_SDL_GetPerformanceCounter(); }
void __wrap_SDL_Delay(Uint32 ms) { idle = 0; if (drive == 2) { now_ += ms; asks = 0; usleep(50); } else __real_SDL_Delay(ms); }
int __real_SDL_RenderReadPixels(SDL_Renderer *, const SDL_Rect *, Uint32, void *, int);
static void shot(const char *f) {
  int w = 0, h = 0; SDL_Surface *s; if (gl) { SDL_GL_GetDrawableSize(win, &w, &h); s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ABGR8888); void (*rd)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *) = SDL_GL_GetProcAddress("glReadPixels"); Uint32 *a = malloc((size_t)(w * h) * 4); if (!rd || !a || !s) return; rd(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, a); for (int y = 0; y < h; y++) memcpy((char *)s->pixels + y * s->pitch, a + (h - 1 - y) * w, (size_t)w * 4); free(a); }
  else if (ren) { SDL_Rect r; SDL_Texture *t = SDL_GetRenderTarget(ren); SDL_SetRenderTarget(ren, NULL); SDL_GetRendererOutputSize(ren, &w, &h); r = (SDL_Rect){0, 0, w, h}; int lw, lh; SDL_RenderGetLogicalSize(ren, &lw, &lh); if (lw) SDL_RenderSetLogicalSize(ren, 0, 0); SDL_Rect v; SDL_RenderGetViewport(ren, &v); SDL_RenderSetViewport(ren, NULL); s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888); if (s) __real_SDL_RenderReadPixels(ren, &r, s->format->format, s->pixels, s->pitch); SDL_RenderSetViewport(ren, &v); if (lw) SDL_RenderSetLogicalSize(ren, lw, lh); SDL_SetRenderTarget(ren, t); }
  else s = win ? SDL_ConvertSurfaceFormat(SDL_GetWindowSurface(win), SDL_PIXELFORMAT_ARGB8888, 0) : NULL; if (s) SDL_SaveBMP(s, f), SDL_FreeSurface(s); }
static void do_(char *l) {
  static const char *const X[] = {"lx", "ly", "rx", "ry", "lt", "rt"}; char a[300] = ""; int p, v, n = 0;
  if (sscanf(l, "pads %d", &n) == 1) { if (!SDL_WasInit(SDL_INIT_GAMECONTROLLER)) SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER); for (int i = 0; i < n && i < 4; i++) if (!vp[i]) { SDL_VirtualJoystickDesc d = {.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION, .type = SDL_JOYSTICK_TYPE_GAMECONTROLLER, .naxes = SDL_CONTROLLER_AXIS_MAX, .nbuttons = 15, .vendor_id = 0x045e, .product_id = 0x028e, .name = "Xbox 360 Controller"}; vp[i] = SDL_JoystickOpen(SDL_JoystickAttachVirtualEx(&d)); if (!vp[i]) printf("no pad: %s\n", SDL_GetError()); else for (int x = 4; x < 6; x++) SDL_JoystickSetVirtualAxis(vp[i], x, -32768); } }
  else if (sscanf(l, "pad %d %290s %d", &p, a, &v) == 3 && p >= 0 && p < 4 && vp[p]) { int x = 0; while (x < 6 && strcmp(X[x], a)) x++; if (x < 6) SDL_JoystickSetVirtualAxis(vp[p], x, (Sint16)(x > 3 ? v * 2 - 32768 : v)); else SDL_JoystickSetVirtualButton(vp[p], SDL_GameControllerGetButtonFromString(a), (Uint8)v); }
  else if (sscanf(l, "gone %d", &p) == 1 && p >= 0 && p < 4 && vp[p]) { SDL_JoystickID me = SDL_JoystickInstanceID(vp[p]); SDL_JoystickClose(vp[p]); vp[p] = NULL; for (int i = 0; i < __real_SDL_NumJoysticks(); i++) if (SDL_JoystickGetDeviceInstanceID(i) == me) { SDL_JoystickDetachVirtual(i); break; } }
  else if (sscanf(l, "key %290[^0-9] %d", a, &v) == 2) { a[strcspn(a, "\n")] = 0; for (size_t i = strlen(a); i && a[i - 1] == ' ';) a[--i] = 0; SDL_SendKeyboardKey(v ? SDL_PRESSED : SDL_RELEASED, SDL_GetScancodeFromName(a)); }
  else if (sscanf(l, "wait %d", &n) == 1) waits = n; else if (sscanf(l, "shot %290s", a) == 1) { shot(a); printf("\nok\n"); }
  else if (!strncmp(l, "state", 5)) { int w = 0, h = 0; if (win) SDL_GetWindowSize(win, &w, &h); printf("\nstate pics=%ld ms=%ld w=%d h=%d gl=%d pads=%d\n", pics, (long)(drive == 2 ? now_ : __real_SDL_GetTicks()), w, h, gl, __real_SDL_NumJoysticks()); }
  else if (!strncmp(l, "quit", 4)) { SDL_Event e = {.type = SDL_QUIT}; SDL_PushEvent(&e); waits = 1 << 30; printf("\nbye\n"); } }
static void driven(void) {
  static char l[4096]; static size_t n; if (waits > 0) { waits--; return; }
  for (;;) { char *q; while ((q = strchr(l, '\n'))) { *q = 0; do_(l); n -= (size_t)(q + 1 - l); memmove(l, q + 1, n + 1); if (waits > 0) { fflush(stdout); return; } } fflush(stdout); ssize_t k = read(0, l + n, sizeof l - n - 1); if (!k && drive == 2) _exit(0); if (k <= 0) return; n += (size_t)k; l[n] = 0; } }

// ---- its window and its pictures ----
static int sync_ = 1;
static void ending(void) { if (told && __real_SDL_GetTicks() - told > 1500) { vlog("it was told to end and did not"); exit(0); } }
static void shown(void) { static bool said; ending(); pics++; idle = 0; if (!said) { said = true; tell_console("shown"); vlog("the first picture after %d ms", (int)__real_SDL_GetTicks()); } if (drive == 2) { double t = now_; now_ = (double)((long)(now_ * 60 / 1000 + 1e-6) + (sync_ ? 1 : 0)) * 1000 / 60; if (now_ < t) now_ = t; } if (drive) driven(); }
int __real_SDL_PollEvent(SDL_Event *), __wrap_SDL_PollEvent(SDL_Event *);                                    // (one that asks and asks and draws nothing: it would keep a core of the machine busy with that. A thousandth of a second each time is no loss; for a test, sixteen of them are as good as a picture)
static bool ours(const SDL_Event *e) { return by_keys && ((e->type >= SDL_JOYAXISMOTION && e->type < SDL_FINGERDOWN)); }
int __wrap_SDL_PollEvent(SDL_Event *e) {
  int r = __real_SDL_PollEvent(e); while (r && e && ours(e)) r = __real_SDL_PollEvent(e);
  if (r && e && e->type == SDL_QUIT && !told) told = SDL_max(1u, __real_SDL_GetTicks()); ending(); if (r || ++idle < 4) return r; if (drive == 2) now_ += 1, usleep(20); else __real_SDL_Delay(1); if (drive && idle % 16 == 0) driven(); return 0; }
SDL_Window *__real_SDL_CreateWindow(const char *, int, int, int, int, Uint32), *__wrap_SDL_CreateWindow(const char *, int, int, int, int, Uint32); SDL_Renderer *__real_SDL_CreateRenderer(SDL_Window *, int, Uint32), *__wrap_SDL_CreateRenderer(SDL_Window *, int, Uint32);
SDL_Window *__wrap_SDL_CreateWindow(const char *t, int x, int y, int w, int h, Uint32 f) {
  pads_on(); asked_w = w; asked_h = h; gl = f & SDL_WINDOW_OPENGL; f &= ~(Uint32)(SDL_WINDOW_FULLSCREEN | SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED | SDL_WINDOW_ALLOW_HIGHDPI);
  if (!drive) f |= SDL_WINDOW_FULLSCREEN_DESKTOP; else { const char *s = getenv("OWN_SIZE"); w = 1920; h = 1080; if (s) sscanf(s, "%dx%d", &w, &h); } win = __real_SDL_CreateWindow(t, x, y, w, h, f); SDL_ShowCursor(SDL_DISABLE); return win; }
int __real_SDL_SetWindowFullscreen(SDL_Window *, Uint32), __wrap_SDL_SetWindowFullscreen(SDL_Window *, Uint32); int __wrap_SDL_SetWindowFullscreen(SDL_Window *w, Uint32 f) { (void)w; (void)f; return 0; }      // (it is, and stays so)
void __real_SDL_SetWindowSize(SDL_Window *, int, int), __wrap_SDL_SetWindowSize(SDL_Window *, int, int); void __wrap_SDL_SetWindowSize(SDL_Window *w, int x, int y) { (void)w; (void)x; (void)y; }
SDL_Renderer *__wrap_SDL_CreateRenderer(SDL_Window *w, int i, Uint32 f) { (void)i; (void)f; ren = __real_SDL_CreateRenderer(w, -1, drive ? SDL_RENDERER_SOFTWARE | SDL_RENDERER_TARGETTEXTURE : SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_TARGETTEXTURE);
#ifdef LOGICAL
  if (ren) SDL_RenderSetLogicalSize(ren, asked_w, asked_h);      // (one that knows only the size it has asked for)
#endif
  return ren; }      // (always in step with the screen)
int __wrap_SDL_CreateWindowAndRenderer(int w, int h, Uint32 f, SDL_Window **a, SDL_Renderer **b); int __wrap_SDL_CreateWindowAndRenderer(int w, int h, Uint32 f, SDL_Window **a, SDL_Renderer **b) { *a = __wrap_SDL_CreateWindow("", 0, 0, w, h, f); *b = *a ? __wrap_SDL_CreateRenderer(*a, -1, 0) : NULL; return *b ? 0 : -1; }
void __real_SDL_RenderPresent(SDL_Renderer *), __wrap_SDL_RenderPresent(SDL_Renderer *); void __wrap_SDL_RenderPresent(SDL_Renderer *r) { if (drive) shown(); __real_SDL_RenderPresent(r); if (!drive) shown(); }      // (a picture is read before it is given away; and with no screen there, nothing else would ever empty what the driver has to do)
void __real_SDL_GL_SwapWindow(SDL_Window *), __wrap_SDL_GL_SwapWindow(SDL_Window *); void __wrap_SDL_GL_SwapWindow(SDL_Window *w) { if (drive) { shown(); static void (*done)(void); if (!done) done = (void (*)(void))SDL_GL_GetProcAddress("glFinish"); if (done) done(); } __real_SDL_GL_SwapWindow(w); if (!drive) shown(); }
int __real_SDL_RenderReadPixels(SDL_Renderer *, const SDL_Rect *, Uint32, void *, int), __wrap_SDL_RenderReadPixels(SDL_Renderer *, const SDL_Rect *, Uint32, void *, int);
int __wrap_SDL_RenderReadPixels(SDL_Renderer *r, const SDL_Rect *q, Uint32 f, void *to, int pitch) {          // (a game that draws small and lets SDL make it large keeps room for a small picture, and SDL would write the whole screen there: it gets the small one)
  int w, h, ok = -1; float sx, sy; SDL_Rect v; SDL_RenderGetLogicalSize(r, &w, &h); if (q || !w || SDL_GetRenderTarget(r)) return __real_SDL_RenderReadPixels(r, q, f, to, pitch); SDL_RenderGetViewport(r, &v); SDL_RenderGetScale(r, &sx, &sy);
  SDL_Surface *a = SDL_CreateRGBSurfaceWithFormat(0, (int)((float)v.w * sx + 1), (int)((float)v.h * sy + 1), 32, f ? f : SDL_PIXELFORMAT_ARGB8888), *b = SDL_CreateRGBSurfaceWithFormatFrom(to, w, h, 32, pitch, f ? f : SDL_PIXELFORMAT_ARGB8888);
  if (a && b && !(ok = __real_SDL_RenderReadPixels(r, NULL, a->format->format, a->pixels, a->pitch))) { SDL_SetSurfaceBlendMode(a, SDL_BLENDMODE_NONE); SDL_Rect s = {0, 0, a->w - 1, a->h - 1}; SDL_SoftStretch(a, &s, b, NULL); } SDL_FreeSurface(a); SDL_FreeSurface(b); return ok; }
int __real_SDL_GL_SetSwapInterval(int), __wrap_SDL_GL_SetSwapInterval(int); int __wrap_SDL_GL_SetSwapInterval(int i) { sync_ = i; return __real_SDL_GL_SetSwapInterval(i); }
int __real_SDL_UpdateWindowSurface(SDL_Window *), __wrap_SDL_UpdateWindowSurface(SDL_Window *); int __wrap_SDL_UpdateWindowSurface(SDL_Window *w) { if (drive) shown(); int r = __real_SDL_UpdateWindowSurface(w); if (!drive) shown(); return r; }
