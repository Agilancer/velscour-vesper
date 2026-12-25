// pads.c: Neverball's pads, in place of its share/joy.c: whatever the pad, its buttons and sticks come as the numbers Neverball gives an Xbox pad (share/config.c). Every pad plays; the cross is the left stick; the triggers turn the view like the shoulders.
#include <SDL.h>
#include "joy.h"
#include "state.h"
#define PADS 4
static SDL_GameController *c[PADS]; static int was[PADS], from = -1; static float at[4];
void joy_init(void) { SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER); }
void joy_quit(void) { for (int i = 0; i < PADS; i++) if (c[i]) SDL_GameControllerClose(c[i]); }
void joy_add(int device) { (void)device; }
void joy_remove(int instance) { (void)instance; }
int joy_button(int instance, int b, int d) { (void)instance; (void)b; (void)d; return 1; }
void joy_axis(int instance, int a, float v) { (void)instance; (void)a; (void)v; }
int joy_poll(void) {
  static const char of[] = { SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_START };
  static const int axis[4] = { 0, 1, 3, 4 }; int go = 1, moved = -1; SDL_GameControllerUpdate();
  for (int i = 0; i < PADS; i++) if (c[i] && !SDL_GameControllerGetAttached(c[i])) { SDL_GameControllerClose(c[i]); c[i] = NULL; was[i] = 0; if (from == i) from = -1; }
  for (int j = 0; j < SDL_NumJoysticks(); j++) { SDL_JoystickID id = SDL_JoystickGetDeviceInstanceID(j); int i, room = -1; for (i = 0; i < PADS; i++) { if (c[i] && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(c[i])) == id) break; if (!c[i] && room < 0) room = i; } if (i == PADS && room >= 0 && SDL_IsGameController(j)) c[room] = SDL_GameControllerOpen(j); }
  float v[PADS][4];
  for (int i = 0; i < PADS; i++) { if (!c[i]) continue; int now = 0; for (int b = 0; b < 8; b++) now |= SDL_GameControllerGetButton(c[i], of[b]) << b;
#define AXIS(x) (SDL_GameControllerGetAxis(c[i], SDL_CONTROLLER_AXIS_##x) / 32767.f)
    if (AXIS(TRIGGERLEFT) > .3f) now |= 16; if (AXIS(TRIGGERRIGHT) > .3f) now |= 32;
    v[i][0] = AXIS(LEFTX) + SDL_GameControllerGetButton(c[i], SDL_CONTROLLER_BUTTON_DPAD_RIGHT) - SDL_GameControllerGetButton(c[i], SDL_CONTROLLER_BUTTON_DPAD_LEFT); v[i][1] = AXIS(LEFTY) + SDL_GameControllerGetButton(c[i], SDL_CONTROLLER_BUTTON_DPAD_DOWN) - SDL_GameControllerGetButton(c[i], SDL_CONTROLLER_BUTTON_DPAD_UP); v[i][2] = AXIS(RIGHTX); v[i][3] = AXIS(RIGHTY);
    for (int a = 0; a < 4; a++) { v[i][a] = v[i][a] > 1 ? 1 : v[i][a] < -1 ? -1 : v[i][a]; if (SDL_fabsf(v[i][a]) < .12f) v[i][a] = 0; else if (moved < 0) moved = i; }
    for (int b = 0; b < 8; b++) if ((now ^ was[i]) >> b & 1) { if (now >> b & 1) from = i; if (!st_buttn(b, now >> b & 1)) go = 0; } was[i] = now; }
  if (from < 0 || !c[from] || (moved >= 0 && !v[from][0] && !v[from][1] && !v[from][2] && !v[from][3])) from = moved;      // the sticks of the one that moved last
  for (int a = 0; a < 4; a++) { float n = from >= 0 && c[from] ? v[from][a] : 0; if (n != at[a]) st_stick(axis[a], at[a] = n); }
  return go; }
