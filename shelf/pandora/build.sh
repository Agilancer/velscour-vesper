# The Pandoran War: plain C on SDL 2, drawn for 1280 x 720 and shown at the screen's size. Its mouse is gone: pad.c stands in for src/system/input.c, and every page says what may be picked on it
src stephenjsweeney/tbftss 79d1a78fe1f954a3534c013c237c9d5ccf4c44c7; cp "$R/shelf/pandora/pad.c" src/system/input.c
python3 -I - . <<'P'
import sys, re, json; from pathlib import Path; S = Path(sys.argv[1])
def do(f, *l):
    p = S / f; s = p.read_text()
    for a, b in l: assert s.count(a) == 1, (f, a, s.count(a)); s = s.replace(a, b)
    p.write_text(s)
def body(f, name, to):      # a function, written anew
    p = S / f; s = p.read_text(); i = s.index('\n' + name + '\n{\n'); j = s.index('\n}\n', i); p.write_text(s[:i] + '\n' + name + '\n{\n' + to + s[j:])
(S / 'src/system/input.h').write_text('extern void clearInput(void);\nextern void doInput(void);\nextern void initInput(void);\nextern void padSpot(SDL_Rect r);\nextern void padAt(SDL_Rect r);\nextern int padTurn(void);\nextern const char *padName(int control);\n'); p = S / 'src/system/widgets.h'; p.write_text(p.read_text() + '\nextern int widgetTurn(int dir);\n')
c = json.loads((S / 'data/app/config.json').read_text()); del c['controls']; (S / 'data/app/config.json').write_text(json.dumps(c))
w = json.loads((S / 'data/widgets/options.json').read_text()); w = [x for x in w if x['name'] not in ('windowSize', 'fullscreen')]; [x.update(y=y) for x, y in zip(w, (210, 290, 370, 500))]; (S / 'data/widgets/options.json').write_text(json.dumps(w))
w = json.loads((S / 'data/widgets/controls.json').read_text()); w = [x for x in w if x['name'] == 'ok']; w[0]['x'] = -1; (S / 'data/widgets/controls.json').write_text(json.dumps(w))
# one sheet for the game and its pages: the screen is filled once, not twice
do('src/system/init.c', ('	app.uiBuffer = SDL_CreateTexture(app.renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, UI_WIDTH, UI_HEIGHT);\n	SDL_SetTextureBlendMode(app.uiBuffer, SDL_BLENDMODE_BLEND);\n', '	app.uiBuffer = app.backBuffer;\n'), ('SDL_CreateTexture(app.renderer, SDL_PIXELFORMAT_RGBA8888, ', 'SDL_CreateTexture(app.renderer, SDL_PIXELFORMAT_ARGB8888, '), (', updateCustomResolutionOption}', '}'), ('''	for (i = 0; i < SDL_NumJoysticks(); i++)
	{
		if (SDL_IsGameController(i))
		{
			app.controllerIndex = i;
			app.controller = SDL_GameControllerOpen(i);
			break;
		}
	}
''', ''), ('	int i;\n\n	/* do this here', '\n	/* do this here'), ('MIN(MAX(app.winWidth, 1280), 7680)', '1280'), ('MIN(MAX(app.winHeight, 720), 4320)', '720'))
do('src/system/draw.c', ('	SDL_SetRenderTarget(app.renderer, app.uiBuffer);\n	SDL_SetRenderDrawColor(app.renderer, 0, 0, 0, 0);\n	SDL_RenderClear(app.renderer);\n\n', ''), ('	SDL_RenderCopy(app.renderer, app.uiBuffer, NULL, &uiDest);\n	if (!app.hideMouse)\n	{\n		drawMouse();\n	}\n', ''), ('	SDL_Rect uiDest;\n\n	uiDest.w = UI_WIDTH;\n	uiDest.h = UI_HEIGHT;\n	uiDest.x = app.uiOffset.x;\n	uiDest.y = app.uiOffset.y;\n\n', ''))
do('src/main.c', ('		if (isControl(CONTROL_SCREENSHOT))\n		{\n			saveScreenshot();\n\n			clearControl(CONTROL_SCREENSHOT);\n		}\n\n', ''), ('	createScreenshotFolder();\n\n', ''))
# what is picked: a row of settings as a whole, its value by left and right
do('src/system/widgets.c', ('mouseOver = (w->type != WT_SELECT && w->enabled', 'mouseOver = (w->type != WT_SELECT_BUTTON && w->enabled'), ('			if (!mouseOver && !app.awaitingWidgetInput)\n', '			if (w->enabled && w->type != WT_SELECT_BUTTON) padSpot(w->rect);\n			if (!mouseOver && !app.awaitingWidgetInput)\n'), ('''	selectedWidget = getWidget(name, group);
}
''', '''	selectedWidget = getWidget(name, group); if (selectedWidget) padAt(selectedWidget->rect);
}

int widgetTurn(int dir)
{
	if (!hoverWidget || hoverWidget->type != WT_SELECT || !hoverWidget->enabled) return 0;
	changeSelectedValue(hoverWidget, dir); return 1;
}
'''), ("		if (app.mouse.button[SDL_BUTTON_LEFT] || app.controllerButton[CONTROL_ACCELERATE])", "		if (app.mouse.button[SDL_BUTTON_LEFT])"))
s = (S / 'src/system/widgets.c').read_text(); s = s.replace('						if (w->type == WT_BUTTON || w->type == WT_IMG_BUTTON || w->type == WT_CONTROL_CONFIG)\n', '						if (w->type != WT_SELECT_BUTTON)\n'); (S / 'src/system/widgets.c').write_text(s)
s = (S / 'src/game/options.c').read_text()
for n in ('windowSize', 'fullscreen'): s = re.sub(r'\n[^\n]*(getWidget|setWidgetOption)\("%s", "options"[^\n]*' % n, '', s)
s = s.replace('	selectWidget("windowSize", "options");\n', '	selectWidget("soundVolume", "options");\n').replace('	sprintf(optionStr, "%d x %d", app.winWidth, app.winHeight);\n', '').replace('	drawText(UI_WIDTH / 2, r.y + r.h - 135, 16, TA_CENTER, colors.yellow, RESOLUTION_TEXT);\n', '')
i = s.index('#if FIXED'); j = s.index('#endif', i) + 7; s = s[:i] + s[j:]; i = s.index('void updateCustomResolutionOption'); j = s.index('static void controls(void)\n{'); s = s[:i] + s[j:]
for n in ('static void changeWindowSize(char *value)\n{', 'static void changeFullscreen(char *value)\n{'): i = s.index(n); j = s.index('\n}\n', i) + 3; s = s[:i] + s[j:]
s = s.replace('static void changeWindowSize(char *value);\n', '').replace('static void changeFullscreen(char *value);\n', '').replace('r.h = 600;', 'r.h = 500;').replace('drawText(UI_WIDTH / 2, 70, 28', 'drawText(UI_WIDTH / 2, r.y + 15, 28').replace('r.x, 120, r.x + r.w, 120', 'r.x, r.y + 60, r.x + r.w, r.y + 60'); (S / 'src/game/options.c').write_text(s)
# what the buttons do: a page to read
s = (S / 'src/system/controls.c').read_text(); i = s.index('	for (i = 0; i < CONTROL_MAX; i++)\n	{\n		controlWidget'); j = s.index('	CONTROLS_TEXT ='); s = s[:i] + s[j:]; s = s.replace('static void restoreDefaults(void);\n', '').replace('static Widget     *controlWidget[CONTROL_MAX];\n', ''); i = s.index('static void restoreDefaults(void)\n{'); s = s[:i]; i = s.index('void initControls(void)\n{\n'); s = s[:i] + s[i:].replace('	int i;\n\n', '', 1)
i = s.index('	for (i = 0; i < CONTROL_MAX; i++)\n	{\n		drawText('); j = s.index('	app.textWidth = 0;', i); s = s[:i] + '''	for (i = 0; i < CONTROL_MAX; i++)
	{
		if (!padName(i)) continue;
		drawText(r.x + 80, r.y + 2, 20, TA_RIGHT, colors.cyan, padName(i)); drawText(r.x + 105, r.y + 2, 20, TA_LEFT, colors.white, controlName[i]);
		r.y += 65; if (r.y > 500) { r.y = 125; r.x += 390; }
	}
	drawText(UI_WIDTH / 2, 540, 20, TA_CENTER, colors.white, "Left stick: where the ship turns to"); drawText(UI_WIDTH / 2, 585, 20, TA_CENTER, colors.white, "START: the menu      BACK: the objectives");

''' + s[j:]; (S / 'src/system/controls.c').write_text(s)
body('src/system/controls.c', 'void initControlsDisplay(void)', ''); body('src/system/controls.c', 'int isControl(int type)', '	return app.controllerButton[type];'); body('src/system/controls.c', 'int isAcceptControl(void)', '	return app.mouse.button[SDL_BUTTON_LEFT];'); body('src/system/controls.c', 'void clearControl(int type)', '	app.controllerButton[type] = 0;'); body('src/system/controls.c', 'void resetAcceptControls(void)', '	app.mouse.button[SDL_BUTTON_LEFT] = 0;\n\n	clearControl(CONTROL_ACCELERATE);'); do('src/system/controls.c', ('#include "../system/io.h"\n', '#include "../system/input.h"\n#include "../system/io.h"\n'))
# no pointer walks about
for f in ('src/game/title.c', 'src/battle/battle.c', 'src/galaxy/galacticMap.c', 'src/challenges/challengeHome.c'):
    s = (S / f).read_text(); s = s.replace('static void handleController(void);\n', '').replace('static void     handleController(void);\n', '').replace('static void  handleController(void);\n', '').replace('	handleController();\n\n', ''); i = s.index('static void handleController(void)\n{'); j = s.index('\n}\n', i) + 4; s = s[:i] + s[j:]; assert 'handleController' not in s, f; (S / f).write_text(s)
