/* vv.c: what a console needs of Meritous. A picture as wide as a TV, in the game's own 256 greys, coloured as it is shown; the pads (any of them plays); sounds loaded once; songs */
#include "vv.h"
#include <SDL/pads.h>
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern SDL_Surface *screen; void draw_text(int x, int y, char *str, Uint8 c);
static SDL_Surface *tv; static Uint32 colour[256]; static SDL_Color grey[256]; static int was, fresh, deaf;

void vv_leave(void) { Mix_HaltMusic(); Mix_HaltChannel(-1); Mix_CloseAudio(); SDL_Quit(); exit(0); }
void vv_open(void) {
    int i; if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) SDL_Init(SDL_INIT_VIDEO);
    if (!(tv = SDL_SetVideoMode(VW, VH, 32, SDL_SWSURFACE))) { fprintf(stderr, "no picture: %s\n", SDL_GetError()); exit(1); }
    SDL_WM_SetCaption("Meritous", "Meritous"); SDL_ShowCursor(0); for (i = 0; i < 256; i++) { grey[i].r = grey[i].g = grey[i].b = i; }
    screen = SDL_CreateRGBSurface(SDL_SWSURFACE, VW, VH, 8, 0, 0, 0, 0); SDL_SetPalette(screen, SDL_LOGPAL, grey, 0, 256); vv_palette(grey);
    if (Mix_OpenAudio(44100, AUDIO_S16SYS, 2, 1024) < 0) fprintf(stderr, "no sound: %s\n", SDL_GetError()); Mix_AllocateChannels(16); vv_pads(); }

/* ---- the picture ---- */
void vv_palette(const SDL_Color *c) { int i; for (i = 0; i < 256; i++) colour[i] = SDL_MapRGB(tv->format, c[i].r, c[i].g, c[i].b); }
void vv_show(void) {
    int x, y; SDL_LockSurface(tv); for (y = 0; y < VH; y++) { const Uint8 *s = (Uint8 *)screen->pixels + y * screen->pitch; Uint32 *d = (Uint32 *)((Uint8 *)tv->pixels + y * tv->pitch); for (x = 0; x < VW; x++) d[x] = colour[s[x]]; }
    SDL_UnlockSurface(tv); SDL_Flip(tv); }
SDL_Surface *vv_load(const char *file) {      /* a picture as greys, whatever it was kept as */
    int x, y; SDL_Surface *s = IMG_Load(file), *d; if (!s) { fprintf(stderr, "no %s: %s\n", file, SDL_GetError()); exit(1); }
    d = SDL_CreateRGBSurface(SDL_SWSURFACE, s->w, s->h, 8, 0, 0, 0, 0); SDL_SetPalette(d, SDL_LOGPAL, grey, 0, 256); SDL_LockSurface(s);
    for (y = 0; y < s->h; y++) for (x = 0; x < s->w; x++) { const Uint8 *p = (Uint8 *)s->pixels + y * s->pitch + x * s->format->BytesPerPixel; Uint8 r, g, b; Uint32 v = 0; memcpy(&v, p, s->format->BytesPerPixel); SDL_GetRGB(v, s->format, &r, &g, &b); ((Uint8 *)d->pixels)[y * d->pitch + x] = (r + g + b) / 3; }
    SDL_UnlockSurface(s); SDL_FreeSurface(s); return d; }
SDL_Surface *vv_wide(const char *file) {      /* a picture of 640 dots, its two edges drawn out to the sides of the TV */
    int x, y; SDL_Surface *s = vv_load(file), *d = SDL_CreateRGBSurface(SDL_SWSURFACE, VW, VH, 8, 0, 0, 0, 0); SDL_SetPalette(d, SDL_LOGPAL, grey, 0, 256);
    for (y = 0; y < VH && y < s->h; y++) for (x = 0; x < VW; x++) { int f = x - (VW - s->w) / 2; ((Uint8 *)d->pixels)[y * d->pitch + x] = ((Uint8 *)s->pixels)[y * s->pitch + (f < 3 ? 3 : f > s->w - 4 ? s->w - 4 : f)]; }
    SDL_FreeSurface(s); return d; }
