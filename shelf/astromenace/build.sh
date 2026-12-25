# AstroMenace: C++, drawn with old OpenGL (shelf/oldgl.c), sound from OpenAL. Made for a mouse: pads.cpp goes from button to button instead. It packs its own pictures and models into gamedata.vfs
get "$W/ft" libsdl-org/freetype e68b75d34dc591a3f8e86962af329e5f1588a7d5      # (the headers only: the letters' library is one of ours)
src viewizard/astromenace bbdb3ac5af2774c92b85c4d9b2a238f606911e66; mkdir -p "$W/inc/AL" "$W/inc/GL"; cp "$R/shelf/astromenace/alut.h" "$W/inc/AL/"; cp "$R/shelf/astromenace/glu.h" "$W/inc/GL/"; cp "$R/shelf/astromenace/pads.cpp" src/platform/joystick.cpp
python3 -I - <<'P'
import re
def cut(f, a, b, to=''):      # from `a` on up to `b`
    s = open(f).read(); assert s.count(a) == 1, (f, a, s.count(a)); i = s.index(a); j = s.index(b, i); open(f, 'w').write(s[:i] + to + s[j:])
def put(f, *t):
    s = open(f).read()
    for a, b, n in t: assert s.count(a) == n, (f, a, s.count(a)); s = s.replace(a, b)
    open(f, 'w').write(s)
