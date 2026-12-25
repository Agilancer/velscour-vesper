// pointer.h: Billy Frontier was made for a mouse. Here the left stick moves its crosshairs, the right one (or the pad's left and right) turns the view, A or the right trigger shoots, B or a left one ducks. Included by its Input.c, once every picture
float vv_x = -1, vv_y, vv_turn; int vv_first; static int vv_buttons, vv_step_x, vv_step_y;
static float vv_axis(SDL_Gamepad *g, int a) { return SDL_GetGamepadAxis(g, a) / 32767.f; }
static void vv_pointer(void) {
  static Uint32 was; static int held; const Uint32 now = SDL_GetTicks(); const float s = SDL_min(now - was, 50u) / 1000.f; was = now;
  if (vv_x < 0) { vv_x = gGameWindowWidth / 2; vv_y = gGameWindowHeight / 2; }
  vv_buttons = vv_step_x = vv_step_y = 0; vv_turn = 0; if (!gGamepads[0].open) return;
  SDL_Gamepad *g = gGamepads[0].sdlGamepad; const float x = vv_axis(g, SDL_GAMEPAD_AXIS_LEFTX), y = vv_axis(g, SDL_GAMEPAD_AXIS_LEFTY), far = sqrtf(x * x + y * y), r = vv_axis(g, SDL_GAMEPAD_AXIS_RIGHTX);
  if (far > .16f) {      // slow near the middle of the stick, to aim by; fast at its rim
    const float m = SDL_min((far - .16f) / .8f, 1), v = gGameWindowHeight * (.4f * m + 1.1f * m * m * m) * (.7f + .3f * gGamePrefs.mouseWheelScrollSpeed) * s;
    gMouseDeltaX = x / far * v; gMouseDeltaY = y / far * v; gMouseMotionNow = true;
    vv_x = SDL_clamp(vv_x + gMouseDeltaX, 0, gGameWindowWidth - 1); vv_y = SDL_clamp(vv_y + gMouseDeltaY, 0, gGameWindowHeight - 1); }
  if (fabsf(r) > .2f) vv_turn = (fabsf(r) - .2f) / .8f * (r < 0 ? -1 : 1);
  const int left = SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_LEFT), right = SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_RIGHT), up = SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_UP), down = SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
  if (left || right) vv_turn = right - left;
  if (!held) { vv_step_x = right - left; vv_step_y = down - up; } held = left || right || up || down;
  if (SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_SOUTH) || vv_axis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > .3f) vv_buttons |= SDL_BUTTON_LMASK;
  if (SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_EAST) || SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) || vv_axis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > .3f) vv_buttons |= SDL_BUTTON_RMASK;
  if (SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_NORTH) || SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_WEST) || SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)) vv_buttons |= SDL_BUTTON_MMASK; }
// the pad's cross in a menu: on to the next thing that way; and a menu just opened begins at its first
void vv_step(const OGLPoint2D *at, int n) {
  if (vv_first && n) { const OGLPoint2D w = LogicalPointToWindow(at[0]); vv_first = 0; vv_x = w.x; vv_y = w.y; return; }
  if (!vv_step_x && !vv_step_y) return;
  const OGLPoint2D p = WindowPointToLogical((OGLPoint2D){vv_x, vv_y}); int best = -1; float least = 1e9f;
  for (int i = 0; i < n; i++) { const float dx = at[i].x - p.x, dy = at[i].y - p.y, on = dx * vv_step_x + dy * vv_step_y, by = fabsf(vv_step_x ? dy : dx), d = on + by * 1.5f; if (on > 8 && d < least) { least = d; best = i; } }
  if (best >= 0) { const OGLPoint2D w = LogicalPointToWindow(at[best]); vv_x = w.x; vv_y = w.y; } }
