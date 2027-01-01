// The backgrounds that are no pictures (skies.c): called by scene.c
#ifndef VV_SKIES_H
#define VV_SKIES_H
#include <stdbool.h>
int sky_rows(const char *id);                           // how many rows of dots it is drawn in; 0: there is none of that name
bool sky_draw(const char *id, float W, float H, float camx);
const char *sky_id(int i);                             // the i-th of them; NULL: there are no more
#endif
