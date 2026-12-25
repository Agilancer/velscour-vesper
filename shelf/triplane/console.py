# console.py <src>: Triplane for a console: pads, no keyboard, no mouse, an end when it is told to end. And it teaches Triplane's pages to say where they mind the mouse. Each `x >= a && x <= b && y >= c && y <= d` becomes spot(x, y, a, b, c, d): the same answer, and pads.cpp has it noted, so that the cross can go from one to the next
import re, sys
S = sys.argv[1]; num = r'(\((?:[^()]|\([^()]*\))*\)|\d+)'; n = 0
def do(f, *pairs):
    s = open(f'{S}/{f}', encoding='latin-1', newline='').read()
    for a, b in pairs: assert s.count(a) == 1, (f, s.count(a), a); s = s.replace(a, b)
    open(f'{S}/{f}', 'w', encoding='latin-1', newline='').write(s)
def spots(f):
    global n; s = open(f'{S}/{f}', encoding='latin-1', newline='').read()
    for p, g in ((rf'x\s*>=\s*{num}\s*&&\s*x\s*(<=?)\s*{num}\s*&&\s*y\s*>=\s*{num}\s*&&\s*y\s*(<=?)\s*{num}', (1, 2, 3, 4, 5, 6)), (rf'x\s*>=\s*{num}\s*&&\s*y\s*>=\s*{num}\s*&&\s*x\s*(<=?)\s*{num}\s*&&\s*y\s*(<=?)\s*{num}', (1, 3, 4, 2, 5, 6))):
        s, k = re.subn(p, lambda m: 'spot(x, y, {}, {}{}, {}, {}{})'.format(m[g[0]], m[g[2]], ' - 1' * (m[g[1]] == '<'), m[g[3]], m[g[5]], ' - 1' * (m[g[4]] == '<')), s); n += k
    open(f'{S}/{f}', 'w', encoding='latin-1', newline='').write(s)
do('menus/tripmenu.cpp', ('''    if (n1 || n2) {
      for (l = 0; l <= highest_mission; l++) {
        if (x >= 23 && x <= 125 && y > (20 + 27 * l) && y < (45 + 27 * l)) {''', '''    {
      for (l = 0; l <= highest_mission; l++) {
        if (x >= 23 && x <= 125 && y >= (21 + 27 * l) && y <= (44 + 27 * l) && (n1 || n2)) {'''), ('      if (x >= 140) {', '      if (x >= 140 && (n1 || n2)) {'))
do('triplane.cpp', ('''    if (n1 || n2) {
      if (x >= 92''', '''    {
      if (x >= 92'''), ('y <= 134) {\n        flag = 0;\n        response = 1;', 'y <= 134 && (n1 || n2)) {\n        flag = 0;\n        response = 1;'), ('y <= 134) {\n        flag = 0;\n        response = 0;', 'y <= 134 && (n1 || n2)) {\n        flag = 0;\n        response = 0;'))
spots('menus/tripmenu.cpp'); spots('triplane.cpp')
s = open(f'{S}/menus/tripmenu.cpp', encoding='latin-1', newline='').read()
s, k = re.subn(r'if \(\(spot\([^\n]*\)\) \|\|(?:.|\n)*?\) \{', lambda m: m[0].replace('spot(', 'within('), s); assert k == 4, k      # the rim of a page is its way back: that is B's
yes = 'if ((x >= 214 && x <= 221) || (x >= 224 && x <= 231)) {'; assert s.count(yes) == 4; s = s.replace(yes, '{')      # the boxes of the options, yes and no
s, k = re.subn(r'if \(y >= (\d+) && y <= (\d+)\) \{', r'if (spot(x, y, 214, 221, \1, \2) | spot(x, y, 224, 231, \1, \2)) {', s); print(n, 'spots,', k, 'boxes')
open(f'{S}/menus/tripmenu.cpp', 'w', encoding='latin-1', newline='').write(s)

for f, pre in ('menus/tripmenu.cpp', '../'), ('triplane.cpp', ''), ('io/sdl_compat.cpp', '../'):
    s = open(f'{S}/{f}', encoding='latin-1', newline='').read(); at = s.index('#include'); s = s[:at] + f'#include "{pre}io/pads.h"\n#include <SDL/pads.h>\n' + s[at:]; open(f'{S}/{f}', 'w', encoding='latin-1', newline='').write(s)
# a page asks for keys: B is the one that leaves it. Told to end, it writes down what it knows and ends
do('io/sdl_compat.cpp', ('int kbhit() {\n  SDL_Event e;\n  int ret;\n\n  io::timing::nopeuskontrolli();\n', """extern void save_config(), save_roster();
static void over() { save_config(); save_roster(); SDL_Quit(); _exit(0); }

int kbhit() {
  SDL_Event e;
  int ret;

  io::timing::nopeuskontrolli();
  if (pad_key(0)) return 1;
"""), ('    if (e.type == SDL_KEYUP) {\n      return 1;', '    if (e.type == SDL_QUIT) over();\n    if (e.type == SDL_KEYUP) {\n      return 1;'), ('  for (;;) {\n    if (SDL_PollEvent(&e)) {', '  if (int k = pad_key(1)) return k;\n  for (;;) {\n    if (SDL_PollEvent(&e)) {\n      if (e.type == SDL_QUIT) over();'),
   ('  while (SDL_PollEvent(&e)) {\n    ;', '  while (SDL_PollEvent(&e)) {\n    if (e.type == SDL_QUIT) over();'), ('#include <ctype.h>', '#include <ctype.h>\n#include <unistd.h>'))
