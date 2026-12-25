#pragma once
#include <SDL.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct { Uint32 rate, from, n; } FPSmanager;
void SDL_initFramerate(FPSmanager *); int SDL_setFramerate(FPSmanager *, Uint32); Uint32 SDL_framerateDelay(FPSmanager *);
#ifdef __cplusplus
}
#endif