do('src/battle/battle.c', ('if ((app.keyboard[SDL_SCANCODE_ESCAPE] || app.controllerStart) &&', 'if ((app.keyboard[SDL_SCANCODE_ESCAPE] || (show != SHOW_BATTLE && app.mouse.button[SDL_BUTTON_RIGHT])) &&'), ('		selectWidget("ok", "startBattle");\n\n		SDL_SetWindowGrab(app.window, 0);\n', '		app.keyboard[SDL_SCANCODE_TAB] = 0; selectWidget("ok", "startBattle");\n\n		SDL_SetWindowGrab(app.window, 0);\n'))
# the ship keeps its heading when the stick is let go
do('src/battle/player.c', ('	if (app.controllerX != CONTROLLER_NOINPUT)\n	{\n		wantedAngle = getAngle(0, 0, app.controllerAxis[0], app.controllerAxis[1]);\n	}\n	else\n	{\n		wantedAngle = getAngle(x, y, app.mouse.x, app.mouse.y);\n	}\n', '	if (!app.controllerAxis[0] && !app.controllerAxis[1]) return;\n	wantedAngle = getAngle(0, 0, app.controllerAxis[0], app.controllerAxis[1]);\n'), ('	int x, y, wantedAngle;\n\n	x = player->x - battle.camera.x;\n	y = player->y - battle.camera.y;\n', '	int wantedAngle;\n\n'))
# the map of the stars: from star to star, the camera after it
f = 'src/galaxy/galacticMap.c'; body(f, 'static void doStarSystems(void)', '''	StarSystem *s, *best = NULL; int t = padTurn(), dx = t == 4 ? 1 : t == 3 ? -1 : 0, dy = t == 2 ? 1 : t == 1 ? -1 : 0, on, off, far = 1 << 30, d;

	if (!selectedStarSystem || !selectedStarSystem->availableMissions) {
		for (s = game.starSystemHead.next; s != NULL; s = s->next) if (s->availableMissions && (!best || (best->completedMissions >= best->availableMissions && s->completedMissions < s->availableMissions))) best = s;
	} else if (app.controllerButton[CONTROL_GUNS]) {      /* (RB: the next with something to do) */
		app.controllerButton[CONTROL_GUNS] = 0; for (d = 0, s = selectedStarSystem; !best && d < 400; d++) { s = s->next ? s->next : game.starSystemHead.next; if (s->completedMissions < s->availableMissions && s != selectedStarSystem) best = s; }
	} else if (t) for (s = game.starSystemHead.next; s != NULL; s = s->next) if (s != selectedStarSystem && s->availableMissions) {
		on = (s->x - selectedStarSystem->x) * (dx ? dx : dy); off = s->y - selectedStarSystem->y; if (dy) { on = (s->y - selectedStarSystem->y) * dy; off = s->x - selectedStarSystem->x; }
		if (on > 0 && abs(off) < on * 2 && on + abs(off) * 2 < far) { far = on + abs(off) * 2; best = s; } }
	if (best) { selectedStarSystem = best; playSound(SND_GUI_CLICK); }
	if (selectedStarSystem && app.mouse.button[SDL_BUTTON_LEFT]) { selectStarSystem(); fresh = 1; app.mouse.button[SDL_BUTTON_LEFT] = 0; }''')
