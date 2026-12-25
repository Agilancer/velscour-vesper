"""SDL Sopwith for a pad and a television: `python3 -I console.py <its src folder>`. Every text to be changed must be there once. What is new lies in screen.c."""
import re, sys
from pathlib import Path
S = Path(sys.argv[1])


def swap(name, *pairs):
    f = S / name; t = f.read_text()
    for a, b in pairs:
        if t.count(a) != 1: sys.exit(f'{name}: {t.count(a)} times: {a[:90]}')
        t = t.replace(a, b)
    f.write_text(t)


v = (S / 'sdl/video.c').read_text(); a = v.index('struct palette {'); b = v.index('\n};\n', v.index('video_palettes[] = {')) + 4; (S / 'palettes.h').write_text(v[a:b])      # (its colours, as they are)
swap('sw.h', ('#define SCR_WDTH 320 /* Screen Width */', '#include "screen.h"\n#define SCR_WDTH vv_wide'), ('\tstruct obj *ob_xprev;\n', '\tstruct obj *ob_xprev;\n\tint vv_x, vv_y, vv_t;      // (where it was a turn ago, and which turn that was)\n'))
swap('swobject.c', ('\tob->ob_drwflg = 0;\n', '\tob->ob_drwflg = 0; ob->vv_t = -1;\n'))
swap('swmove.c', ('\t\tob->ob_drwflg = (*ob->ob_movef)(ob);', '\t\tob->vv_x = ob->ob_x; ob->vv_y = ob->ob_y; ob->vv_t = countmove; ob->ob_drwflg = (*ob->ob_movef)(ob);'), ('if (playmode != PLAYMODE_ASYNCH && !quit) {', 'if (!quit) {'))
v = (S / 'video.c').read_text(); a = v.index('int Vid_GetGameKeys(void)'); b = v.index('\n}\n', a) + 3; (S / 'video.c').write_text(v[:a] + v[b:])
# the picture: a view for each pilot, and pictures between the turns
swap('swgrpha.c', ('#define NOTIFICATION_BUF_SIZE ((SCR_WDTH / 8) + 1)', '#define NOTIFICATION_BUF_SIZE 45'), ('void swdisp(void)\n{\n\tOBJECTS *ob;\n\n\tVid_ClearBuf();\n', '''static int part = 256; static bool ring;
static inline int vv_between_two(int was, int is) { return was + (is - was) * part / 256; }
static bool vv_moved(OBJECTS *ob) { return ob->vv_t == countmove - 1 && abs(ob->ob_x - ob->vv_x) < 40 && abs(ob->ob_y - ob->vv_y) < 40; }      // (one that has only now come, or was set down elsewhere, does not slide there)

static void View(void)
{
	OBJECTS *ob;

	Vid_ClearBuf();
'''), ('if (consoleplayer->ob_athome && !successful_flight', 'if (consoleplayer->ob_endsts == PLAYING && consoleplayer->ob_athome && !successful_flight'), ('displx = clamp_range(0, consoleplayer->ob_x - SCR_CENTR,', 'displx = clamp_range(0, (vv_moved(consoleplayer) ? vv_between_two(consoleplayer->vv_x, consoleplayer->ob_x) : consoleplayer->ob_x) - SCR_CENTR,'),
     ('\t\tx = ob->ob_x;\n\t\ty = ob->ob_y;\n', '\t\tx = ob->ob_x;\n\t\ty = ob->ob_y;\n\t\tif (vv_moved(ob)) x = vv_between_two(ob->vv_x, x), y = vv_between_two(ob->vv_y, y);\n'), ('\t\t\tif (ob->ob_soundf) {', '\t\t\tif (ob->ob_soundf && ring) {'),
     ('''	// need to update the screen as we arent writing
	// directly into vram any more
	Vid_Update();
}
''', '''}

void vv_paint(int p, bool r)      // (how far, of 256, from the last turn to this one; and whether what is seen is to be heard: once a turn)
{
	OBJECTS *one = consoleplayer; part = p; ring = r;
	if (vv_two) for (int i = 0; i < 2; i++) consoleplayer = planes[i], vv_half(2 * i), View(); else View();
	consoleplayer = one; vv_half(0);
}
void swdisp(void) { vv_paint(vv_smooth ? 0 : 256, true); if (!vv_smooth) Vid_Update(); }
'''))
g = (S / 'swgrpha.c').read_text(); a = g.index('\tswcolor(2);\n\tswposcur(1, 2);\n\tswputs("BEGINNER\'S HELP");'); b = g.index('\n}\n', a); g = g[:a] + '''	static const char *const H[][2] = {{"Nose", "stick: where it points"}, {"Faster", "RT"}, {"Slower", "LT"}, {"Guns", "A"}, {"Bomb", "B"}, {"Turn over", "X"}, {"Fly home", "Y"}, {"Halt", "START"}};
	vv_words(1, 2, 2, "BEGINNER'S HELP"); for (i = 0; i < arrlen(H); i++) vv_words(1, 3 + i, 3, H[i][0]), vv_words(11, 3 + i, 3, H[i][1]);
	vv_words(1, 12, 1, "RT until it runs, then point the nose up.");''' + g[b:]
