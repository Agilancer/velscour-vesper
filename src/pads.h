// Controllers. vesperd alone opens the real ones, whatever their make, and speaks of them two ways:
//  - to the console's own screens, as named presses (KEYS below) down its socket;
//  - to a game, as a virtual Xbox 360 controller that keeps its place (player 1 to 4) through a lost battery or a
//    dropped Bluetooth link. Every pad looks the same to every game, the guide button never reaches one, and rumble
//    asked of the virtual pad is played on the real one.
// Keyboards are read as well (arrows, Enter, Esc...) but never held back from a game: the compositor gives it those.
#ifndef VV_PADS_H
#define VV_PADS_H
#include <poll.h>
#include <stdbool.h>
#include <stddef.h>
enum { K_A, K_B, K_X, K_Y, K_LB, K_RB, K_BACK, K_START, K_GUIDE, K_L3, K_R3, K_UP, K_DOWN, K_LEFT, K_RIGHT, K_LT, K_RT, K_N };
#define SLOTS 4                                     // so many can play
extern const char *const KEYS[K_N];
int key_named(const char *s);

typedef struct {
  void (*key)(int pad, int key, bool down);         // pad -1: a keyboard
  void (*text)(const char *utf8);                   // what a keyboard typed
  void (*changed)(void);                            // a controller came or went
  void (*lost)(int slot);                           // one that was playing went
  void (*raw)(int pad, const char *what);           // while learning: "b304", "a17-" (axis 17 toward its low end)
} PadHooks;
bool pads_init(const PadHooks *h);                  // false: this machine has no /dev/input to watch
void pads_quit(void);
int pads_pollfds(struct pollfd *p, int max);        // fill in what to wait on
void pads_handle(const struct pollfd *p, int n);
void pads_route(bool to_game);                      // who hears them from now on; everything held is let go first
int pads_count(void);
char *pads_list(char *out, size_t n);               // a line each: slot|name|battery or -1|kind|vendor:product
char *pads_makes(char out[SLOTS + 1]);              // whose names each player's buttons bear: x Xbox, s PlayStation, p PlayStation 5, n Nintendo, j one Joy-Con on its side; - nobody there
void pads_learn(bool on);
bool pads_teach(int pad, const char *map);          // "a=b304 up=a17- ...", kept for that make of pad from now on
#endif
