// One window over the whole screen, and a GL context in it.
#ifndef VV_WINDOW_H
#define VV_WINDOW_H
#include "../common.h"
#include "gfx.h"
#include <poll.h>
extern const char *win_name; extern void (*win_key)(int code, bool down);   // set win_key before win_open to be told of a keyboard
bool win_open(bool see_through); void win_close(void);
int win_fd(void); bool win_pump(void);                 // false: the compositor is gone
bool win_ready(void); void win_size(int *w, int *h); void win_swap(void); int64_t win_waiting(void);   // how long a finished picture has gone unshown (a game stands in front)
#endif