body(f, 'static void scrollGalaxy(void)', '''	int x = camera.x, y = camera.y, tx, ty;

	ssx = ssy = 0; if (!selectedStarSystem) return;
	tx = selectedStarSystem->x - app.winWidth / 2 - x; ty = selectedStarSystem->y - app.winHeight / 2 - y; camera.x += abs(tx) < 8 ? (tx > 0) - (tx < 0) : tx / 8; camera.y += abs(ty) < 8 ? (ty > 0) - (ty < 0) : ty / 8; ssx = (camera.x - x) / 4.5; ssy = (camera.y - y) / 4.5;''')
body(f, 'static void doStarSystemView(void)', '''	Mission *mission;

	for (mission = selectedStarSystem->missionHead.next; mission != NULL; mission = mission->next)
	{
		if (mission->available && collision(app.uiMouse.x, app.uiMouse.y, 1, 1, mission->rect.x, mission->rect.y, mission->rect.w, mission->rect.h))
		{
			hoverMission = game.currentMission = mission;
			if (app.mouse.button[SDL_BUTTON_LEFT]) { app.mouse.button[SDL_BUTTON_LEFT] = 0; if (startMissionButton->enabled) { playSound(SND_GUI_SELECT); startMission(); return; } playSound(SND_GUI_DENIED); }
		}
	}''')
