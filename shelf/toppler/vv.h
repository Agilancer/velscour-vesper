/* vv.h: what a console needs of Tower Toppler (vv.cc) */
#ifndef VV_TOPPLER_H
#define VV_TOPPLER_H
#include <SDL.h>
#include <string>

#define VV_START SDLK_F13                              /* START on a page: goes on in the menu before a game, back into the game in the one that halts it */
extern int vv_held;                                    /* what the pads hold now, as ttkeys */
void vv_pads_begin();
void vv_look();
int vv_button(int button, SDL_Keycode &s);             /* a pad's button: what it is in a game (ttkey), and on a page */
unsigned vv_chance();
void vv_bar(SDL_Surface *d, int x, int y, int w, int h, int r, int g, int b, int a);
void vv_water(SDL_Surface *d, int top, const Sint8 *waves, int t);
std::string vv_letter(char c, int by);                 /* the letter after or before this one, for a name by the pad */
int vv_reached(const std::string &mission);            /* the highest tower he has stood on there, from 0 */
void vv_reach(const std::string &mission, int tower);
#endif
