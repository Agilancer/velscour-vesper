# TecnoballZ 0.93.1: C++ on SDL 1.2 (shelf/sdl12), 640 x 480 dots of 256 colours. Its makers' archive has all of it, but their site is not always there: Ubuntu's and Debian's copies are. pads.cpp is its pads, music.cpp its music.
# console.patch: the two of them in their places; the first three hunks' worth of mends are Debian's, by its maker (the paddle's way ends at the walls, the gauge of the Gigablitz fills, no lost life at a wrong moment); its files in one folder
. "$R/shelf/sdl12/sdl12.sh"; sdl12; mkdir -p "$W/src" "$W/xml"; U=ubuntu.com/ubuntu D=deb.debian.org/debian
fetch tecnoballz.tar.gz 5915bbe9efbf79713f2b0bb23a3cd33c54272b03739db22b52bcf5e1f9ef82e8 http://archive.$U/pool/universe/t/tecnoballz/tecnoballz_0.93.1.orig.tar.gz http://$D/pool/main/t/tecnoballz/tecnoballz_0.93.1.orig.tar.gz
fetch tinyxml.tar.gz 15bdfdcec58a7da30adc87ac2b078e4417dbe5392f3afb719f9ba6d062645593 http://archive.$U/pool/universe/t/tinyxml/tinyxml_2.6.2.orig.tar.gz http://$D/pool/main/t/tinyxml/tinyxml_2.6.2.orig.tar.gz
tar -xzf "$W/tecnoballz.tar.gz" -C "$W/src" --strip-components=1 --no-same-owner; tar -xzf "$W/tinyxml.tar.gz" -C "$W/xml" --strip-components=1 --no-same-owner; cd "$W/src"; patch -p1 -s <"$R/shelf/$ID/console.patch"
cp "$R/shelf/$ID/"*.cpp src/; cp "$R/shelf/$ID/mikmod.h" include/; echo '#define DATADIR "share"' >config.h
CPLUS=1 compile tecnoballz "$SDL12 -std=gnu++11 -fsigned-char -include config.h -I. -Iinclude -I$W/xml" "mixer image" $(ls src/*.cc src/*.cpp) "$W/xml/"tinyxml{,parser,error}.cpp "$W/xml/tinystr.cpp"
mkdir -p "$O/share"; cp -r src/TecnoballZ/. "$O/share/"; find "$O/share" -name 'Makefile*' -delete; licence COPYING AUTHORS; cp "$W/xml/readme.txt" "$O/licences/tinyxml.txt"