do(f, ('static void     drawPulses(void);\n', 'static void     drawPulses(void);\nstatic int      fresh;\n'), ('	arrowPulse = 0;\n\n	selectedStarSystem = NULL;\n', '	arrowPulse = 0;\n'), ('	handleKeyboard();\n\n	handleMouse();\n', '	handleKeyboard();\n'), ('static void     handleMouse(void);\n', ''), ("			drawText(210, y, 22, TA_LEFT, mission->completed", "			if (app.modalDialog.type == MD_NONE) padSpot(mission->rect);\n			if (fresh && mission == game.currentMission) { padAt(mission->rect); fresh = 0; }\n			drawText(210, y, 22, TA_LEFT, mission->completed"),
  ("		drawText(r.x, r.y + 12, 14, TA_CENTER, color, starSystem->name);\n", "		drawText(r.x, r.y + 12, 14, TA_CENTER, color, starSystem->name);\n		if (starSystem == selectedStarSystem && show == SHOW_GALAXY) { drawCircle(r.x, r.y, 34 + sin(arrowPulse) * 3, 255, 255, 0, 255); drawCircle(r.x, r.y, 35 + sin(arrowPulse) * 3, 255, 255, 0, 255); setAtlasColor(255, 255, 255, 255); }\n"),
  ("	drawText((app.winWidth / 2), 5, 18, TA_CENTER, colors.white, MISSIONS_TEXT, game.completedMissions, game.availableMissions);\n", "	drawText((app.winWidth / 2), 5, 18, TA_CENTER, colors.white, MISSIONS_TEXT, game.completedMissions, game.availableMissions);\n	if (show == SHOW_GALAXY) { drawText(15, 5, 18, TA_LEFT, colors.lightGrey, \"A: its missions     RB: the next one waiting\"); drawText(app.winWidth - 15, 5, 18, TA_RIGHT, colors.lightGrey, \"B: menu\"); }\n"))
