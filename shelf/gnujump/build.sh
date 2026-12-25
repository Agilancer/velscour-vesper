# GNUjump 1.0.8: C on SDL 1.2 (shelf/sdl12), 640 x 480 dots, drawn without OpenGL. It has no songs of its own (its music is a file of silence): here are two of C-Dogs SDL's. pads.c is its pads.
# console.patch: the pads in their places (one player for each), menus without a mouse, a name by the pad, no folders, windows or keys to choose; its background's choice of scrolling had set how the tower falls; no dates, for the console has no clock
. "$R/shelf/sdl12/sdl12.sh"; sdl12; F=g/gnujump/gnujump_1.0.8.orig.tar.gz
fetch src.tar.gz 13c3fe5f430eb0c010560c7e438123a573ca61a55c6708aa750cfbf56bf25e17 http://archive.ubuntu.com/ubuntu/pool/universe/$F https://deb.debian.org/debian/pool/main/$F; mkdir "$W/src"; tar -xzf "$W/src.tar.gz" -C "$W/src" --strip-components=1 --no-same-owner
get "$W/dogs" cxong/cdogs-sdl 3b0d8f52bbd8d5942a8a48d21349c36174399d4b; cd "$W/src"; patch -p1 -s <"$R/shelf/$ID/console.patch"; cp "$R/shelf/$ID/"pads.[ch] src/; echo '#define VERSION "1.0.8"
#define PACKAGE "gnujump"' >src/config.h; rm src/SDL_2dgl.c
compile gnujump "$SDL12 -std=gnu99 -fsigned-char -DHAVE_CONFIG_H -Isrc" "mixer image" src/*.c
mkdir "$O/skins" "$O/sound"; for s in default xjump; do cp -r "skins/$s" "$O/skins/"; done; cp sound/*.ogg sound/config.sounds "$O/sound/"; rm "$O/sound/silence.ogg"; find "$O" -name 'Makefile*' -delete
M=$W/dogs/music; cp "$M/game/space_dimensions_8bit.ogg" "$O/sound/tower.ogg"; cp "$M/menu/metamorphosis2.ogg" "$O/sound/menu.ogg"; sed -i 's/mus_game = "silence.ogg"/mus_game = "tower.ogg"/; s/mus_menu = "silence.ogg"/mus_menu = "menu.ogg"/' "$O/sound/config.sounds"; grep -c 'tower.ogg\|menu.ogg' "$O/sound/config.sounds"
licence COPYING AUTHORS; { echo tower.ogg:; cat "$M/game/space_dimensions_8bit.txt"; echo; echo; echo menu.ogg:; cat "$M/menu/metamorphosis2.txt"; } >"$O/licences/songs.txt"
