/* pads.cpp */
#ifndef VV_OURS
#define VV_OURS
#include "SDL.h"
#include <SDL/pads.h>
#include <string>
extern float vv_wide;      /* how much wider than 4:3 the screen is */
extern bool vv_start;      /* START, just now */
int vv_pads_on();
void vv_tick();
Uint32 vv_now();
void vv_menu();
void vv_begin();
void vv_let_go();
void vv_play(bool halted, bool two);
unsigned vv_chance();
char *vv_file(const char *name);
#endif
