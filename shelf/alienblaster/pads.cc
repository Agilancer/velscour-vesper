/* A pad for each of the two pilots. In the menus: stick or cross moves, A or START takes, B or BACK goes back, left, right or X changes your own ship. In play: stick or cross flies, A or RT fires, B or LT uses the special weapon, X or LB takes the next
   second gun, Y or RB the next special one, START halts, and BACK then leaves */
#include <vector>
#include <string>
using namespace std;
#include "racers.h"
#include "global.h"
#include "pads.h"
#include <SDL/pads.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { UP, DOWN, LEFT, RIGHT, TAKE, BACK, SHIP, N };
static const SDLKey KEY[N] = {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT, SDLK_RETURN, SDLK_ESCAPE, SDLK_x};
static int was[4][N], next[4][N]; static SDL_Event q[32]; static int qn;

int vv_pads_on(void) { int p, n = 0; vv_pads(); for (p = 0; p < 4; p++) n += !!vv_pad_there(p); return n; }
static bool down(int p, int k, int much = 18000) {
    int x = vv_pad_axis(p, VV_LX), y = vv_pad_axis(p, VV_LY);
    switch (k) {
        case UP: return vv_pad_button(p, VV_UP) || y < -much;
        case DOWN: return vv_pad_button(p, VV_DOWN) || y > much;
        case LEFT: return vv_pad_button(p, VV_LEFT) || x < -much;
        case RIGHT: return vv_pad_button(p, VV_RIGHT) || x > much;
        case TAKE: return vv_pad_button(p, VV_A) || vv_pad_button(p, VV_START);
        case BACK: return vv_pad_button(p, VV_B) || vv_pad_button(p, VV_BACK);
        default: return vv_pad_button(p, VV_X); } }

int vv_poll(SDL_Event *e) {
    int p, k, t = SDL_GetTicks();
    if (!qn) { vv_pads(); for (p = 0; p < 4; p++) for (k = 0; k < N; k++) {
        bool d = vv_pad_there(p) && down(p, k), go = d && !was[p][k];
        if (go) next[p][k] = t + 420;
        else if (d && k < TAKE && t - next[p][k] >= 0) { go = true; next[p][k] = t + 110; }
        was[p][k] = d;
        if (go && qn < 32) { SDL_Event *n = q + qn++; memset(n, 0, sizeof *n); n->type = SDL_KEYDOWN; n->key.which = p; n->key.state = SDL_PRESSED; n->key.keysym.sym = KEY[k]; } } }
    if (qn) { *e = q[0]; memmove(q, q + 1, --qn * sizeof *q); return 1; }
    while (SDL_PollEvent(e)) if (e->type == SDL_QUIT || e->type == SDL_KEYDOWN) return 1;
    return 0; }

static const PlayerEvent DO[] = {PE_UP, PE_DOWN, PE_LEFT, PE_RIGHT, PE_FIRE_WEAPONS, PE_FIRE_SPECIALS, PE_CHOOSE_WEAPON_SECONDARY, PE_CHOOSE_WEAPON_SPECIALS};
static bool held[2][8], halt[4][2], fresh[2][4];
void vv_begin(void) {      /* (what is held as a flight begins counts once it was let go of) */
    int p, i; vv_pads(); memset(held, 0, sizeof held); memset(fresh, 0, sizeof fresh); for (p = 0; p < 4; p++) for (i = 0; i < 2; i++) halt[p][i] = vv_pad_button(p, i ? VV_BACK : VV_START); }
int vv_play(bool paused) {      /* 1: START, 2: BACK, 4: something else was pressed */
    int p, i, r = 0; SDL_Event e;
    while (SDL_PollEvent(&e)) if (e.type == SDL_QUIT) exit(0);
    vv_pads();
    for (p = 0; p < 4; p++) for (i = 0; i < 2; i++) { bool d = vv_pad_there(p) && vv_pad_button(p, i ? VV_BACK : VV_START); if (d && !halt[p][i]) r |= i ? 2 : 1; halt[p][i] = d; }
    for (p = 0; p < 2; p++) {
        bool on = vv_pad_there(p), d[8] = {down(p, UP, 11000), down(p, DOWN, 11000), down(p, LEFT, 11000), down(p, RIGHT, 11000), vv_pad_button(p, VV_A) || vv_pad_axis(p, VV_RT) > 9000, vv_pad_button(p, VV_B) || vv_pad_axis(p, VV_LT) > 9000,
            vv_pad_button(p, VV_X) || vv_pad_button(p, VV_LB), vv_pad_button(p, VV_Y) || vv_pad_button(p, VV_RB)};
        for (i = 4; i < 8; i++) { if (on && d[i] && !fresh[p][i - 4]) r |= 4; fresh[p][i - 4] = on && d[i]; }
        for (i = 0; i < 8; i++) { bool v = on && !paused && d[i]; if (v != held[p][i]) racers->handlePlayerEvent(DO[i], p, held[p][i] = v); } }
    if (r) for (p = 0; p < 4; p++) for (i = 0; i < N; i++) was[p][i] = down(p, i);      /* (the button that leaves is not yet an answer to the page behind it) */
    return r; }

unsigned vv_chance(void) { unsigned n = 1; const char *d = getenv("OWN_DRIVE"); FILE *f = d && *d == '2' ? NULL : fopen("/dev/urandom", "rb"); if (f) { if (!fread(&n, sizeof n, 1, f)) n = 1; fclose(f); } return n; }      /* (the console has no clock to begin from; under test every flight is the same) */
std::string vv_home(void) { const char *h = getenv("HOME"); return std::string(h ? h : "."); }