s = (S / f).read_text(); i = s.index('static void handleMouse(void)\n{'); j = s.index('\n}\n', i) + 4; s = s[:i] + s[j:]; s = s.replace('static int          scrollingMap;\n', '').replace('static PointF       cameraMin, cameraMax;\n', ''); s = s.replace('#include "../system/input.h"\n', '#include "../system/input.h"\n#include "../system/draw.h"\n', 1) if '"../system/draw.h"' not in s else s; (S / f).write_text(s)
# challenges: moving picks one, A starts it
f = 'src/challenges/challengeHome.c'; body(f, 'static void doChallengeList(void)', '''	Mission *c; int i = 0, startIndex = page * CHALLENGES_PER_PAGE, end = startIndex + CHALLENGES_PER_PAGE;

	for (c = game.challengeMissionHead.next; c != NULL; c = c->next, i++) if (i >= startIndex && i < end && c->available && collision(app.uiMouse.x, app.uiMouse.y, 1, 1, c->rect.x, c->rect.y, c->rect.w, c->rect.h))
	{
		if (game.currentMission != c) { game.currentMission = c; updateChallengeMissionData(); start->enabled = 1; playSound(SND_GUI_CLICK); }
		if (app.mouse.button[SDL_BUTTON_LEFT]) { app.mouse.button[SDL_BUTTON_LEFT] = 0; playSound(SND_GUI_SELECT); startChallengeMission(); return; }
	}''')
do(f, ('			drawText(r.x + (r.w / 2), r.y + 28, 30, TA_CENTER, colors.white, "%d", i + 1);\n', '			if (show == SHOW_CHALLENGES && m->available && app.modalDialog.type == MD_NONE) padSpot(r);\n			if (fresh && m == game.currentMission) { padAt(r); fresh = 0; }\n			drawText(r.x + (r.w / 2), r.y + 28, 30, TA_CENTER, colors.white, "%d", i + 1);\n'), ('static int          show;\n', 'static int          show, fresh;\n'),
  ('	SDL_SetWindowGrab(app.window, 0);\n\n	autoSize', '	fresh = 1; for (m = game.challengeMissionHead.next; m != game.currentMission; m = m->next) page++;\n	page /= CHALLENGES_PER_PAGE; next->visible = page < maxPages - 1; prev->visible = page > 0;\n\n	SDL_SetWindowGrab(app.window, 0);\n\n	autoSize'))
do(f, ('	blit(planetTexture, planet.x, planet.y, 1);\n', '	setAtlasColor(255, 255, 255, 255);\n	blit(planetTexture, planet.x, planet.y, 1);\n'))
do('src/game/credits.c', ('app.controllerButton[CONTROL_BOOST])\n', 'app.controllerButton[CONTROL_BOOST] || app.mouse.button[SDL_BUTTON_LEFT])\n'))
P
sed -i 's|sprintf(dir, "%s/.local/share/tbftss", userHome);|sprintf(dir, "%s/.local", userHome); mkdir(dir, 0755); sprintf(dir, "%s/.local/share", userHome); mkdir(dir, 0755); sprintf(dir, "%s/.local/share/tbftss", userHome);|' src/plat/unix/unixInit.c
compile pandora '-DVERSION=1.5 -DREVISION=1 -DDATA_DIR="\"share\"" -DLOCALE_DIR="\"locale\""' "mixer image ttf" $(find src -name '*.c' ! -path '*/win32/*'); share data gfx music sound; licence LICENSE README.md
