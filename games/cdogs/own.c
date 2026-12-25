// C-Dogs SDL on the console: the few things its own code asks the console for (console.patch says where). Everything else in it is Cong Xu's, Ronny Wester's and their friends' (tools/cdogs.sh fetches it).
#include "../../src/common.h"
#include <SDL.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <cdogs/actors.h>
#include <cdogs/campaigns.h>
#include <cdogs/events.h>
#include <cdogs/grafx.h>
#include <cdogs/game_events.h>
#include <cdogs/gamedata.h>
#include <cdogs/mission.h>
#include <cdogs/player.h>

const char *vv_data(void) { static char d[600]; if (!*d) fmts(d, sizeof d, "%s/cdogs/", dir_share()); return d; }
__attribute__((constructor)) static void at_home(void) { unsetenv("XDG_CONFIG_HOME"); unsetenv("CDOGS_CONFIG_DIR"); }      // (what it keeps is in ~/.local/share/cdogs, whatever the house says)
void vv_leave(void) { SDL_Quit(); fflush(NULL); _exit(0); }
int vv_scale(int w) { int k = (w + 240) / 480; return k < 1 ? 1 : k; }      // (480 across at 1080p, 427 at 720p: what a screen of 1997 showed, and the sides a television has besides)

// ---- what it writes (its settings, how far one has come, the best scores, the players' looks) is written beside, flushed, then moved into place: the linker sends its fopen and fclose here ----
FILE *__real_fopen(const char *, const char *), *__wrap_fopen(const char *, const char *); int __real_fclose(FILE *), __wrap_fclose(FILE *);
static struct { FILE *f; char to[600]; } wr[4];
FILE *__wrap_fopen(const char *p, const char *m) {
  int i = 0; if (*m != 'w' || strlen(p) > 590) return __real_fopen(p, m); while (i < 4 && wr[i].f) i++; if (i == 4) return __real_fopen(p, m);
  char t[610]; fmts(t, sizeof t, "%s.new", p); FILE *f = __real_fopen(t, m); if (f) { wr[i].f = f; fmts(wr[i].to, sizeof wr[i].to, "%s", p); } return f; }
int __wrap_fclose(FILE *f) {
  int i = 0; while (i < 4 && wr[i].f != f) i++; if (i == 4 || !f) return __real_fclose(f);
  char t[610]; fmts(t, sizeof t, "%s.new", wr[i].to); bool ok = !ferror(f) && !fflush(f) && !fsync(fileno(f)); int r = __real_fclose(f); wr[i].f = NULL; if (!ok || r || rename(t, wr[i].to)) { unlink(t); return EOF; } return 0; }

