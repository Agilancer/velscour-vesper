/* pads.cc */
#ifndef VV_PADS
#define VV_PADS
#include <string>
#include "SDL.h"
int vv_poll(SDL_Event *e);
int vv_pads_on(void);
void vv_begin(void);
int vv_play(bool paused);
unsigned vv_chance(void);
std::string vv_home(void);
#endif
