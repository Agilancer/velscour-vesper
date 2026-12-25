// The console's screen, pads and second pilot for SDL Sopwith (GPL-2.0 or later), in place of its sdl/video.c, sdl/controller.c, swasynio.c and tcpcomm.c. The game draws 200 lines of dots; here they are 352 wide, which
// fills a television, and for two each has 200 lines of 704. The stick points the nose, the cross is the old elevator and throttle. No keys, mouse, touch, windows or network.
#include <math.h>
#include <SDL.h>
#include "sw.h"
#include "swasynio.h"
#include "swinit.h"
#include "swmain.h"
#include "swsound.h"
#include "swtext.h"
#include "swgrpha.h"
#include "swobject.h"
#include "video.h"
#include "screen.h"
#include "palettes.h"

enum { UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8, A = 16, B = 32, X = 64, Y = 128, FAST = 256, SLOW = 512, START = 1024, BACK = 2048, SUP = 4096, SDOWN = 8192 };
int vv_wide = 352, asynport; bool vv_two, vv_smooth = true, vid_fullscreen = true; enum asyn_mode asynmode; char *asynhost; int keybindings[NUM_KEYS], controller_bindings[NUM_KEYS];
static SDL_Window *win; static SDL_Renderer *ren; static SDL_Texture *dots, *big; static uint8_t *base; static const SDL_Color *pal = video_palettes[0].color; static int kx, ky;
static struct { SDL_GameController *c; int held, hit, x, y; } pad[4]; static Uint32 again; static int turned;

static void opened(int i) { if (!SDL_IsGameController(i)) return; SDL_JoystickID id = SDL_JoystickGetDeviceInstanceID(i); int s = -1;
	for (int p = 0; p < 4; p++) if (!pad[p].c) { if (s < 0) s = p; } else if (SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad[p].c)) == id) return;
	if (s >= 0) pad[s].c = SDL_GameControllerOpen(i); }
static int now(int p) { static const struct { int b, k; } T[] = {{SDL_CONTROLLER_BUTTON_DPAD_UP, UP}, {SDL_CONTROLLER_BUTTON_DPAD_DOWN, DOWN}, {SDL_CONTROLLER_BUTTON_DPAD_LEFT, LEFT}, {SDL_CONTROLLER_BUTTON_DPAD_RIGHT, RIGHT}, {SDL_CONTROLLER_BUTTON_A, A}, {SDL_CONTROLLER_BUTTON_B, B}, {SDL_CONTROLLER_BUTTON_X, X},
		{SDL_CONTROLLER_BUTTON_Y, Y}, {SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SLOW}, {SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, FAST}, {SDL_CONTROLLER_BUTTON_START, START}, {SDL_CONTROLLER_BUTTON_BACK, BACK}};
	SDL_GameController *c = pad[p].c; if (!c) return pad[p].x = pad[p].y = 0; int k = 0, x = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTX), y = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTY);
	for (int i = 0; i < arrlen(T); i++) if (SDL_GameControllerGetButton(c, T[i].b)) k |= T[i].k;
	if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 9000) k |= FAST; if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 9000) k |= SLOW;
	if (y < -16000 && abs(y) > abs(x)) k |= SUP; if (y > 16000 && abs(y) > abs(x)) k |= SDOWN; pad[p].x = x; pad[p].y = y; return k; }
static void look(void) { SDL_Event e; while (SDL_PollEvent(&e)) switch (e.type) { case SDL_QUIT: exit(0); case SDL_CONTROLLERDEVICEADDED: opened(e.cdevice.which); break;
		case SDL_CONTROLLERDEVICEREMOVED: for (int p = 0; p < 4; p++) if (pad[p].c && !SDL_GameControllerGetAttached(pad[p].c)) SDL_GameControllerClose(pad[p].c), pad[p].c = NULL; }
	for (int p = 0; p < 4; p++) { int k = now(p); pad[p].hit |= k & ~pad[p].held; pad[p].held = k; } }
static int hits(int which) { int r = 0; for (int p = 0; p < 4; p++) r |= pad[p].hit & which, pad[p].hit &= ~which; return r; }      // (what was pressed since it was last asked for, on any pad)
static void forget(void) { look(); hits(-1); }
int vv_pads(void) { int n = 0; look(); for (int p = 0; p < 4; p++) n += pad[p].c != NULL; return n; }

