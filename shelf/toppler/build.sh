# Tower Toppler 1.3: C++ on SDL 2, with zlib for its one file of pictures, sounds and missions; data.py takes two of these out and sets its name on its title. vv.cc is its pads, the towers he has reached and its water
F=t/toppler/toppler_1.3.orig.tar.bz2
fetch src.tar.bz2 4fc21df3da22993f88c93289f8add48f89a688b4e274f62f43b605e056abdf2d http://archive.ubuntu.com/ubuntu/pool/universe/$F https://deb.debian.org/debian/pool/main/$F; mkdir "$W/src"; python3 -I -c 'import bz2, sys; sys.stdout.buffer.write(bz2.open(sys.argv[1]).read())' "$W/src.tar.bz2" | tar -x -C "$W/src" --strip-components=1 --no-same-owner      # (no bzip2 on GitHub's machine)
cd "$W/src"; patch -p1 -s <"$R/shelf/$ID/console.patch"; cp "$R/shelf/$ID/"vv.* src/
printf '#define VERSION "1.3"\n#define TOP_DATADIR "."\n#define HISCOREDIR "/nowhere"\n#define ENABLE_NLS 0\n' >src/config.h
MORE=-l:libz.a compile toppler "-std=c++20 -fsigned-char -w -Isrc -include algorithm -include src/config.h" "mixer" $(ls src/*.cc | grep -v leveledit)
python3 -I "$R/shelf/$ID/data.py" toppler.dat "$O/toppler.dat"; cp toppler.ogg "$O/"
licence COPYING AUTHORS README.md
