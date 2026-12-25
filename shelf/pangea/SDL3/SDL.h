/* SDL.h: what the games of Pangea Software, as Iliyas Jorio keeps them alive, ask of SDL 3, told to our SDL 2 (which the console's pads, its arrowless window and the tests are built on). A pad goes by its instance everywhere, as in SDL 3. No arrow, no window to size, one screen */
#pragma once
#include <SDL.h>
#include <time.h>
#ifndef __cplusplus
#include <stdbool.h>
#endif
#define SDL_Init(f) (SDL_Init(f) == 0)
#define SDL_InitSubSystem(f) (SDL_InitSubSystem(f) == 0)
#define SDL_INIT_GAMEPAD SDL_INIT_GAMECONTROLLER
#define SDL_SetAppMetadata(a, b, c) ((void)0)
#define SDL_SetLogPriorities(p) SDL_LogSetAllPriority(p)
/* the window: the whole screen */
#define SDL_WINDOW_HIGH_PIXEL_DENSITY 0
#define SDL_CreateWindow(t, w, h, f) SDL_CreateWindow(t, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, (f) | SDL_WINDOW_FULLSCREEN_DESKTOP)
#define SDL_GL_MakeCurrent(w, c) (SDL_GL_MakeCurrent(w, c) == 0)
#define SDL_GL_DestroyContext SDL_GL_DeleteContext
#define SDL_SetWindowFullscreen(w, on) ((void)0)
#define SDL_SetWindowSize(a, w, h) ((void)(w), (void)(h))
#define SDL_SetWindowPosition(a, x, y) ((void)(x), (void)(y))
#define SDL_SyncWindow(w) ((void)0)
typedef Uint32 SDL_DisplayID;
static inline SDL_DisplayID *SDL_GetDisplays(int *n) { SDL_DisplayID *d = (SDL_DisplayID *)SDL_calloc(2, sizeof *d); d[0] = 1; *n = 1; return d; }
#define SDL_GetDisplayForWindow(w) 1
#define SDL_GetDisplayUsableBounds(d, r) (SDL_GetDisplayUsableBounds(0, r) == 0)
/* never an arrow */
#define SDL_ShowCursor() ((void)0)
#define SDL_HideCursor() ((void)0)
#define SDL_SYSTEM_CURSOR_DEFAULT 0
#define SDL_SYSTEM_CURSOR_POINTER 0
#define SDL_CreateSystemCursor(k) ((SDL_Cursor *)NULL)
#define SDL_GetCursor() ((SDL_Cursor *)NULL)
#define SDL_SetCursor(c) ((void)(c))
#define SDL_DestroyCursor(c) ((void)(c))
#define SDL_BUTTON_MASK(b) SDL_BUTTON(b)
static inline Uint32 own_mouse(float *x, float *y) { if (x) *x = 0; if (y) *y = 0; return 0; }
#define SDL_GetMouseState own_mouse
#define SDL_SetWindowRelativeMouseMode(w, on) ((void)0)
#define SDL_GetWindowRelativeMouseMode(w) false
#define SDL_GetRelativeMouseMode() false
#define SDL_SetWindowMouseGrab(w, on) ((void)0)
#define SDL_WarpMouseInWindow(w, x, y) ((void)0)
#define SDL_CursorVisible() false
#define SDL_GetRelativeMouseState own_mouse
/* keys */
#define SDL_SCANCODE_COUNT SDL_NUM_SCANCODES
#define SDL_GetKeyboardState(n) ((const bool *)SDL_GetKeyboardState(n))
#define SDL_GetScancodeFromKey(k, m) SDL_GetScancodeFromKey(k)
#define SDL_StartTextInput(w) SDL_StartTextInput()
#define SDL_StopTextInput(w) SDL_StopTextInput()
#define SDL_TextInputActive(w) SDL_IsTextInputActive()
/* what happens */
#define SDL_EVENT_QUIT SDL_QUIT
#define SDL_EVENT_WINDOW_CLOSE_REQUESTED 0x7f01
#define SDL_EVENT_WINDOW_RESIZED 0x7f02
#define SDL_EVENT_WINDOW_FOCUS_LOST 0x7f03
#define SDL_EVENT_WINDOW_FOCUS_GAINED 0x7f04
#define SDL_EVENT_FINGER_CANCELED 0x7f05
#define SDL_EVENT_GAMEPAD_REMAPPED SDL_CONTROLLERDEVICEREMAPPED
#define SDL_EVENT_TEXT_INPUT SDL_TEXTINPUT
#define SDL_EVENT_MOUSE_MOTION SDL_MOUSEMOTION
#define SDL_EVENT_MOUSE_WHEEL SDL_MOUSEWHEEL
#define SDL_EVENT_KEY_DOWN SDL_KEYDOWN
#define SDL_EVENT_GAMEPAD_ADDED SDL_CONTROLLERDEVICEADDED
#define SDL_EVENT_GAMEPAD_REMOVED SDL_CONTROLLERDEVICEREMOVED
#define SDL_EVENT_GAMEPAD_BUTTON_DOWN SDL_CONTROLLERBUTTONDOWN
#define SDL_EVENT_GAMEPAD_BUTTON_UP SDL_CONTROLLERBUTTONUP
#define gdevice cdevice
static inline bool own_event(SDL_Event *e) { if (!SDL_PollEvent(e)) return false; if (e->type == SDL_CONTROLLERDEVICEADDED) e->cdevice.which = SDL_JoystickGetDeviceInstanceID(e->cdevice.which); return true; }
#define SDL_PollEvent own_event
/* pads */
typedef SDL_GameController SDL_Gamepad;
#define SDL_AddGamepadMappingsFromFile(f) ((void)(f), 0)
static inline int own_pad(SDL_JoystickID id) { for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_JoystickGetDeviceInstanceID(i) == id) return i; return -1; }
static inline bool SDL_IsGamepad(SDL_JoystickID id) { int i = own_pad(id); return i >= 0 && SDL_IsGameController(i); }
static inline SDL_Gamepad *SDL_OpenGamepad(SDL_JoystickID id) { int i = own_pad(id); return i < 0 ? NULL : SDL_GameControllerOpen(i); }
static inline SDL_JoystickID SDL_GetGamepadID(SDL_Gamepad *g) { return SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(g)); }
static inline SDL_JoystickID *SDL_GetJoysticks(int *n) { *n = SDL_NumJoysticks(); SDL_JoystickID *l = (SDL_JoystickID *)SDL_calloc(*n + 1, sizeof *l); for (int i = 0; i < *n; i++) l[i] = SDL_JoystickGetDeviceInstanceID(i); return l; }
static inline const char *SDL_GetJoystickNameForID(SDL_JoystickID id) { return SDL_JoystickNameForIndex(own_pad(id)); }
#define SDL_CloseGamepad SDL_GameControllerClose
#define SDL_GetGamepadName SDL_GameControllerName
#define SDL_SetGamepadPlayerIndex SDL_GameControllerSetPlayerIndex
#define SDL_GetGamepadButton(g, b) SDL_GameControllerGetButton(g, (SDL_GameControllerButton)(b))
#define SDL_GetGamepadAxis(g, a) SDL_GameControllerGetAxis(g, (SDL_GameControllerAxis)(a))
#define SDL_GetGamepadStringForButton(b) SDL_GameControllerGetStringForButton((SDL_GameControllerButton)(b))
#define SDL_GetGamepadStringForAxis(a) SDL_GameControllerGetStringForAxis((SDL_GameControllerAxis)(a))
#define SDL_RumbleGamepad SDL_GameControllerRumble
enum { SDL_GAMEPAD_BUTTON_INVALID = -1, SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH, SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_GUIDE, SDL_GAMEPAD_BUTTON_START, SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK,
  SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT, SDL_GAMEPAD_BUTTON_COUNT = SDL_CONTROLLER_BUTTON_MAX };
