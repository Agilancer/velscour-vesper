# Freedoom, Phase 1 and Phase 2 (WAD says which): the levels as their makers hand them out, on Chocolate Doom, which is plain C on SDL 2. Made for a pad: the left stick walks, the right one turns, the right trigger fires, A opens and says yes, B goes back in the menu.
src chocolate-doom/chocolate-doom eebe7313d110b354b580288a6dbfa6a2f0f220a3
printf '#define PACKAGE_NAME "Freedoom"\n#define PACKAGE_TARNAME "freedoom"\n#define PACKAGE_VERSION "3.1"\n#define PACKAGE_STRING "Chocolate Doom 3.1"\n#define PROGRAM_PREFIX ""\n#define HAVE_DIRENT_H\n#define HAVE_DECL_STRCASECMP 1\n#define HAVE_DECL_STRNCASECMP 1\n' >src/config.h
swap src/doom/m_menu.c 'if (JOY_BUTTON_PRESSED(joybfire))' 'if (JOY_BUTTON_PRESSED(joybfire) || (ev->data1 & 1))'; swap src/doom/m_menu.c 'if (JOY_BUTTON_PRESSED(joybuse))' 'if (ev->data1 & 2)'
swap src/doom/m_menu.c 'M_QuitResponse(key_menu_confirm);' 'I_Quit();'; swap src/doom/m_menu.c '            S_StartSound(NULL,sfx_swtchn);
            M_QuitDOOM(0);
        }

        return true;' '            I_Quit();
        }

        return true;'
swap src/i_joystick.c 'if (gamepad != NULL)
    {
        event_t ev;' 'if (use_gamepad && (gamepad == NULL || !SDL_GameControllerGetAttached(gamepad))) { static int n; if (n++ % 70 == 69 && SDL_NumJoysticks() > 0) { if (gamepad) { SDL_GameControllerClose(gamepad); gamepad = NULL; } static char id[64]; id[0] = 0; joystick_guid = id; joystick_index = -1; I_InitGamepad(); } }
    if (gamepad != NULL)
    {
        event_t ev;'
swap src/i_joystick.c '        ev.type = ev_joystick;
        ev.data1 = GetButtonsStateGamepad();' '        { static const struct { int b, x, v; } D[] = {{SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_AXIS_LEFTY, -32767}, {SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_AXIS_LEFTY, 32767}, {SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_AXIS_RIGHTX, -32767}, {SDL_CONTROLLER_BUTTON_DPAD_RIGHT, SDL_CONTROLLER_AXIS_RIGHTX, 32767}}; for (int i = 0; i < 4; i++) if (SDL_GameControllerGetButton(gamepad, D[i].b)) axis_values[D[i].x] = D[i].v; }
        ev.type = ev_joystick;
        ev.data1 = GetButtonsStateGamepad();'
compile freedoom '-Isrc -Iopl -Ipcsound -Itextscreen -Isrc/doom -Isrc/opl' "mixer net" src/i_main.c src/i_system.c src/m_argv.c src/m_misc.c $(sed -n '/^set(GAME_SOURCE_FILES/,/)$/p' src/CMakeLists.txt | grep -oE '[a-z0-9_]+\.c\b' | sed 's|^|src/|') src/deh_{io,main,mapping,text}.c src/doom/*.c $(ls opl/*.c pcsound/*.c textscreen/*.c | grep -v '_test\|win32\|obsd\|bsd')
curl -fsSL --retry 4 -o "$W/f.zip" https://github.com/freedoom/freedoom/releases/download/v0.13.0/freedoom-0.13.0.zip; echo "3f9b264f3e3ce503b4fb7f6bdcb1f419d93c7b546f4df3e874dd878db9688f59  $W/f.zip" | sha256sum -c --quiet; python3 -I -m zipfile -e "$W/f.zip" "$W/f"
mkdir -p "$O/share"; cp "$W/f/freedoom-0.13.0/${WAD:-freedoom1}.wad" "$O/share/"; cp "$R"/shelf/freedoom1/*.cfg "$O/share/"; cp "$R/shelf/freedoom1/play.sh" "$O/"; licence COPYING.md AUTHORS; for f in COPYING CREDITS CREDITS-MUSIC; do cp "$W/f/freedoom-0.13.0/$f.txt" "$O/licences/Freedoom-$f.txt"; done
