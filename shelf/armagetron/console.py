# console.py: Armagetron Advanced for a console (console.cpp is laid beside its gGame.cpp)
import re
def edit(p, *pairs):
  s = open(p).read()
  for a, b in pairs: assert s.count(a) == 1, (p, a, s.count(a)); s = s.replace(a, b)
  open(p, 'w').write(s)
def cut(p, a, b, new):      # from a up to b
  s = open(p).read(); assert s.count(a) == 1, (p, a); i = s.index(a); open(p, 'w').write(s[:i] + new + s[s.index(b, i):])
edit('src/tools/tResourceManager.cpp', ('#error libcurl or libxml nanohttp required; configure should have told you. Please file a bug.', '    // (nothing is fetched from the network here)'))
edit('src/render/rTexture.cpp', ('IMG_InvertAlpha(true);', ''))
edit('src/render/rSysdep.cpp', ('#include <png.h>', '')); cut('src/render/rSysdep.cpp', 'static void SDL_SavePNG(', '\n}\n', 'static void SDL_SavePNG(SDL_Surface *, tString) {')      # (no pictures of itself)
edit('src/tron/gGame.cpp', ('void MainMenu(bool ingame){', '#include "console.cpp"\nstatic void __attribute__((unused)) their_pages(bool ingame){'))
edit('src/ui/uInputQueue.cpp', ('void su_FetchAndStoreSDLInput()\n{', 'void su_FetchAndStoreSDLInput()\n{\n    return;      // (once a picture is enough: it would ask for every rider in every part of the screen)'), ('SDL_PollEvent(&tEvent);', 'vv_pad_event(&tEvent) || SDL_PollEvent(&tEvent);'), ('bool su_GetSDLInput(SDL_Event &tEvent,REAL &time){', 'bool vv_pad_event(SDL_Event *);\nbool su_GetSDLInput(SDL_Event &tEvent,REAL &time){'))
cut('src/tron/gArmagetron.cpp', '    sg_StartupLanguageMenu();', '}\n', '    st_FirstUse=false;\n    sr_textOut = textOutBack;\n')      # no pages before the first (the language, a name, a lesson by the keyboard)
edit('src/tron/gArmagetron.cpp', ('        bool showSplash = true;', '        bool showSplash = false;'))
s = open('src/ui/uMenu.cpp').read(); a = '            default:\n                // let the input subsystem handle events for later processing\n                su_HandleEvent( event, true );\n                break;\n            }'; assert s.count(a) == 1
open('src/ui/uMenu.cpp', 'w').write(s.replace(a, '            default: break;      // (no turn of the ride is saved up while a page is open)\n            }'))
edit('src/tools/tDirectories.cpp', ('static tString ret( GeneratePrefix() );', 'static tString ret( "." );      // (it stands in its own folder)'), ('static tString GeneratePrefix()\n', 'static tString __attribute__((unused)) GeneratePrefix()\n'))
edit('src/engine/ePlayer.cpp', ('            con << o;\n\n            // trigger transmission to the clients', '            // (nothing to tell anybody here)'), ('sr_con.SetHeight(7,false);', 'sr_con.SetHeight(3,false);'))
s = open('src/tron/gGame.cpp').read(); a = '    sr_con.SetHeight(7);\n'; i = s.rindex(a); open('src/tron/gGame.cpp', 'w').write(s[:i] + '    sr_con.SetHeight(3);\n' + s[i + len(a):])      # (three lines of news at the head of the screen, not seven)
edit('src/ui/uInput.cpp', ('#ifndef DEDICATED\n    if (sym<=SDLK_LAST)', """#ifndef DEDICATED
    static char const * const pad[] = {"the stick to the left", "the stick to the right", "A", "LB", "RB", "the right stick down", "X"};      // (console.cpp's own keys)
    if (sym >= 160 && sym < 188) return pad[(sym - 160) % 7];
    if (sym == SDLK_ESCAPE) return "START";
    if (sym <= SDLK_LAST)"""), ('last = tString("<") + keyname(i) + ">";', 'last = keyname(i);'), ('                if(identicalTooltipCount >= 3)', '                if(false)      // (there is no page where keys are chosen)'))
edit('language/english_base.txt', ('Exit Menu', 'Back'), ('input_cycle_brake_tooltip   Press \\1 to brake (or activate other special functions).', 'input_cycle_brake_tooltip   \\1 brakes.'), ('Press \\1 to turn right.', 'Push \\1 to turn right.'), ('Press \\1 to turn left.', 'Push \\1 to turn left.'), ('Press \\1 to glance back.', 'Push \\1 to look back.'), ('Press \\1 to access the in-game menu.', '\\1 opens the pages.'))
edit('src/tools/tSysTime.cpp', ('#include <sys/time.h>\n\nvoid GetTime( tTime & time )', '#include <sys/time.h>\nextern "C" unsigned long long SDL_GetPerformanceCounter(void), SDL_GetPerformanceFrequency(void);\n\nvoid GetTime( tTime & time )'),
  ('    gettimeofday(&tp, &tzp);\n', '    (void)tzp; unsigned long long at = SDL_GetPerformanceCounter(), hz = SDL_GetPerformanceFrequency(); tp.tv_sec = at / hz; tp.tv_usec = at % hz * 1000000 / hz;      // (the console has no clock of its own: the time of day leaps when the network tells it)\n'))
s = open('src/tron/gLogo.cpp').read(); a = 'Color(1,1,1, sg_DisplayStatus);\n\n        BeginQuads();'; assert s.count(a) == 3; open('src/tron/gLogo.cpp', 'w').write(s.replace(a, 'Color(.38, .38, .38, sg_DisplayStatus);\n\n        BeginQuads();').replace('static bool sg_Big       = true;', 'static bool sg_Big       = false;'))
from PIL import Image      # its title picture, for a wide screen, without the words that are of no use here; it stands dimly behind the first page
t = Image.open('textures/title.jpg').convert('RGB'); t.paste((0, 0, 0), (640, 98, 800, 145)); t.crop((0, 0, 800, 500)).save('textures/title.jpg', quality=92)
