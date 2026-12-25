/* Four pads for four jumpers. In the menus: stick or cross moves, A or START takes, B or BACK goes back. In play: stick or cross runs, A, B, X or Y jumps (held longer: higher), START halts and B or BACK then asks whether to end the match */
#include "gnujump.h"
#include "game.h"
#include "pads.h"
#include <SDL/pads.h>
extern L_gblOptions gblOps; extern SDL_Surface *screen;
enum { UP, DOWN, SIDE_L, SIDE_R, TAKE, BACK, N };
static const SDLKey KEY[N] = {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT, SDLK_RETURN, SDLK_ESCAPE};
static int was[4][N], next[4][N], halt[4][2]; static SDL_Event q[32]; static int qn;

int vv_pads_on(void) { int p, n = 0; vv_pads(); for (p = 0; p < 4; p++) n += !!vv_pad_there(p); return n; }
static int down(int p, int k) {
    int x = vv_pad_axis(p, VV_LX), y = vv_pad_axis(p, VV_LY);
    switch (k) {
        case UP: return vv_pad_button(p, VV_UP) || y < -18000;
        case DOWN: return vv_pad_button(p, VV_DOWN) || y > 18000;
        case SIDE_L: return vv_pad_button(p, VV_LEFT) || x < -18000;
        case SIDE_R: return vv_pad_button(p, VV_RIGHT) || x > 18000;
        case TAKE: return vv_pad_button(p, VV_A) || vv_pad_button(p, VV_START);
        default: return vv_pad_button(p, VV_B) || vv_pad_button(p, VV_BACK); } }

static void menus(void) {      /* as many players as there are pads, until somebody says otherwise */
    static int had = -1; int p, k, n = vv_pads_on(), t = SDL_GetTicks();
    if (n != had) { had = n; if (n) gblOps.nplayers = n - 1; }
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
int vv_wait(SDL_Event *e) { while (!vv_poll(e)) { SDL_UpdateRect(screen, 0, 0, 0, 0); SDL_Delay(20); } return 1; }

void vv_begin(void) { int p; vv_pads(); for (p = 0; p < 4; p++) { halt[p][0] = vv_pad_button(p, VV_START); halt[p][1] = vv_pad_button(p, VV_BACK); } }      /* (what is held as a match begins or goes on counts once it was let go of) */
int updateInput(game_t *g) {      /* 0, or PAUSED, or 1: somebody wants to go */
    int p, i, r = 0; SDL_Event e;
    while (SDL_PollEvent(&e)) if (e.type == SDL_QUIT) exit(0);
    vv_pads();
    for (p = 0; p < 4; p++) for (i = 0; i < 2; i++) { int d = vv_pad_there(p) && vv_pad_button(p, i ? VV_BACK : VV_START); if (d && !halt[p][i]) r = PAUSED; halt[p][i] = d; }
    for (p = 0; p < g->numHeros; p++) {
        hero_t *h = &g->heros[p]; int x = vv_pad_axis(p, VV_LX), on = vv_pad_there(p);
        h->left.pressed = on && (vv_pad_button(p, VV_LEFT) || x < -12000); h->right.pressed = on && !h->left.pressed && (vv_pad_button(p, VV_RIGHT) || x > 12000);
        h->up.pressed = on && (vv_pad_button(p, VV_A) || vv_pad_button(p, VV_B) || vv_pad_button(p, VV_X) || vv_pad_button(p, VV_Y)); }
    if (r) for (p = 0; p < 4; p++) for (i = 0; i < N; i++) was[p][i] = down(p, i);      /* (the button that halts it is not yet an answer) */
    return r; }

unsigned vv_chance(void) { unsigned n = 1; const char *d = getenv("OWN_DRIVE"); FILE *f = d && *d == '2' ? NULL : fopen("/dev/urandom", "rb"); if (f) { if (!fread(&n, sizeof n, 1, f)) n = 1; fclose(f); } return n; }      /* (the console has no clock to begin from; under test every tower is the same) */
