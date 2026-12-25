// pads.cpp: Triplane was made for a mouse and a keyboard. On its pages the cross or the stick goes from one thing to the next (spot, put there by spots.py, notes them all as the page asks after the mouse); A clicks, B goes back.
// In the air the nose goes to where the stick points, by the shorter way round; the cross turns it one way and the other, as the keys did
#include "mouse.h"
#include "pads.h"
#include "sdl_compat.h"
#include "timing.h"
#include "video.h"
#include "../gfx/font.h"
#include "../triplane.h"
#include <SDL/SDL.h>
#include <SDL/pads.h>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>

struct Spot { int x0, x1, y0, y1; int cx() const { return (x0 + x1) / 2; } int cy() const { return (y0 + y1) / 2; } };
static std::vector<Spot> coming, here; static int px = 160, py = 100;
extern int shown; static unsigned was[4]; static int way; static Uint32 since, last; static bool held, escape;

bool spot(int x, int y, int x0, int x1, int y0, int y1) { coming.push_back({x0, x1, y0, y1}); return within(x, y, x0, x1, y0, y1); }
void hiiri_to(int x, int y) { px = x; py = y; }

bool pad_new(int p, int b) { bool on = vv_pad_button(p, b), old = was[p] >> b & 1; was[p] = (was[p] & ~(1u << b)) | (unsigned)on << b; return on && !old; }
static bool any(int b) { bool r = false; for (int p = 0; p < 4; p++) r |= vv_pad_button(p, b); return r; }
static int cross() {
  for (int p = 0; p < 4; p++) { int x = vv_pad_axis(p, VV_LX), y = vv_pad_axis(p, VV_LY); if (abs(x) > 18000 || abs(y) > 18000) return abs(x) > abs(y) ? (x < 0 ? 3 : 4) : (y < 0 ? 1 : 2); }
  return any(VV_UP) ? 1 : any(VV_DOWN) ? 2 : any(VV_LEFT) ? 3 : any(VV_RIGHT) ? 4 : 0; }
static void go(int d) {
  const Spot *best = nullptr; double least = 1e9;
  for (const Spot &s : here) {
    if (within(px, py, s.x0, s.x1, s.y0, s.y1)) continue; int dx = s.cx() - px, dy = s.cy() - py, on = d == 1 ? -dy : d == 2 ? dy : d == 3 ? -dx : dx, off = d < 3 ? (s.x0 > px ? s.x0 - px : s.x1 < px ? px - s.x1 : 0) : (s.y0 > py ? s.y0 - py : s.y1 < py ? py - s.y1 : 0);
    if (on <= 3) continue; double far = on + off * 2.5; if (far < least) least = far, best = &s; }
  if (best) px = best->cx(), py = best->cy(); }

void koords(int *x, int *y, int *n1, int *n2) {
  SDL_PumpEvents(); static int then; if (shown == then) do_all(); then = shown; Uint32 now = SDL_GetTicks();
  if (!coming.empty()) { here.swap(coming); coming.clear(); bool in = false; const Spot *near = nullptr; int least = 1 << 30; for (const Spot &s : here) { in |= within(px, py, s.x0, s.x1, s.y0, s.y1); int d = abs(s.cx() - px) + abs(s.cy() - py); if (d < least) least = d, near = &s; } if (!in) px = near->cx(), py = near->cy(); }
  int d = cross(); if (d != way) { way = d; since = last = now; if (d) go(d); } else if (d && now - since > 420 && now - last > 130) last = now, go(d);
  bool b = any(VV_B) || any(VV_BACK); if (b && !held) escape = true; held = b;
  *x = px; *y = py; *n1 = any(VV_A); *n2 = 0; }
int pad_key(int take) { bool b = any(VV_B) || any(VV_BACK); if (b && !held) escape = true; held = b; int k = escape ? 27 : 0; if (take) escape = false; return k; }

static int one(int b);
static int paper() { extern SDL_Color curpal[256]; int at = 0, least = 1 << 30; for (int i = 0; i < 256; i++) { int d = abs(curpal[i].r - 212) + abs(curpal[i].g - 212) + abs(curpal[i].b - 208); if (d < least) least = d, at = i; } return at; }      // the colours change from page to page
static void larger(int x, int y, int w, int h, int k, void (*words)(int, int)) {      // the battle's picture is 800 x 600 and its letters five high: these are put down k times their size (in the corner first, whose picture is put back)
  static unsigned char was[256 * 64], now[256 * 64]; SDL_Surface *s = video_state.surface; unsigned char *px8 = (unsigned char *)s->pixels; for (int i = 0; i < h; i++) memcpy(was + i * w, px8 + i * s->pitch, w); words(0, 0);
  for (int i = 0; i < h; i++) memcpy(now + i * w, px8 + i * s->pitch, w), memcpy(px8 + i * s->pitch, was + i * w, w); for (int i = 0; i < h * k; i++) for (int j = 0; j < w * k; j++) px8[(y + i) * s->pitch + x + j] = now[i / k * w + j / k]; }
void hangar_words(int l) { extern int computer_active[16]; if (!computer_active[l]) larger(200 * l + 20, 84, 56, 9, 2, [](int x, int y) { fillrect(x, y, 56, 9, paper()); frost->printf(x + 4, y + 2, "A: take off"); }); }
bool pad_pause() {
  static const int all[] = {VV_START, VV_BACK, VV_A, VV_B};
  bool s = one(VV_START), b = one(VV_BACK); if (!s && !b) return false; for (int i : all) one(i);
  auto words = [](int x, int y) { fillrect(x, y, 156, 40, paper()); grid2->printf(x + 8, y + 7, "Standing still"); frost->printf(x + 8, y + 22, "START: fly on     BACK: give up"); };
  if (current_mode == VGA_MODE) words(82, 80); else larger(166, 240, 156, 40, 3, words); do_all();
  for (;;) { io::timing::nopeuskontrolli(); update_key_state(); do_all(); if (one(VV_START) || one(VV_B) || one(VV_A)) return false; if (one(VV_BACK)) return held = true; } }

