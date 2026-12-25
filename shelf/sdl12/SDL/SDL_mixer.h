#ifndef _SDL_MIXER_H
#define _SDL_MIXER_H
#include "SDL.h"
#ifdef __cplusplus
extern "C" {
#endif
#define SDL_MIXER_MAJOR_VERSION 1
#define SDL_MIXER_MINOR_VERSION 2
#define SDL_MIXER_PATCHLEVEL 12
typedef enum { MIX_INIT_FLAC = 1, MIX_INIT_MOD = 2, MIX_INIT_MP3 = 8, MIX_INIT_OGG = 16 } MIX_InitFlags;
#define MIX_CHANNELS 8
#define MIX_DEFAULT_FREQUENCY 22050
#define MIX_DEFAULT_FORMAT AUDIO_S16LSB
#define MIX_DEFAULT_CHANNELS 2
#define MIX_MAX_VOLUME 128
#define MIX_CHANNEL_POST -2
#define MIX_EFFECTSMAXSPEED "MIX_EFFECTSMAXSPEED"
typedef struct Mix_Chunk { int allocated; Uint8 *abuf; Uint32 alen; Uint8 volume; } Mix_Chunk;
typedef enum { MIX_NO_FADING, MIX_FADING_OUT, MIX_FADING_IN } Mix_Fading;
typedef enum { MUS_NONE, MUS_CMD, MUS_WAV, MUS_MOD, MUS_MID, MUS_OGG, MUS_MP3 } Mix_MusicType;
typedef struct _Mix_Music Mix_Music; typedef void (*Mix_EffectFunc_t)(int chan, void *stream, int len, void *udata); typedef void (*Mix_EffectDone_t)(int chan, void *udata);
extern int Mix_Init(int flags), Mix_OpenAudio(int frequency, Uint16 format, int channels, int chunksize), Mix_QuerySpec(int *frequency, Uint16 *format, int *channels), Mix_AllocateChannels(int n), Mix_VolumeChunk(Mix_Chunk *c, int v), Mix_Volume(int channel, int v), Mix_VolumeMusic(int v);
extern void Mix_Quit(void), Mix_CloseAudio(void), Mix_FreeChunk(Mix_Chunk *c), Mix_FreeMusic(Mix_Music *m), Mix_ChannelFinished(void (*f)(int)), Mix_HookMusicFinished(void (*f)(void)), Mix_HookMusic(void (*f)(void *, Uint8 *, int), void *arg), Mix_SetPostMix(void (*f)(void *, Uint8 *, int), void *arg);
extern Mix_Chunk *Mix_LoadWAV_RW(SDL_RWops *src, int freesrc), *Mix_QuickLoad_WAV(Uint8 *mem), *Mix_QuickLoad_RAW(Uint8 *mem, Uint32 len), *Mix_GetChunk(int channel);
#define Mix_LoadWAV(file) Mix_LoadWAV_RW(SDL_RWFromFile(file, "rb"), 1)
extern Mix_Music *Mix_LoadMUS(const char *file), *Mix_LoadMUS_RW(SDL_RWops *src); extern Mix_MusicType Mix_GetMusicType(const Mix_Music *m);
extern int Mix_RegisterEffect(int chan, Mix_EffectFunc_t f, Mix_EffectDone_t d, void *arg), Mix_UnregisterEffect(int channel, Mix_EffectFunc_t f), Mix_UnregisterAllEffects(int channel);
extern int Mix_SetPanning(int channel, Uint8 left, Uint8 right), Mix_SetPosition(int channel, Sint16 angle, Uint8 distance), Mix_SetDistance(int channel, Uint8 distance), Mix_SetReverseStereo(int channel, int flip);
extern int Mix_ReserveChannels(int n), Mix_GroupChannel(int which, int tag), Mix_GroupChannels(int from, int to, int tag), Mix_GroupAvailable(int tag), Mix_GroupCount(int tag), Mix_GroupOldest(int tag), Mix_GroupNewer(int tag);
extern int Mix_PlayChannelTimed(int channel, Mix_Chunk *c, int loops, int ticks), Mix_PlayMusic(Mix_Music *m, int loops), Mix_FadeInMusic(Mix_Music *m, int loops, int ms), Mix_FadeInMusicPos(Mix_Music *m, int loops, int ms, double at), Mix_FadeInChannelTimed(int channel, Mix_Chunk *c, int loops, int ms, int ticks);
#define Mix_PlayChannel(channel, chunk, loops) Mix_PlayChannelTimed(channel, chunk, loops, -1)
#define Mix_FadeInChannel(channel, chunk, loops, ms) Mix_FadeInChannelTimed(channel, chunk, loops, ms, -1)
extern int Mix_HaltChannel(int channel), Mix_HaltGroup(int tag), Mix_HaltMusic(void), Mix_ExpireChannel(int channel, int ticks), Mix_FadeOutChannel(int which, int ms), Mix_FadeOutGroup(int tag, int ms), Mix_FadeOutMusic(int ms), Mix_Paused(int channel), Mix_PausedMusic(void), Mix_SetMusicPosition(double at), Mix_Playing(int channel), Mix_PlayingMusic(void);
extern Mix_Fading Mix_FadingMusic(void), Mix_FadingChannel(int which); extern void Mix_Pause(int channel), Mix_Resume(int channel), Mix_PauseMusic(void), Mix_ResumeMusic(void), Mix_RewindMusic(void);
#define Mix_SetError SDL_SetError
#define Mix_GetError SDL_GetError
#ifdef __cplusplus
}
#endif
#endif
