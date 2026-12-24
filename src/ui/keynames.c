// The buttons' names, for the screens (vesperd has its own in src/pads.c, with all that goes with real controllers).
#include "../pads.h"
#include <string.h>
const char *const KEYS[K_N] = {"a", "b", "x", "y", "lb", "rb", "back", "start", "guide", "l3", "r3", "up", "down", "left", "right", "lt", "rt"};
int key_named(const char *s) { for (int i = 0; i < K_N; i++) if (!strcmp(s, KEYS[i])) return i; return -1; }
