/* mikmod.h: TecnoballZ looks into libmikmod to see where a tune is, for each of its modules holds several: a level's two, the shop's, one for a level won and one for a ball lost. Here libxmp plays them (music.cpp) and says as much */
#ifndef VV_MIKMOD_H
#define VV_MIKMOD_H
struct MODULE { int sngpos, patpos, numpos; };      // the place in the order of patterns, the row, how many places there are
MODULE *vv_play (const char *file);      // from its start; NULL: it cannot be played
void vv_stop (), vv_go (int place), vv_loudness (int of128), Player_TogglePause ();
bool Player_Paused ();
#endif
