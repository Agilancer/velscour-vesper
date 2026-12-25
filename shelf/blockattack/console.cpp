// What Block Attack has of its own on this console
#include "global.hpp"
#include "common.h"
#include "gamecontroller.h"
#include "sago/SagoTextField.hpp"
#include <map>
#include <string>
#undef SDL_GetTicks
#include <SDL.h>

// ---- its clock: it stands still while the game is halted, by itself or by the console ----
static Uint32 lost, last; static bool held;
Uint32 vv_ticks(void) { Uint32 t = SDL_GetTicks(); if (held || t - last > 700) lost += t - last; last = t; return t - lost; }
void vv_hold(bool on) { vv_ticks(); held = on; }

// ---- pads: the stick is a cross, and both repeat ----
void vv_repeat(void) {
  static std::map<SDL_JoystickID, std::pair<int, Uint32>> was; const int U = SDL_CONTROLLER_BUTTON_DPAD_UP;
  for (int i = 0; i < SDL_NumJoysticks(); i++) {
    SDL_JoystickID id = SDL_JoystickGetDeviceInstanceID(i); SDL_GameController *c = id < 0 ? nullptr : SDL_GameControllerFromInstanceID(id); if (!c) continue;
    int d = -1; bool stick = false; for (int k = 0; k < 4; k++) if (SDL_GameControllerGetButton(c, (SDL_GameControllerButton)(U + k))) d = U + k;
    auto &w = was.try_emplace(id, -1, 0).first->second; int x = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTX), y = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTY), far = w.first >= 0 ? 11000 : 17000;
    if (d < 0 && (abs(x) > far || abs(y) > far)) { d = abs(x) > abs(y) ? (x < 0 ? U + 2 : U + 3) : y < 0 ? U : U + 1; stick = true; }
    Uint32 now = SDL_GetTicks(); bool on = false; if (d != w.first) { on = stick; w = {d, now + 240}; } else if (d >= 0 && (Sint32)(now - w.second) >= 0) { on = true; w.second = now + 65; }
    if (on) { SDL_Event e = {}; e.type = SDL_CONTROLLERBUTTONDOWN; e.cbutton.which = id; e.cbutton.button = (Uint8)d; e.cbutton.state = SDL_PRESSED; SDL_PushEvent(&e); } } }

// ---- a line of words in the middle ----
void vv_say(const char *s, int y, int size) {
  static std::map<std::string, sago::SagoTextField> had; if (had.size() > 24) had.clear();
  auto &f = had[std::to_string(size) + s]; f.SetHolder(&globalData.spriteHolder->GetDataHolder()); f.SetFont("freeserif"); f.SetFontSize(size); f.SetColor({255, 255, 255, 255}); f.SetOutline(2, {20, 40, 80, 255}); f.SetText(s);
  f.Draw(globalData.screen, globalData.xsize / 2, y, sago::SagoTextField::Alignment::center, sago::SagoTextField::VerticalAlignment::center, &globalData.logicalResize); }

// ---- the halt: the stacks are not shown. Says whether they have had enough ----
bool vv_pause(void) {
  bool enough = false; vv_hold(true); Mix_PauseMusic();
  for (bool on = true; on;) {
    DrawBackground(globalData.screen); vv_say("The blocks stand still", 300, 48); vv_say("START: go on", 400, 30); vv_say("BACK: give up", 445, 30); SDL_RenderPresent(globalData.screen);
    for (SDL_Event e; SDL_PollEvent(&e);) { if (e.type == SDL_QUIT) { Config::getInstance()->setShuttingDown(5); enough = true; on = false; } if (e.type != SDL_CONTROLLERBUTTONDOWN) continue; int b = e.cbutton.button; if (b == SDL_CONTROLLER_BUTTON_START || b == SDL_CONTROLLER_BUTTON_B) on = false; if (b == SDL_CONTROLLER_BUTTON_BACK) { enough = true; on = false; } } }
  vv_hold(false); Mix_ResumeMusic(); return enough; }
