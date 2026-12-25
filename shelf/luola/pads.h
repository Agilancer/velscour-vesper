/* the pads (pads.c): in its menus they press the keys it knows (key.which says whose pad it was), in play each flies its own ship */
#include <SDL/SDL.h>
int vv_poll(SDL_Event *e);
int vv_wait(SDL_Event *e);
extern int vv_gave_up;
void vv_begin(void);
int vv_play(void);
int vv_pads_on(void);
unsigned vv_chance(void);
