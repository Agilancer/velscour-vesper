/* pad.c: The Pandoran War's src/system/input.c for a console. The game was made for a mouse; its pointer is still here but nobody sees it: it stands on what is picked, and the cross (or the left stick) carries it to the next thing that way.
   While a page is drawn it says what may be picked (padSpot, from drawWidgets and the pages with lists); the first thing is picked when a page is new */
#include "../common.h"
#include "../system/sound.h"
#include "../system/widgets.h"
#include "input.h"
extern App app;
static SDL_Rect spot[96], first, home; static int spots, homely, way, turn, fire, tgt; static Uint32 again, since; static int sx, sy, bx, by;
static const struct { int button, control; } B[] = { { SDL_CONTROLLER_BUTTON_A, CONTROL_ACCELERATE }, { SDL_CONTROLLER_BUTTON_B, CONTROL_BOOST }, { SDL_CONTROLLER_BUTTON_X, CONTROL_ECM }, { SDL_CONTROLLER_BUTTON_Y, CONTROL_BRAKE }, { SDL_CONTROLLER_BUTTON_LEFTSHOULDER, CONTROL_MISSILE },
  { SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, CONTROL_GUNS }, { SDL_CONTROLLER_BUTTON_DPAD_UP, CONTROL_RADAR }, { SDL_CONTROLLER_BUTTON_DPAD_LEFT, CONTROL_PREV_FIGHTER }, { SDL_CONTROLLER_BUTTON_DPAD_RIGHT, CONTROL_NEXT_FIGHTER } };
const char *padName(int control) { static const char *n[CONTROL_MAX]; n[CONTROL_FIRE] = "RT"; n[CONTROL_ACCELERATE] = "A"; n[CONTROL_BOOST] = "B"; n[CONTROL_ECM] = "X"; n[CONTROL_BRAKE] = "Y"; n[CONTROL_TARGET] = "LT"; n[CONTROL_MISSILE] = "LB"; n[CONTROL_GUNS] = "RB"; n[CONTROL_RADAR] = "Up"; n[CONTROL_PREV_FIGHTER] = "Left"; n[CONTROL_NEXT_FIGHTER] = "Right"; return n[control]; }
void initInput(void) { memset(&app.mouse, 0, sizeof(Mouse)); app.mouse.w = app.mouse.h = 2; }
void padSpot(SDL_Rect r) { if (spots < 96) spot[spots++] = r; }
void padAt(SDL_Rect r) { home = r; homely = 1; }
int padTurn(void) { int t = turn; turn = 0; return t; }                                        /* 1 up, 2 down, 3 left, 4 right: for a page that has nothing to pick (the map of the stars) */
static int in(SDL_Rect r) { return app.uiMouse.x >= r.x && app.uiMouse.x < r.x + r.w && app.uiMouse.y >= r.y && app.uiMouse.y < r.y + r.h; }
static void to(SDL_Rect r) { app.uiMouse.x = r.x + r.w / 2; app.uiMouse.y = r.y + r.h / 2; app.mouse.x = app.uiMouse.x; app.mouse.y = app.uiMouse.y; }
static void go(int w) {
  int i, dx = w == 4 ? 1 : w == 3 ? -1 : 0, dy = w == 2 ? 1 : w == 1 ? -1 : 0, best = 1 << 30, found = -1, on, off, mid, far; SDL_Rect a = { app.uiMouse.x, app.uiMouse.y, 1, 1 }, b;
  if (dx && widgetTurn(dx)) return;
  for (i = 0; i < spots; i++) if (in(spot[i])) a = spot[i];
  for (i = 0; i < spots; i++) { b = spot[i]; if (b.x == a.x && b.y == a.y) continue;
    on = dx > 0 ? b.x - a.x - a.w : dx < 0 ? a.x - b.x - b.w : dy > 0 ? b.y - a.y - a.h : a.y - b.y - b.h; off = dx ? MAX(b.y - a.y - a.h, a.y - b.y - b.h) : MAX(b.x - a.x - a.w, a.x - b.x - b.w); mid = dx ? abs(b.y + b.h / 2 - a.y - a.h / 2) : abs(b.x + b.w / 2 - a.x - a.w / 2);
    if (on < -4) continue; far = MAX(on, 0) * 4 + MAX(off, 0) * 8 + mid + (off > 0 && dx ? 4000 : 0); if (far < best) { best = far; found = i; } }
  if (found >= 0) to(spot[found]); }
