# I Have No Tomatoes 1.55: C++ on SDL 1.2 (shelf/sdl12) and old OpenGL (shelf/oldgl.c), a wide screen, one song (IT). pads.cpp is its pads and its clock.
# console.patch: the pads in their places (one player for each), a page that tells them where its keys were set, names by the pad; the whole of a wide screen; the best lists and the settings in the player's own folder; no thread for its clock
. "$R/shelf/sdl12/sdl12.sh"; sdl12; F=t/tomatoes/tomatoes_1.55.orig.tar.gz
fetch src.tar.gz f524b7f4a54d15988da09e0d28cd7eb2d54d54608e44a6e483bd8e979792e1a1 http://archive.ubuntu.com/ubuntu/pool/universe/$F https://deb.debian.org/debian/pool/main/$F; mkdir "$W/src"; tar -xzf "$W/src.tar.gz" -C "$W/src" --strip-components=1 --no-same-owner
cd "$W/src"; patch -p1 -s <"$R/shelf/$ID/console.patch"; cp "$R/shelf/$ID/"pads.* src/; rm src/screenshot.cpp
printf '#define LINUX\n#define MPK_DIR "./"\n#define MUSIC_DIR "music/"\n#define OVERRIDE_DIR "own/"\n' >include/dirs.h
OLDGL=1 CPLUS=1 compile tomatoes "$SDL12 -std=gnu++98 -fsigned-char -w -Iinclude -Isrc -include include/dirs.h" "mixer image" src/*.cpp
cp tomatoes.mpk "$O/"; mkdir "$O/music"; cp music/IHaveNoTomatoes.it "$O/music/"
licence README
