/* A pad for each gaucho. In the menus: stick or cross moves, A or START takes, B or BACK goes back. In play: stick or cross walks, climbs and ducks, A, X or RT throws, B, Y, LT, LB or RB rolls, START halts, and BACK then leaves */
#include "pads.h"
#include <SDL/pads.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int vv_pair, vv_steps, vv_shown; static int was[4][VV_K_N], next[4][VV_K_N], edge[VV_K_N];

int vv_pads_on(void) { int n = 0; vv_pads(); for (int p = 0; p < 4; p++) n += !!vv_pad_there(p); return n; }
static int down(int p, int k, int much) {
    if (!vv_pad_there(p)) return 0;
    int x = vv_pad_axis(p, VV_LX), y = vv_pad_axis(p, VV_LY), side = abs(x) > abs(y);      /* (the stick means one way at a time: who walks does not duck) */
    switch (k) {
        case VV_K_LEFT: return vv_pad_button(p, VV_LEFT) || (side && x < -much);
        case VV_K_RIGHT: return vv_pad_button(p, VV_RIGHT) || (side && x > much);
        case VV_K_UP: return vv_pad_button(p, VV_UP) || (!side && y < -much);
        case VV_K_DOWN: return vv_pad_button(p, VV_DOWN) || (!side && y > much);
        case VV_K_A: return vv_pad_button(p, VV_A);
        case VV_K_B: return vv_pad_button(p, VV_B);
        case VV_K_START: return vv_pad_button(p, VV_START);
        default: return vv_pad_button(p, VV_BACK); } }
void vv_poll(void) {
    int t = SDL_GetTicks(); vv_pads();
    for (int p = 0; p < 4; p++) for (int k = 0; k < VV_K_N; k++) {
        int d = down(p, k, 16000);
        if (d && !was[p][k]) { edge[k] = 1; next[p][k] = t + 420; }
        else if (d && k <= VV_K_DOWN && t - next[p][k] >= 0) { edge[k] = 1; next[p][k] = t + 110; }
        was[p][k] = d; } }
void vv_clear(void) { memset(edge, 0, sizeof edge); }
int vv_hit(int k) { int e = edge[k]; edge[k] = 0; return e; }
static int any(int who, int (*f)(int, int), int k) { if (vv_pair) return f(who, k); for (int p = 0; p < 4; p++) if (f(p, k)) return 1; return 0; }
static int walks(int p, int k) { return down(p, k, k <= VV_K_RIGHT ? 9000 : 16000); }
static int button(int p, int k) {
    if (!vv_pad_there(p)) return 0;
    if (!k) return vv_pad_button(p, VV_A) || vv_pad_button(p, VV_X) || vv_pad_axis(p, VV_RT) > 9000;
    return vv_pad_button(p, VV_B) || vv_pad_button(p, VV_Y) || vv_pad_button(p, VV_LB) || vv_pad_button(p, VV_RB) || vv_pad_axis(p, VV_LT) > 9000; }
int vv_hold(int who, int k) { return any(who, walks, k); }
int vv_fire(int who) { return any(who, button, 0); }
int vv_sweep(int who) { return any(who, button, 1); }

void vv_show(SDL_Surface *s) { vv_shown = 1; vv_flip(s); }
SDL_Surface *vv_fit(SDL_Surface *s) { SDL_Surface *n = !s ? NULL : s->format->Amask ? SDL_DisplayFormatAlpha(s) : SDL_DisplayFormat(s); if (!n) return s; SDL_FreeSurface(s); return n; }
void vv_blue(SDL_Surface *s) {      /* hat and waistcoat from brown to blue, the scarf from blue to red */
    SDL_LockSurface(s);
    for (int y = 0; y < s->h; y++) for (int x = 0; x < s->w; x++) {
        Uint32 *q = (Uint32 *)((Uint8 *)s->pixels + y * s->pitch) + x; Uint8 r, g, b, a; SDL_GetRGBA(*q, s->format, &r, &g, &b, &a);
        if (r > 80 && b * 6 < r && g * 100 < r * 60) *q = SDL_MapRGBA(s->format, r / 4, r * 5 / 9, r + (255 - r) / 5, a);
        else if (b > r + 30 && b > g + 20) *q = SDL_MapRGBA(s->format, b + (255 - b) / 3, r / 2, r / 2, a); }
    SDL_UnlockSurface(s); }

unsigned vv_chance(void) { unsigned n = 1; const char *d = getenv("OWN_DRIVE"); FILE *f = d && *d == '2' ? NULL : fopen("/dev/urandom", "rb"); if (f) { if (!fread(&n, sizeof n, 1, f)) n = 1; fclose(f); } return n; }      /* (the console has no clock to begin from; under test every game is the same) */
char *vv_file(const char *name) { static char s[600]; const char *h = getenv("HOME"); snprintf(s, sizeof s, "%s/%s", h ? h : ".", name); return s; }
void vv_write(char *name) {
    static const char L[] = "abcdefghijklmnopqrstuvwxyz0123456789.- "; int n = strlen(name), m = sizeof L - 1; if (!n) { strcpy(name, "a"); n = 1; }
    const char *at = strchr(L, name[n - 1]); int i = at ? at - L : 0;
    if (vv_hit(VV_K_UP)) name[n - 1] = L[(i + 1) % m];
    if (vv_hit(VV_K_DOWN)) name[n - 1] = L[(i + m - 1) % m];
    if ((vv_hit(VV_K_RIGHT) | vv_hit(VV_K_A)) && n < 12) { name[n] = 'a'; name[n + 1] = 0; }
    if ((vv_hit(VV_K_LEFT) | vv_hit(VV_K_B)) && n > 1) name[n - 1] = 0; }
