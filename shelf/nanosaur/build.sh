# Nanosaur: see shelf/pangea
. "$R/shelf/pangea/pangea.sh"; pangea Nanosaur 29c451b8cedd2febaf0d0d6b09b678e08d42c926 69ee58bd06d4e9ab76b472c15ca5b6e06672be73; version src/Headers Nanosaur Nanosaur io.jor.nanosaur 1 4 5
# this version opens the pad and forgets to keep it; a pad's words; no keys, window, screen or antialiasing to set up; a name for the high scores without a keyboard: up and down change the letter
python3 - src <<'X'
import sys; from pathlib import Path; S = Path(sys.argv[1])
def do(f, *l):
    p = S / f; s = p.read_text(errors='surrogateescape')
    for a, b in l: assert s.count(a) == 1, (f, a, s.count(a)); s = s.replace(a, b)
    p.write_text(s, errors='surrogateescape')
def lines(f, *l): p = S / f; t = p.read_text(errors='surrogateescape').split('\n'); n = [x for x in t if not any(a in x for a in l)]; assert len(t) - len(n) == len(l), (f, len(t) - len(n)); p.write_text('\n'.join(n), errors='surrogateescape')
do('System/Input.c', ('	if (newGamepad)\n	{\n		// OK\n', '	if (newGamepad)\n	{\n		gSDLGamepad = newGamepad;\n'))
do('Screens/Title.c', ('MoveTo(494, 480-4);', 'MoveTo(516, 480-4);'), (' Hit SPACE to continue ', ' Press A to go on '))
s = (S / 'Screens/Title.c').read_text(errors='surrogateescape'); a = s.index('	RGBForeColor2(0x404040);'); b = s.index('void ShowHelp(void)\n')
(S / 'Screens/Title.c').write_text(s[:a] + '''	static const char *const L[] = { "Left stick: walk and turn", "A: jump, again in the air: higher", "X: shoot", "B: pick an egg up, throw it", "Y, LB, RB: change the weapon", "LT and RT: jet pack up and down", "Right stick: camera", "BACK: the map", "START: pause" };
	RGBForeColor2(0x202020); RGBBackColor2(0x9e9e9e); for (int i = 0; i < 9; i++) { MoveTo(20, 310 + i * 18); DrawStringC(L[i]); }
}

''' + s[b:], errors='surrogateescape')
do('Screens/MainMenu.c', ('Use the Arrow Keys to change the Selection.  Press the Spacebar to make a Selection.', 'Left and right: choose.   A: go.'))
lines('Screens/SettingsScreen.c', '"Configure Controls"	, Callback', '"Fullscreen"', '"V-Sync"', '"Preferred Display"', '"Antialiasing"', '"Debug Info in Title Bar"', '"Show Help in Main Menu"')
s = (S / 'Screens/SettingsScreen.c').read_text(errors='surrogateescape'); a = '	{nil							, nil					, nil,						0,  { NULL } },\n'; i = s.index(a); s = s[:i] + s[i + len(a):]; s = s.replace(a + a, a); (S / 'Screens/SettingsScreen.c').write_text(s, errors='surrogateescape')
do('Screens/HighScores.c', ('	} while (!GetSDLKeyState(SDL_SCANCODE_RETURN) && !GetSDLKeyState(SDL_SCANCODE_KP_ENTER));', '	} while (!GetNewNeedState(kNeed_UIPause));'), ('	SDL_StartTextInput(gSDLWindow);\n', ''), ('	SDL_StopTextInput(gSDLWindow);\n', ''),
   ('if (GetNewSDLKeyState(SDL_SCANCODE_BACKSPACE))', 'if (GetNewNeedState(kNeed_UIBack))'), ('else if (GetNewSDLKeyState(SDL_SCANCODE_LEFT))', 'else if (GetNewNeedState(kNeed_UILeft))'), ('else if (GetNewSDLKeyState(SDL_SCANCODE_RIGHT))', 'else if (GetNewNeedState(kNeed_UIRight) || GetNewNeedState(kNeed_Jump))'),
   ('			/* ADD NEW LETTER TO NAME */\n', '''	static float again; int way = GetNeedState(kNeed_UIUp) - GetNeedState(kNeed_UIDown); again -= gFramesPerSecondFrac; if (!way) again = 0;
	if (way && again <= 0) { static const char L[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.!?-\\':#"; int n = sizeof L - 1; const char *c = strchr(L, gNewName.name[gCursorPosition]); again = GetNewNeedState(kNeed_UIUp) || GetNewNeedState(kNeed_UIDown) ? .35f : .09f; gNewName.name[gCursorPosition] = L[((c ? c - L : 0) + way + n) % n]; PlayEffect(EFFECT_SELECT); return true; }
'''))
X
shorts; game nanosaur src "" QD3D Graphics Video; cp -r Data "$O/"; licence LICENSE.md
