// pads.c: the pads of FreeGish, in place of its src/input/joystick.c: whatever the pad, its buttons are A 0, B 1, X 2, Y 3, and 8 is what chooses on a page (A) and halts the game (START); stick and cross are one. Up to four, each a player of its own.
#include "../sdl/sdl.h"
#include <SDL.h>
#include <string.h>
#include "../input/joystick.h"
#include "../input/keyboard.h"
#include "../game/config.h"
int numofjoysticks, joystickenabled, joystickused; SDL_Joystick *joy[16]; _joystick joystick[16]; _prevjoystick prevjoystick[16]; int pads_page;      // (a page is there: said by checkmenuitems)
static SDL_GameController *c[4]; static SDL_JoystickID id[4];
int joysticknumofinputs(int n) { (void)n; return 4; }
void setupjoysticks(void) { SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER); }
void checkjoystick(void) {
  SDL_GameControllerUpdate(); for (int i = 0; i < 4; i++) if (c[i] && !SDL_GameControllerGetAttached(c[i])) { SDL_GameControllerClose(c[i]); c[i] = NULL; }
  for (int j = 0; j < SDL_NumJoysticks(); j++) { SDL_JoystickID me = SDL_JoystickGetDeviceInstanceID(j); int i, free_ = -1; for (i = 0; i < 4; i++) { if (c[i] && id[i] == me) break; if (!c[i] && free_ < 0) free_ = i; } if (i == 4 && free_ >= 0 && SDL_IsGameController(j) && (c[free_] = SDL_GameControllerOpen(j))) id[free_] = me; }
  numofjoysticks = 4; if (pads_page > 0) pads_page--;
  for (int i = 0; i < 4; i++) {
    memcpy(&prevjoystick[i], &joystick[i], sizeof joystick[0]); _joystick *k = &joystick[i]; memset(k, 0, sizeof *k); strcpy(k->name, c[i] ? "" : "NO PAD"); k->numofbuttons = 9; k->numofaxes = 2; if (!c[i]) continue;
#define B(x) SDL_GameControllerGetButton(c[i], SDL_CONTROLLER_BUTTON_##x)
    int x = SDL_GameControllerGetAxis(c[i], SDL_CONTROLLER_AXIS_LEFTX), y = SDL_GameControllerGetAxis(c[i], SDL_CONTROLLER_AXIS_LEFTY); k->axis[0] = x < -10000 || B(DPAD_LEFT) ? -1 : x > 10000 || B(DPAD_RIGHT) ? 1 : 0; k->axis[1] = y < -10000 || B(DPAD_UP) ? 1 : y > 10000 || B(DPAD_DOWN) ? -1 : 0;
    k->button[0] = B(A); k->button[1] = B(B) || SDL_GameControllerGetAxis(c[i], SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 9000; k->button[2] = B(X) || SDL_GameControllerGetAxis(c[i], SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 9000; k->button[3] = B(Y); 
    int go = pads_page ? B(A) || B(START) : 0, back = pads_page ? B(B) || B(BACK) : B(START); static int all[4], went[4], left[4]; int now = B(A) | B(START) << 1 | B(B) << 2 | B(BACK) << 3, new = now & ~all[i]; all[i] = now;      // (what was held when a page came or went is not a press on it)
    went[i] = go && (new & 3 || went[i]); left[i] = back && (new & 14 || left[i]); k->button[8] = went[i]; if (left[i]) keyboard[SDL_SCANCODE_ESCAPE] = 1; } }