enum { SDL_GAMEPAD_AXIS_INVALID = -1, SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY, SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, SDL_GAMEPAD_AXIS_COUNT };
typedef int SDL_GamepadAxis;
typedef SDL_Gamepad *SDL_PropertiesID;
#define SDL_GetGamepadProperties(g) (g)
#define SDL_PROP_GAMEPAD_CAP_RUMBLE_BOOLEAN 0
#define SDL_GetBooleanProperty(p, n, d) ((void)(n), SDL_GameControllerHasRumble(p))
#define SDL_GetGamepadFromPlayerIndex SDL_GameControllerFromPlayerIndex
/* a picture of one's own on the graphics chip; threads (Mighty Mike) */
#define SDL_CreateRenderer(w, n) SDL_CreateRenderer(w, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC)
#define SDL_SetRenderVSync(r, v) ((void)0)
#define SDL_GetRendererName(r) "sdl2"
#define SDL_LOGICAL_PRESENTATION_LETTERBOX SDL_FALSE
#define SDL_LOGICAL_PRESENTATION_INTEGER_SCALE SDL_TRUE
#define SDL_SetRenderLogicalPresentation(r, w, h, m) (SDL_RenderSetLogicalSize(r, w, h), SDL_RenderSetIntegerScale(r, m))
#define SDL_SCALEMODE_NEAREST SDL_ScaleModeNearest
#define SDL_SCALEMODE_LINEAR SDL_ScaleModeLinear
#define SDL_UpdateTexture(t, r, p, n) (SDL_UpdateTexture(t, r, p, n) == 0)
#define SDL_RenderTexture(r, t, a, b) (SDL_RenderCopy(r, t, a, b) == 0)
#define SDL_Condition SDL_cond
#define SDL_CreateCondition SDL_CreateCond
#define SDL_DestroyCondition SDL_DestroyCond
#define SDL_SignalCondition SDL_CondSignal
#define SDL_BroadcastCondition SDL_CondBroadcast
#define SDL_WaitCondition SDL_CondWait
#define SDL_GetNumLogicalCPUCores SDL_GetCPUCount
#define SDL_GL_GetSwapInterval(p) (*(p) = SDL_GL_GetSwapInterval(), true)
#define SDL_SYSTEM_CURSOR_COUNT 1
#define SDL_OpenHapticFromJoystick(j) ((SDL_Haptic *)NULL)
#define SDL_InitHapticRumble(h) false
#define SDL_PlayHapticRumble(h, f, n) ((void)0)
#define SDL_CloseHaptic(h) ((void)0)
#define SDL_GetGamepadJoystick SDL_GameControllerGetJoystick
static inline Uint32 SDL_StepUTF8(const char **p, size_t *n) {
  const unsigned char *s = (const unsigned char *)*p; Uint32 c = *s; int more = c < 0x80 ? 0 : c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : c >= 0xc0 ? 1 : 0; if (!c || (n && !*n)) return 0;
  c = more ? c & (0x3f >> more) : c; s++; while (more-- && (*s & 0xc0) == 0x80) c = c << 6 | (*s++ & 0x3f); if (n) { size_t k = (size_t)(s - (const unsigned char *)*p); *n -= k < *n ? k : *n; } *p = (const char *)s; return c; }
