#pragma once
#include <SDL.h>
#define SMOOTHING_OFF 0
#ifdef __cplusplus
extern "C"
#endif
SDL_Surface *zoomSurface(SDL_Surface *, double, double, int);
