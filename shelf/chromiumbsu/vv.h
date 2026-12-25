/* put before every source file of Chromium B.S.U. (vv.cpp) */
#ifndef VV_CHROMIUM_H
#define VV_CHROMIUM_H
#define PACKAGE "chromium-bsu"
#define PACKAGE_STRING "Chromium B.S.U. 0.9.16.1"
class Text; class Audio;
extern int vv_due;            /* steps of the game that are due for this picture: one, where the screen keeps its sixty a second */
extern float vv_half;         /* how far a wide screen reaches to either side, where the ships fly */
Text *vv_letters();
Audio *vv_sound();
unsigned vv_chance();
void vv_menu();                /* what START does in the menu, while a game waits */
extern int vv_best_skill, vv_best_rank;      /* the newest name among the best */
void vv_middle(const char *line, float y, float size, float alpha);      /* a line of small letters over the field */
#endif
