/* vv.cpp: what a console needs of Kobo Deluxe: the pads (any of them flies), stars at both sides of its 4:3 picture, chance */
#include <SDL.h>
#include <SDL/pads.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vv.h"
#include "config.h"
#include "gamectl.h"
#include "gamestate.h"
#include "states.h"
#include "kobo.h"
#include "random.h"

enum { A = 1, B = 2, START = 4, BACK = 8, FIRE = 16, UP = 32, DOWN = 64, LEFT = 128, RIGHT = 256 };
static int now, hit;      // what is held, and what has been pressed since the game was last told

static int look() {
    int n = 0; vv_pads();
    for (int p = 0; p < 4; p++) if (vv_pad_there(p)) {
        int x = vv_pad_axis(p, VV_LX), y = vv_pad_axis(p, VV_LY), ax = abs(x), ay = abs(y);
        if (vv_pad_button(p, VV_A)) n |= A | FIRE;
        if (vv_pad_button(p, VV_B)) n |= B | FIRE;
        if (vv_pad_button(p, VV_X) || vv_pad_button(p, VV_Y) || vv_pad_button(p, VV_LB) || vv_pad_button(p, VV_RB) || vv_pad_axis(p, VV_LT) > 9000 || vv_pad_axis(p, VV_RT) > 9000) n |= FIRE;
        if (vv_pad_button(p, VV_START)) n |= START;
        if (vv_pad_button(p, VV_BACK)) n |= BACK;
        if (vv_pad_button(p, VV_UP)) n |= UP;
        if (vv_pad_button(p, VV_DOWN)) n |= DOWN;
        if (vv_pad_button(p, VV_LEFT)) n |= LEFT;
        if (vv_pad_button(p, VV_RIGHT)) n |= RIGHT;
        if (ax * ax + ay * ay > 11000 * 11000) {      // eight ways, each an eighth of the round
            if (ax * 29 > ay * 12) n |= x < 0 ? LEFT : RIGHT;
            if (ay * 29 > ax * 12) n |= y < 0 ? UP : DOWN;
        }
    }
    return n;
}
void vv_look() { int n = look(); hit |= n & ~now; now = n; }
void vv_steer(int menu) {
    static const struct { int bit, say; } WAY[4] = {{UP, BTN_UP}, {DOWN, BTN_DOWN}, {LEFT, BTN_LEFT}, {RIGHT, BTN_RIGHT}};
    static int held, was, pads;
    vv_look(); int h = hit; hit = 0;
    int n = now | h; if (n || pads) gamecontrol.pads(n & LEFT, n & RIGHT, n & UP, n & DOWN, n & FIRE);
    pads = n;
    gamestate_t *at = gsm.current(); bool play = at == &st_game, halt = at == &st_pause_game, soon = at == &st_get_ready || at == &st_game_over;
    if (halt) h &= A | B | START | BACK;      // (a stick that is touched does not end it)
    int d = now & (UP | DOWN | LEFT | RIGHT);
    if (menu && !halt && !soon && d && d == was) { if (++held >= 9 && held % 3 == 0) h |= d; } else held = 0;      // held: once more after a quarter of a second, then ten a second
    was = d;
    for (int i = 0; i < 4; i++) if (h & WAY[i].bit) gsm.press(WAY[i].say);
    if (h & START) gsm.press(play ? BTN_PAUSE : BTN_START);
    else if (play) { if (h & BACK) gsm.press(BTN_EXIT); }
    else if (h & (soon ? A | B : A)) gsm.press(BTN_FIRE);      // (B fires as well: whoever still leans on it does not mean to leave)
    else if (h & (B | BACK)) gsm.press(BTN_EXIT);
}

unsigned vv_chance() {      // (the console has no clock to begin from; under test every flight is the same)
    unsigned n = 1; const char *d = getenv("OWN_DRIVE"); FILE *f = d && *d == '2' ? NULL : fopen("/dev/urandom", "rb");
    if (f) { if (fread(&n, sizeof n, 1, f) != 1) n = 1; fclose(f); }
    return n | 1;
}