static void steer(int w) { if (w == way) return; way = w; again = SDL_GetTicks() + 400; if (w) { if (spots) go(w); else turn = w; } }
void doInput(void) {
  SDL_Event e; int i, d; Uint32 now = SDL_GetTicks();
  app.mouse.button[SDL_BUTTON_LEFT] = app.mouse.button[SDL_BUTTON_RIGHT] = 0; turn = 0;
  if (!spots) first.w = 0;                                                                     /* (a page that is new: what is picked on it, and a moment in which A does nothing, for a thumb that was still flying) */
  else if (first.x != spot[0].x || first.y != spot[0].y || first.w != spot[0].w) { since = now + (first.w ? 120 : 600); first = spot[0]; to(homely ? home : first); homely = 0; }
  else if (homely) { to(home); homely = 0; }
  else { for (i = 0; i < spots && !in(spot[i]); i++) {} if (i == spots) to(first); }
  while (SDL_PollEvent(&e)) switch (e.type) {
    case SDL_CONTROLLERDEVICEADDED: app.controller = SDL_GameControllerOpen(e.cdevice.which); break;
    case SDL_CONTROLLERDEVICEREMOVED: memset(app.controllerButton, 0, sizeof app.controllerButton); sx = sy = bx = by = 0; if (!spots) app.keyboard[SDL_SCANCODE_ESCAPE] = 1; break;
    case SDL_CONTROLLERAXISMOTION: d = e.caxis.value;
      if (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX) sx = d; else if (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY) sy = d;
      else if (e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) { if ((d > 9000) != fire) app.controllerButton[CONTROL_FIRE] = fire = d > 9000; }
      else if (e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT) { if ((d > 9000) != tgt) app.controllerButton[CONTROL_TARGET] = tgt = d > 9000; } break;
    case SDL_CONTROLLERBUTTONDOWN: case SDL_CONTROLLERBUTTONUP: d = e.type == SDL_CONTROLLERBUTTONDOWN;
      for (i = 0; i < (int)(sizeof B / sizeof *B); i++) if (B[i].button == e.cbutton.button) app.controllerButton[B[i].control] = d;
      switch (e.cbutton.button) { case SDL_CONTROLLER_BUTTON_A: if (d && now >= since) app.mouse.button[SDL_BUTTON_LEFT] = 1; break; case SDL_CONTROLLER_BUTTON_B: if (d) app.mouse.button[SDL_BUTTON_RIGHT] = 1; break;
        case SDL_CONTROLLER_BUTTON_START: app.keyboard[SDL_SCANCODE_ESCAPE] = d; break; case SDL_CONTROLLER_BUTTON_BACK: app.keyboard[SDL_SCANCODE_TAB] = d; break;
        case SDL_CONTROLLER_BUTTON_DPAD_UP: by = -d; break; case SDL_CONTROLLER_BUTTON_DPAD_DOWN: by = d; break; case SDL_CONTROLLER_BUTTON_DPAD_LEFT: bx = -d; break; case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: bx = d; break; } break;
    case SDL_QUIT: exit(0); }
  i = abs(sx) > abs(sy); d = MAX(abs(sx), abs(sy)); steer(bx ? (bx < 0 ? 3 : 4) : by ? (by < 0 ? 1 : 2) : d > 20000 || (way && d > 12000) ? (i ? (sx < 0 ? 3 : 4) : sy < 0 ? 1 : 2) : 0);
  if (way && now >= again) { again = now + 110; if (spots) go(way); else turn = way; }
  i = sqrt((double)sx * sx + (double)sy * sy) > 9000; app.controllerX = 0; app.controllerAxis[0] = i ? sx / 256 : 0; app.controllerAxis[1] = i ? sy / 256 : 0; spots = 0; }
void clearInput(void) { memset(app.keyboard, 0, sizeof app.keyboard); memset(app.mouse.button, 0, sizeof app.mouse.button); memset(app.controllerButton, 0, sizeof app.controllerButton); }
