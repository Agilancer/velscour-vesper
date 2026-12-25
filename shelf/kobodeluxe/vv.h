/* vv.h: see vv.cpp */
#ifndef VV_H
#define VV_H
enum { VW = 854, VH = 480 };      /* the picture: its own pixels one for one, on a screen as wide as a TV */
struct vv_pad_t { int x, y, fire; };      /* where the stick or the cross points (-1, 0, 1), and whether a trigger or a button is held */
void vv_look();                            /* at the pads: with every picture, so that no short press is lost */
void vv_steer(int menu);                   /* what they say goes to the game: once a step of it */
void vv_sky(int xo, int yo);               /* the stars at both sides of the machine */
unsigned vv_chance();
#endif
