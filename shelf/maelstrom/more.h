/* more.h: what Maelstrom asks of SDL 3 beyond what the bridge of shelf/pangea knows: files as streams, a place for what is kept, pictures that know their size. Its drawing is screen.h's */
#pragma once
#include <SDL3/SDL.h>
#include <SDL_image.h>
#ifdef __cplusplus
extern "C" {
#endif
/* streams */
typedef SDL_RWops SDL_IOStream;
#define SDL_IOFromFile SDL_RWFromFile
SDL_RWops *SDL_IOFromDynamicMem(void);
void *own_mem(SDL_RWops *f);
#define SDL_LoadFile_IO SDL_LoadFile_RW
#define SDL_ReadIO(f, p, n) SDL_RWread(f, p, 1, n)
#define SDL_WriteIO(f, p, n) SDL_RWwrite(f, p, 1, n)
#define SDL_GetIOSize(f) SDL_RWsize(f)
static inline void SDL_CloseIO(SDL_RWops *f) { if (f) SDL_RWclose(f); }
static inline bool own_r8(SDL_RWops *f, Uint8 *v) { return SDL_RWread(f, v, 1, 1) == 1; }
static inline bool own_r32(SDL_RWops *f, void *v) { Uint32 n = 0; bool ok = SDL_RWread(f, &n, 4, 1) == 1; n = SDL_SwapLE32(n); SDL_memcpy(v, &n, 4); return ok; }
static inline bool own_w32(SDL_RWops *f, Uint32 v) { v = SDL_SwapLE32(v); return SDL_RWwrite(f, &v, 4, 1) == 1; }
static inline bool own_w8(SDL_RWops *f, Uint8 v) { return SDL_RWwrite(f, &v, 1, 1) == 1; }
#define SDL_ReadU8 own_r8
#define SDL_ReadU32LE own_r32
#define SDL_WriteU8 own_w8
#define SDL_WriteU32LE own_w32
#define SDL_LoadWAV_IO(f, c, s, d, n) (SDL_LoadWAV_RW(f, c, s, d, n) != NULL)
/* what is kept: files under the game's own home */
typedef struct SDL_Storage SDL_Storage;
typedef int SDL_EnumerationResult;
#define SDL_ENUM_CONTINUE 1
bool SDL_EnumerateStorageDirectory(SDL_Storage *s, const char *dir, SDL_EnumerationResult (*f)(void *, const char *, const char *), void *ud);
bool SDL_RemoveStoragePath(SDL_Storage *s, const char *path);
#define SDL_CloseStorage(s) ((void)(s))
/* pictures */
#define SDL_LoadSurface_IO IMG_Load_RW
#define SDL_DestroySurface SDL_FreeSurface
#define SDL_ConvertSurface(s, f) SDL_ConvertSurfaceFormat(s, f, 0)
#define SDL_SCALEMODE_NEAREST 0
static inline SDL_Surface *SDL_ScaleSurface(SDL_Surface *s, int w, int h, int how) { SDL_Surface *d = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, s->format->format); (void)how; if (d) { SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_NONE); SDL_BlitScaled(s, NULL, d, NULL); } return d; }
/* keys and pads, as this game names them */
#define SDL_KMOD_NONE KMOD_NONE
#define SDL_KMOD_ALT KMOD_ALT
#define SDL_KMOD_CTRL KMOD_CTRL
#define SDL_KMOD_SHIFT KMOD_SHIFT
#define SDL_EVENT_KEY_UP SDL_KEYUP
#define SDL_EVENT_TEXT_EDITING SDL_TEXTEDITING
#define SDL_EVENT_MOUSE_BUTTON_DOWN SDL_MOUSEBUTTONDOWN
#define SDL_EVENT_MOUSE_BUTTON_UP SDL_MOUSEBUTTONUP
#define SDL_EVENT_GAMEPAD_AXIS_MOTION SDL_CONTROLLERAXISMOTION
#define SDL_EVENT_USER SDL_USEREVENT
#define SDL_EVENT_WINDOW_MINIMIZED 0x7f06
#define SDL_EVENT_WINDOW_RESTORED 0x7f07
#define SDL_EVENT_GAMEPAD_STEAM_HANDLE_UPDATED 0x7f08
static inline SDL_JoystickID *SDL_GetGamepads(int *n) { return SDL_GetJoysticks(n); }
#define SDL_GetGamepadNameForID SDL_GetJoystickNameForID
#define SDL_HasKeyboard() false
#define SDL_IsTablet() false
#define SDL_IsTV() true
/* the rest */
#define SDL_Swap16BE SDL_SwapBE16
#define SDL_Swap32BE SDL_SwapBE32
#define SDL_Swap16LE SDL_SwapLE16
#define SDL_Swap32LE SDL_SwapLE32
#define SDL_GetTicks SDL_GetTicks64
#define SDL_COMPILE_TIME_ASSERT(a, b)
static inline Uint32 SDL_rand_bits(void) { return (Uint32)rand() << 16 ^ (Uint32)rand(); }
static inline Sint32 SDL_rand(Sint32 n) { return n > 0 ? (Sint32)(SDL_rand_bits() % (Uint32)n) : 0; }
static inline Uint32 SDL_StepUTF8(const char **s, size_t *n) {
  const unsigned char *p = (const unsigned char *)*s; if (!*n || !*p) return 0; int more = *p >= 0xf0 ? 3 : *p >= 0xe0 ? 2 : *p >= 0xc0 ? 1 : 0; Uint32 c = more ? *p & (0x3f >> more) : *p; p++; --*n;
  while (more-- && *n && (*p & 0xc0) == 0x80) { c = c << 6 | (*p++ & 0x3f); --*n; } *s = (const char *)p; return c; }
#ifdef __cplusplus
}
/* a picture and its size: SDL 3 lets one read it off */
struct Pic { SDL_Texture *t; int w, h; };
#define SDL_Texture Pic
#define SDL_SetTextureAlphaMod(p, a) SDL_SetTextureAlphaMod((p)->t, a)
#define SDL_SetTextureColorMod(p, r, g, b) SDL_SetTextureColorMod((p)->t, r, g, b)
#endif
#ifdef __cplusplus
enum SDL_AppResult { SDL_APP_CONTINUE, SDL_APP_SUCCESS, SDL_APP_FAILURE };
SDL_AppResult SDL_AppInit(void **st, int n, char **a); SDL_AppResult SDL_AppEvent(void *st, SDL_Event *e); SDL_AppResult SDL_AppIterate(void *st); void SDL_AppQuit(void *st, SDL_AppResult r);
#endif