// The game shows a square of space, and how much of it is a part of how hard it is: it stays that size. What a wide screen has round its machine is the same sky, moving as he flies (screen.cpp does its own the same way)
static unsigned char open_[VH][VW];      // where nothing of the machine is: found once, from the edges inwards over all that is black
static void find_open(SDL_Surface *m, int side, int top) {
    static int todo[VW * VH]; int n = 0; SDL_LockSurface(m);
    for (int y = 0; y < VH; y++) for (int x = 0; x < VW; x++) if (x < side || x >= side + m->w || y < top || y >= top + m->h) { open_[y][x] = 1; todo[n++] = y * VW + x; }
    while (n) { int at = todo[--n]; static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1}; for (int i = 0; i < 4; i++) {
        int x = at % VW + DX[i], y = at / VW + DY[i], mx = x - side, my = y - top; if (mx < 0 || my < 0 || mx >= m->w || my >= m->h || y >= VH || x >= VW || open_[y][x]) continue;
        Uint8 r, g, b, a; Uint32 v = 0; memcpy(&v, (Uint8 *)m->pixels + my * m->pitch + mx * m->format->BytesPerPixel, m->format->BytesPerPixel); SDL_GetRGBA(v, m->format, &r, &g, &b, &a);
        if (r + g + b < 9) { open_[y][x] = 1; todo[n++] = y * VW + x; } } }
    SDL_UnlockSurface(m); }
void vv_sky(int xo, int yo) {
    enum { N = 900 }; static struct { short x, y; unsigned z; int at; } star[N]; static bool made; static int ox, oy; static const int WX = WORLD_SIZEX << 8, WY = WORLD_SIZEY << 8;
    SDL_Surface *s = gengine->surface(); s_sprite_t *m = gengine->get_sprite(B_SCREEN, 0); if (!s || s->format->BytesPerPixel != 4 || s->w != VW || s->h != VH || !m || !m->surface) return;
    if (!made) { made = true; find_open(m->surface, wdash->phys_rect.x, wdash->phys_rect.y); for (int i = 0; i < N; i++) { star[i].x = pubrand.get(); star[i].y = pubrand.get(); int z = 255 * i / N; star[i].z = (65025 - z * z) >> 6; star[i].at = -1; } }
    int dx = (xo - ox) & (WX - 1), dy = (yo - oy) & (WY - 1); ox = xo; oy = yo; if (dx & (WX >> 1)) dx -= WX; if (dy & (WY >> 1)) dy -= WY;
    dx = dx * 512 / VW; dy = dy * 512 / VH; SDL_LockSurface(s); Uint32 *p = (Uint32 *)s->pixels; int w = s->pitch / 4;
    #define DOT(c) { for (int j = 0; j < k; j++) for (int i_ = 0; i_ < k; i_++) if (x + i_ < VW && y + j < VH && open_[y + j][x + i_]) p[(y + j) * w + x + i_] = c; }
    for (int i = 0; i < N; i++) if (star[i].at >= 0) { int x = star[i].at % VW, y = star[i].at / VW, k = star[i].z < 500 ? 2 : 1; DOT(0) star[i].at = -1; }
    for (int i = 0; i < N; i++) {
        star[i].x -= dx * 256 / (int)(star[i].z + 256); star[i].y -= dy * 256 / (int)(star[i].z + 256);
        int x = (star[i].x + 32768) * VW >> 16, y = (star[i].y + 32768) * VH >> 16, k = star[i].z < 500 ? 2 : 1; if (!open_[y][x]) continue;
        int c = 50 + (1023 - (int)star[i].z) * 150 / 1023; bool warm = i & 1; star[i].at = y * VW + x; Uint32 v = SDL_MapRGB(s->format, warm ? c : c * 6 / 10, c * 9 / 10, warm ? c * 6 / 10 : c); DOT(v)
    }
    SDL_UnlockSurface(s);
}
