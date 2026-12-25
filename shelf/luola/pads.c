/* Four pads for four players. In the menus: stick or cross moves, A or START takes, B or BACK goes back. In play: stick or cross turns (up, or a trigger: thrust), A fires, B, X, LB and RB the special weapon, Y leaves the ship, START halts and BACK then
   ends the round. A pad's own row of its game's keys is told once for each thing that changed, as its keyboard would */
#include <SDL/SDL.h>
#include <SDL/pads.h>
#include <stdio.h>
#include <stdlib.h>
#include "player.h"
#include "ship.h"
#include "pads.h"
enum { UP, DOWN, LEFT, RIGHT, TAKE, BACK, N };
static const SDLKey KEY[N] = {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT, SDLK_RETURN, SDLK_ESCAPE};
int vv_gave_up; static int was[4][N], next[4][N], hold[4][VV_RIGHT + 1]; static SDL_Event q[32]; static int qn;

int vv_pads_on(void) { int p, n = 0; vv_pads(); for (p = 0; p < 4; p++) n |= vv_pad_there(p) ? 1 << p : 0; return n; }

static int stick(int p, int axis, int way, int much) { return vv_pad_axis(p, axis) * way > much; }
static int down(int p, int k) {
    switch (k) {
        case UP: return vv_pad_button(p, VV_UP) || stick(p, VV_LY, -1, 18000);
        case DOWN: return vv_pad_button(p, VV_DOWN) || stick(p, VV_LY, 1, 18000);
        case LEFT: return vv_pad_button(p, VV_LEFT) || stick(p, VV_LX, -1, 18000);
        case RIGHT: return vv_pad_button(p, VV_RIGHT) || stick(p, VV_LX, 1, 18000);
        case TAKE: return vv_pad_button(p, VV_A) || vv_pad_button(p, VV_START);
        default: return vv_pad_button(p, VV_B) || vv_pad_button(p, VV_BACK); } }

static void menus(void) {
    int p, k, t = SDL_GetTicks();
    vv_pads();
    for (p = 0; p < 4; p++) for (k = 0; k < N; k++) {
        int d = vv_pad_there(p) && down(p, k), go = d && !was[p][k];
        if (go) next[p][k] = t + 420;
        else if (d && k < TAKE && t - next[p][k] >= 0) { go = 1; next[p][k] = t + 110; }
        was[p][k] = d;
        if (go && qn < 32) { SDL_Event *e = q + qn++; memset(e, 0, sizeof *e); e->type = SDL_KEYDOWN; e->key.which = p; e->key.state = SDL_PRESSED; e->key.keysym.sym = KEY[k]; } } }

int vv_poll(SDL_Event *e) {
    if (!qn) menus();
    if (qn) { *e = q[0]; memmove(q, q + 1, --qn * sizeof *q); return 1; }
    while (SDL_PollEvent(e)) if (e->type == SDL_QUIT || e->type == SDL_KEYDOWN) return 1;
    return 0; }
int vv_wait(SDL_Event *e) { while (!vv_poll(e)) { SDL_Surface *s = SDL_GetVideoSurface(); if (s) SDL_UpdateRect(s, 0, 0, 0, 0); SDL_Delay(25); } return 1; }

static int fresh(int p, int b) { int d = vv_pad_button(p, b), g = d && !hold[p][b]; hold[p][b] = d; return g; }
static void set(int p, int what, int v) {
    GameController *c = &players[p].controller;
    switch (what) {
        case 0: if (c->axis[0] == v) return; c->axis[0] = v; break;
        case 1: if (c->axis[1] == v) return; c->axis[1] = v; break;
        case 2: if (c->weapon1 == v) return; c->weapon1 = v; break;
        default: if (hold[p][VV_GUIDE] == v) return; hold[p][VV_GUIDE] = c->weapon2 = v; }      /* (the game lets go of a weapon that shoots once by itself) */
    player_key_update(p); }
void vv_begin(void) { int p, b; vv_pads(); for (p = 0; p < 4; p++) for (b = 0; b < VV_RIGHT; b++) hold[p][b] = b == VV_GUIDE ? 0 : vv_pad_button(p, b); }      /* (what is held as a round begins counts once it was let go of) */
int vv_play(void) {
    int p, k, r = 0;
    vv_pads();
    for (p = 0; p < 4; p++) {
        int s = fresh(p, VV_START), b = fresh(p, VV_BACK), y = fresh(p, VV_Y);
        if (!vv_pad_there(p)) { if (players[p].state == ALIVE) for (k = 0; k < 4; k++) set(p, k, 0); continue; }
        if (s) r |= 1; if (b) r |= 2;
        if (players[p].state != ALIVE) continue;
        if (y && players[p].ship && players[p].ship->state == INTACT) { GameController c = players[p].controller; c.weapon1 = c.weapon2 = 0; players[p].controller.axis[0] = -1; players[p].controller.weapon1 = 1; player_key_update(p); if (players[p].ship) players[p].controller = c; continue; }
        k = vv_pad_button(p, VV_UP) || stick(p, VV_LY, -1, 21000) || vv_pad_axis(p, VV_RT) > 9000 || vv_pad_axis(p, VV_LT) > 9000 ? 1 : vv_pad_button(p, VV_DOWN) || stick(p, VV_LY, 1, 21000) ? -1 : 0;
        set(p, 0, k);
        k = vv_pad_button(p, VV_LEFT) || stick(p, VV_LX, -1, 13000) ? 1 : vv_pad_button(p, VV_RIGHT) || stick(p, VV_LX, 1, 13000) ? -1 : 0; set(p, 1, k);
        set(p, 2, vv_pad_button(p, VV_A)); set(p, 3, vv_pad_button(p, VV_B) || vv_pad_button(p, VV_X) || vv_pad_button(p, VV_LB) || vv_pad_button(p, VV_RB)); }
    return r; }
unsigned vv_chance(void) { unsigned n = 1; const char *d = getenv("OWN_DRIVE"); FILE *f = d && *d == '2' ? NULL : fopen("/dev/urandom", "rb"); if (f) { if (!fread(&n, sizeof n, 1, f)) n = 1; fclose(f); } return n; }      /* (the console has no clock to begin from; under test every round is the same) */