// ---- its pictures: more than a thousand small ones are drawn for every one on the screen, and it kept each in a texture of its own. Here they lie together on a few large sheets, so that a Pi's graphics driver is asked once for a whole run of them ----
// What the game holds for such a picture is a Spot, told from a texture of SDL's by its odd address. Places given back are used again for pictures of the same size, to the nearest eight; a new window (SDL's renderer) starts new sheets.
enum { SHEET = 1024, BIG = 256, CELLS = BIG / 8 + 2 };
typedef struct Spot { SDL_Rect at; SDL_Texture *on; int age; struct Spot *next; } Spot;
static struct { SDL_Renderer *r; int age, foot; SDL_Texture *last; struct { int x, y; SDL_Texture *on; } shelf[CELLS]; Spot *spare[CELLS][CELLS]; } sheets; static int draws, runs; static SDL_Texture *run_of;
static Spot *spot_of(SDL_Texture *t) { return (uintptr_t)t & 1 ? (Spot *)((uintptr_t)t - 1) : NULL; }
SDL_Texture *vv_spot(SDL_Renderer *r, int w, int h, const void *px) {
  if (w > BIG || h > BIG || w < 1 || h < 1) { SDL_Texture *t = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, h); if (t) { SDL_UpdateTexture(t, NULL, px, w * 4); SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); } return t; }
  if (sheets.r != r) { int age = sheets.age + 1; memset(&sheets, 0, sizeof sheets); sheets.r = r; sheets.age = age; }
  int cw = w / 8 + 1, ch = h / 8 + 1; Spot *s = sheets.spare[cw][ch];      // (at least one empty dot to the right of it and below)
  if (s) sheets.spare[cw][ch] = s->next;
  else {
    typeof(sheets.shelf[0]) *f = &sheets.shelf[ch];
    if (!f->on || f->x + cw * 8 > SHEET) {
      if (!sheets.last || sheets.foot + ch * 8 > SHEET) {
        SDL_Texture *t = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, SHEET, SHEET); if (!t) return NULL;
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(t, SDL_ScaleModeNearest); sheets.last = t; sheets.foot = 0; }
      f->on = sheets.last; f->x = 0; f->y = sheets.foot; sheets.foot += ch * 8; }
    if (!(s = calloc(1, sizeof *s))) return NULL;
    s->on = f->on; s->at.x = f->x; s->at.y = f->y; s->age = sheets.age; f->x += cw * 8; }
  s->at.w = w; s->at.h = h; s->next = NULL; static Uint32 cell[(BIG + 8) * (BIG + 8)]; memset(cell, 0, (size_t)(cw * ch) * 256);
  for (int y = 0; y < h; y++) memcpy(cell + y * cw * 8, (const Uint32 *)px + y * w, (size_t)w * 4);
  SDL_UpdateTexture(s->on, &(SDL_Rect){s->at.x, s->at.y, cw * 8, ch * 8}, cell, cw * 32); return (SDL_Texture *)((uintptr_t)s + 1); }
void vv_unspot(SDL_Texture *t) { Spot *s = spot_of(t); if (!s) { SDL_DestroyTexture(t); return; } if (s->age != sheets.age) { free(s); return; } int cw = s->at.w / 8 + 1, ch = s->at.h / 8 + 1; s->next = sheets.spare[cw][ch]; sheets.spare[cw][ch] = s; }
SDL_Texture *vv_on_sheet(SDL_Texture *t, SDL_Rect *src, const SDL_Rect **srcP) {
  Spot *s = spot_of(t);
  if (s) { if (*srcP) { SDL_Rect whole = {0, 0, s->at.w, s->at.h}, part; if (!SDL_IntersectRect(src, &whole, &part)) return NULL; *src = part; } else *src = (SDL_Rect){0, 0, s->at.w, s->at.h}; src->x += s->at.x; src->y += s->at.y; *srcP = src; t = s->on; }      // (never past its own edge into its neighbour)
  draws++; if (t != run_of) { runs++; run_of = t; } return t; }

