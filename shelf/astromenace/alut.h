// alut.h: the little that AstroMenace wants of ALUT: a WAV file into a buffer of OpenAL. SDL reads it.
#pragma once
#include <AL/al.h>
#include <SDL2/SDL.h>
#define ALUT_ERROR_NO_ERROR 0
static inline int alutGetError() { return 0; }
static inline const char *alutGetErrorString(int) { return ""; }
static inline bool alutInitWithoutContext(int *, char **) { return true; }
static inline bool alutExit() { return true; }
static inline int alutGetMajorVersion() { return 1; }
static inline int alutGetMinorVersion() { return 1; }
static inline ALuint alutCreateBufferFromFileImage(const void *data, int size) {
  SDL_AudioSpec s; Uint8 *p; Uint32 n; ALuint b = 0; if (!SDL_LoadWAV_RW(SDL_RWFromConstMem(data, size), 1, &s, &p, &n)) return 0; int bits = SDL_AUDIO_BITSIZE(s.format);
  if (s.channels <= 2 && (bits == 8 || s.format == AUDIO_S16LSB)) { alGenBuffers(1, &b); alBufferData(b, s.channels == 2 ? bits == 8 ? AL_FORMAT_STEREO8 : AL_FORMAT_STEREO16 : bits == 8 ? AL_FORMAT_MONO8 : AL_FORMAT_MONO16, p, static_cast<ALsizei>(n), s.freq); } SDL_FreeWAV(p); return b; }