enum menukey Vid_ControllerMenuKey(void) { look(); int h = hits(-1), up = 0, dn = 0; for (int p = 0; p < 4; p++) up |= pad[p].held & (UP | SUP), dn |= pad[p].held & (DOWN | SDOWN);
	if (h & (A | START)) return MENUKEY_START; if (h & (B | BACK)) return MENUKEY_BACK; int w = up ? 1 : dn ? 2 : 0; Uint32 t = SDL_GetTicks(); bool go = h & (UP | SUP | DOWN | SDOWN);
	if (w && !go && w == turned && SDL_TICKS_PASSED(t, again)) go = true, again = t + 130; else if (go) again = t + 420;
	turned = w; return !go ? MENUKEY_NONE : up ? MENUKEY_UP : MENUKEY_DOWN; }
bool Vid_HaveController(void) { return true; }
const char *Vid_ControllerButtonName(enum gamekey key) { return NULL; }

// What a pilot's pad says for one turn of the game (a tenth of a second). The stick points the nose: it is the pull on the elevator that brings the plane round to where the stick points, the shorter way
static int pull(int who, double x, double y) { OBJECTS *ob = planes[who]; if (!ob || x * x + y * y < 14000. * 14000.) return 0; int want = (int) lround(atan2(-y, x) * ANGLES / (2 * M_PI)), d = (want - ob->ob_angle + 5 * ANGLES / 2) % ANGLES - ANGLES / 2;
	if (!d) return 0; bool up = d > 0; if (ob->ob_orient && !conf_harrykeys) up = !up; return up ? K_FLAPU : K_FLAPD; }
static int turn(int who) { int h = 0, n = 0, x = 0, y = 0, k = 0; for (int p = 0; p < 4; p++) if (vv_two ? p == who : 1) { h |= pad[p].held | (pad[p].hit & ~(START | BACK)); n |= pad[p].hit; pad[p].hit &= START | BACK; if (abs(pad[p].x) + abs(pad[p].y) > abs(x) + abs(y)) x = pad[p].x, y = pad[p].y; }
	if (h & DOWN) k |= K_FLAPU; if (h & UP) k |= K_FLAPD; if (h & (FAST | RIGHT)) k |= K_ACCEL; if (h & (SLOW | LEFT)) k |= K_DEACC; if (h & A) k |= K_SHOT; if (h & B) k |= K_BOMB; if (n & X) k |= K_FLIP; if (n & Y) k |= K_HOME;
	return k & (K_FLAPU | K_FLAPD) ? k : k | pull(who, x, y); }
int Vid_GetGameKeys(void) { look(); return turn(0); }

// The second pilot, who in the old game sat at the far end of a wire: his command is put beside the first one's, every turn
void init1asy(void) { player = 0; gamenum = starting_level; }
void asynput(int first) { latest_player_commands[1][latest_player_time[1] % MAX_NET_LAG] = turn(1) | (conf_harrykeys ? K_HARRYKEYS : 0); ++latest_player_time[1]; }
void asynupdate(void) {}
char *asynclos(void) { return NULL; }

static void made(void) { int w = 1280, h = 720, H = vv_two ? 2 * SCR_HGHT : SCR_HGHT; SDL_GetRendererOutputSize(ren, &w, &h); if (dots) SDL_DestroyTexture(dots), SDL_DestroyTexture(big);
	for (kx = 1; kx * vv_wide < w && (kx + 1) * vv_wide <= 2048; ) kx++; for (ky = 1; ky * H < h && (ky + 1) * H <= 2048; ) ky++;      // (whole dots first, and then the little that is left smoothly: no dot is fatter than its neighbour)
	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest"); dots = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, vv_wide, H);
	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear"); big = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, kx * vv_wide, ky * H); if (!dots || !big) ErrorExit("no picture: %s", SDL_GetError()); }
void vv_layout(bool two) { if (two == vv_two) return; vv_two = two; vv_wide = two ? 704 : 352; vid_vram = base; memset(base, 0, 704 * 2 * SCR_HGHT); made(); }
void vv_half(int n) { vid_vram = base + n * SCR_HGHT / 2 * vid_pitch; }      // (0: the upper one, 2: the lower, 1: across both)
void Vid_Init(void) { if (win) return; if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) < 0) ErrorExit("no screen: %s", SDL_GetError()); SDL_ShowCursor(0); srand(time(NULL));
	win = SDL_CreateWindow("Sopwith", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 720, SDL_WINDOW_FULLSCREEN_DESKTOP); ren = win ? SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_TARGETTEXTURE) : NULL; if (!ren) ErrorExit("no picture: %s", SDL_GetError());
	base = vid_vram = checked_calloc(704, 2 * SCR_HGHT); vid_pitch = 704; made(); for (int i = 0; i < SDL_NumJoysticks(); i++) opened(i); }