m = 'src/core/platform/mouse.cpp'; cut(m, 'void vw_GetMousePos(int &X, int &Y)', '/*\n * Set left mouse button double'); cut(m, 'bool vw_MouseOverRect(', '} // viewizard namespace')
put('src/core/platform/platform.h', ('bool vw_MouseOverRect(const sRECT &MDetect);', 'bool vw_MouseOverRect(const sRECT &MDetect);\n// pads (src/platform/joystick.cpp)\nbool vw_SpotOverRect(const sRECT &r);\nvoid pads_like();\nvoid pads_back(const std::u32string &t);\nvoid pads_dialog(bool on);\nvoid pads_rows(int first, int last);\nbool pads_press();\nvoid pads_carry(bool on);', 1))
put('src/platform/platform.h', ('void JoystickEmulateMouseMovement(float Time);', 'void JoystickEmulateMouseMovement(float Time);\nfloat pads_stick(int axis);\nvoid pads_frame();', 1))
cut('src/main.cpp', "                if (MenuStatus == eMenuStatus::GAME) {\n                    SetCurrentDialogBox(eDialogBox::QuitNoSave);", '                break;\n\n            case SDL_MOUSEMOTION:', '                NeedQuitFromLoop = true;      // (the console has asked already)\n'); cut('src/main.cpp', '            case SDL_MOUSEMOTION:', '            case SDL_WINDOWEVENT:'); put('src/main.cpp', ('        SetCurrentDialogBox(eDialogBox::ChoseLanguage);\n', '', 1))
put('src/main.cpp', ('    if (FirstStart) {\n        if (vw_DevCaps()', '    if (false) {      // (always the settings for a small machine; its options have the others)\n        if (vw_DevCaps()', 1), ('    vw_InitOpenGLStuff(GameConfig().Width,', '    SDL_GetWindowSize(SDL_GL_GetCurrentWindow(), &ChangeGameConfig().Width, &ChangeGameConfig().Height);\n    vw_InitOpenGLStuff(GameConfig().Width,', 1))
put('src/loop_proc.cpp', ('    DrawDialogBox();\n    CursorDraw();\n', '    pads_dialog(true);\n    DrawDialogBox();\n    pads_dialog(false);\n    pads_frame();\n    CursorDraw();\n', 1))
c = 'src/ui/cursor.cpp'; cut(c, '    switch (CursorStatus) {\n    case eCursorStatus::Undefined:', '}\n\n/*\n * Set cursor status.', '    if (CursorStatus == eCursorStatus::DraggingItem) DrawDraggingItemIcon(MouseX, MouseY - 40);      // (never an arrow)\n')
put(c, ('    sRECT SrcRect(0, 0, 64, 64);\n    sRECT DstRect(MouseX-12, MouseY-13, MouseX+64-12, MouseY+64-13);\n', '', 1))
# buttons: one that is off is no place to go to; and which of them leads back
b = open('src/menu/button.cpp').read(); b, n = re.subn(r'if  ?\(vw_MouseOverRect\((DstRect|MouseRect)\) && !isDialogBoxDrawing\(\) && Transp == 1\.0f && !DragWeapon\)', 'if (false)', b); assert n == 5, n
i = b.index('bool DrawListUpButton('); b = b[:i].replace('if ((vw_MouseOverRect(', 'pads_back(Text);\n    if ((vw_MouseOverRect(') + b[i:].replace('vw_MouseOverRect(MouseRect)', 'false'); open('src/menu/button.cpp', 'w').write(b)
d = open('src/menu/dialog.cpp').read(); n = d.count('    if (vw_MouseOverRect(DstRect) || InFocusByKeyboard) {'); assert n == 2, n; open('src/menu/dialog.cpp', 'w').write(d.replace('    if (vw_MouseOverRect(DstRect) || InFocusByKeyboard) {', '    pads_back(Text);\n    if (vw_MouseOverRect(DstRect) || InFocusByKeyboard) {'))
# its wheel (LB and RB) turns wherever one is
for f in ('information', 'mission', 'workshop_weaponry', 'workshop_shipyard'): put(f'src/menu/menu_{f}.cpp', ('\n    if (vw_MouseOverRect(DstRect)) {\n', '\n    if (true) {\n', 1))
o = open('src/menu/menu_options.cpp').read(); assert o.count('vw_MouseOverRect(DstRect)') == 4; open('src/menu/menu_options.cpp', 'w').write(o.replace('vw_MouseOverRect(DstRect)', 'false')); o = open('src/menu/menu_conf_control.cpp').read(); assert o.count('vw_MouseOverRect(DstRect)') == 2; open('src/menu/menu_conf_control.cpp', 'w').write(o.replace('vw_MouseOverRect(DstRect)', 'false'))
# the list of missions: past its last line it goes on; A begins
f = 'src/menu/menu_mission.cpp'; cut(f, '    // handle dragging the slider to display', '    int X = GameConfig().InternalWidth / 2 - 284;', '    pads_rows(StartMission > 0 ? 270 + 32 : 0, StartMission < AllMission - 5 && EndMission < GameConfig().Profile[CurrentProfile].OpenLevelNum ? 270 + 4 * 64 + 32 : 0);\n')
put(f, ('                    TMPSoundOnMissionID = i;\n', '                    TMPSoundOnMissionID = i;\n', 1), ('                if ((vw_MouseOverRect(DstRect) || InFocusByKeyboard) && !isDialogBoxDrawing()) {', '                const bool Over = vw_MouseOverRect(DstRect);\n                if (CurrentMission == i) pads_like();\n                if ((Over || InFocusByKeyboard) && !isDialogBoxDrawing()) {', 1))
put('src/menu/menu_profile.cpp', ('            if (!isDialogBoxDrawing() && (vw_MouseOverRect(DstRect) || InFocusByKeyboard)) {', '            const bool Over = vw_MouseOverRect(DstRect);\n            if (CurrentProfile == i) pads_like();      // (A on the pilot who flies: to the missions)\n            if (!isDialogBoxDrawing() && (Over || InFocusByKeyboard)) {', 1))
# weapons: A takes one up, the stick carries it, A puts it into a slot
w = 'src/menu/menu_workshop_weaponry.cpp'; s = open(w).read()
s = s.replace('!vw_GetMouseLeftClick(false) && DragWeapon', 'DragWeapon && pads_press()').replace('vw_GetMouseLeftClick(false) && !DragWeapon', '!DragWeapon && pads_press()').replace('        if (vw_GetMouseLeftClick(false)) {', '        if (pads_press()) {'); assert 'vw_GetMouseLeftClick(false)' not in s
a = '''    if (((DstRect.right >= MouseX && DstRect.left <= MouseX && DstRect.bottom >= MouseY && DstRect.top <= MouseY)
         || InFocusByKeyboard)'''; assert s.count(a) == 1; s = s.replace(a, '    if ((vw_MouseOverRect(DstRect) || InFocusByKeyboard)')
a = '''    DstRect(X,Y,X+128,Y+64);
    if (vw_MouseOverRect(DstRect) && !isDialogBoxDrawing()) {'''; print(s.count(a)); assert s.count(a) >= 1; s = s.replace(a, a.replace('vw_MouseOverRect', 'vw_SpotOverRect'))
a = '    if (vw_MouseOverRect(DstRect) && !isDialogBoxDrawing()) {'; assert s.count(a) == 1, s.count(a); s = s.replace(a, '    if (DragWeapon && vw_SpotOverRect(DstRect) && !isDialogBoxDrawing()) {')
a = 'void Workshop_Weaponry()\n{\n'; assert s.count(a) == 1; s = s.replace(a, a + '    pads_carry(DragWeapon);\n'); open(w, 'w').write(s)
# a tip is told once (its box is ticked already)
n = 0
for f in ('menu', 'menu_mission', 'menu_workshop'):
    f = f'src/menu/{f}.cpp'; s, k = re.subn(r'if \((.*)GameConfig\(\)\.NeedShowHint\[(\d)\]\) \{', r'if (\1pads_tip(\2)) {', open(f).read()); n += k; open(f, 'w').write(s)