do('io/video.cpp', ('void do_all(int /*do_retrace*/) {', 'int shown;\n\nvoid do_all(int /*do_retrace*/) {\n  shown++;'), ('video_state.haverealpalette ? SDL_PHYSPAL : SDL_LOGPAL', 'SDL_PHYSPAL | SDL_LOGPAL'))      # (pads.cpp: a page that only waits is shown again)
do('io/timing.cpp', ('if (diff > 10 && diff < 1000) {\n                SDL_Delay(diff);', 'if (diff < 1000) {\n                SDL_Delay(diff ? diff : 1);'))
# in the air
s = open(f'{S}/triplane.cpp', encoding='latin-1', newline='').read(); a = s.index('    int is_joy = 0;\n'); b = s.index('    if (player_spinning[l]) {\n      if (!player_rolling[l])\n        player_rolling[l] = 1;', a)
s = s[:a] + """    if (!computer_active[l]) {
      int nth = 0, engine; for (int i = 0; i < l; i++) nth += player_exists[i] && !computer_active[i];
      const bool ground = hangarmenu_active[l] || in_closing[l];
      pad_fly(playing_solo ? -1 : nth, hangarmenu_active[l], player_angle[l], player_upsidedown[l], &new_mc_down[l], &new_mc_up[l], &engine, &new_mc_roll[l], &new_mc_guns[l], &new_mc_bomb[l]);
      if (!power_on_off) { if (!power_reverse) new_mc_power[l] = engine; else if (engine) new_mc_power[l] = power_break_active[l] = 0; else new_mc_power[l] = !power_break_active[l]; }
      else { if (engine && !controls_power2[l]) new_mc_power[l] = !new_mc_power[l]; controls_power2[l] = engine; if (in_closing[l]) new_mc_power[l] = 0; }
      const bool belly = player_angle[l] > 23040 && player_angle[l] < 69120;      // it rights itself while it is not being turned, as with the joysticks of old
      if (!ground && !player_rolling[l] && new_mc_down[l] == new_mc_up[l] && (player_upsidedown[l] ? !belly && player_angle[l] != 23040 && player_angle[l] != 69120 : belly)) new_mc_roll[l] = 1;
    }

""" + s[b:]
a = s.index('    if (key[SDLK_PAUSE]) {\n'); b = s.index('    if (quit_flag) {', a); s = s[:a] + '    if (pad_pause()) { flag = 0; mission_interrupted = 1; }\n\n' + s[b:]
open(f'{S}/triplane.cpp', 'w', encoding='latin-1', newline='').write(s)

# its pages. A pilot's name is written with the cross; no keys to set, so no page for that (pads.cpp has one that says what the buttons do); X on the board: alone or a battle; START on another pad: in or out
def cut(f, a, b, new):
    s = open(f'{S}/{f}', encoding='latin-1', newline='').read(); i = s.index(a); j = s.index(b, i + 1); open(f'{S}/{f}', 'w', encoding='latin-1', newline='').write(s[:i] + new + s[j:])
cut('gfx/font.cpp', '    int Font::scanf(', '    void Font::count_scale() {', """    int Font::scanf(int x, int y, char *str, int max_len) {
        Bitmap under(x, y, (width + 1) * (max_len + 1), height);
        do { under.blit(x, y); printf(printf(x, y, "%s", str), y, "_"); do_all(); } while (!pad_spell(str, max_len));
        return strlen(str);
    }

""")
s = open(f'{S}/gfx/font.cpp', encoding='latin-1', newline='').read(); at = s.index('#include'); open(f'{S}/gfx/font.cpp', 'w', encoding='latin-1', newline='').write(s[:at] + '#include "../io/pads.h"\n' + s[at:])
cut('menus/tripmenu.cpp', 'static void joystick_setup(', 'void assign_menu() {', '')
do('menus/tripmenu.cpp', ('void joystick_roster_setup(Bitmap *controlme);\n', 'void controls_menu();\n'), ('    grid2->printf(34, 156, "Press F1\\nfor Help");', '    grid2->printf(33, 154, "X: alone,\\nor a battle");\n    board_pads();'),
   ('        setk1->blit(286, 190);\n', ''), ('"Type name of\\nthe pilot\\nand press\\nenter."', '"Up, down\\nA: next\\nB: back\\nSTART: done"'),
   ("""    if (spot(x, y, 286, 318, 190, 198)) {
      frost->printf(15, 24, "Toggle setkeys\\n mode");
      menuselect = 6;
    }
""", ''), ('      help_on = 0;\n\n      switch (menuselect) {', '      help_on = 0;\n      const int mx = x, my = y;\n\n      switch (menuselect) {'), ('        credits_menu();\n\n        break;\n      }\n', '        credits_menu();\n\n        break;\n      }\n      hiiri_to(mx, my);\n      save_config(); save_roster();\n'), ('Quit to OS', 'Leave'), ('''      frost->printf(73, 110, "Use %s window?",
                    split_num == 2
                        ? "800x600"
                        : (split_num == 1 ? "1200x400" : "2400:200"));''', '      frost->printf(73, 110, "Larger view in battle?");'),
   ('          joystick_roster_setup(rosteri);\n', ''))
