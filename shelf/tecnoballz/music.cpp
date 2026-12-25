// music.cpp: libxmp under SDL_mixer's sounds, for mikmod.h. The place is noted as each piece of sound is made, and a jump is done between two
#include <SDL/SDL.h>
#include <SDL/SDL_mixer.h>
#include <mutex>
#include "mikmod.h"
extern "C" { typedef char *xmp_context; xmp_context xmp_create_context (void); void xmp_free_context (xmp_context); int xmp_load_module (xmp_context, const char *); void xmp_release_module (xmp_context); int xmp_start_player (xmp_context, int, int);
  void xmp_end_player (xmp_context); int xmp_play_buffer (xmp_context, void *, int, int); int xmp_set_position (xmp_context, int); void xmp_get_frame_info (xmp_context, void *); void xmp_get_module_info (xmp_context, void *); }
static xmp_context tune; static MODULE at; static int loud = 128, go = -1; static bool halted; static std::mutex one; static union { int n[8]; char room[1 << 16]; } info;      // (libxmp's own notes begin with place, pattern, row; the rest is long)

static void more (void *, Uint8 *out, int bytes) {
  std::lock_guard<std::mutex> l (one); if (!tune || halted) return;
  if (go >= 0) xmp_set_position (tune, go), at.sngpos = go, at.patpos = 0, go = -1;
  if (xmp_play_buffer (tune, out, bytes, 0) < 0) return;
  xmp_get_frame_info (tune, &info); at.sngpos = info.n[0]; at.patpos = info.n[2];
  Sint16 *s = (Sint16 *) out; for (int i = 0; i < bytes / 2; i++) s[i] = s[i] * loud / 128; }

MODULE *vv_play (const char *file) {
  vv_stop (); xmp_context c = xmp_create_context (); int rate = 44100, kinds = 2; Uint16 form; Mix_QuerySpec (&rate, &form, &kinds);
  if (xmp_load_module (c, file) < 0) { xmp_free_context (c); return NULL; }
  struct { unsigned char md5[16]; int vol_base; struct { char name[64], type[64]; int pat, trk, chn, ins, smp, spd, bpm, len; } *mod; char room[256]; } what; xmp_get_module_info (c, &what); at.numpos = what.mod->len;
  xmp_start_player (c, rate, 0); tune = c; at.sngpos = at.patpos = 0; go = -1; halted = false; Mix_HookMusic (more, NULL); return &at; }
void vv_stop () { if (!tune) return; Mix_HookMusic (NULL, NULL); xmp_end_player (tune); xmp_release_module (tune); xmp_free_context (tune); tune = NULL; }
void vv_go (int place) { std::lock_guard<std::mutex> l (one); go = at.sngpos = place; at.patpos = 0; halted = false; }
void vv_loudness (int of128) { loud = of128; }
void Player_TogglePause () { halted = !halted; }
bool Player_Paused () { return halted; }
