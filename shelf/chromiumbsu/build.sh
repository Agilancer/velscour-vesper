# Chromium B.S.U. 0.9.16.1: C++ on SDL 1.2 (shelf/sdl12) and OpenGL of old (shelf/oldgl.c). vv.cpp is its window, its pads, its clock, its letters, its pictures and its sounds, in place of six files of its own.
# console.patch: steps by the clock; the ground, the bars and the menu as wide as the screen; help that names the pad; the best kept at once. Its licence, the Clarified Artistic one, wants a notice at the head of every changed file (there is one), the program under a name of its own (chromium-vv) and a word where the standard version is: chromium-bsu.sourceforge.net
. "$R/shelf/sdl12/sdl12.sh"; sdl12; F=c/chromium-bsu/chromium-bsu_0.9.16.1.orig.tar.gz
fetch src.tar.gz a1c141a34d19a59607ae81166a19864eb8c84cf86b155462fed31a6d56e1624a http://archive.ubuntu.com/ubuntu/pool/universe/$F https://deb.debian.org/debian/pool/main/$F; mkdir "$W/src"; tar -xzf "$W/src.tar.gz" -C "$W/src" --strip-components=1 --no-same-owner
get "$W/dogs" cxong/cdogs-sdl 3b0d8f52bbd8d5942a8a48d21349c36174399d4b; cd "$W/src"; patch -p1 -s <"$R/shelf/$ID/console.patch"; cp "$R/shelf/$ID/"vv.* src/; rm src/{main,MainSDL,MainSDL_Event,MainGLUT,Image,AudioOpenAL,AudioSDLMixer,TextFTGL,TextGLC}.cpp
mkdir src/GL; echo '#include <SDL/SDL_opengl.h>' >src/GL/glu.h
OLDGL=1 CPLUS=1 compile chromium-vv "$SDL12 -std=gnu++98 -w -Isrc -include src/vv.h" "mixer image ttf" src/*.cpp
mkdir -p "$O/data/png" "$O/data/wav" "$O/data/songs"; cp data/png/*.png "$O/data/png/"; rm "$O/data/png/"{check,cursor,icon32,gndBaseSea}.png; cp data/wav/{power,explo*,life_*,music_menu}.wav "$O/data/wav/"; cp "$R/share/fonts/Barlow-SemiBold.ttf" "$O/data/letters.ttf"
# its own music for a flight is six seconds, round and round: three songs from C-Dogs take its place, one a level
n=0; for s in space_dimensions_8bit:game red_doors2:game Futuristic_junk:briefing; do n=$((n+1)); f=$W/dogs/music/${s#*:}/${s%:*}; cp "$f.ogg" "$O/data/songs/$n.ogg"; { echo "$n.ogg:"; cat "$f.txt"; echo; echo; } >>"$W/songs.txt"; done
licence COPYING AUTHORS "$W/songs.txt" "$R/share/fonts/Barlow-OFL.txt" data/wav/license.txt
