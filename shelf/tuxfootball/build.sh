# Tux Football: its footballers, pitch, sounds and the feel of its ball; the engine is our own (main.cpp, match.h, pages.h on shelf/stage), the pictures taken apart and laid out anew by bake.py
fetch src.tgz 44056c15572c2a3f0e3794719961915af15fef5f05596d2ef3f9e247f8a1f3e5 http://archive.ubuntu.com/ubuntu/pool/universe/t/tuxfootball/tuxfootball_0.3.1.orig.tar.gz https://deb.debian.org/debian/pool/main/t/tuxfootball/tuxfootball_0.3.1.orig.tar.gz
mkdir -p "$W/src" "$W/stage" "$W/game" "$O/art" "$O/snd"; tar -xzf "$W/src.tgz" -C "$W/src" --strip-components=1 --no-same-owner; cd "$W/game"; cp "$R/shelf/$ID/"{main.cpp,match.h,pages.h,bake.py} .; cp "$R/shelf/stage/stage.h" ../stage/; python3 -I bake.py ../src "$O/art" art.h; cp "$R/share/fonts/Barlow-SemiBold.ttf" "$O/art/letters.ttf"
CPLUS=1 compile tuxfootball "-I. -Wall -Wextra -Wno-misleading-indentation" "mixer image ttf" main.cpp
(cd "$W/src/data/sound"; cp {kick,bounce,refwhistleshort,refwhistletwice,refwhistleend,crowdcheer,crowdboo,crowdooh,select_beep,increment_beep}.wav ingame.ogg titlemusic.ogg "$O/snd/")
cd "$W/src"; licence COPYING AUTHORS "$R/share/fonts/Barlow-OFL.txt"
