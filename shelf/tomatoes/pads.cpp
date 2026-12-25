/* A pad for each of the two. In the menus: stick or cross moves, A or START takes, B or BACK goes back. In play: stick or cross walks (up is up and to the right, as the field lies), A or RT throws a bomb, B, X, Y or LT opens the powers, START halts, and BACK then leaves.
   They are written into the game's own list of keys, and its time is made here: sixty turns a second by the clock, but one for each picture where the screen keeps that pace, and none for the while the console's menu had the game halted */
#include "pads.h"
#include "game.h"
#include "init.h"
#include "timer.h"
#include "select_special.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
float vv_wide = 1; bool vv_start;
static Uint32 last, rest, turns;
static bool was[4][6], halt[4][2], wait_a[2], power[4], seen; static Uint32 next[4][6]; static int heading[4], want[2];

int vv_pads_on() { int n = 0; vv_pads(); for(int p = 0; p < 4; p++) n += !!vv_pad_there(p); return n; }
void vv_tick() {
    Uint32 now = SDL_GetTicks(), d = now - last; last = now;
    rest += d > 250 ? 1000 : d >= 15 && d <= 18 ? 1000 : d >= 32 && d <= 35 ? 2000 : d * 60;
    for(; rest >= 1000; rest -= 1000) { timer_count++; turns++; } }
Uint32 vv_now() { return (Uint32)((unsigned long long)turns * 1000 / 60); }

static void events() { SDL_Event e; while(SDL_PollEvent(&e)) if(e.type == SDL_QUIT) exit(0); vv_pads(); memset(key, 0, sizeof key); }
static bool down(int p, int k) {
    int x = vv_pad_axis(p, VV_LX), y = vv_pad_axis(p, VV_LY), much = 18000;
    switch(k) {
        case 0: return vv_pad_button(p, VV_UP) || y < -much;
        case 1: return vv_pad_button(p, VV_DOWN) || y > much;
        case 2: return vv_pad_button(p, VV_LEFT) || x < -much;
        case 3: return vv_pad_button(p, VV_RIGHT) || x > much;
        case 4: return vv_pad_button(p, VV_A) || vv_pad_button(p, VV_START);
        default: return vv_pad_button(p, VV_B) || vv_pad_button(p, VV_BACK); } }
static void look() { for(int p = 0; p < 4; p++) { for(int k = 0; k < 6; k++) { was[p][k] = down(p, k); next[p][k] = turns + 25; } halt[p][0] = vv_pad_button(p, VV_START); halt[p][1] = vv_pad_button(p, VV_BACK); power[p] = true; } }

void vv_menu() {
    static const int KEY[6] = {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT, SDLK_RETURN, SDLK_ESCAPE};
    events(); vv_start = false;
    for(int p = 0; p < 4; p++) { bool s = vv_pad_there(p) && vv_pad_button(p, VV_START); vv_start |= s && !halt[p][0]; halt[p][0] = s; }
    for(int p = 0; p < 4; p++) for(int k = 0; k < 6; k++) {
        bool d = vv_pad_there(p) && down(p, k), go = d && !was[p][k];
        if(go) next[p][k] = turns + 25; else if(d && k < 4 && (int)(turns - next[p][k]) >= 0) { go = true; next[p][k] = turns + 7; }
        was[p][k] = d; if(go) key[KEY[k]] = 1; } }

void vv_begin() { vv_pads(); look(); vv_let_go(); seen = false; }      /* (what is held as a page or a game begins counts once it was let go of) */
void vv_let_go() { wait_a[0] = wait_a[1] = true; want[0] = want[1] = 0; }

// Which way along the field a stick or a cross points: 0 up and right, 1 up and left, 2 down and left, 3 down and right; each reaches from 25 degrees before the straight direction to 25 past the slanting one, so that plain up is always the same way
static int way(int p) {
    float x = vv_pad_axis(p, VV_LX), y = vv_pad_axis(p, VV_LY); int cx = vv_pad_button(p, VV_RIGHT) - vv_pad_button(p, VV_LEFT), cy = vv_pad_button(p, VV_DOWN) - vv_pad_button(p, VV_UP);
    if(cx || cy) { x = cx * 32000.f; y = cy * 32000.f; } else if(x * x + y * y < 13000.f * 13000.f) return heading[p] = -1;
    float a = atan2f(-y, x) * 57.29578f - 20; if(a < 0) a += 360;
    int old = heading[p]; if(old >= 0 && !(cx || cy)) { float o = a - old * 90; if(o > 270) o -= 360; if(o > -9 && o < 99) return old; }
    return heading[p] = (int)(a / 90) % 4; }

void vv_play(bool halted, bool two) {
    events(); bool go[2] = {false, false};
    if(icon_menu.visible != seen) { seen = icon_menu.visible; vv_let_go(); }
    for(int p = 0; p < 4; p++) {
        bool on = vv_pad_there(p), s = on && vv_pad_button(p, VV_START), b = on && vv_pad_button(p, VV_BACK);
        if(s && !halt[p][0]) key[halted ? SDLK_RETURN : SDLK_ESCAPE] = 1;
        if(b && !halt[p][1] && halted) key[SDLK_ESCAPE] = 1;
        halt[p][0] = s; halt[p][1] = b; int w = two ? p : 0; if(!on || w > 1) continue;
        int d = way(p); if(d >= 0) key[(d == 0 ? config.key_up : d == 1 ? config.key_left : d == 2 ? config.key_down : config.key_right)[w]] = 1;
        if(vv_pad_button(p, VV_A) || vv_pad_axis(p, VV_RT) > 9000) go[w] = true;
        bool q = vv_pad_button(p, VV_B) || vv_pad_button(p, VV_X) || vv_pad_button(p, VV_Y) || vv_pad_axis(p, VV_LT) > 9000; if(q && !power[p]) want[w] = 14; power[p] = q; }
    for(int w = 0; w < 2; w++) { if(!go[w]) wait_a[w] = false; else if(!wait_a[w]) key[config.key_shoot[w]] = 1; if(want[w] && !halted) { want[w]--; key[config.key_special[w]] = 1; } } }

unsigned vv_chance() { unsigned n = 1; const char *d = getenv("OWN_DRIVE"); FILE *f = d && *d == '2' ? NULL : fopen("/dev/urandom", "rb"); if(f) { if(!fread(&n, sizeof n, 1, f)) n = 1; fclose(f); } return n; }      /* (the console has no clock to begin from; under test every game is the same) */
char *vv_file(const char *name) { static char s[600]; const char *h = getenv("HOME"); snprintf(s, sizeof s, "%s/tomatoes-%s", h ? h : ".", name); return s; }