a = g.index('\tconst struct {\n\t\tchar *name;\n\t\tint key;'); b = g.index('\t};\n', a) + 4; g = g[:a] + g[b:]; g = g.replace('\tconst char *name;\n\tchar buf[64];\n\tint i;\n', '\tint i;\n'); (S / 'swgrpha.c').write_text(g)
swap('swend.c', ('swputs("THE END");', 'swputs(!vv_two ? "THE END" : consoleplayer->ob_endsts == WINNER ? "YOU WIN" : "YOU LOSE");'), ('\t\tendcount = 72;', '\t\tendcount = vv_two ? 60 : 72;'), ('\t\tendcount = 20;', '\t\tendcount = vv_two ? 60 : 20;'))
swap('swmain.c', ('\tint nexttic;\n', '\tint nexttic, turned = 0;\n'), ('\t\tnowtime = Timer_GetMS();\n', '\t\tif (vv_halt()) { nexttic = Timer_GetMS(); if (restart_flag) goto restart; }\n\t\tnowtime = Timer_GetMS();\n'), ('\t\t\tswmove();\n', '\t\t\tturned = nowtime; swmove();\n'),
     ('\t\tTimer_Sleep(10);', '\t\tif (restart_flag) continue; if (vv_smooth) vv_paint(imin(256, (Timer_GetMS() - turned) * 256 * FPS / 1000), false), Vid_Update(); else Timer_Sleep(8);'), ('swinit(argc, argv);', 'swinit(1, argv);'))
swap('swinit.c', ('if (consoleplayer->ob_endsts == WINNER) {\n\t\tinc = 0;', 'if (consoleplayer->ob_endsts == WINNER && !vv_two) {\n\t\tinc = 0;'), ('\t\t\tswdisp();\n\t\t\tVid_Update();\n\n\t\t\ttime = Timer_GetMS();\n\t\t\twhile (Timer_GetMS() < time + 200)\n\t\t\t\t;', '\t\t\tvv_paint(256, false); vv_wait(200);'), ('\tint inc;\n\tint time;\n', '\tint inc;\n'))
# its pages
swap('swmenu.c', ('swputs("   ESC - Exit Menu");', 'swputs("B: back");'), ('x = 19 - title_len / 2;', 'x = 22 - title_len / 2;'), ('prefix = i == 0 ? "Key:" : "";', 'prefix = "     ";'), ('prefix = i == selected ? "   \\x1a" : "";', 'prefix = i == selected ? "   \u2192 " : "     ";'), ('snprintf(buf, sizeof(buf), "%-5s%c - %s%s", prefix, key,\n\t\t         items[i].label, suffix);', 'snprintf(buf, sizeof(buf), "%s%s%s", prefix, items[i].label, suffix);'), ('swposcur(1, 22);\n\tswputs("B: back")', 'swposcur(2, 22);\n\tswputs("A: change     B: back")'),
     ('#define CONFIG_SETTING_COLUMN 28', '#define CONFIG_SETTING_COLUMN 32'))
