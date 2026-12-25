# Frozen Bubble 2.212: its rules, pictures and sounds; the engine is our own (main.cpp, pages.h), the pictures laid out anew by bake.py
F=f/frozen-bubble/frozen-bubble_2.212.orig.tar.gz
fetch src.tar.gz 721e04ff69c5233060656bfbf4002aa1aeadd96c95351f0c57bb85b6da35a305 http://archive.ubuntu.com/ubuntu/pool/universe/$F https://deb.debian.org/debian/pool/main/$F; mkdir "$W/src"; tar -xzf "$W/src.tar.gz" -C "$W/src" --strip-components=1 --no-same-owner
mkdir -p "$O/art" "$O/snd"; cd "$W"; cp "$R/shelf/$ID/"{main.cpp,pages.h,bake.py} .; python3 -I bake.py src/share/gfx "$O/art" art.h; cp src/share/data/levels "$O/art/"; cp "$R/share/fonts/Barlow-SemiBold.ttf" "$O/art/letters.ttf"
CPLUS=1 compile frozenbubble "-I. -Wall -Wextra" "mixer image ttf" main.cpp
(cd src/share/snd; cp stick.ogg destroy_group.ogg newroot.ogg newroot_solo.ogg lose.ogg hurry.ogg pause.ogg menu_change.ogg menu_selected.ogg rebound.ogg launch.ogg malus.ogg noh.ogg cancel.ogg typewriter.ogg applause.ogg introzik.ogg frozen-mainzik-1p.ogg frozen-mainzik-2p.ogg "$O/snd/")
licence src/COPYING src/AUTHORS "$R/share/fonts/Barlow-OFL.txt"
