# LBreakoutHD 1.1.6: C++ on SDL 2 with an old engine in C. vv.cpp is its pads; of its hundred and forty level sets those are here that borrow no heroes, no brands and no emblems, and call nobody names
F=l/lbreakouthd/lbreakouthd_1.1.6.orig.tar.gz
fetch src.tar.gz 1a8af62e733cbe2eac9096f37d1e74db7275dc6c6fa9ca48aee6bd4be9d3fd2d http://archive.ubuntu.com/ubuntu/pool/universe/$F https://deb.debian.org/debian/pool/main/$F; mkdir "$W/src"; tar -xzf "$W/src.tar.gz" -C "$W/src" --strip-components=1 --no-same-owner
cd "$W/src"; patch -p1 -s <"$R/shelf/$ID/console.patch"; cp "$R/shelf/$ID/"vv.* src/
CPLUS=1 compile lbreakouthd "-fsigned-char -w -include src/vv.h" "mixer image ttf" libgame/*.c $(ls src/*.cpp | grep -v editor)
mkdir -p "$O/themes/Standard" "$O/levels"; T=src/themes/Standard; cp $T/*.jpg $T/*.png $T/*.otf $T/*.wav $T/theme.ini "$O/themes/Standard/"; rm "$O/themes/Standard/"dam*.wav
(cd src/levels; cp Abc Africa Alex Alexandre America Asia Astra Astro Bertrand BigBang Blues Bombs CalendarFun Celine Chaos Choices Circle Classique Composers Cool Crossing D2K Daves Europe Family Flower Football Frozen FunCity Germany GreenWall GreenWall2 GreenWall3 Hans Hieroglyphs HighBall Holidays Impossibility Invisible \
  Karnickel Kazan-1 KungFu LBreakout1 LBreakout2 LBreakoutHD Lattices Maze Memory Nations NewBricks Oceania Patience Pawset PlayAgain R-World RichQuick Silly SkillShot Smilies SnyMaxx Symmetry Symmetry-MKII T.C.S. TheGauntlet TimeWaster TrickShot Tricky Twilight WallBricks WonderWalls X Yexter Zigies Zooligan "$O/levels/")
licence COPYING README $T/CREDITS $T/SIL-OFL.txt