/* the rest */
#include <string.h>
#define SDL_strnlen strnlen
static inline Uint64 SDL_GetTicksNS(void) { return (Uint64)((double)SDL_GetPerformanceCounter() * 1e9 / (double)SDL_GetPerformanceFrequency()); }
typedef SDL_mutex SDL_Mutex;
typedef Sint64 SDL_Time;
typedef struct { int year, month, day, hour, minute, second, nanosecond, day_of_week, utc_offset; } SDL_DateTime;
static inline bool SDL_GetCurrentTime(SDL_Time *t) { *t = (Sint64)time(NULL) * 1000000000; return true; }
static inline bool SDL_TimeToDateTime(SDL_Time t, SDL_DateTime *d, bool here) { time_t s = (time_t)(t / 1000000000); struct tm m; localtime_r(&s, &m); d->year = m.tm_year + 1900; d->month = m.tm_mon + 1; d->day = m.tm_mday; d->hour = m.tm_hour; d->minute = m.tm_min; d->second = m.tm_sec; d->nanosecond = 0; d->day_of_week = m.tm_wday; return true; }
static inline SDL_Locale **SDL_GetPreferredLocales2(int *n) { SDL_Locale **l = (SDL_Locale **)SDL_calloc(1, 2 * sizeof *l + sizeof **l); l[0] = (SDL_Locale *)(l + 2); l[0]->language = "en"; *n = 1; return l; }      // English, as the console speaks it
#define SDL_GetPreferredLocales SDL_GetPreferredLocales2
