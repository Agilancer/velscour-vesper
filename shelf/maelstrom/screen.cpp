/* screen.cpp: the rest of screen.h, the picking of things by the pad's cross on every page, and the game's main */
#include "../screenlib/SDL_FrameBuf.h"
#include "../screenlib/UIManager.h"
#include "../screenlib/UIPanel.h"
#include "../screenlib/UIDialogButton.h"
#include "../screenlib/UIElementEditbox.h"
#include "../game/Maelstrom_Globals.h"
Pic *FrameBuf::Sheet(int w, int h, const char *how) { SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, how); Pic *p = new Pic{ SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, w, h), w, h }; SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0"); return p; }
int FrameBuf::Init(int w, int h, Uint32, const char *title, SDL_Surface *) {
  W = w; H = h; clip = { 0, 0, w, h }; window = SDL_CreateWindow(title, w, h, 0); if (!window) { SetError("No window: %s", SDL_GetError()); return -1; }
  renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_TARGETTEXTURE); if (!renderer) { SetError("Nothing to draw with: %s", SDL_GetError()); return -1; }
  int sw = w, sh = h; SDL_GetRendererOutputSize(renderer, &sw, &sh); there.h = sh; there.w = sh * w / h; if (there.w > sw) { there.w = sw; there.h = sw * h / w; } there.x = (sw - there.w) / 2; there.y = (sh - there.h) / 2;
  int k = SDL_max(2, there.h / h); dots = Sheet(w, h, "0"); twice = Sheet(w * k, h * k, "1"); if (!dots->t || !twice->t) { SetError("No sheet to draw on: %s", SDL_GetError()); return -1; }
  SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND); SDL_SetRenderTarget(renderer, dots->t); Clear(); return 0; }
FrameBuf::~FrameBuf() { FreeImage(dots); FreeImage(twice); if (renderer) SDL_DestroyRenderer(renderer); if (window) SDL_DestroyWindow(window); }
void FrameBuf::DrawLine(int x, int y, int x2, int y2, Uint32 c, Uint8 a) { if (x == x2 || y == y2) FillRect(SDL_min(x, x2), SDL_min(y, y2), SDL_abs(x2 - x) + 1, SDL_abs(y2 - y) + 1, c, a); else { Ink(c, a); SDL_RenderDrawLine(renderer, x, y, x2, y2); } }
void FrameBuf::QueueBlit(Pic *p, int sx, int sy, int sw, int sh, int x, int y, int w, int h, clipval c, float angle) {
  SDL_Rect s = { sx, sy, sw, sh }, d = { x, y, w, h }; if (!p || (c == DOCLIP && !SDL_HasIntersection(&clip, &d))) return;
  if (c == DOCLIP) SDL_RenderSetClipRect(renderer, &clip);
  if (angle != 0) SDL_RenderCopyEx(renderer, p->t, &s, &d, angle, nullptr, SDL_FLIP_NONE); else SDL_RenderCopy(renderer, p->t, &s, &d);
  if (c == DOCLIP) SDL_RenderSetClipRect(renderer, nullptr); }
void FrameBuf::Show(Uint8 light) {
  SDL_SetRenderTarget(renderer, twice->t); SDL_RenderCopy(renderer, dots->t, nullptr, nullptr); SDL_SetRenderTarget(renderer, nullptr); Clear(); SDL_SetTextureColorMod(twice, light, light, light); SDL_RenderCopy(renderer, twice->t, nullptr, &there);
  SDL_RenderPresent(renderer); SDL_SetRenderTarget(renderer, dots->t); }