void pad_fly(int p, bool hangar, int angle, bool upside, int *down, int *up, int *power, int *roll, int *guns, int *bombs) {
  if (p < 0) for (p = 0; p < 3 && !vv_pad_there(p); p++);      // alone: whichever pad there is
  int x = vv_pad_axis(p, VV_LX), y = vv_pad_axis(p, VV_LY); bool U = vv_pad_button(p, VV_UP), D = vv_pad_button(p, VV_DOWN), L = vv_pad_button(p, VV_LEFT), R = vv_pad_button(p, VV_RIGHT); *down = *up = 0;
  if (hangar) {      // what goes on board: left and right choose, up and down more and less, A and off
    *down = U || y < -18000; *up = D || y > 18000; *guns = R || x > 18000; *bombs = L || x < -18000; *roll = vv_pad_button(p, VV_A) || vv_pad_button(p, VV_START); *power = 0; return; }
  if (U || L) *up = 1; else if (D || R) *down = 1;
  else if (hypot(x, y) > 13000) { int to = (int)(atan2(-y, x) * 180 / M_PI * 256), off = ((to - angle) % 92160 + 92160 + 46080) % 92160 - 46080; if (abs(off) > 5 * 256) (off > 0) != upside ? *up = 1 : *down = 1; }
  *power = vv_pad_axis(p, VV_RT) > 8000 || vv_pad_button(p, VV_X) || vv_pad_button(p, VV_RB); *guns = vv_pad_button(p, VV_A); *bombs = vv_pad_button(p, VV_B); *roll = vv_pad_button(p, VV_Y) || vv_pad_button(p, VV_LB);
  if (vv_pad_axis(p, VV_LT) > 8000) *power = 0, *up = *down = 1; }

static int one(int b) { int r = 0; for (int p = 0; p < 4; p++) if (pad_new(p, b)) r = p + 1; return r; }
bool pad_spell(char *name, int most) {
  static const char all[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-"; const int n = sizeof all - 1; int at = (int)strlen(name) - 1; if (at < 0) { strcpy(name, "A"); at = 0; for (int b : {VV_A, VV_B, VV_START}) one(b); }
  io::timing::nopeuskontrolli(); update_key_state(); const Uint32 now = SDL_GetTicks(); int d = cross(); d = d == 1 || d == 2 ? d : 0; bool step = false; if (d != way) way = d, since = last = now, step = d; else if (d && now - since > 380 && now - last > 80) last = now, step = true;
  if (step) { const char *p = strchr(all, name[at]); name[at] = all[((p ? p - all : 0) + (d == 1 ? 1 : n - 1)) % n]; }
  if (one(VV_A) && at + 1 < most) name[at + 1] = name[at] == ' ' ? 'A' : name[at], name[at + 2] = 0;
  if (one(VV_B) && at) name[at] = 0;
  if (one(VV_START)) { while (at >= 0 && name[at] == ' ') name[at--] = 0; return true; } return false; }

void board_pads() {
  static bool first = true; if (first) { first = false; one(VV_X); one(VV_START); }
  if (one(VV_X)) {      // a battle; alone for each of the four countries; a battle again
    int solo = -1, me = 0; for (int l = 0; l < 4; l++) if (config.player_type[l] == 1) solo = l, me = config.player_number[l]; if (solo < 0 && config.player_type[0] == 3) me = config.player_number[0]; if (me < 0) me = 0;
    for (int l = 0; l < 4; l++) config.player_type[l] = 0, config.player_number[l] = -1;
    if (solo < 3) config.player_type[solo + 1] = 1, config.player_number[solo + 1] = me; else { config.player_type[0] = 3; config.player_number[0] = me; for (int l = 1; l < 4; l++) config.player_type[l] = 2; } }
  int s = one(VV_START); bool battle = true; for (int l = 0; l < 4; l++) battle &= config.player_type[l] != 1;
  if (s > 1 && battle) { int l = s - 1; if (config.player_type[l] == 3) config.player_type[l] = 2, config.player_number[l] = -1; else { int who = -1; for (int i = 0; i < MAX_PLAYERS_IN_ROSTER && roster[i].pilotname[0] && who < 0; i++) { bool taken = false; for (int k = 0; k < 4; k++) taken |= config.player_number[k] == i; if (!taken) who = i; } if (who >= 0) config.player_type[l] = 3, config.player_number[l] = who; } }
  if (battle) frost->printf(100, 173, "START: more pads join"); }

void controls_menu() {
  bool stay = true;
  while (stay) { kbhit(); menu1->blit(0, 0); fillrect(24, 24, 272, 158, paper());
    grid2->printf(34, 28, "In the air"); frost->printf(34, 44, "Left stick\nCross\nRight trigger, X, RB\nA\nB\nY, LB\nLeft trigger\nSTART"); frost->printf(140, 44, "the nose goes where it points\nturns it up and down, as keys would\nthe engine\nguns\na bomb\nroll over (it rights itself, too)\nbrake\nstand still, or give up");
    grid2->printf(34, 112, "On the ground"); frost->printf(34, 128, "Land on your own field, engine off, and when\nyou stand: B or Y, into the hangar. There choose\nbombs, ammunition and fuel with the cross; A: off again."); frost->printf(34, 164, "B: back");
    do_all(); int x, y, a, b; koords(&x, &y, &a, &b); if (a || pad_key(1)) stay = false; }
  int x, y, a = 1, b; while (a) koords(&x, &y, &a, &b); }
