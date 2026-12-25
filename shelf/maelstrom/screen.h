/* screen.h: Maelstrom's screenlib/SDL_FrameBuf.h for a console. It draws its 640 x 480 dots into a picture of that size; that goes on the screen whole, doubled first so that a dot stays a dot, then smoothed to the height there is */
#pragma once
#include <SDL3/SDL.h>
#include "../utils/array.h"
#include "../utils/ErrorBase.h"
typedef enum { DOCLIP, NOCLIP } clipval;
class FrameBuf : public ErrorBase {
public:
  int Init(int width, int height, Uint32 flags, const char *title = nullptr, SDL_Surface *icon = nullptr);
  virtual ~FrameBuf();
  Uint32 MapRGB(Uint8 r, Uint8 g, Uint8 b) { return 0xFF000000 | (Uint32)r << 16 | (Uint32)g << 8 | b; }
  void GetRGB(Uint32 c, Uint8 *r, Uint8 *g, Uint8 *b) { *r = c >> 16; *g = c >> 8; *b = c; }
  void ClipBlit(SDL_Rect *r) { clip = *r; }
  void GetClip(SDL_Rect *r) { *r = clip; }
  void SetLogicalSize(int, int) {}
  void ProcessEvent(SDL_Event *) {}
  void EnableTextInput(int, int, int, int, bool = false) {}
  void DisableTextInput() {}
  void SetGamepadMouse(bool) {}
  void ToggleFullScreen() {}
  SDL_Window *GetWindow() const { return window; }
  int Width() const { return W; }
  int Height() const { return H; }
  void QueueBlit(SDL_Texture *p, int sx, int sy, int sw, int sh, int x, int y, int w, int h, clipval c, float angle = 0);
  void QueueBlit(SDL_Texture *p, int x, int y, int w, int h, clipval c, float angle = 0) { QueueBlit(p, 0, 0, p->w, p->h, x, y, w, h, c, angle); }
  void QueueBlit(SDL_Texture *p, int x, int y, clipval c, float angle = 0) { QueueBlit(p, 0, 0, p->w, p->h, x, y, p->w, p->h, c, angle); }
  void StretchBlit(const SDL_Rect *to, SDL_Texture *p, const SDL_Rect *from) { SDL_RenderCopy(renderer, p->t, from, to); }
  void Update();
  void FadeOut() { if (!faded) step = 1; }
  void FadeIn() { if (faded) step = 1; }
  bool Fading() { return step > 0; }
  void FadeStep();
  void Clear(Uint32 c = 0) { Ink(c, 255); SDL_RenderClear(renderer); }
  void DrawPoint(int x, int y, Uint32 c, Uint8 a = 255) { Ink(c, a); SDL_RenderDrawPoint(renderer, x, y); }
  void DrawLine(int x, int y, int x2, int y2, Uint32 c, Uint8 a = 255);
  void DrawRect(int x, int y, int w, int h, Uint32 c, Uint8 a = 255) { FillRect(x, y, w, 1, c, a); FillRect(x, y + h - 1, w, 1, c, a); FillRect(x, y + 1, 1, h - 2, c, a); FillRect(x + w - 1, y + 1, 1, h - 2, c, a); }
  void FillRect(int x, int y, int w, int h, Uint32 c, Uint8 a = 255) { SDL_Rect r = { x, y, w, h }; if (w > 0 && h > 0) { Ink(c, a); SDL_RenderFillRect(renderer, &r); } }
  SDL_Texture *LoadImage(SDL_Surface *s);
  SDL_Texture *LoadImage(int w, int h, Uint32 *dots);
  int GetImageWidth(SDL_Texture *p) { return p->w; }
  int GetImageHeight(SDL_Texture *p) { return p->h; }
  void FreeImage(SDL_Texture *p) { if (p) { SDL_DestroyTexture(p->t); delete p; } }
  int ScreenDump(const char *, int, int, int, int) { return -1; }
  void ShowCursor() {}
  void HideCursor() {}
private:
  SDL_Window *window = nullptr; SDL_Renderer *renderer = nullptr; Pic *dots = nullptr, *twice = nullptr; SDL_Rect clip, there; int W = 0, H = 0, step = 0; bool faded = false;
  void Ink(Uint32 c, Uint8 a) { SDL_SetRenderDrawColor(renderer, c >> 16, c >> 8, c, a); }
  void Show(Uint8 light);
  Pic *Sheet(int w, int h, const char *how);
};
