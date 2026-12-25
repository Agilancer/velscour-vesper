// What screen.c gives the rest of the game (the console's port of SDL Sopwith)
#ifndef VV_SCREEN_H
#define VV_SCREEN_H
#include <stdbool.h>
extern int vv_wide; extern bool vv_two, vv_smooth;      // how many dots wide a pilot's view is; two pilots; pictures between the game's ten turns a second
int vv_pads(void);
bool vv_second(void), vv_halt(void);      // is there a second pad (a page asks for it); START: the halt, true if there was one
void vv_layout(bool two), vv_half(int n), vv_paint(int part, bool ring), vv_wait(int ms), vv_box(int row, int rows, int cols), vv_words(int col, int row, int colour, const char *s);
#endif
