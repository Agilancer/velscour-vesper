# OpenMRac: C++ on SDL 2, OpenGL ES 2 of its own, and a small mixer of its own in place of OpenAL (USE_MINIAL). Pads: pads.h
. "$R/shelf/gles/gles.sh"; gles
get "$W/glm" g-truc/glm 0af55ccecd98d4e5a8d1fad7de25ba429d60e863; get "$W/data" Franticware/OpenMRac-data e68c2bb7636d08668ed11c5862c923d3db41c0c2; src Franticware/OpenMRac c301961d28eda40c2d30245160d87964b9cccd99; cd src; cp "$R/shelf/openmrac/pads.h" .
# its settings are asked for in a window of their own, each time: here they are those of a console
swap main.cpp '#include "settings_dat.h"' '#include "settings_dat.h"
#include "pads.h"
Pads g_pads;'
swap main.cpp '    bool skipSettings = false;' '    bool skipSettings = true;'
swap main.cpp 'SDL_INIT_VIDEO | SDL_INIT_JOYSTICK' 'SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER'
swap main.cpp '        int numJoysticks = SDL_NumJoysticks();' '        int numJoysticks = 0;      // (pads.h)'
swap main.cpp '    unsigned int isfullscreen = settings.get("fullscreen");' '    settings.set("fullscreen", 1); settings.set("vsync", 1); settings.set("renderer", DEFAULT_PROFILE); settings.set("antialiasing", 0); settings.set("texture_filter", 1); settings.set("freq", 2);
    unsigned int isfullscreen = settings.get("fullscreen");'
swap settings_dat.cpp '{"last_players", 2, 1, 4, ""}' '{"last_players", 1, 1, 4, ""}'
# pads
swap main.cpp '            // check for messages
            switch (event.type)' '            g_pads.seen(event);
            if (int k = Pads::button(event, menu.p_bactive || gamemng.p_gamemenu.bmenu || gamemng.p_state == 2)) {
                if (menu.p_bactive) { if (menu.keydown(k)) done = true; }
                else gamemng.p_gamemenu.keydown(k == SDLK_RETURN && gamemng.p_gamemenu.bmenu && event.cbutton.button == SDL_CONTROLLER_BUTTON_START ? SDLK_ESCAPE : k);
            }
            // check for messages
            switch (event.type)'
swap main.cpp '        float deltaT = getdeltaT(); // čas mezi snímky v sekundách' '        if (menu.p_bactive || gamemng.p_gamemenu.bmenu) if (int k = g_pads.arrow()) { if (menu.p_bactive) menu.keydown(k); else gamemng.p_gamemenu.keydown(k); }
        g_pads.drive(player_bkeys);
        float deltaT = getdeltaT(); // čas mezi snímky v sekundách'
swap gamemng_frame.cpp '                    car2dp.steer_left();' '                    car2dp.steer_by(g_pads.steer[i]);'
swap gamemng_frame.cpp '                    car2dp.steer_right();' '                    car2dp.steer_by(g_pads.steer[i]);'
sed -i '0,/^#include/s//#include "pads.h"\n#include/' gamemng_frame.cpp mainmenu.cpp
swap car2d.h '    void steer_center();' '    void steer_center();
    void steer_by(float to);'
swap car2d.cpp 'void Car2D::steer_center()' '// a stick: no quicker than the keys when it is all the way over, but it may stop half way
void Car2D::steer_by(float to)
{
    const float was = p_whl_a_i;
    if (to > 0) steer_left(); else steer_right();
    if (std::abs(to) >= 1.f) return;
    const float step = 2.4f*p_rbsolver->p_timesync->p_T, from = was * to < 0 ? 0 : was;
    p_whl_a_i = from < to ? std::min(to, from + step) : std::max(to, from - step);
    p_whr_a_i = p_whl_a_i;
    p_whl_a_ren_i = std::abs(p_whl_a_ren_i) > std::abs(to) ? to : p_whl_a_ren_i;
    steer_aux();
}

void Car2D::steer_center()'
sed -i '0,/^#include/s//#include <algorithm>\n#include <cmath>\n#include/' car2d.cpp
# a chip that draws in tiles has to fetch the old picture when it is not told that it may forget it
swap main.cpp 'if (frame_clr_cnt >= 100 || g_freecam)' 'if (true)'
# pure green under pure red is hard to look at on a television: a dusk instead
swap gamemng.cpp '                                            -10, -10, -10,  0, 1, 0.2, 1,
                                            10, -10, -10,   0, 1, 0.2, 1,
                                            -10, 10, -10,   1, 0, 0.2, 1,
                                            10, 10, -10,    1, 0, 0.2, 1,' '                                            -10, -10, -10,  0.62, 0.22, 0.08, 1,
                                            10, -10, -10,   0.62, 0.22, 0.08, 1,
                                            -10, 10, -10,   0.04, 0.05, 0.15, 1,
                                            10, 10, -10,    0.04, 0.05, 0.15, 1,'
