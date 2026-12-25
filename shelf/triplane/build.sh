# Triplane Classic: C++ on SDL 1.2 (shelf/sdl12), 320 x 200 dots of 256 colours, 800 x 600 for a battle. Its mouse and its joysticks are pads.cpp
. "$R/shelf/sdl12/sdl12.sh"; sdl12; src vranki/triplane 9944e62bdab9ac2a4d7b8d79f809010a4f807674; cp "$R/shelf/triplane/pads.cpp" "$R/shelf/triplane/pads.h" src/io/; rm src/io/mouse.cpp; python3 -I "$R/shelf/triplane/console.py" src
c++ -std=c++23 -O1 -w -Isrc -o "$W/dksbuild" src/tools/dksbuild/dksbuild.cc; mkdir -p "$O/share"; "$W/dksbuild" data/fokker.lst; mv fokker.dks "$O/share/"
printf '#define TRIPLANE_DATA "share"\n#define TRIPLANE_VERSION "1.0.8"\n' >"$W/where.h"
CPLUS=1 compile triplane "$SDL12 -std=c++23 -DHAVE_SDL_MIXER -include $W/where.h -Isrc" "mixer" $(find src -name '*.cpp' ! -path '*/tools/*') src/tools/lvledit/lvledit.cpp
licence data/LICENSE COPYING
