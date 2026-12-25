# Violetland: its rules, pictures and sounds; the engine is our own (main.cpp, game.h, pages.h), the pictures laid out anew by bake.py
src ooxi/violetland a03bd44ae591475fc7da5a31cf7383c38d1a9b18
mkdir -p "$O/art" "$O/snd"; cd "$W"; cp "$R/shelf/$ID/"{main.cpp,game.h,pages.h,bake.py} .; python3 -I bake.py src "$O/art" art.h; cp src/fonts/xolonium/Xolonium-Regular.ttf "$O/art/"
CPLUS=1 compile violetland "-I. -Wall -Wextra -Wno-misleading-indentation" "mixer image ttf" main.cpp
(cd src; cp music/0[1-5].ogg "$O/snd/"; cp sounds/*.ogg "$O/snd/"; for g in weapon/*/; do n=$(basename "$g"); for s in shot reload; do cp "$g$s.ogg" "$O/snd/$n-$s.ogg"; done; done; cp monsters/runner/sounds/hit/hit.ogg "$O/snd/runner0.ogg"; cp monsters/zombie/sounds/hit/hit.ogg "$O/snd/zombie0.ogg"; for i in 1 2 3; do cp "monsters/spider/sounds/hit/hit_$i.ogg" "$O/snd/spider$((i - 1)).ogg"; done)
cp src/weapon/M-32/reload.LICENSE M-32-reload.txt; cp src/fonts/xolonium/LICENSE.txt Xolonium-OFL.txt; licence src/LICENSE.CODE src/LICENSE.ASSETS src/CONTRIBUTORS.md M-32-reload.txt Xolonium-OFL.txt
