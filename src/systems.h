// The consoles of old that this one can be: what the screens (src/ui/roms.c), the player (games/retro/player.c) and whatever takes games in (src/drop.c) must agree on.
// A new one is a line in the table (systems.c), its core in tools/cores.sh, an entry in share/library, a picture (tools/make_systems.py), and a home-made game of its own in tests/roms.py.
#ifndef VV_SYSTEMS_H
#define VV_SYSTEMS_H
#include "common.h"
enum { TWO, FOUR, SEGA2, SEGA6, DISC, CUBE };       // which way round its buttons lie under a modern pad (games/retro/player.c, MAP). DISC and, with the GameCube's buttons where its own pad has them, CUBE: both sticks and every button, for the machines whose pads had them all
typedef struct { const char *id, *name, *core, *small, *ext, *folders, *ask; int pad; bool disc; int heavy; bool late; } Sys;
// ext: what its games' files end in; the first ones are its alone and say by themselves whose they are, those after the | must lie in its folder. folders: what such a folder may be called (letters and figures only, small).
// small: the core for a Pi 3 and its like, where the other is too much for them; ask: a file of the maker's own it can do with or without (a name may hold * ? [0-9]; where a + stands before them, one of them must be there); heavy: 1 it is slow on anything less than a Pi 5, 2 it asks much even of that one; late: one of those that came with 0.10.0, which a Pi 3 is not given (the owner's word of 1 January 2027): most of them are too much for it, and three cannot be drawn by its chip at all
enum { NSYS = 17 }; extern const Sys SYS[NSYS];      // the table itself: systems.c (one for all: some reckon with where in it one stands)
const Sys *sys_get(const char *id);
bool sys_there(const Sys *s);                                             // may its tile stand on home? Not on a Pi 3, if it is a late one; and not while its core is still to come: a console that an older updater brought to this version fetches the later machines afterwards (system/bin/vesper-update, "rest")
bool sys_takes(const Sys *s, const char *file, bool in_its_folder);       // is this one of its games? (`.zip` counts when it lies in its folder)
const Sys *sys_of_file(const char *file);                                 // whose it is by its ending alone; NULL if that does not say
const Sys *sys_of_folder(const char *folder);                             // whose games a folder of that name holds
bool sys_lacks(const Sys *s);                                             // does it wait for a file of the maker's own that is not on this console? (the PlayStation 2: nobody may hand that one out, and nothing stands in for it)
bool sys_part(const char *file);                                          // a part of a disc's game (.bin, .sub, .img ...), which another file names
void sys_clean(char *out, size_t n, const char *file);                    // "Castle of Somebody (USA) (Rev 1) [!].sfc" -> "Castle of Somebody"
const char *sys_own(const Sys *s, const char *file);                       // a file of the maker's own it asks for: the name it is kept under (in <data>/roms/bios); NULL if it is none
#endif
