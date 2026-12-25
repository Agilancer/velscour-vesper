# Blobby Volley 2: C++ on SDL 2, with PhysicsFS (which reads its files) linked in. Pads press its keys (keys.h): the right blob's are moved off the arrows, which the menus use; and with one pad the right blob is the machine's.
# Its menu has no arrow and something chosen from the start, and does not offer games over a network, for which one has to write addresses.
src icculus/physfs eb3383b532c5f74bfeb42ec306ba2cf80eed988c physfs; cmake -S . -B b -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS="-O2 $CPU" -DPHYSFS_BUILD_SHARED=OFF -DPHYSFS_BUILD_TEST=OFF -DPHYSFS_BUILD_DOCS=OFF; cmake --build b -j "$J"
src danielknobe/blobbyvolley2 c28c5fa87872b7592f34f5f86196e93d127b6cf9
for k in left:j right:l up:i; do swap data/inputconfig.xml "<var name=\"right_blobby_keyboard_$([ ${k%:*} = up ] && echo jump || echo ${k%:*})\" value=\"${k%:*}\"/>" "<var name=\"right_blobby_keyboard_$([ ${k%:*} = up ] && echo jump || echo ${k%:*})\" value=\"${k#*:}\"/>"; done
swap src/state/LocalGameState.cpp 'if (config.getBool(prefix + "_player_human"))' 'if (config.getBool(prefix + "_player_human") && (side == LEFT_PLAYER || own_pads() > 1))'; swap src/state/LocalGameState.cpp 'LocalGameState::LocalGameState()' 'extern "C" int own_pads(void);
LocalGameState::LocalGameState()'
swap src/IMGUI.cpp 'mDrawCursor = draw;' 'mDrawCursor = false;'; sed -i 's/mActiveButton = -1;/mActiveButton = 0;/' src/IMGUI.cpp
swap src/state/State.cpp 'if (imgui.doButton(GEN_ID, Vector2(34, 300.0), TextManager::MNU_LABEL_ONLINE))' 'if (false)'; swap src/state/State.cpp 'if (imgui.doButton(GEN_ID, Vector2(34, 340.0), TextManager::MNU_LABEL_LAN))' 'if (false)'
swap data/config.xml '<var name="showfps" value="true"/>' '<var name="showfps" value="false"/>'
for d in $(find data -name CMakeLists.txt -exec dirname {} \;); do rm "$d/CMakeLists.txt"; done
EXTRA=$W/physfs/b/libphysfs.a compile blobby '-I. -Isrc -Ideps/lua -Ideps/tinyxml -I'"$W"'/physfs/src -DBLOBBY_DATA_DIR="\"share\""' '' $(find src deps -name '*.cpp' -o -path 'deps/lua/*.c' | grep -vE 'servermain|botbench|runtest|deps/lua/luac?\.c|/test/')
share data/*; licence COPYING AUTHORS README.md; cp "$W/physfs/LICENSE.txt" "$O/licences/PhysicsFS.txt"
