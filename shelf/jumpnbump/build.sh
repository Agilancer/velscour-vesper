# Jump 'n Bump: plain C on SDL 2. A pad presses its keys (keys.h), so its own way with joysticks, which counts them from the last, is left out; so are its network and its packed levels.
src LibreGames/jumpnbump d2600b6c128acb59758e2c82d7d40082a34e8584
sed -i 's/num_joys = SDL_NumJoysticks();/num_joys = 0;/' sdl/input.c; sed -i 's/exit(1);/exit(0);/' sdl/interrpt.c; make -s -C modify CC=cc; make -s -C data
compile jumpnbump '-I. -fno-common -ffast-math -Dstricmp=strcasecmp -Dstrnicmp=strncasecmp -DNDEBUG -DUSE_SDL -DGAMEDATADIR="\"share\""' mixer main.c menu.c filter.c network.c sdl/gfx.c sdl/input.c sdl/interrpt.c sdl/sound.c
mkdir -p "$O/share/jumpnbump"; cp data/jumpbump.dat "$O/share/jumpnbump/"; licence COPYING AUTHORS README.md
