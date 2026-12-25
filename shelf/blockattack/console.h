// Read before each of the game's files: where its files are, and a clock that stands still while the game does
#pragma once
#ifdef __cplusplus
#include <SDL.h>
#define SHAREDIR "share"
extern "C" int own_pads(void);                                       // (how many pads there are)
Uint32 vv_ticks(void); void vv_hold(bool on);
void vv_repeat(void); void vv_say(const char *s, int y = 750, int size = 24); bool vv_pause(void);
void vv_alone(bool on);                                              // (alone: every pad is the first player's)
#define SDL_GetTicks vv_ticks
#endif