swap('swconf.c', ('{"vid_fullscreen", CONF_BOOL, {&vid_fullscreen}},', '{"smooth", CONF_BOOL, {&vv_smooth}},'), ('#ifndef NO_FULLSCREEN\n    CONFIG_OPTION("Run fullscreen", "vid_fullscreen"),\n#endif\n', '    CONFIG_OPTION("Smooth flight", "smooth"),\n'), ('    {0, ""},\n    {\'K\', "Key bindings >>>", SubMenu, &keys_menu},\n', ''),
     ('CONFIG_OPTION("Harry keys mode", "conf_harrykeys")', 'CONFIG_OPTION("Cross turns by the screen", "conf_harrykeys")'), ('"OPTIONS > KEY BINDINGS"', '"OPTIONS"'), ('"Video palette"', '"Colours"'), ('"HUD splats"', '"Splats on the glass"'))
c = (S / 'swconf.c').read_text(); a = c.index('static const struct menuitem keys_menu_items[]'); b = c.index('static const struct menuitem options_menu_items[]'); (S / 'swconf.c').write_text(c[:a] + c[b:])
t = (S / 'swtitle.c').read_text(); a = t.index('static bool gethost(void)'); b = t.index('static enum menu_action StartNovice('); (S / 'swtitle.c').write_text(t[:a] + '''static enum menu_action StartTwo(const struct menuitem *item)
{
	if (!vv_second()) return MENU_ACTION_NONE;
	playmode = PLAYMODE_ASYNCH; vv_layout(true);
	return MENU_ACTION_RETURN;
}

static enum menu_action StartTanks(const struct menuitem *item)      // (one of the maps that come with it: a line of tanks to be stopped)
{
	static bool read;
	if (!read) LoadCustomLevel("share/tank_strike.sop");
	read = have_custom_level = true; playmode = PLAYMODE_SINGLE;
	return MENU_ACTION_RETURN;
}

''' + t[b:])
swap('swtitle.c', ('    {\'E\', "expert player", StartExpert},\n', '    {\'E\', "expert player", StartExpert},\n    {\'T\', "tank strike, for experts", StartTanks},\n'), ('\ttitle_screen_start = Timer_GetMS();\n\tplaymode', '\tvv_layout(false); have_custom_level = false; title_screen_start = Timer_GetMS();\n\tplaymode'),
     ('''#ifdef TCPIP
    {'N', "network game", SubMenu, &netgame_menu},
#endif
''', '''    {'2', "two players, a half each", StartTwo},
'''))
# a name for the table of high scores, letter by letter; and a tune that is free: Colonel Bogey (1914), from its own maps/bogey.sop, for The Wild Blue Yonder (1939)
h = (S / 'hiscore.c').read_text(); a = h.index('\tswposcur(TABLE_X - 1, 17);\n\tswputs("[    ]");'); b = h.index('\treturn strlen(hs->name) > 0;', a); h = h[:a] + '''	static const char L[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-."; static int was[3]; int at = 0, i;
	while (at < 3) { enum menukey k = Vid_ControllerMenuKey(); int n = arrlen(L) - 1; if (k == MENUKEY_UP) was[at] = (was[at] + 1) % n; else if (k == MENUKEY_DOWN) was[at] = (was[at] + n - 1) % n; else if (k == MENUKEY_START) at++; else if (k == MENUKEY_BACK && at) at--;
		Vid_ClearBuf(); DrawHighScoreTable(); vv_words(TABLE_X, 15, 2, "NEW HIGH SCORE!"); for (i = 0; i < 3; i++) hs->name[i] = L[was[i]]; hs->name[3] = 0; swcolor(3); DrawHighScore(hs, TABLE_X, 18); if (at < 3) vv_words(TABLE_X + at, 19, 1, "\u2191");
		vv_words(5, 23, 1, "UP, DOWN: letter   A: next   B: back"); Vid_Update(); }

''' + h[b:]; h = h.replace('\tchar *p;\n\n\t// TODO: Add a new music', '\t// TODO: Add a new music').replace('#define TABLE_X 9', '#define TABLE_X 11'); (S / 'hiscore.c').write_text(h)
b = re.findall(r'"([^"]*)"', (S.parent / 'maps/bogey.sop').read_text().split('title_tune:')[1]); s = (S / 'swsound.c').read_text(); m = re.search(r'char \*expltune =\n.*?;\n', s, re.S); (S / 'swsound.c').write_text(s[:m.start()] + 'char *expltune =\n' + '\n'.join(f'    "{x}"' for x in b) + ';\n' + s[m.end():])
