# Alien Blaster 1.1.0: C++ on SDL 1.2 (shelf/sdl12), 640 x 480 dots. pads.cc is its pads.
# console.patch: the pads in their places (one player for each), pages told by them, a name by the pad, no keys, windows or folders to choose; the highscore in the player's own folder; a clock that may leap; its information pages had piled their pictures up
. "$R/shelf/sdl12/sdl12.sh"; sdl12; F=a/alienblaster/alienblaster_1.1.0.orig.tar.gz
fetch src.tar.gz c4081548c05acdd92df4d721c556f6f2c18a60e2bf5c513cb18690ad9d769980 http://archive.ubuntu.com/ubuntu/pool/universe/$F https://deb.debian.org/debian/pool/main/$F; mkdir "$W/src"; tar -xzf "$W/src.tar.gz" -C "$W/src" --strip-components=1 --no-same-owner
cd "$W/src"; patch -p1 -s <"$R/shelf/$ID/console.patch"; cp "$R/shelf/$ID/"pads.* src/; rm src/settings.cc src/input.cc
CPLUS=1 compile alienblaster "$SDL12 -std=gnu++98 -fsigned-char -w -Isrc" "mixer" src/*.cc
cp -r images sound cfg "$O/"; rm "$O/cfg/alienBlaster.cfg" "$O/cfg/highscore.dat"
licence LICENSE AUTHORS