// ---- driven by a test: CDOGS_DRIVE=1, no screen, no sound, pads of SDL's own making, a line a command on its input ----
//   pads N | gone P | pad P <button, lx, ly, lt or rt> V | wait N (turns of its loop) | shot file.bmp | state | win (this mission: everything it asked for is done) | fall P (that player is hit hard) | look 1 | quit
// With CDOGS_DRIVE=2 its clock is ours as well: it waits for nothing but its next command, and the same commands play the same game (CDOGS_SEED: another one). It works out every picture but paints none, unless told to look
static int drive, look; static Uint32 now_;
Uint32 __real_SDL_GetTicks(void), __wrap_SDL_GetTicks(void); void __real_SDL_Delay(Uint32), __wrap_SDL_Delay(Uint32); time_t __real_time(time_t *), __wrap_time(time_t *);
Uint32 __wrap_SDL_GetTicks(void) { return drive == 2 ? now_ : __real_SDL_GetTicks(); }
void __wrap_SDL_Delay(Uint32 ms) { if (drive == 2) now_ += ms; else __real_SDL_Delay(ms); }
int __real_SDL_RenderCopyEx(SDL_Renderer *, SDL_Texture *, const SDL_Rect *, const SDL_Rect *, double, const SDL_Point *, SDL_RendererFlip), __wrap_SDL_RenderCopyEx(SDL_Renderer *, SDL_Texture *, const SDL_Rect *, const SDL_Rect *, double, const SDL_Point *, SDL_RendererFlip);
int __real_SDL_RenderCopy(SDL_Renderer *, SDL_Texture *, const SDL_Rect *, const SDL_Rect *), __wrap_SDL_RenderCopy(SDL_Renderer *, SDL_Texture *, const SDL_Rect *, const SDL_Rect *);
int __wrap_SDL_RenderCopyEx(SDL_Renderer *r, SDL_Texture *t, const SDL_Rect *a, const SDL_Rect *b, double g, const SDL_Point *c, SDL_RendererFlip f) { return drive == 2 && !look ? 0 : __real_SDL_RenderCopyEx(r, t, a, b, g, c, f); }
int __wrap_SDL_RenderCopy(SDL_Renderer *r, SDL_Texture *t, const SDL_Rect *a, const SDL_Rect *b) { return drive == 2 && !look ? 0 : __real_SDL_RenderCopy(r, t, a, b); }
time_t __wrap_time(time_t *t) { if (drive != 2) return __real_time(t); time_t v = 1700000000 + (time_t)now_ / 1000 + 1000 * (getenv("CDOGS_SEED") ? atoi(getenv("CDOGS_SEED")) : 0); if (t) *t = v; return v; }
static SDL_Joystick *vp[4]; static int waits, turns;
static void do_(char *l) {
  char a[300] = ""; int p, v, n = 0; if (sscanf(l, "pads %d", &n) == 1) { for (int i = 0; i < n && i < 4; i++) if (!vp[i]) { SDL_VirtualJoystickDesc d = {.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION, .type = SDL_JOYSTICK_TYPE_GAMECONTROLLER, .naxes = SDL_CONTROLLER_AXIS_MAX, .nbuttons = SDL_CONTROLLER_BUTTON_MAX, .vendor_id = 0x045e, .product_id = 0x028e, .name = "Velscour Vesper Pad"};
      vp[i] = SDL_JoystickOpen(SDL_JoystickAttachVirtualEx(&d)); if (!vp[i]) printf("no pad: %s\n", SDL_GetError()); } }
  else if (sscanf(l, "pad %d %290s %d", &p, a, &v) == 3 && p >= 0 && p < 4 && vp[p]) { SDL_GameControllerAxis x = !strcmp(a, "lx") ? SDL_CONTROLLER_AXIS_LEFTX : !strcmp(a, "ly") ? SDL_CONTROLLER_AXIS_LEFTY : !strcmp(a, "lt") ? SDL_CONTROLLER_AXIS_TRIGGERLEFT : !strcmp(a, "rt") ? SDL_CONTROLLER_AXIS_TRIGGERRIGHT : SDL_CONTROLLER_AXIS_INVALID;
    if (x != SDL_CONTROLLER_AXIS_INVALID) SDL_JoystickSetVirtualAxis(vp[p], x, (Sint16)v); else SDL_JoystickSetVirtualButton(vp[p], SDL_GameControllerGetButtonFromString(a), (Uint8)v); }
  else if (sscanf(l, "gone %d", &p) == 1 && p >= 0 && p < 4 && vp[p]) { int me = SDL_JoystickInstanceID(vp[p]); SDL_JoystickClose(vp[p]); vp[p] = NULL; for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_JoystickGetDeviceInstanceID(i) == me) { SDL_JoystickDetachVirtual(i); break; } }
  else if (sscanf(l, "wait %d", &n) == 1) waits = n;
  else if (sscanf(l, "look %d", &n) == 1) look = n;
  else if (sscanf(l, "fall %d", &p) == 1 && p >= 0 && p < (int)gPlayerDatas.size) { const PlayerData *q = CArrayGet(&gPlayerDatas, p); TActor *t = q->ActorUID >= 0 ? ActorGetByUID(q->ActorUID) : NULL; if (t) InjureActor(t, 10000); }
  else if (sscanf(l, "shot %290s", a) == 1) { SDL_Renderer *r = gGraphicsDevice.gameWindow.renderer; int w, h; SDL_GetRendererOutputSize(r, &w, &h); SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888); SDL_RenderReadPixels(r, NULL, s->format->format, s->pixels, s->pitch); SDL_SaveBMP(s, a); SDL_FreeSurface(s); printf("shot %s %dx%d\n", a, w, h); }
  else if (!strncmp(l, "state", 5)) { int human = 0, alive = 0, score = 0, foes = 0; CA_FOREACH(const PlayerData, q, gPlayerDatas) if (q->IsLocal && q->inputDevice != INPUT_DEVICE_AI) { human++; score += q->Totals.Score + q->Stats.Score; if (q->ActorUID >= 0 && IsPlayerAlive(q)) alive++; } CA_FOREACH_END()
    CA_FOREACH(const TActor, t, gActors) if (t->isInUse && t->PlayerUID < 0 && t->health > 0) foes++; CA_FOREACH_END()
    printf("state campaign=%d mission=%d time=%d players=%d alive=%d foes=%d score=%d pads=%d turns=%d ms=%d draws=%d runs=%d title=%s\n", gCampaign.IsLoaded, gCampaign.MissionIndex, gMission.time, human, alive, foes, score, (int)gEventHandlers.joysticks.size, turns, (int)SDL_GetTicks(), draws, runs, gCampaign.IsLoaded && gCampaign.Setting.Title ? gCampaign.Setting.Title : ""); }
  else if (!strncmp(l, "win", 3) && gMission.missionData) { CA_FOREACH(Objective, o, gMission.missionData->Objectives) o->done = MAX(o->done, o->Required); CA_FOREACH_END() GameEvent e = GameEventNew(GAME_EVENT_MISSION_END); e.u.MissionEnd.Mission = gMission.index + 1; GameEventsEnqueue(&gGameEvents, e); }
  else if (!strncmp(l, "quit", 4)) { SDL_Event e = {.type = SDL_QUIT}; SDL_PushEvent(&e); waits = 1 << 20; printf("bye\n"); } }
