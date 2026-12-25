# SuperTux: C++, the last release. Drawn by its path for old OpenGL (shelf/oldgl.c), which asks the least of a machine; sound from OpenAL. No network, no level editor (it wants a mouse), nothing that opens a web page
get "$W/physfs" icculus/physfs eb3383b532c5f74bfeb42ec306ba2cf80eed988c; get "$W/fmt" fmtlib/fmt 0c9fce2ffefecfdce794e1859584e25877b7b592; get "$W/glm" g-truc/glm 0af55ccecd98d4e5a8d1fad7de25ba429d60e863
get "$W/ssq" SuperTux/simplesquirrel 37c2410b5f31d3aea3431d83b9b4398883224f23; get "$W/sq" SuperTux/squirrel abab32a2077397c3739c70fc8b5b22a18bc2b5de; get "$W/sexp" SuperTux/sexp-cpp 02d50145911ad90c87e99ee700b9afdbad83cb65; get "$W/tgt" SuperTux/tinygettext 3b239e2f27ff7e3055baada9b95635d51a414c34
src SuperTux/supertux a4365f9ba2fd2b5f5030eb3a1e0195c5db0bf56d; mkdir -p "$W/inc/GL"; cp "$R/shelf/supertux/glew.h" "$W/inc/GL/"
cat >"$W/inc/config.h" <<'H'
#pragma once
#define PACKAGE_NAME "supertux2"
#define INSTALL_SUBDIR_BIN "."
#define INSTALL_SUBDIR_SHARE "data"
#define ICONV_CONST
#define HAVE_OPENGL
#define HAVE_GLEW
#define BUILD_DATA_DIR "data"
#define BUILD_CONFIG_DATA_DIR "data"
#define IS_SUPERTUX_RELEASE
#define HIDE_NONMOBILE_OPTIONS
H
cat >"$W/inc/version.h" <<'H'
#pragma once
#define PACKAGE_VERSION "0.7.0.1"
#define PACKAGE_VERSION_TAG "v0.7.0.1"
#define LOGO_FILE "logo.png"
H
python3 -I - <<'P'
def put(f, *t):
    s = open(f).read()
    for a, b in t: assert s.count(a) == 1, (f, a, s.count(a)); s = s.replace(a, b)
    open(f, 'w').write(s)
def drop(f, *t):      # the whole of a menu's line, to its last ;
    s = open(f).read()
    for a in t: assert s.count(a) == 1, (f, a, s.count(a)); i = s.index(a); s = s[:i] + s[s.index(';\n', i) + 2:]
    open(f, 'w').write(s)
c = 'src/supertux/gameconfig.cpp'; put(c, ('  use_fullscreen(false),\n', '  use_fullscreen(true),\n'), ('  video(VideoSystem::VIDEO_SDL),', '  video(VideoSystem::VIDEO_OPENGL20),'), ('  pause_on_focusloss(true),', '  pause_on_focusloss(false),'), ('  fancy_gfx(true),', '  fancy_gfx(false),'), ('  confirmation_dialog(false),', '  confirmation_dialog(true),'))
m = 'src/supertux/menu/main_menu.cpp'; drop(m, '  add_submenu(_("Add-ons"),', '  add_entry(MNID_DONATE,')
o = 'src/supertux/menu/options_menu.cpp'
drop(o, '        add_submenu(_("Language Packs"),', '      add_vsync();\n\n', '      add_toggle(MNID_FANCY_GFX,', '      add_submenu(_("Change Video System"),', '      add_submenu(_("Setup Keyboard"),', '      add_submenu(_("Setup Joystick"),', '      add_submenu(_("Integrations and presence"),', '        add_toggle(MNID_DEVELOPER_MODE,', '      add_toggle(MNID_PAUSE_ON_FOCUSLOSS,', '      add_toggle(MNID_PREFER_WAYLAND,', '      add_inactive(_("Network support is disabled."))')
drop('src/supertux/menu/multiplayer_menu.cpp', '  add_toggle(-2, _("Allow Multibind"),', '  add_toggle(-3, _("Unlock player limit"),')
s = open('src/video/gl/gl_video_system.cpp').read(); i = s.index('  Size target_size = g_config->use_fullscreen ?'); j = s.index(';\n', i) + 2; open('src/video/gl/gl_video_system.cpp', 'w').write(s[:i] + '  int w_ = 0, h_ = 0; SDL_GetWindowSize(m_sdl_window.get(), &w_, &h_); m_desktop_size = Size(w_, h_);\n  Size target_size = m_desktop_size;      // (as large as its window is)\n' + s[j:])
drop('src/supertux/menu/contrib_menu.cpp', '  add_entry(1,_("Community Contrib Levels"))', '  add_entry(2,_("User Contrib Levels"))')      # (there are none without a network)
s = open('src/supertux/title_screen.cpp').read(); i = s.index('m_videosystem_name,'); i = s.rindex('context.color()', 0, i); j = s.index(';\n', i) + 2; open('src/supertux/title_screen.cpp', 'w').write(s[:i] + s[j:])
put('src/supertux/sector.cpp', ('_("Press escape to skip")', '"START: skip"'))
put('src/object/infoblock.cpp', ('  // Split text string lines into a vector\n', '''  for (const auto& [a, b] : std::initializer_list<std::pair<const char*, const char*>>{{"the ACTION key", "the ACTION button (X)"}, {"The ACTION key", "The ACTION button (X)"}, {"ACTION Key", "ACTION button (X)"}, {"the JUMP key", "the JUMP button (A)"}, {" KEY", ""}, {"UP key", "UP"}, {"DOWN key", "DOWN"}, {"DOWN Key", "DOWN"}, {"LEFT key", "LEFT"}, {"RIGHT key", "RIGHT"}})
    for (size_t i = 0; (i = m_message.find(a, i)) != std::string::npos; i += strlen(b)) m_message.replace(i, strlen(a), b);      // (a pad has no keys)
  // Split text string lines into a vector
'''), ('#include "supertux/sector.hpp"\n', '#include "supertux/sector.hpp"\n#include <cstring>\n'))
put('src/gui/mousecursor.cpp', ('MouseCursor::draw(DrawingContext& context)\n{\n', 'MouseCursor::draw(DrawingContext& context)\n{\n  return;      // (never an arrow)\n'))
# the clock is SDL's (a test has its own)
s = open('src/supertux/screen_manager.cpp').read(); assert s.count('std::chrono::steady_clock::now()') == 4; s = s.replace('std::chrono::steady_clock::now()', 'own_now()'); a = '#include "video/drawing_context.hpp"\n'; b = 'SDL_Delay(static_cast<Uint32>('; assert s.count(a) == 1 and s.count(b) == 1; s = s.replace(b, 'SDL_Delay(1 + static_cast<Uint32>(').replace(a, a + '#include <SDL.h>\n#include <chrono>\nstatic std::chrono::steady_clock::time_point own_now() { static const double f = 1e9 / static_cast<double>(SDL_GetPerformanceFrequency()); return std::chrono::steady_clock::time_point(std::chrono::nanoseconds(static_cast<long long>(static_cast<double>(SDL_GetPerformanceCounter()) * f))); }\n'); open('src/supertux/screen_manager.cpp', 'w').write(s)
# pads: X or a trigger runs, Y as well as BACK lets the item in store down
put('src/control/game_controller_manager.cpp', ('    case SDL_CONTROLLER_BUTTON_Y:\n      break;', '    case SDL_CONTROLLER_BUTTON_Y:\n      set_control(Control::ITEM, ev.state);\n      break;'),
  ('    case SDL_CONTROLLER_AXIS_TRIGGERLEFT:\n      break;\n\n    case SDL_CONTROLLER_AXIS_TRIGGERRIGHT:\n      break;', '    case SDL_CONTROLLER_AXIS_TRIGGERLEFT:\n    case SDL_CONTROLLER_AXIS_TRIGGERRIGHT:\n      if ((ev.value > 12000) != controller.hold(Control::ACTION)) set_control(Control::ACTION, ev.value > 12000);\n      break;'))