s = open(f'{S}/menus/tripmenu.cpp', encoding='latin-1', newline='').read(); s, k = re.subn(r'Juha Rytk[^n]*nen', lambda m: 'Juha Rytk\\224nen', s); assert k == 1; open(f'{S}/menus/tripmenu.cpp', 'w', encoding='latin-1', newline='').write(s)
# the first time: four pilots, and a battle of one against three of the machine's
do('settings.cpp', ('  is_there_sound = config.sound_on;\n}', '  else { config.player_type[0] = 3; config.player_number[0] = 0; for (int i = 1; i < 4; i++) config.player_type[i] = 2; }\n\n  is_there_sound = config.sound_on;\n}'),
   ('      roster[l].pilotname[0] = 0;\n      roster[l].solo_mis_flown = 0;', '      static const char *const first[] = {"PILOT ONE", "PILOT TWO", "PILOT THREE", "PILOT FOUR"}; strcpy(roster[l].pilotname, l < 4 ? first[l] : "");\n      roster[l].solo_mis_flown = 0;'),
   ('    swap_roster_endianes();\n    fwrite(&roster, sizeof(roster), 1, faili);\n    fclose(faili);\n    swap_roster_endianes();', '    fclose(faili); save_roster();'))
# sixteen squadrons share four sets of pictures; its last clean-up moved them away from the first four, and a battle then had no planes
for f in ('triplane.h', 'triplane.cpp'):
    s = open(f'{S}/{f}', encoding='latin-1', newline='').read(); assert 'std::unique_ptr<Bitmap> planes[16]' in s; s = s.replace('std::unique_ptr<Bitmap> planes[16]', 'std::shared_ptr<Bitmap> planes[16]'); s, k = re.subn(r'std::move\((planes\[\d+\]\[l\]\[l2\]\[l3\])\)', r'\1', s); assert k == (12 if f == 'triplane.cpp' else 0); open(f'{S}/{f}', 'w', encoding='latin-1', newline='').write(s)
do('gfx/bitmap.h', ('rotate_bitmap(std::unique_ptr<Bitmap>& picture', 'rotate_bitmap(Bitmap *picture')); do('gfx/bitmap.cpp', ('rotate_bitmap(std::unique_ptr<Bitmap>& picture', 'rotate_bitmap(Bitmap *picture'))
s = open(f'{S}/triplane.cpp', encoding='latin-1', newline='').read(); s, k = re.subn(r'rotate_bitmap\((bomb\[0\]|planes\[l2\]\[0\]\[l3\]\[0\]),', r'rotate_bitmap(\1.get(),', s); assert k == 3; open(f'{S}/triplane.cpp', 'w', encoding='latin-1', newline='').write(s)
do('menus/tripmenu.cpp', ('        if (ch == SDLK_ESCAPE)\n          exit_flag = 1;', '        hiiri_to(254, 120);      // (B on the board does not leave the game: EXIT does)'))
do('triplane.cpp', ('  setpal_range(&ruutu.normaalipaletti[224], 224, 8, 1);\n}', '  vv_still = 1; setpal_range(&ruutu.normaalipaletti[224], 224, 8, 1); vv_still = 0;      // (the water; it shows with the next picture, not as one of its own)\n}'), ('#include <SDL/SDL.h>', '#include <SDL/SDL.h>\n#include <SDL/pads.h>'))
do('triplane.cpp', ('      if (n1 || n2) {\n        if (playing_solo) {\n          if (spot(x, y, 72', '      if (playing_solo) spot(x, y, 72, 88, 191, 199), spot(x, y, 54, 70, 191, 199);\n      if (n1 || n2) {\n        if (playing_solo) {\n          if (spot(x, y, 72'))
do('world/terrain.cpp', ('      hangarmenu->blit(200 * l + 20, 0);', '      hangarmenu->blit(200 * l + 20, 0); hangar_words(l);'), ('#include "terrain.h"', '#include "terrain.h"\n#include "../io/pads.h"'))
do('menus/tripmenu.cpp', ("  while (temp_storage[locator] != '#' && locator < dkssize()) {", "  while (locator < dkssize() && temp_storage[locator] != '#') {"))      # (the last mission's words end with the file)
