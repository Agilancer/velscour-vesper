/* pads.h: Triplane by pads, in place of its mouse and its joysticks */
#ifndef PADS_H
#define PADS_H
bool spot(int x, int y, int x0, int x1, int y0, int y1);      /* is the pointer there? (and: here is something to point at) */
inline bool within(int x, int y, int x0, int x1, int y0, int y1) { return x >= x0 && x <= x1 && y >= y0 && y <= y1; }
int pad_key(int take);      /* what a pad says to a page: 27 for B, 0 for nothing */
bool pad_new(int pad, int button);      /* newly pressed since one last asked */
bool pad_pause();      /* START was pressed: it stands still; is it given up? */
void pad_fly(int pad, bool hangar, int angle, bool upside, int *down, int *up, int *power, int *roll, int *guns, int *bombs);
bool pad_spell(char *name, int most);      /* a name by the cross; is it done? */
void hangar_words(int l);      /* under the panel of the bombs, the ammunition and the fuel */
void board_pads();      /* the board's own buttons, and what they do */
#endif
