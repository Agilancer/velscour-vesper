# Meritous 1.5: C on SDL 1.2 (shelf/sdl12), 256 greys that are coloured as they are shown. vv.c is its window, its pads and its sounds.
# console.patch: a picture as wide as a TV (it was 640 dots), the map and the end as well; pads, and texts that name their buttons; no waiting without a picture; a record of the journey is put in the old one's place once it is whole; English alone
. "$R/shelf/sdl12/sdl12.sh"; sdl12; F=m/meritous/meritous_1.5.orig.tar.gz
fetch src.tar.gz ed513a9210fbd0c88de5ca6b899af06d776e5da2e5ae6d97a7a09d68a76b49d7 http://archive.ubuntu.com/ubuntu/pool/universe/$F https://deb.debian.org/debian/pool/main/$F; mkdir "$W/src"; tar -xzf "$W/src.tar.gz" -C "$W/src" --strip-components=1 --no-same-owner
get "$W/dogs" cxong/cdogs-sdl 3b0d8f52bbd8d5942a8a48d21349c36174399d4b; cd "$W/src"; patch -p1 -s <"$R/shelf/$ID/console.patch"; cp "$R/shelf/$ID/"vv.* src/; rm src/i18n.c
MORE=-l:libz.a compile meritous "$SDL12 -std=gnu99 -fsigned-char -w -Isrc -Dgame_load=on_record" "mixer image" src/*.c
mkdir -p "$O/dat/m"; cp -r dat/a dat/i dat/d "$O/dat/"; rm "$O/dat/i/"{icon,linetest}.png "$O/dat/d/"{helpfile-android.txt,icon_bitmask.dat}
# its own thirteen songs were not free (Debian took them out as well): songs of C-Dogs', each credited, take their places
for s in "halls menu/space_0" "deeper menu/metamorphosis2" "junk briefing/Futuristic_junk" "doors game/red_doors2" "tense briefing/A Really Tense Moment FULL" "title end/The 9th Circle V2" "curse lose/CrashedShip" "battle menu/Battle_2" "last lose/Epic Fall" "after victory/Party Sector"; do
  f=$W/dogs/music/${s#* }; cp "$f.ogg" "$O/dat/m/${s%% *}.ogg"; [ -f "$f.txt" ] || f=$f.ogg; { echo "${s%% *}.ogg:"; cat "$f.txt"; echo; echo; } >>"$W/songs.txt"; done
licence COPYING README "$W/songs.txt"
