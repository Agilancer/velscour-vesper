# Block Attack - Rise of the Blocks: C++ on SDL 2, with PhysicsFS (which reads its files) linked in. It knows pads already; console.py and console.cpp give it a stick that repeats, a halt, and pages without mouse, keys or windows
get "$W/physfs" icculus/physfs eb3383b532c5f74bfeb42ec306ba2cf80eed988c; src blockattack/blockattack-game 14085a8dfba440a18ba3bb48c90ab776d00f5c38
cp "$R/shelf/blockattack/console.cpp" "$R/shelf/blockattack/console.h" source/code/; python3 -I "$R/shelf/blockattack/console.py" source/code
(cd "$W/physfs/src"; for f in physfs*.c; do cc $FLAGS -DPHYSFS_SUPPORTS_DEFAULT=0 -DPHYSFS_SUPPORTS_ZIP=1 -c "$f" -o "$W/physfs/$f.o"; done; ar rcs "$W/libphysfs.a" "$W"/physfs/*.o)
L=source/misc/embedded_libs; swap $L/PlatformFolders-4.2.0/sago/platform_folders.cpp 'if ( uid != 0 && homeEnv) {' 'if (homeEnv) {'      # (its home is where it is told, whoever plays)
EXTRA="$W/libphysfs.a" compile blockattack "-std=c++20 -Isource/code -Isource/code/Libs/include -I$W/physfs/src -I$L/fmt-12.1.0/include -I$L/PlatformFolders-4.2.0/sago -I$L/PlatformFolders-4.2.0 -include $PWD/source/code/console.h" "mixer image ttf" \
  $(ls source/code/*.cpp source/code/sago/*.cpp | grep -v 'SagoImGui') $L/fmt-12.1.0/src/{format,os}.cc $L/PlatformFolders-4.2.0/sago/platform_folders.cpp
mkdir -p "$O/share"; cp -RL Game/data "$O/share/blockattack.data"
licence COPYING source/code/AUTHORS Game/data/fonts/penguin_attack_license.txt; cp "$W/physfs/LICENSE.txt" "$O/licences/PhysicsFS.txt"; cp "$L/fmt-12.1.0/LICENSE" "$O/licences/fmt.txt"; cp "$L/PlatformFolders-4.2.0/LICENSE" "$O/licences/PlatformFolders.txt"
