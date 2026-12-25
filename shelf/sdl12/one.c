// one.c: the side of the bridge that sees SDL 1.2 (sdl12.sh): old SDL_image, SDL_ttf and SDL_mixer, where they deal in old surfaces and old streams. The rest of theirs is as it was, and goes to the new ones by itself.
#include "SDL.h"
#include "SDL_image.h"
#include "SDL_mixer.h"
#include "SDL_ttf.h"
#include <stdlib.h>
#include <string.h>
typedef struct { int w, h, pitch, bits; unsigned r, g, b, a, keyed, key; unsigned char pal[256][4]; int colours; void *pixels, *own; } Shape;
extern int vv_picture(const void *, int, const char *, Shape *), vv_letters(void *, const void *, int, int, unsigned, unsigned, Shape *); extern void vv_done(void *), *vv_font(void *, int, int), *vv_sound(const void *, int), *vv_song(const void *, int), vv_song_done(void *);
static void *slurp(SDL_RWops *f, int close, int *n) {
  if (!f) return NULL; int at = SDL_RWtell(f), end = SDL_RWseek(f, 0, RW_SEEK_END); SDL_RWseek(f, at, RW_SEEK_SET); char *b = end > at ? malloc(end - at + 1) : NULL; *n = 0; if (b) while (*n < end - at) { int k = SDL_RWread(f, b + *n, 1, end - at - *n); if (k <= 0) break; *n += k; } if (close) SDL_RWclose(f); return b; }
static SDL_Surface *surface(Shape *o) {
  SDL_Surface *s = SDL_CreateRGBSurface(SDL_SWSURFACE | (o->a ? SDL_SRCALPHA : 0), o->w, o->h, o->bits, o->r, o->g, o->b, o->a); if (s) { int row = o->w * o->bits / 8; SDL_LockSurface(s); for (int y = 0; y < o->h; y++) memcpy((char *)s->pixels + y * s->pitch, (char *)o->pixels + y * o->pitch, row); SDL_UnlockSurface(s);
    if (o->colours) { SDL_Color c[256]; for (int i = 0; i < o->colours; i++) c[i] = (SDL_Color){o->pal[i][0], o->pal[i][1], o->pal[i][2], 0}; SDL_SetColors(s, c, 0, o->colours); } if (o->keyed) SDL_SetColorKey(s, SDL_SRCCOLORKEY, o->key); }
  vv_done(o->own); return s; }
SDL_Surface *IMG_LoadTyped_RW(SDL_RWops *f, int close, char *type) { int n; void *b = slurp(f, close, &n); Shape o; SDL_Surface *s = b && vv_picture(b, n, type, &o) ? surface(&o) : NULL; free(b); return s; }
SDL_Surface *IMG_Load_RW(SDL_RWops *f, int close) { return IMG_LoadTyped_RW(f, close, NULL); }
SDL_Surface *IMG_Load(const char *name) { const char *e = strrchr(name, '.'); return IMG_LoadTyped_RW(SDL_RWFromFile(name, "rb"), 1, e ? (char *)e + 1 : NULL); }
TTF_Font *TTF_OpenFontRW(SDL_RWops *f, int close, int size) { int n; void *b = slurp(f, close, &n); return b ? vv_font(b, n, size) : NULL; }      // (its file stays as long as the game does)
#define RGB_(c) ((c).r | (c).g << 8 | (unsigned)(c).b << 16)
#define LETTERS(x, kind, T) \
  SDL_Surface *TTF_Render##x##_Solid(TTF_Font *f, const T *t, SDL_Color c) { Shape o; return vv_letters(f, t, kind, 0, RGB_(c), 0, &o) ? surface(&o) : NULL; } \
  SDL_Surface *TTF_Render##x##_Shaded(TTF_Font *f, const T *t, SDL_Color c, SDL_Color b) { Shape o; return vv_letters(f, t, kind, 1, RGB_(c), RGB_(b), &o) ? surface(&o) : NULL; } \
  SDL_Surface *TTF_Render##x##_Blended(TTF_Font *f, const T *t, SDL_Color c) { Shape o; return vv_letters(f, t, kind, 2, RGB_(c), 0, &o) ? surface(&o) : NULL; }
LETTERS(Text, 0, char) LETTERS(UTF8, 1, char) LETTERS(UNICODE, 2, Uint16)
Mix_Chunk *Mix_LoadWAV_RW(SDL_RWops *f, int close) { int n; void *b = slurp(f, close, &n), *c = b ? vv_sound(b, n) : NULL; free(b); return c; }
static struct { void *song, *at; } songs[64];      // a song is read while it plays: its file is kept until the song is done with
Mix_Music *Mix_LoadMUS_RW(SDL_RWops *f) { int n; void *b = slurp(f, 0, &n), *m = b ? vv_song(b, n) : NULL; if (!m) { free(b); return NULL; } for (int i = 0; i < 64; i++) if (!songs[i].song) { songs[i].song = m; songs[i].at = b; break; } return m; }
int vv_still;
void Mix_FreeMusic(Mix_Music *m) { if (!m) return; vv_song_done(m); for (int i = 0; i < 64; i++) if (songs[i].song == m) { free(songs[i].at); songs[i].song = songs[i].at = NULL; } }
