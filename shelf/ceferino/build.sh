# Don Ceferino Hazaña 0.97.8: C++ on SDL 1.2 (shelf/sdl12), 640 x 480 dots, one song (XM). pads.cc is its pads, its clock and the one place that shows a picture.
# console.patch: the pads in their places; a partner in blue for a second pad (each his own knives, the lives are shared); pages that tell the buttons and the things; names by the pad, a best list for one and one for two; START halts anywhere; time is counted in steps, so that a halt by the console costs none
. "$R/shelf/sdl12/sdl12.sh"; sdl12; F=c/ceferino/ceferino_0.97.8%2bsvn37.orig.tar.gz
fetch src.tar.gz b52ccce6051e78d8c368d76335d027442162e6bac44709ef06627a8fa8cb2fc6 http://archive.ubuntu.com/ubuntu/pool/universe/$F https://deb.debian.org/debian/pool/main/$F; mkdir "$W/src"; tar -xzf "$W/src.tar.gz" -C "$W/src" --strip-components=1 --no-same-owner
cd "$W/src"; patch -p1 -s <"$R/shelf/$ID/console.patch"; cp "$R/shelf/$ID/"pads.* src/; rm src/main_ed.cc src/main_op.cc src/opciones.cc
CPLUS=1 compile ceferino "$SDL12 -std=gnu++98 -fsigned-char -w -Isrc -include src/pads.h" "mixer image" src/*.cc
mkdir "$O/ima" "$O/levels"; cp data/ima/*.png data/ima/*.jpg "$O/ima/"; rm "$O/ima/"{editor,op_items,fuente,fuente1,fuente2,how_to_play}.png "$O/ima/fondo.jpg"; cp data/levels/base.map "$O/levels/"; cp -R data/music data/sounds "$O/"; rm "$O/"{music,sounds}/{Makefile.am,LICENSE-KIND.FILES}
licence COPYING AUTHORS