# its menus: no page of keys, no test of them; how to drive stands on the first page
swap mainmenu.cpp '"Race\nControls\nOptions\nBest Laps\nQuit"' '"Race\nOptions\nBest Laps\nQuit"'
swap mainmenu.cpp 'if (sym == SDLK_DOWN) p_state = STATE_CONTROLS;' 'if (sym == SDLK_DOWN) p_state = STATE_OPTIONS;'
swap mainmenu.cpp 'if (sym == SDLK_DOWN) p_state = STATE_BEST_LAPS;
        else if (sym == SDLK_UP) p_state = STATE_CONTROLS;' 'if (sym == SDLK_DOWN) p_state = STATE_BEST_LAPS;
        else if (sym == SDLK_UP) p_state = STATE_RACE;'
swap mainmenu.cpp '            p_text_main.set_color(p_state-STATE_RACE, font_color_hi);' '            p_text_main.set_color(p_state == STATE_RACE ? 0 : p_state-STATE_RACE-1, font_color_hi);'
swap mainmenu.cpp '"github.com/Franticware/OpenMRac"' '"Steer: left stick or cross     Gas: A or right trigger     Brake, reverse: B or left trigger"'
swap mainmenu.cpp 'p_text_main_www.init(70, 1, /*0.8f*/ 1.2f' 'p_text_main_www.init(100, 1, 1.0f'
swap mainmenu.cpp '    p_players = p_settings->get("last_players");' '    p_players = std::min<unsigned>(std::max<unsigned>(p_settings->get("last_players"), 1), g_pads.count());'
swap mainmenu.cpp '{++p_players; if (p_players > 4) p_players = 4;}' '{++p_players; if (p_players > unsigned(g_pads.count())) p_players = g_pads.count();}'
python3 -I - <<'P'
def put(f, *t):
    s = open(f).read()
    for a, b, n in t: assert s.count(a) == n, (f, a, s.count(a)); s = s.replace(a, b)
    open(f, 'w').write(s)
put('mainmenu.cpp', ('p_text_race_n.set_color(0, font_color_hi);\n            p_text_race_status.puts(0, "Press Left/Right to change.");', 'p_text_race_n.set_color(0, font_color_hi);\n            p_text_race_status.puts(0, g_pads.count() < 4 ? "Left and right change it. Each player needs a pad." : "Left and right change it.");', 1),
    ('Press Left/Right to change.', 'Left and right change it.', 3), ('Press Return/Enter to select car.', 'A chooses a car.', 1), ('Press Return/Enter to select track.', 'A chooses a track.', 1))
put('gamemenu.cpp', ('                "Restart Race\\n"\n                "Test Keys\\n"\n', '                "Restart Race\\n"\n', 1), ('        "Restart Race\\n"\n        "Test Keys\\n"\n', '        "Restart Race\\n"\n', 1),
    ('gltext_menu.set_color(state - GMSTATE_RESTART, font_color_hi);', 'gltext_menu.set_color(state == GMSTATE_RESTART ? 0 : state - GMSTATE_RESTART - 1, font_color_hi);', 1),
    ('state = p_gamemng->p_state != 2 ? GMSTATE_TEST : GMSTATE_OPTIONS;', 'state = GMSTATE_OPTIONS;', 1), ('state = p_gamemng->p_state != 2 ? GMSTATE_TEST : GMSTATE_RESTART;', 'state = GMSTATE_RESTART;', 1))
P
MORE="-l:libpng.a -l:libjpeg.a -l:libz.a" compile openmrac "-std=c++20 -DNDEBUG -DUSE_GLESv2 -DUSE_MINIAL -I. -I$W/glm -I$LIBS/include" "" $(ls -- *.cpp | grep -v _win32)
# its data: one file, as its own Makefile packs it (the sounds without their heads)
cd "$W/data"; python3 -I - "$O/openmrac.dat" <<'P'
import glob, io, sys, tarfile, wave
t = tarfile.open(sys.argv[1], 'w', format=tarfile.USTAR_FORMAT)
for f in sorted(x for e in ('jpg', 'png', '3dm', '3mt', 'cmo', 'def', 'wav') for x in glob.glob('*.' + e)):
    b = open(f, 'rb').read()
    if f.endswith('.wav'): w = wave.open(f); assert w.getparams()[:3] == (1, 2, 22050); b = w.readframes(w.getnframes()); f = f[:-4] + '.raw'
    i = tarfile.TarInfo(f); i.size = len(b); i.mode = 0o644; t.addfile(i, io.BytesIO(b))
t.close()
P
licence "$W/src/LICENSE"; cp "$W/glm/copying.txt" "$O/licences/GLM.txt"; cp "$W/data/LICENSE" "$O/licences/CC0.txt"; cp "$W/data/README.md" "$O/licences/data.md"
