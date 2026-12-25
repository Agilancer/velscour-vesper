# Kobo Deluxe 0.5.1: C++ and C on SDL 1.2 (shelf/sdl12). Its sounds and its songs are made by its own synthesiser out of small scripts.
. "$R/shelf/sdl12/sdl12.sh"; sdl12; F=k/kobodeluxe/kobodeluxe_0.5.1.orig.tar.gz
fetch src.tar.gz 2d5a4c3cd573e39640d4fdf81517eff7cb13fd6d433fc053563e79bb18b8071a http://archive.ubuntu.com/ubuntu/pool/universe/$F https://deb.debian.org/debian/pool/main/$F; mkdir "$W/src"; tar -xzf "$W/src.tar.gz" -C "$W/src" --strip-components=1 --no-same-owner
cd "$W/src"; patch -p1 -s <"$R/shelf/$ID/console.patch"; cp "$R/shelf/$ID/"vv.* .
CPLUS=1 compile kobodeluxe "$SDL12 -fsigned-char -w -I. -Isound -Igraphics -Ieel -Idata/sfx" "image" *.cpp *.c graphics/*.cpp graphics/*.c sound/*.c eel/*.c
mkdir -p "$O/gfx" "$O/sfx"; cp data/gfx/*.png "$O/gfx/"; cp data/sfx/*.agw data/sfx/*.mid data/sfx/*.h "$O/sfx/"
licence COPYING COPYING.LIB README README.xkobo