# its files in sixteen lots, as the makers' own COMPILE_AMALGATION has them in one: a quarter of the time
import collections, glob, os, re      # (a name that two of them have for something of their own gets a number)
L = sorted(sum((glob.glob(g) for g in ('src/*/*.cpp', 'src/supertux/menu/*.cpp', 'src/video/sdl/*.cpp', 'src/video/null/*.cpp', 'src/video/gl/*.cpp')), [])); z = [os.path.getsize(f) + 60000 for f in L]; at, n = 0, sum(z) / 16; lots = {}
for f, k in zip(L, z): lots.setdefault(int(at / n), []).append(f); at += k
own = {f: set(re.findall(r'^ {0,2}(?:static |inline )*(?:const|constexpr)\b[^;(={]*?\b([A-Z][A-Z0-9_]+)(?:\[\w*\])? *[=({]', open(f).read(), re.M)) for f in L}; many = collections.Counter(n for v in own.values() for n in v)
for k, fs in lots.items():
    t = ''
    for q, f in enumerate(fs): two = sorted(n for n in own[f] if many[n] > 1); t += ''.join(f'#define {n} {n}_{q}\n' for n in two) + f'#include "{f[4:]}"\n' + ''.join(f'#undef {n}\n' for n in two)
    open(f'src/lot{k:02}.cpp', 'w').write(t)
P
python3 -I "$R/shelf/supertux/belt.py" data/images/objects/conveyor_belt; cp data/sounds/hurt.wav data/sounds/kill.wav; sed -i '/conveyor_belt/d;/^\* kill.wav/d' data/AUTHORS      # (those two were for no commercial use)
rm -rf data/images/background/antarctic/misty_snowhills_small.deprecated.png
(cd "$W/physfs/src"; for f in physfs*.c; do cc $FLAGS -DPHYSFS_SUPPORTS_7Z=0 -DPHYSFS_SUPPORTS_DEFAULT=0 -DPHYSFS_SUPPORTS_ZIP=1 -c "$f" -o "$W/physfs/$f.o"; done; ar rcs "$W/libphysfs.a" "$W"/physfs/*.o)
export EXTRA="$W/libphysfs.a"; openal
OLDGL=1 MORE="-l:libvorbisfile.a -l:libvorbis.a -l:libogg.a -l:libpng.a -l:libz.a" compile supertux "-I$W/inc -Isrc -I$W/al/include -I$W/al/include/AL -I$W/physfs/src -I$W/fmt/include -I$W/glm -I$W/ssq/include -I$W/sq/include -I$W/sexp/include -I$W/tgt/include -Iexternal/obstack -Iexternal/findlocale -Iexternal/partio_zip -Iexternal/SDL_SavePNG -DFMT_HEADER_ONLY -DGLM_ENABLE_EXPERIMENTAL -DAL_LIBTYPE_STATIC -std=c++17 -fno-strict-aliasing -D_SQ64" "image ttf" \
  src/main.cpp src/lot*.cpp external/obstack/obstack.c external/findlocale/findlocale.c external/partio_zip/zip_manager.cpp external/SDL_SavePNG/savepng.c "$W"/ssq/source/*.cpp "$W"/sq/{squirrel,sqstdlib}/*.cpp "$W"/sexp/src/*.cpp "$W"/tgt/src/*.cpp
cp -R data "$O/data"; licence LICENSE.txt data/AUTHORS data/ACKNOWLEDGEMENTS.txt
