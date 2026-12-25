# Dodgin' Diamond II 0.2.2: C on SDL 1.2 (shelf/sdl12), 320 x 200 dots, two tunes (XM). pads.c is its pads.
# console.patch: the pads in their places (one player for each), a page that tells them in the place of its settings, a name by the pad, the scores in the player's own folder and kept at once; lists that ended one behind their end; no two seconds of black before each flight
. "$R/shelf/sdl12/sdl12.sh"; sdl12; F=d/dd2/dd2_0.2.2.orig.tar.gz
fetch src.tar.gz 9cecf8c3ce264977c66b7f6c6aa1eee9a80564a5c9a479404c82cd96f1dea5cc http://archive.ubuntu.com/ubuntu/pool/universe/$F https://deb.debian.org/debian/pool/main/$F; mkdir "$W/src"; tar -xzf "$W/src.tar.gz" -C "$W/src" --strip-components=1 --no-same-owner
cd "$W/src"; patch -p1 -s <"$R/shelf/$ID/console.patch"; cp "$R/shelf/$ID/"pads.* src/; rm src/control.c
printf '#define PACKAGE "dd2"\n#define VERSION "0.2.2"\n#define DD2_DATA "data"\n' >src/config.h
compile dodgindiamond2 "$SDL12 -std=gnu99 -fsigned-char -w -Isrc -include src/config.h" "mixer" src/*.c
mkdir "$O/data"; cp src/data/*.xm src/data/*.wav src/data/gfx.bmp src/data/game.act "$O/data/"
licence COPYING AUTHORS