static void driven(void) { static char l[4096]; static size_t n; turns++; if (waits > 0) { waits--; return; }
  for (;;) { char *q; while ((q = strchr(l, '\n'))) { *q = 0; do_(l); n -= (size_t)(q + 1 - l); memmove(l, q + 1, n + 1); if (waits > 0) { fflush(stdout); return; } } fflush(stdout); ssize_t k = read(0, l + n, sizeof l - n - 1); if (!k && drive == 2) vv_leave(); if (k <= 0) return; n += (size_t)k; l[n] = 0; } }

__attribute__((constructor)) static void driven_from_the_start(void) { drive = getenv("CDOGS_DRIVE") ? MAX(1, atoi(getenv("CDOGS_DRIVE"))) : 0; }
void vv_ready(void) {
  if (drive == 1) fcntl(0, F_SETFL, fcntl(0, F_GETFL) | O_NONBLOCK);
  setenv("SDL_VIDEODRIVER", drive ? "offscreen" : "wayland", 0); setenv("SDL_RENDER_DRIVER", drive ? "software" : "opengles2", 0); setenv("SDL_AUDIODRIVER", drive ? "dummy" : "alsa", 0); setenv("SDL_VIDEO_WAYLAND_WMCLASS", "cdogs", 0);
  if (drive) SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");
  SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");      // (the console's menu has had the keyboard's attention: the pads are the game's all the same)
  SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "1"); SDL_SetHint(SDL_HINT_RENDER_BATCHING, "1"); }
static int SDLCALL first_button(void *u, SDL_Event *e) { if (e->type == SDL_CONTROLLERBUTTONDOWN) { vlog("cdogs: the first button"); SDL_DelEventWatch(first_button, u); } return 0; }
void vv_shown(void) { static bool said; if (!said) { said = true; tell_console("shown"); vlog("cdogs: the first picture after %d ms", (int)SDL_GetTicks()); SDL_AddEventWatch(first_button, NULL); } }
void vv_turn(void) { if (drive) driven(); }
