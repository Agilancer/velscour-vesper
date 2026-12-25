# Luola 1.3.2: C on SDL 1.2 (shelf/sdl12), its lines and fades by SDL_gfx, 960 x 540 dots. It has no levels of its own and no songs: here are both packs of its own makers' levels, and four songs of C-Dogs SDL. pads.c is its pads.
# console.patch: the pads in their places (who switches one on is in; everybody chooses his weapons and says when he is ready), as wide as a television, two players side by side, a page of what the buttons do in place of keys and window
. "$R/shelf/sdl12/sdl12.sh"; sdl12; U=http://archive.ubuntu.com/ubuntu/pool/universe D=https://deb.debian.org/debian/pool/main
pull() { fetch "$1.tar.gz" "$3" "$U/$2" "$D/$2"; mkdir -p "$W/$1"; tar -xzf "$W/$1.tar.gz" -C "$W/$1" ${4:-} --no-same-owner; }
pull src l/luola/luola_1.3.2.orig.tar.gz 3d0af35f379f9e058a0178f341100c1f9d28ced21d6c623a458661ca44cda337 --strip-components=1; pull gfx s/sdlgfx/sdlgfx_2.0.25.orig.tar.gz a5a11cc7246e7e30427300022c49b85892ded4484427090496e41faa53bd137e --strip-components=1
pull levels l/luola-levels/luola-levels_6.0.orig.tar.gz 70882a078de3e81793c31d1cfea11981dae4c1475c6f8a68c514e2461a64338b; pull nostalgy l/luola-nostalgy/luola-nostalgy_1.2.orig.tar.gz 675b51423cae1fcf2c4b0cb774e2130c8ce761b6cd91c1db59a6fca0ba18f202
get "$W/dogs" cxong/cdogs-sdl 3b0d8f52bbd8d5942a8a48d21349c36174399d4b; cd "$W/src"; patch -p1 -s <"$R/shelf/$ID/console.patch"; cp "$R/shelf/$ID/"pads.[ch] src/
echo '#define HAVE_LIBSDL_GFX 1
#define HAVE_LIBSDL_MIXER 1
#define HAVE_LIBSDL_TTF 1
#define PACKAGE "luola"
#define PACKAGE_STRING "Luola 1.3.2"
#define VERSION "1.3.2"
#define PACKAGE_DATA_DIR "data"' >config.h; mkdir "$W/h"; ln -s "$W/gfx/"*.h "$W/h/"; ln -s "$W/h" "$W/h/SDL"
MORE=-l:libz.a compile luola "$SDL12 -std=gnu99 -fsigned-char -DHAVE_CONFIG_H -include config.h -I$W/h" "mixer image ttf" src/*.c "$W/gfx/SDL_gfxPrimitives.c" "$W/gfx/SDL_gfxBlitFunc.c" "$W/gfx/SDL_rotozoom.c"
mkdir -p "$O/data/songs" "$O/data/levels"; cp -r data/font data/*.ldat "$O/data/"; find "$W/levels" "$W/nostalgy" -name '*.lev' -o -name '*.png' | while read -r f; do cp "$f" "$O/data/levels/"; done; rm "$O/data/font/"Makefile*
M=$W/dogs/music; for s in "game/red_doors2" "menu/Battle_2" "end/The 9th Circle V2" "victory/low-fi"; do n=$(basename "$s" | tr ' ' '_'); cp "$M/$s.ogg" "$O/data/songs/$n.ogg"; echo "data/songs/$n.ogg" >>"$O/data/battle.pls"; { echo "$n.ogg:"; cat "$M/$s.txt"; echo; echo; } >>"$W/songs.txt"; done
licence COPYING AUTHORS; cp "$W/songs.txt" "$O/licences/songs.txt"; cp "$W/gfx/LICENSE" "$O/licences/SDL_gfx.txt"; find "$W/levels" "$W/nostalgy" -name 'README*' -exec cat {} + >"$O/licences/levels.txt"
