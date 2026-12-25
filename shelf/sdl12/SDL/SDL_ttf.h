#ifndef _SDL_TTF_H
#define _SDL_TTF_H
#include "SDL.h"
#ifdef __cplusplus
extern "C" {
#endif
#define SDL_TTF_MAJOR_VERSION 2
#define SDL_TTF_MINOR_VERSION 0
#define SDL_TTF_PATCHLEVEL 11
typedef struct _TTF_Font TTF_Font;
#define TTF_STYLE_NORMAL 0
#define TTF_STYLE_BOLD 1
#define TTF_STYLE_ITALIC 2
#define TTF_STYLE_UNDERLINE 4
extern int TTF_Init(void), TTF_WasInit(void); extern void TTF_Quit(void), TTF_CloseFont(TTF_Font *f), TTF_SetFontStyle(TTF_Font *f, int style), TTF_SetFontHinting(TTF_Font *f, int h), TTF_SetFontKerning(TTF_Font *f, int on);
extern TTF_Font *TTF_OpenFont(const char *file, int size), *TTF_OpenFontRW(SDL_RWops *src, int freesrc, int size);
extern int TTF_GetFontStyle(const TTF_Font *f), TTF_FontHeight(const TTF_Font *f), TTF_FontAscent(const TTF_Font *f), TTF_FontDescent(const TTF_Font *f), TTF_FontLineSkip(const TTF_Font *f), TTF_GlyphMetrics(TTF_Font *f, Uint16 c, int *x0, int *x1, int *y0, int *y1, int *advance);
extern int TTF_SizeText(TTF_Font *f, const char *t, int *w, int *h), TTF_SizeUTF8(TTF_Font *f, const char *t, int *w, int *h), TTF_SizeUNICODE(TTF_Font *f, const Uint16 *t, int *w, int *h);
extern SDL_Surface *TTF_RenderText_Solid(TTF_Font *f, const char *t, SDL_Color c), *TTF_RenderText_Shaded(TTF_Font *f, const char *t, SDL_Color c, SDL_Color b), *TTF_RenderText_Blended(TTF_Font *f, const char *t, SDL_Color c);
extern SDL_Surface *TTF_RenderUTF8_Solid(TTF_Font *f, const char *t, SDL_Color c), *TTF_RenderUTF8_Shaded(TTF_Font *f, const char *t, SDL_Color c, SDL_Color b), *TTF_RenderUTF8_Blended(TTF_Font *f, const char *t, SDL_Color c);
extern SDL_Surface *TTF_RenderUNICODE_Solid(TTF_Font *f, const Uint16 *t, SDL_Color c), *TTF_RenderUNICODE_Shaded(TTF_Font *f, const Uint16 *t, SDL_Color c, SDL_Color b), *TTF_RenderUNICODE_Blended(TTF_Font *f, const Uint16 *t, SDL_Color c);
#define TTF_RenderText TTF_RenderText_Shaded
#define TTF_RenderUTF8 TTF_RenderUTF8_Shaded
#define TTF_SetError SDL_SetError
#define TTF_GetError SDL_GetError
#ifdef __cplusplus
}
#endif
#endif
