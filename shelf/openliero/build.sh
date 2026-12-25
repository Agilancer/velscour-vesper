# OpenLiero: C++ on SDL 2. Its sounds are the free ones made by "sea" for lierolibre (it says so itself); their names are in capitals, which only Windows does not mind. Pads press its keys (keys.h): the second worm's are moved off the arrows,
# which the menus use; both can dig with one button; and with one pad the second worm is the machine's, whatever the menu says of it.
src gliptic/liero a2ed03cbbabc4fd0af0ed6f1e4f37aa4b69e45fa
swap src/game/settings.cpp '{0xA0, 0xA8, 0xA3, 0xA5, 0x75, 0x90, 0x36}' '{0x17, 0x25, 0x24, 0x26, 0x18, 0x19, 0x16}'
swap src/game/settings.cpp 'wormSettings[i]->controlsEx[j] = defControls[i][j];' 'wormSettings[i]->controlsEx[j] = defControls[i][j]; wormSettings[i]->controlsEx[7] = i ? 0x31 : 0x2F;'
swap src/game/controller/localController.cpp 'worm2->ai = createAi(worm2->settings->controller, *worm2, *settings);' 'worm2->ai = createAi(worm2->settings->controller || own_pads() > 1 ? worm2->settings->controller : 1, *worm2, *settings);'
swap src/game/weapsel.cpp 'bool randomWeapons = (ws.controller != 0 &&' 'bool randomWeapons = ((ws.controller != 0 || (i == 1 && own_pads() < 2)) &&'; swap src/game/weapsel.cpp 'isReady[i] = (ws.controller != 0 &&' 'isReady[i] = ((ws.controller != 0 || (i == 1 && own_pads() < 2)) &&'; swap src/game/settings.cpp ', selectBotWeapons(true)' ', selectBotWeapons(false)'
swap src/game/gfx.cpp 'if(!controller->process())' 'if(!running || !controller->process())'
swap src/game/gfx.cpp '		process();
	}
	while(selected < 0);' '		process(); if(!running) selected = MainMenu::MaQuit;
	}
	while(selected < 0);'
swap src/game/weapsel.cpp 'if(worm.pressed(Worm::Fire))' 'if(worm.pressed(Worm::Fire) || worm.pressed(Worm::Jump))'
for f in weapsel controller/localController; do sed -i '1i extern "C" int own_pads(void);' src/game/$f.cpp; done
compile openliero '-std=gnu++11 -Isrc -Isrc/game -DNDEBUG' image $(sed -n '/^set(SOURCES/,/^)/p;/^set(GAME_SOURCES ${SOURCES}/,/^)/p' CMakeLists.txt | grep -oE 'src/[^ ]*\.(cpp|c)' | sort -u) src/game/sdlmain.cpp
for f in TC/openliero/sounds/*.wav; do n=$(basename "$f"); mv "$f" "TC/openliero/sounds/_$n"; mv "TC/openliero/sounds/_$n" "TC/openliero/sounds/${n,,}"; done
mkdir -p "$O/share"; cp -R TC "$O/share/"; licence README.md TC/openliero/sounds/sounds.txt
