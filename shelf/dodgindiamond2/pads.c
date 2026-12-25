/* A pad for each of the two ships. In the menus: stick or cross moves, A or START takes, B or BACK goes back. In play: stick or cross flies, A, B, X or Y fires a shot, RT held keeps firing, START halts, and BACK then leaves */
#include "main.h"
#include "engine.h"
#include "pads.h"
#include <string.h>
extern pDesc player[2];
enum { UP, DOWN, SIDE_L, SIDE_R, TAKE, BACK, N };
static const SDLKey KEY[N] = {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT, SDLK_RETURN, SDLK_ESCAPE};
static int was[4][N], next[4][N], halt[4][2], shot[2]; static SDL_Event q[32]; static int qn; static Uint32 since[2];

int vv_pads_on(void) { int p, n = 0; vv_pads(); for (p = 0; p < 4; p++) n += !!vv_pad_there(p); return n; }
static int down(int p, int k, int much) {
    int x = vv_pad_axis(p, VV_LX), y = vv_pad_axis(p, VV_LY);
    switch (k) {
        case UP: return vv_pad_button(p, VV_UP) || y < -much;
        case DOWN: return vv_pad_button(p, VV_DOWN) || y > much;
        case SIDE_L: return vv_pad_button(p, VV_LEFT) || x < -much;
        case SIDE_R: return vv_pad_button(p, VV_RIGHT) || x > much;
        case TAKE: return vv_pad_button(p, VV_A) || vv_pad_button(p, VV_START);
        default: return vv_pad_button(p, VV_B) || vv_pad_button(p, VV_BACK); } }

int vv_poll(SDL_Event *e) {
    int p, k, t = SDL_GetTicks();
    if (!qn) { vv_pads(); for (p = 0; p < 4; p++) for (k = 0; k < N; k++) {
        int d = vv_pad_there(p) && down(p, k, 18000), go = d && !was[p][k];
        if (go) next[p][k] = t + 420;
        else if (d && k < TAKE && t - next[p][k] >= 0) { go = 1; next[p][k] = t + 110; }
        was[p][k] = d;
        if (go && qn < 32) { SDL_Event *n = q + qn++; memset(n, 0, sizeof *n); n->type = SDL_KEYDOWN; n->key.which = p; n->key.state = SDL_PRESSED; n->key.keysym.sym = KEY[k]; } } }
    if (qn) { *e = q[0]; memmove(q, q + 1, --qn * sizeof *q); return 1; }
    while (SDL_PollEvent(e)) if (e->type == SDL_QUIT || e->type == SDL_KEYDOWN) return 1;
    return 0; }

void vv_begin(void) { int p; vv_pads(); for (p = 0; p < 4; p++) { halt[p][0] = vv_pad_button(p, VV_START); halt[p][1] = vv_pad_button(p, VV_BACK); } shot[0] = shot[1] = 1; }      /* (what is held as a flight begins counts once it was let go of) */
int vv_play(int paused) {      /* 1: START, 2: BACK, 4: somebody fires */
    int p, i, r = 0; SDL_Event e;
    while (SDL_PollEvent(&e)) if (e.type == SDL_QUIT) exit(0);
    vv_pads();
    for (p = 0; p < 4; p++) for (i = 0; i < 2; i++) { int d = vv_pad_there(p) && vv_pad_button(p, i ? VV_BACK : VV_START); if (d && !halt[p][i]) r |= i ? 2 : 1; halt[p][i] = d; }
    for (p = 0; p < 2; p++) {
        pDesc *s = &player[p]; int on = vv_pad_there(p), a = on && vv_pad_axis(p, VV_RT) > 9000, f = a || (on && (vv_pad_button(p, VV_A) || vv_pad_button(p, VV_B) || vv_pad_button(p, VV_X) || vv_pad_button(p, VV_Y)));
        if (f && !shot[p]) r |= 4;
        shot[p] = f; if (paused || !s->shield) continue;
        s->incx = on ? down(p, SIDE_R, 11000) - down(p, SIDE_L, 11000) : 0; s->incy = on ? down(p, DOWN, 11000) - down(p, UP, 11000) : 0;
        if (!f) s->fire = 0; else if (!s->fire || (a && s->fire != 1 && SDL_GetTicks() - since[p] >= 125)) { s->fire = 1; since[p] = SDL_GetTicks(); } }
    if (r) for (p = 0; p < 4; p++) for (i = 0; i < N; i++) was[p][i] = down(p, i, 18000);      /* (the button that leaves is not yet an answer to the page behind it) */
    return r; }

unsigned vv_chance(void) { unsigned n = 1; const char *d = getenv("OWN_DRIVE"); FILE *f = d && *d == '2' ? NULL : fopen("/dev/urandom", "rb"); if (f) { if (!fread(&n, sizeof n, 1, f)) n = 1; fclose(f); } return n; }      /* (the console has no clock to begin from; under test every flight is the same) */
char *vv_scores(void) { static char s[600]; const char *h = getenv("HOME"); snprintf(s, sizeof s, "%s/dd2-hiscore", h ? h : "."); return s; }
