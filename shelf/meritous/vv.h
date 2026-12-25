/* vv.c */
#ifndef VV_OURS
#define VV_OURS
#include <SDL.h>
#define VW 854      /* the picture: as wide as a TV (it was 640) */
#define VH 480
#define MID (VW / 2)
#define WIDER (VW - 640)
enum { DO_A = 1, DO_B = 2, DO_X = 4, DO_Y = 8, DO_START = 16, DO_BACK = 32, DO_UP = 64, DO_DOWN = 128, DO_LEFT = 256, DO_RIGHT = 512, DO_RT = 1024 };
void vv_open(void);
void vv_show(void);
void vv_palette(const SDL_Color *c);
SDL_Surface *vv_load(const char *file);
SDL_Surface *vv_wide(const char *file);
int vv_poll(SDL_Event *e);
int vv_held(void);
int vv_new(void);
void vv_forget(void);
void vv_leave(void);
unsigned vv_chance(void);
void vv_middle(int y, const char *s, int c);
void vv_play(const char *file, int loud);
void vv_hum(const char *file, int loud);
void vv_music(int track, int loud);
#endif