void vv_middle(int y, const char *s, int c) { draw_text((VW - (int)strlen(s) * 8) / 2, y, (char *)s, c); }

/* ---- the pads: all of them are the one player's ---- */
static int look(void) {
    static const int AT[10] = {VV_A, VV_B, VV_X, VV_Y, VV_START, VV_BACK, VV_UP, VV_DOWN, VV_LEFT, VV_RIGHT}; int p, i, n = 0; vv_pads();
    for (p = 0; p < 4; p++) if (vv_pad_there(p)) {
        int x = vv_pad_axis(p, VV_LX), y = vv_pad_axis(p, VV_LY), ax = abs(x), ay = abs(y); for (i = 0; i < 10; i++) if (vv_pad_button(p, AT[i])) n |= 1 << i;
        if (vv_pad_axis(p, VV_RT) > 9000 || vv_pad_axis(p, VV_LT) > 9000 || vv_pad_button(p, VV_RB) || vv_pad_button(p, VV_LB)) n |= DO_RT;
        if (ax > 11000 && ax * 5 > ay * 2) n |= x < 0 ? DO_LEFT : DO_RIGHT;
        if (ay > 11000 && ay * 5 > ax * 2) n |= y < 0 ? DO_UP : DO_DOWN; }
    return n; }
int vv_poll(SDL_Event *e) {      /* the keys of a keyboard, one by one; then, once, a look at the pads */
    while (SDL_PollEvent(e)) { if (e->type == SDL_QUIT) vv_leave(); if (e->type == SDL_KEYDOWN || e->type == SDL_KEYUP) return 1; }
    { int n = look(); deaf &= n; fresh = n & ~was & ~deaf; was = n; } return 0; }
int vv_held(void) { return was & ~deaf; }
int vv_new(void) { return fresh; }
void vv_forget(void) { was = look(); deaf = was & ~(DO_UP | DO_DOWN | DO_LEFT | DO_RIGHT); fresh = 0; }      /* (what is held now counts again once it was let go of) */

unsigned vv_chance(void) { unsigned n = 1; const char *d = getenv("OWN_DRIVE"); FILE *f = d && *d == '2' ? NULL : fopen("/dev/urandom", "rb"); if (f) { if (!fread(&n, sizeof n, 1, f)) n = 1; fclose(f); } return n; }      /* (the console has no clock to begin from; under test every dome is the same) */

/* ---- sounds: each is read from the card once ---- */
static Mix_Chunk *sound(const char *file) {
    static struct { char *name; Mix_Chunk *c; } all[32]; int i; for (i = 0; i < 32 && all[i].name; i++) if (!strcmp(all[i].name, file)) return all[i].c;
    if (i == 32) return NULL; all[i].name = strdup(file); return all[i].c = Mix_LoadWAV(file); }
void vv_play(const char *file, int loud) { Mix_Chunk *c = sound(file); int i; if (c) for (i = 8; i < 16; i++) if (!Mix_Playing(i)) { Mix_Volume(i, loud < 0 ? 0 : loud > 128 ? 128 : loud); Mix_PlayChannel(i, c, 0); return; } }
void vv_hum(const char *file, int loud) {      /* the circuit, for as long as it is charged or fills up again */
    static const char *on; if (on != file) { Mix_HaltChannel(0); on = file; if (file) { Mix_Chunk *c = sound(file); if (c) Mix_PlayChannel(0, c, -1); } }
    Mix_Volume(0, loud < 0 ? 0 : loud > 128 ? 128 : loud); }
void vv_music(int track, int loud) {      /* its own music was not free: songs of C-Dogs' stand for its thirteen */
    static const char *const FILES[13] = {"halls", "deeper", "junk", "doors", "tense", "title", "curse", "battle", "battle", "battle", "last", "after", "last"}; static const char *on; static Mix_Music *m; const char *f = track < 0 || track > 12 ? NULL : FILES[track];
    Mix_VolumeMusic(loud); if (f == on) return; on = f; if (m) { Mix_HaltMusic(); Mix_FreeMusic(m); m = NULL; }
    if (f) { char s[64]; snprintf(s, sizeof s, "dat/m/%s.ogg", f); if ((m = Mix_LoadMUS(s))) Mix_PlayMusic(m, -1); } }
