/* pads.c */
#ifndef VV_OURS
#define VV_OURS
#include <stdio.h>
#include <stdlib.h>
#include "SDL.h"
#include <SDL/pads.h>
int vv_poll(SDL_Event *e);
int vv_pads_on(void);
void vv_begin(void);
int vv_play(int paused);
unsigned vv_chance(void);
char *vv_scores(void);
#endif