void FrameBuf::Update() { if (!Fading() && !faded) Show(255); }
void FrameBuf::FadeStep() { const int all = 24; int v = faded ? step : all - step; Show((Uint8)(255 * v / all)); if (++step > all) { step = 0; faded = !faded; } }
Pic *FrameBuf::LoadImage(SDL_Surface *s) { SDL_Surface *o = s; Uint32 f = s->format->format; if (SDL_ISPIXELFORMAT_INDEXED(f)) o = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0); Pic *p = o ? new Pic{ SDL_CreateTextureFromSurface(renderer, o), s->w, s->h } : nullptr; if (p && !p->t) { SetError("%s", SDL_GetError()); delete p; p = nullptr; } if (p) SDL_SetTextureBlendMode(p->t, SDL_BLENDMODE_BLEND); if (o != s) SDL_FreeSurface(o); return p; }
Pic *FrameBuf::LoadImage(int w, int h, Uint32 *dot) { SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(dot, w, h, 32, w * 4, SDL_PIXELFORMAT_ARGB8888); Pic *p = s ? LoadImage(s) : nullptr; SDL_FreeSurface(s); return p; }

/* the cross goes to the next thing that way, A presses it, B is Escape. A number changes with left and right. Where there is nothing to pick, A turns the page */
static UIPanel *page, *before; static UIElementButton *at, *left;      /* (left: what was picked on the page beneath a dialog) */
static bool seen(UIBaseElement *e) { for (; e; e = e->GetParent()) if (!e->IsShown() || e->IsDisabled()) return false; return true; }
static void things(UIPanel *p, array<UIElementButton *> &l) { array<UIBaseElement *> a; p->GetElements(a); for (unsigned i = 0; i < a.length(); i++) { UIBaseElement *e = a[i]; if ((e->IsA(UIElementEditbox::GetType()) || (e->IsA(UIElementButton::GetType()) && !e->IsEmpty())) && seen(e)) l.add((UIElementButton *)e); e->GetElements(a); } }
static void find(UIManager *u) {      /* what is picked on the page that is on top */
  UIPanel *p = u->GetCurrentPanel(); array<UIElementButton *> l; if (p && p->IsCursorVisible()) things(p, l); if (p == page && at && l.find(at)) return;
  if (page && page->IsFullscreen()) { before = page; left = at; } page = p; at = nullptr; if (p && p == before && left && l.find(left)) { at = left; return; } for (unsigned i = 0; i < l.length(); i++) { if (!at) at = l[i]; if (l[i]->IsA(UIDialogButton::GetType()) && ((UIDialogButton *)l[i])->IsDefault()) at = l[i]; if (!SDL_strcmp(l[i]->GetName(), "PlayButton")) { at = l[i]; break; } } }
static void go(int dx, int dy) {
  array<UIElementButton *> l; things(page, l); UIElementButton *to = nullptr; int best = 1 << 30; int l0 = at->X(), r0 = l0 + at->Width(), t0 = at->Y(), b0 = t0 + at->Height();
  for (unsigned i = 0; i < l.length(); i++) { UIElementButton *e = l[i]; if (e == at) continue; int l1 = e->X(), r1 = l1 + e->Width(), t1 = e->Y(), b1 = t1 + e->Height(), on = dx ? (dx > 0 ? l1 - r0 : l0 - r1) : (dy > 0 ? t1 - b0 : t0 - b1), off = dx ? SDL_max(0, SDL_max(t1 - b0, t0 - b1)) : SDL_max(0, SDL_max(l1 - r0, l0 - r1)), mid = dx ? SDL_abs(t1 + b1 - t0 - b0) : SDL_abs(l1 - l0);
    if (on < -4) continue; int far = SDL_max(on, 0) * 4 + off * 12 + mid + (off ? 4000 : 0); if (far < best) best = far, to = e; }
  if (to) { at = to; sound->PlaySound(gMultShotSound, 1); } }
static void key(UIManager *u, SDL_Keycode k, bool down) { SDL_Event e; SDL_zero(e); e.type = down ? SDL_KEYDOWN : SDL_KEYUP; e.key.keysym.sym = k; u->HandleEvent(e); }
static void press(UIManager *u, bool down) { UIElementButton *b = at; UIPanel *p = page; SDL_Event e; SDL_zero(e); e.button.x = b->CenterX(); e.button.y = b->CenterY(); e.button.button = SDL_BUTTON_LEFT; e.type = down ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP; (void)u, (void)p; b->HandleEvent(e); }
static bool held; static int way; static Uint64 again;
static void cross(UIManager *u, int w) {      /* 1 up, 2 down, 3 left, 4 right */
  find(u); if (!at) return; int d = w == 4 ? 1 : w == 3 ? -1 : 0;
  if (d && at->IsA(UIElementEditbox::GetType())) { UIElementEditbox *b = (UIElementEditbox *)at; char t[8]; SDL_snprintf(t, sizeof t, "%d", SDL_clamp(b->GetNumber() + d, 1, 40)); b->SetText(t); sound->PlaySound(gMultShotSound, 1); return; }
  if (w == 1 || w == 2) go(0, w == 2 ? 1 : -1); else go(d, 0); }
