// pads.cpp: TecnoballZ was made for a mouse. In a level the left stick pushes the paddle as a hand would the mouse, the further the faster, and the cross as its keys did; on its pages both go from line to line, in the shop from thing to thing,
// where the right stick moves the pointer freely. Every pad does the same: players take turns
#include <SDL/SDL.h>
#include <SDL/pads.h>
#include <cmath>
#include "../include/handler_keyboard.h"
#include "../include/handler_display.h"

static bool on (int b) { for (int p = 0; p < 4; p++) if (vv_pad_button (p, b)) return true; return false; }
static int most (int a) { int m = 0; for (int p = 0; p < 4; p++) { int v = vv_pad_axis (p, a); if (abs (v) > abs (m)) m = v; } return m; }
static double push (int v, double full) { double a = (abs (v) - 5000) / 27000.; return a <= 0 ? 0 : copysign (pow (a > 1 ? 1 : a, 1.6) * full, v); }

void handler_keyboard::put_mouse (Sint32 x, Sint32 y) { mouse_x_coord = x; mouse_y_coord = y; }

void handler_keyboard::read_pads ()
{
  static bool was[8], start; static double rest, px, py; const bool page = !is_grab_input || command_keys[TOGGLE_POPUP_MENU]; const int x = most (VV_LX), y = most (VV_LY);
  const bool now[8] = { on (VV_LEFT) || (page && x < -16000), on (VV_RIGHT) || (page && x > 16000), on (VV_UP) || y < -16000, on (VV_DOWN) || y > 16000, on (VV_A) || (!page && (most (VV_RT) > 8000 || on (VV_RB))), on (VV_B) || (!page && on (VV_A)),
    on (VV_X) || on (VV_Y) || (!page && (most (VV_LT) > 8000 || on (VV_LB))), false };
  static const Uint32 code[8] = { IJOY_LEFT, IJOY_RIGHT, IJOY_TOP, IJOY_DOWN, IJOY_FIRE, IJOY_RELEASE, IJOY_GIGABLITZ, IJOY_OPTION };
  for (int i = 0; i < 8; i++) { if (now[i] && !was[i]) set_joy (code[i]); if (!now[i] && was[i]) clr_joy (code[i]); was[i] = now[i]; }
  joy_left = now[0]; joy_right = now[1]; joy_top = now[2]; joy_down = now[3]; joy_fire = now[4]; joy_release = now[5]; joy_gigablitz = now[6];
  if (!page) { rest += push (x, 9 * resolution); int whole = (int) rest; rest -= whole; mouse_x_offset += whole; } else rest = 0;
  if (page) { px += push (most (VV_RX), 5 * resolution); py += push (most (VV_RY), 5 * resolution); int a = (int) px, b = (int) py; px -= a; py -= b; if (a || b) { int w = display->get_width () - 1, h = display->get_height () - 1; a += mouse_x_coord; b += mouse_y_coord; put_mouse (a < 0 ? 0 : a > w ? w : a, b < 0 ? 0 : b > h ? h : b); } }
  is_dragging = page && now[4] && (is_dragging || mouse_x_coord >= 290 * resolution);      // (A over what was bought in the shop is a hand that takes it up)
  bool s = on (VV_START) || (is_grab_input && on (VV_BACK)); if (s && !start) toggle_popup_menu (); start = s;
}
