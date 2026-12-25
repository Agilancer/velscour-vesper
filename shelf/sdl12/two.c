// two.c: the side of the bridge that sees SDL 2 (sdl12.sh). The table sdl12-compat looks its functions up in; pictures, letters and songs handed over as bare memory (one.c makes old surfaces of them); and the pads.
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define G(n) extern void n##_(void) __asm__(#n);
#include "two.h"
#undef G
#define G(n) {#n, (void *)n##_},
static const struct { const char *name; void *at; } all[] = {
#include "two.h"
  {NULL, NULL}};
static int SDLCALL desk(int at, SDL_DisplayMode *m) { int r = SDL_GetDesktopDisplayMode(at, m); if (!r && getenv("OWN_DRIVE")) { const char *s = getenv("OWN_SIZE"); m->w = 1920; m->h = 1080; if (s) sscanf(s, "%dx%d", &m->w, &m->h); } return r; }      // (a test's screen is as large as it says: own.c)
void *vv_two(const char *n) { if (!strcmp(n, "SDL_GetDesktopDisplayMode")) return (void *)desk; for (int i = 0; all[i].name; i++) if (!strcmp(all[i].name, n)) return all[i].at; return NULL; }

// ---- pictures: what is asked for lies in memory; what comes back is told by its shape, and freed by vv_done ----
typedef struct { int w, h, pitch, bits; unsigned r, g, b, a, keyed, key; unsigned char pal[256][4]; int colours; void *pixels, *own; } Shape;
static int shape(SDL_Surface *s, Shape *o) {
  if (!s) return 0; if (s->format->BitsPerPixel != 8 && s->format->BitsPerPixel != 24 && s->format->BitsPerPixel != 32) { SDL_Surface *t = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0); SDL_FreeSurface(s); if (!(s = t)) return 0; }
  memset(o, 0, sizeof *o); SDL_LockSurface(s); o->w = s->w; o->h = s->h; o->pitch = s->pitch; o->bits = s->format->BitsPerPixel; o->r = s->format->Rmask; o->g = s->format->Gmask; o->b = s->format->Bmask; o->a = s->format->Amask; o->pixels = s->pixels; o->own = s;
  if (s->format->palette) { o->colours = s->format->palette->ncolors; memcpy(o->pal, s->format->palette->colors, 4 * o->colours); } Uint32 k; if (!SDL_GetColorKey(s, &k)) { o->keyed = 1; o->key = k; } return 1; }
void vv_done(void *own) { SDL_UnlockSurface(own); SDL_FreeSurface(own); }
int vv_picture(const void *at, int n, const char *type, Shape *o) { SDL_RWops *f = SDL_RWFromConstMem(at, n); return f && shape(type ? IMG_LoadTyped_RW(f, 1, type) : IMG_Load_RW(f, 1), o); }
int vv_letters(void *font, const void *text, int kind, int how, unsigned fg, unsigned bg, Shape *o) {      // kind: Latin 1, UTF-8, 16 bits; how: solid, shaded, blended
  SDL_Color c = {fg & 255, fg >> 8 & 255, fg >> 16 & 255, 255}, b = {bg & 255, bg >> 8 & 255, bg >> 16 & 255, 255}; SDL_Surface *s = NULL;
#define EACH(x) how == 0 ? TTF_Render##x##_Solid(font, text, c) : how == 1 ? TTF_Render##x##_Shaded(font, text, c, b) : TTF_Render##x##_Blended(font, text, c)
  s = kind == 0 ? (EACH(Text)) : kind == 1 ? (EACH(UTF8)) : (EACH(UNICODE)); return shape(s, o); }
void *vv_font(void *at, int n, int size) { return TTF_OpenFontRW(SDL_RWFromConstMem(at, n), 1, size); }
void *vv_sound(const void *at, int n) { return Mix_LoadWAV_RW(SDL_RWFromConstMem(at, n), 1); }
void *vv_song(const void *at, int n) { return Mix_LoadMUS_RW(SDL_RWFromConstMem(at, n), 1); }
void vv_song_done(void *m) { Mix_FreeMusic(m); }

// ---- pads ----
static struct { SDL_GameController *c; SDL_JoystickID id; } pad[4];
static void come(int at) {
  SDL_GameController *c = SDL_IsGameController(at) ? SDL_GameControllerOpen(at) : NULL; if (!c) return; SDL_JoystickID id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(c)); for (int i = 0; i < 4; i++) if (pad[i].c && pad[i].id == id) { SDL_GameControllerClose(c); return; }
  for (int i = 0; i < 4; i++) if (!pad[i].c) { pad[i].c = c; pad[i].id = id; return; } SDL_GameControllerClose(c); }
static int SDLCALL heard(void *u, SDL_Event *e) {
  (void)u; if (e->type == SDL_CONTROLLERDEVICEADDED) come(e->cdevice.which); else if (e->type == SDL_CONTROLLERDEVICEREMOVED) for (int i = 0; i < 4; i++) if (pad[i].c && pad[i].id == e->cdevice.which) { SDL_GameControllerClose(pad[i].c); pad[i].c = NULL; } return 0; }
static void begin(void) { static int on; if (on) return; on = 1; SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER); SDL_AddEventWatch(heard, NULL); for (int i = 0; i < SDL_NumJoysticks(); i++) come(i); }
int vv_pads(void) { begin(); int n = 0; for (int i = 0; i < 4; i++) if (pad[i].c) n = i + 1; return n; }
int vv_pad_there(int p) { begin(); return p >= 0 && p < 4 && pad[p].c; }
int vv_pad_button(int p, int b) { begin(); return p >= 0 && p < 4 && pad[p].c && SDL_GameControllerGetButton(pad[p].c, b); }
int vv_pad_axis(int p, int a) { begin(); return p >= 0 && p < 4 && pad[p].c ? SDL_GameControllerGetAxis(pad[p].c, a) : 0; }
