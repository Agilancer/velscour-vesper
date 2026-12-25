/* pads.cc: the pads of the two gauchos, the game's clock, its one place that shows a picture */
#ifndef VV_GAUCHO_H
#define VV_GAUCHO_H
#include <SDL/SDL.h>
#define DATADIR "."
#define VERSION "0.97.8"
enum { VV_K_LEFT, VV_K_RIGHT, VV_K_UP, VV_K_DOWN, VV_K_A, VV_K_B, VV_K_START, VV_K_BACK, VV_K_N };
extern int vv_pair, vv_steps, vv_shown;      /* two play; steps the game has made (100 a second); this picture is on the screen */
int vv_pads_on(void);                       /* how many pads there are */
void vv_poll(void); void vv_clear(void);    /* before the steps of a picture, and after them */
int vv_hit(int k);                          /* a button of anybody's was pressed (with a stick held it comes again and again); true once */
int vv_hold(int who, int k);                /* held now: by him if two play, by anybody if one does */
int vv_fire(int who); int vv_sweep(int who);
void vv_show(SDL_Surface *s); void vv_blue(SDL_Surface *s);      /* a picture to the screen; the second gaucho's clothes */
SDL_Surface *vv_fit(SDL_Surface *s);        /* a picture as the screen has them */
unsigned vv_chance(void); char *vv_file(const char *name);
void vv_write(char *name);                  /* a letter of a name chosen and changed by the pad */
static inline void vv_flip(SDL_Surface *s) { SDL_Flip(s); }      /* (the game itself shows nothing: it did so in the middle of its steps) */
#undef SDL_Flip
#undef SDL_UpdateRect
#undef SDL_UpdateRects
#define SDL_Flip(s) ((void)0)
#define SDL_UpdateRect(s, x, y, w, h) ((void)0)
#define SDL_UpdateRects(s, n, r) vv_show(s)
#endif
