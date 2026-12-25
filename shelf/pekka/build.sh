# Pekka Kana 2: C++ on SDL 2, with Lua linked in; episodes in zip files are left out. It knows pads by itself. On its map one went about with a mouse's arrow: a pad's stick goes from level to level instead, and there is no arrow anywhere. A jumps, X and B throw, Y opens
# what one carries, LB walks; the cross and the stick are one.
src lua/lua 1ab3208a1fceb12fca8f24ba57d6e13c5bff15e3 lua
src danilolc/pk2 b1c5597a0af78e88e1519eae7d8f042d88041d38
cp "$R/shelf/pekka/map.inc" src/screens/; printf 'extern "C" {\n#include "lua.h"\n#include "lualib.h"\n#include "lauxlib.h"\n}\n' >"$W/lua/lua.hpp"; swap src/main.cpp '		quit();
		return 1;

	}

	data_path = data_path_p;' '		quit();
		return;

	}

	data_path = data_path_p;'
swap src/system.cpp 'bool mouse_hidden = false;' 'bool mouse_hidden = true;'; swap src/system.cpp '	PDraw::image_cutclip(game_assets,x,y,621,461,640,480);' ''; swap src/screens/map_screen.cpp 'mouse_hidden = false;' 'mouse_hidden = true;'; swap src/screens/menu_screen.cpp '		mouse_hidden = false;' '		mouse_hidden = true;'
swap src/screens/map_screen.cpp 'int Screen_Map() {
' '#include "map.inc"
int Screen_Map() {
	map_steps();'
swap src/screens/map_screen.cpp 'int PK_Draw_Map_Button(int x, int y, int type){' 'static int map_at = -1;
int PK_Draw_Map_Button(int x, int y, int type){'
swap src/screens/screens.cpp 'bool keys_move = (current_screen == SCREEN_MAP);' 'bool keys_move = false;'; swap src/screens/screens.cpp 'bool relative = Settings.isFullScreen;' 'bool relative = true;'
swap src/screens/menu_screen.cpp '		menu_valittu_id = 0;

	degree' '		menu_valittu_id = 1;

	degree'; swap src/screens/menu_screen.cpp '		editing_name = true;
		PInput::StartKeyboard();
' ''      # (he is Pekka: nobody has to write)
swap src/engine/PUtils.cpp 'const char* locale = SDL_GetPreferredLocales()->language;' 'SDL_Locale* l = SDL_GetPreferredLocales(); const char* locale = l && l->language ? l->language : "en";'      # (a console has none)
swap src/engine/PLog.cpp '		print_to_stdout = true;' '		print_to_stdout = false;'
swap src/engine/PRender.cpp '		render_method = RENDERER_OPENGL;

		#endif' '		render_method = RENDERER_SDL;

		#endif'
swap src/settings.cpp 'Settings.using_controller   = NOT_SET;' 'Settings.using_controller   = SET_TRUE;'
for f in src/settings.cpp:Settings.joystick. src/screens/menu_screen.cpp:Input-\>; do p=${f#*:}; f=${f%%:*}; sed -i -E "s/(${p//./\\.}jump +=) PInput::JOY_UP/\1 PInput::JOY_A/; s/(${p//./\\.}walk_slow +=) PInput::JOY_Y/\1 PInput::JOY_LEFTSHOULDER/; s/(${p//./\\.}attack1 +=) PInput::JOY_A/\1 PInput::JOY_X/; s/(${p//./\\.}open_gift +=) PInput::JOY_LEFTSHOULDER/\1 PInput::JOY_Y/" $f; [ "$(grep -c 'PInput::JOY_X;' $f)" = 1 ]; done
swap src/engine/PInput.cpp '	return SDL_GameControllerGetButton(Controller, (SDL_GameControllerButton)keylist[key]);' '	if (!Controller || !SDL_GameControllerGetAttached(Controller)) { static int n; if (n++ % 200 == 0) for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_IsGameController(i)) { if (Controller) SDL_GameControllerClose(Controller); Controller = SDL_GameControllerOpen(i); break; } }
	int b = keylist[key]; bool on = b == SDL_CONTROLLER_BUTTON_DPAD_LEFT ? GetAxis(0) < -.45 : b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT ? GetAxis(0) > .45 : b == SDL_CONTROLLER_BUTTON_DPAD_UP ? GetAxis(1) < -.55 : b == SDL_CONTROLLER_BUTTON_DPAD_DOWN ? GetAxis(1) > .55 : false;
	return on || SDL_GameControllerGetButton(Controller, (SDL_GameControllerButton)b);'
compile pekka '-std=gnu++17 -Isrc -I'"$W"'/lua -DLUA_USE_POSIX' "mixer image" $(find src -name '*.cpp' | sort) $(ls "$W"/lua/l*.c | grep -vE '/(lua|luac|ltests)\.c')
share res/*; licence licence.txt README.md; sed -n '/^\*\*\*\*/,$p' "$W/lua/lua.h" >"$O/licences/Lua.txt"
