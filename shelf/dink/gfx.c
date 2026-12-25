// What FreeDink takes from SDL2_gfx, in a few lines: a picture at another size, nearest dots; and a clock that keeps to so many pictures a second
#include "SDL2_framerate.h"
#include "SDL2_rotozoom.h"
SDL_Surface *zoomSurface(SDL_Surface *s, double zx, double zy, int smooth) {
  (void)smooth; int w = (int)(s->w * zx), h = (int)(s->h * zy), B = s->format->BytesPerPixel; if (w < 1) w = 1; if (h < 1) h = 1; SDL_PixelFormat *f = s->format; SDL_Surface *d = SDL_CreateRGBSurface(0, w, h, f->BitsPerPixel, f->Rmask, f->Gmask, f->Bmask, f->Amask); if (!d) return NULL;
  if (f->palette) SDL_SetPaletteColors(d->format->palette, f->palette->colors, 0, f->palette->ncolors);
  SDL_LockSurface(s); SDL_LockSurface(d);
  for (int y = 0; y < h; y++) { const Uint8 *a = (Uint8 *)s->pixels + (Sint64)y * s->h / h * s->pitch; Uint8 *b = (Uint8 *)d->pixels + y * d->pitch;
    for (int x = 0; x < w; x++) { const Uint8 *p = a + (Sint64)x * s->w / w * B; for (int i = 0; i < B; i++) *b++ = p[i]; } }
  SDL_UnlockSurface(d); SDL_UnlockSurface(s); return d; }
void SDL_initFramerate(FPSmanager *m) { m->rate = 30; m->from = SDL_GetTicks(); m->n = 0; }
int SDL_setFramerate(FPSmanager *m, Uint32 rate) { if (rate != m->rate) { m->rate = rate; m->from = SDL_GetTicks(); m->n = 0; } return 0; }
Uint32 SDL_framerateDelay(FPSmanager *m) { Uint32 now = SDL_GetTicks(), to = m->from + (Uint32)((Uint64)++m->n * 1000 / m->rate); if (now < to && to - now < 200) SDL_Delay(to - now); else if (now - to > 50 || now < to) { m->from = now; m->n = 0; } return 0; }
