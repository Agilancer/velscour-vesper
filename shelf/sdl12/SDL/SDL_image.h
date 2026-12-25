#ifndef _SDL_IMAGE_H
#define _SDL_IMAGE_H
#include "SDL.h"
#ifdef __cplusplus
extern "C" {
#endif
#define SDL_IMAGE_MAJOR_VERSION 1
#define SDL_IMAGE_MINOR_VERSION 2
#define SDL_IMAGE_PATCHLEVEL 12
typedef enum { IMG_INIT_JPG = 1, IMG_INIT_PNG = 2, IMG_INIT_TIF = 4, IMG_INIT_WEBP = 8 } IMG_InitFlags;
extern int IMG_Init(int flags); extern void IMG_Quit(void);
extern SDL_Surface *IMG_Load(const char *file), *IMG_Load_RW(SDL_RWops *src, int freesrc), *IMG_LoadTyped_RW(SDL_RWops *src, int freesrc, char *type);
#define IMG_LoadPNG_RW(f) IMG_LoadTyped_RW(f, 0, (char *)"PNG")
#define IMG_LoadJPG_RW(f) IMG_LoadTyped_RW(f, 0, (char *)"JPG")
#define IMG_LoadBMP_RW(f) IMG_LoadTyped_RW(f, 0, (char *)"BMP")
#define IMG_LoadGIF_RW(f) IMG_LoadTyped_RW(f, 0, (char *)"GIF")
#define IMG_LoadPCX_RW(f) IMG_LoadTyped_RW(f, 0, (char *)"PCX")
#define IMG_LoadTGA_RW(f) IMG_LoadTyped_RW(f, 0, (char *)"TGA")
#define IMG_LoadXPM_RW(f) IMG_LoadTyped_RW(f, 0, (char *)"XPM")
#define IMG_SetError SDL_SetError
#define IMG_GetError SDL_GetError
#ifdef __cplusplus
}
#endif
#endif