assert n == 10, n
put('src/platform/platform.h', ('void pads_frame();', 'void pads_frame();\nbool pads_tip(int n);', 1)); [put(f'src/menu/{f}.cpp', ('#include "../core/core.h"\n', '#include "../core/core.h"\n#include "../platform/platform.h"\n', 1)) for f in ('menu', 'menu_mission', 'menu_workshop') if '../platform/platform.h' not in open(f'src/menu/{f}.cpp').read()]
# words for a pad
d = open('src/menu/dialog.cpp').read()
for a, b in {'your ship. To buy a weapon, just drag its icon from Weapon Stock': 'your ship. To buy a weapon, press A on it, and A again on', 'to a weapon slot on your ship. Note that each weapon has its': 'a weapon slot of your ship. Note that each weapon has its', 'the reverse operation.': 'the reverse operation. LB and RB show the next weapon.',
        'all available spaceships and their characteristics. Do not': 'all spaceships there are (LB and RB show the next). Do not', 'GAME KEYBOARD SHORTCUTS': 'HOW TO FLY', 'F2 - toggle show/hide game FPS counter.': 'Left stick - fly.', 'F5 - decrease game speed.': 'A or RT - fire Primary weapons.', 'F6 - reset game speed to normal.': 'B or LT - fire Secondary weapons.',
        'F7 - increase game speed.': 'START - show/hide game menu. (Pause.)', 'Note: do not increase game speed, if you have low FPS.': ' ', 'F8 - ': 'Y - ', 'F9 - ': 'LB - ', 'F10 - ': 'RB - ', 'F12 - capture screenshot. (File will be saved on your Desktop.)': 'In the shops, LB and RB show the next ship or weapon.', 'Esc - show/hide game menu. (Pause.)': ' ', 'Note: all changes will be saved in the game configuration file.': ' '}.items():
    assert '"' + a in d, a; d = d.replace('"' + a, '"' + b)
open('src/menu/dialog.cpp', 'w').write(d); put('src/menu/menu_workshop_weaponry.cpp', ('"Click to setup"', '"Choose a button"', 1))
# one screen, one way to hold a pad: what is no choice on a console is off, and the page of keys and mouse buttons is not offered
for f in ('options', 'options_adv', 'interface'):
    f = f'src/menu/menu_{f}.cpp'; s = open(f).read(); s, k = re.subn(r'DrawButton200_2\((.*?), vw_GetTextUTF32\("Config Controls"\), ContentTransp, false\)', r'DrawButton200_2(\1, vw_GetTextUTF32("Config Controls"), ContentTransp, true)', s); assert k == 1, f; open(f, 'w').write(s)
s = open('src/menu/menu_options.cpp').read(); s, k = re.subn(r'DetectWindowSizeArray\(\)\.empty\(\)', 'true', s); assert k >= 3, k; open('src/menu/menu_options.cpp', 'w').write(s)
# in space
put('src/game/game_player_ship.cpp', *[(f'            if (vw_GetKeyStatus(GameConfig().KeyBoard{k})) {{\n                Move{v} {s}= 2.0f *', f'            {{\n                Move{v} {s}= {t} * 2.0f *', 1) for k, v, s, t in (('Down', 'FB', '-', 'std::max(0.0f, pads_stick(1))'), ('Up', 'FB', '+', 'std::max(0.0f, -pads_stick(1))'), ('Left', 'LR', '-', 'std::max(0.0f, -pads_stick(0))'), ('Right', 'LR', '+', 'std::max(0.0f, pads_stick(0))'))])
put('src/config/config.h', ('bool MouseControl{true}', 'bool MouseControl{false}', 1), ('int VSync{0}', 'int VSync{1}', 1))
# a pilot has a name without one having to type it; no web page to give money on
put('src/menu/menu.cpp', ('        NewProfileName.clear();\n', '        NewProfileName = vw_GetTextUTF32("Pilot");\n        for (int i = 4; i > 0; i--) if (GameConfig().Profile[i - 1].Used) { NewProfileName += U\' \'; NewProfileName += static_cast<char32_t>(U\'1\' + i); break; }\n', 1)); put('src/menu/menu_credits.cpp', ('        vw_OpenWebsiteURL("https://viewizard.com/donate.html");\n', '', 1))
P
openal; OLDGL=1 MORE="-l:libvorbisfile.a -l:libvorbis.a -l:libogg.a" compile astromenace "-I$W/inc -I$W/al/include -I$LIBS/include -I$LIBS/include/SDL2 -I$W/ft/include -std=c++11 -fno-exceptions -fno-rtti -DAL_LIBTYPE_STATIC -Wno-deprecated-declarations" ttf $(find src -name '*.cpp' | sort)
mkdir -p "$O/share"; HOME=$W "$O/astromenace" --pack --rawdata="$PWD/gamedata" --dir="$O/share"; licence LICENSE.md AUTHORS.md licenses/*