void Vid_Update(void) { uint32_t c[4], *to; int pitch, H = vv_two ? 2 * SCR_HGHT : SCR_HGHT; for (int i = 0; i < 4; i++) c[i] = 0xff000000u | pal[i].r << 16 | pal[i].g << 8 | pal[i].b;
	if (!SDL_LockTexture(dots, NULL, (void **) &to, &pitch)) { for (int y = 0; y < H; y++, to += pitch / 4) { const uint8_t *s = base + y * vid_pitch; for (int x = 0; x < vv_wide; x++) to[x] = c[s[x] & 3]; } SDL_UnlockTexture(dots); }
	SDL_SetRenderTarget(ren, big); SDL_RenderCopy(ren, dots, NULL, NULL); SDL_SetRenderTarget(ren, NULL); SDL_RenderCopy(ren, big, NULL, NULL); SDL_RenderPresent(ren); }
void Vid_Reset(void) {}

void vv_wait(int ms) { Uint32 t = SDL_GetTicks() + ms; while (!SDL_TICKS_PASSED(SDL_GetTicks(), t)) look(), Vid_Update(); }
void vv_words(int col, int row, int colour, const char *s) { swcolor(colour); swposcur(col, row); swputs(s); }
static void middle(int row, int colour, const char *s) { vv_words((vv_wide / 8 - (int) strlen(s)) / 2, row, colour, s); }
void vv_box(int row, int rows, int cols) { int x = (vv_wide - cols * 8) / 2, y = SCR_HGHT - 1 - row * 8, w = cols * 8, h = rows * 8; Vid_Box(x - 2, y + 2, w + 4, h + 3, 3); Vid_Box(x, y, w, h - 1, 0); }      // (a page over the game: a light rim round the dark)
bool vv_halt(void) { look(); if (!hits(START)) return false; soundoff(); hits(-1); for (bool go = false; !go; ) { vv_paint(256, false); vv_half(vv_two ? 1 : 0); vv_box(8, 7, 26); middle(9, 2, "HALTED"); middle(11, 3, "START: fly on"); middle(13, 3, "BACK: give up"); vv_half(0); Vid_Update();
		look(); int h = hits(-1); if (h & BACK) { swrestart(); break; } go = h & (START | A | B); }
	forget(); return true; }
bool vv_second(void) { forget(); for (;;) { int n = vv_pads(); if (n >= 2) return true; Vid_ClearBuf(); vv_box(7, 9, 32); middle(8, 2, "TWO PILOTS"); middle(10, 3, "Switch on a second pad:"); middle(11, 3, "each has a half of the screen."); middle(14, 1, "B: back"); Vid_Update(); if (hits(B | BACK)) return false; } }

void Vid_SetVideoPalette(int n) { pal = video_palettes[n].color; }
const char *Vid_GetVideoPaletteName(int n) { return video_palettes[n].name; }
int Vid_GetNumVideoPalettes(void) { return arrlen(video_palettes); }
int Vid_GetKey(void) { look(); return 0; }
int Vid_GetChar(void) { look(); return 0; }
bool Vid_GetCtrlBreak(void) { return false; }
const char *Vid_KeyName(int key) { return ""; }
void Vid_StartTextInput(void) {}
void Vid_StopTextInput(void) {}
void Vid_ShowTouchKeys(const char *s) {}
void Vid_ShowTouchGameControls(void) {}
char *Vid_GetPrefPath(void) { return SDL_GetPrefPath("", "sopwith"); }
void ErrorExit(char *s, ...) { va_list a; va_start(a, s); vfprintf(stderr, s, a); va_end(a); fputc('\n', stderr); exit(1); }
int main(int argc, char *argv[]) { return swmain(1, argv); }