bool PadOnPage(UIManager *u, const SDL_Event &e) {
  UIPanel *p = u->GetCurrentPanel(); if (!p || !p->IsCursorVisible()) { way = 0; held = false; return false; } int w = 0; bool a = false;
  if (e.type == SDL_CONTROLLERBUTTONDOWN || e.type == SDL_CONTROLLERBUTTONUP) { bool down = e.type == SDL_CONTROLLERBUTTONDOWN; find(u);
    switch (e.cbutton.button) {
    case SDL_CONTROLLER_BUTTON_A: if (down) { held = true; if (at) press(u, true); else key(u, SDLK_RETURN, true); } else if (held) { held = false; if (at) press(u, false); else key(u, SDLK_RETURN, false); } return true;
    case SDL_CONTROLLER_BUTTON_START: if (at) return true; if (!down) { key(u, SDLK_RETURN, true); key(u, SDLK_RETURN, false); } return true;
    case SDL_CONTROLLER_BUTTON_B: case SDL_CONTROLLER_BUTTON_BACK: if (!down) { key(u, SDLK_ESCAPE, true); key(u, SDLK_ESCAPE, false); } return true;
    case SDL_CONTROLLER_BUTTON_DPAD_UP: case SDL_CONTROLLER_BUTTON_DPAD_DOWN: case SDL_CONTROLLER_BUTTON_DPAD_LEFT: case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: w = down ? e.cbutton.button - SDL_CONTROLLER_BUTTON_DPAD_UP + 1 : 0; a = true; break;
    default: return true; } }
  else if (e.type == SDL_CONTROLLERAXISMOTION) { static int sx, sy; if (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX) sx = e.caxis.value; else if (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY) sy = e.caxis.value; else return true; const int far = 20000, near = 12000; int m = SDL_max(SDL_abs(sx), SDL_abs(sy));
    w = m < near ? 0 : m < far ? way : SDL_abs(sx) > SDL_abs(sy) ? (sx < 0 ? 3 : 4) : sy < 0 ? 1 : 2; a = true; }
  if (!a) return false; if (w != way) { way = w; again = SDL_GetTicks() + 400; if (w) cross(u, w); } return true; }
void PageMark(UIManager *u, FrameBuf *s) {      /* a frame round what is picked */
  find(u); if (way && at && SDL_GetTicks() >= again) { again = SDL_GetTicks() + 110; cross(u, way); } if (!at) return; bool paper = !page->IsFullscreen(); Uint32 t = (Uint32)(SDL_GetTicks() / 260) & 1, c = paper ? (t ? 0xFF3030FF : 0xFF7070FF) : (t ? 0xFFFFFF00 : 0xFFFFFFA0); int g = at->IsA(UIDialogButton::GetType()) ? 6 : paper ? 4 : 2;
  for (int i = 0; i < 2; i++) s->DrawRect(at->X() - g - i, at->Y() - g - i, at->Width() + 2 * (g + i), at->Height() + 2 * (g + i), c); }

int main(int n, char **a) {
  void *st = nullptr; SDL_AppResult r = SDL_AppInit(&st, n, a); SDL_Event e;
  while (r == SDL_APP_CONTINUE) { while (r == SDL_APP_CONTINUE && SDL_PollEvent(&e)) r = SDL_AppEvent(st, &e); if (r == SDL_APP_CONTINUE) r = SDL_AppIterate(st); }
  SDL_AppQuit(st, r); return r == SDL_APP_SUCCESS ? 0 : 1; }
