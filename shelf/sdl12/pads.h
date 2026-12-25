/* pads as they are (shelf/sdl12/two.c), for a game that is taught them: four at most; buttons and axes by the numbers SDL 2 gives them */
#ifndef VV_PADS_H
#define VV_PADS_H
#ifdef __cplusplus
extern "C" {
#endif
enum { VV_A, VV_B, VV_X, VV_Y, VV_BACK, VV_GUIDE, VV_START, VV_LS, VV_RS, VV_LB, VV_RB, VV_UP, VV_DOWN, VV_LEFT, VV_RIGHT };
enum { VV_LX, VV_LY, VV_RX, VV_RY, VV_LT, VV_RT };
int vv_pads(void), vv_pad_there(int pad), vv_pad_button(int pad, int button), vv_pad_axis(int pad, int axis);      /* how many; is it there; 0 or 1; -32768 to 32767, a trigger from 0 */
extern int vv_still;      /* 1: new colours are not shown at once, but with the next picture (a game that changes some with every picture would show each twice) */
#ifdef __cplusplus
}
#endif
#endif
