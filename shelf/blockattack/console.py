# What is changed in Block Attack for this console: python3 -I console.py <its source/code>
import os, re, sys
os.chdir(sys.argv[1])
def edit(f, *pairs):
    s = open(f, encoding='utf-8').read()
    for a, b in pairs:
        n = s.count(a)
        if n != 1: sys.exit(f'error: {f}: {n} times: {a[:90]}')
        s = s.replace(a, b)
    open(f, 'w', encoding='utf-8').write(s)
def cut(f, a, b, new=''):      # from a up to b, which stays
    s = open(f, encoding='utf-8').read(); i = s.index(a); j = s.index(b, i); open(f, 'w', encoding='utf-8').write(s[:i] + new + s[j:])
# no pointer, nowhere
for f in ('main.cpp', 'levelselect.cpp'):
    s = open(f, encoding='utf-8').read(); s, n = re.subn(r'\n\s*globalData\.mouse\.Draw\([^\n]*', '', s); assert n; open(f, 'w', encoding='utf-8').write(s)
# no words behind its name, no editors, no crash file
cut('main.cpp', '#ifdef __EMSCRIPTEN__\n#include <emscripten.h>', '#include <fstream>')
cut('main.cpp', '#include "editor/SagoTextureSelector.hpp"', '#include "menudef_themes.hpp"'); cut('main.cpp', '#include "SagoImGui.hpp"', '\n/****')
cut('main.cpp', 'void RunImGuiGameState(', 'void OpenScoresDisplay() {'); cut('main.cpp', '\t\telse if (editor) {', '\t\telse if (globalData.replayArgument.length())')
cut('main.cpp', '#ifdef __EMSCRIPTEN__\n//The browser build has no command line', '//Physfs 2.0.z', 'static void ParseArguments(int, char*[], globalConfig&) {}\n')
cut('main.cpp', 'static void writeStateFile(', '//Warning: the arguments to main')
edit('main.cpp', ('\t\twriteStateFile(argv[0], PHYSFS_getBaseDir());\n', ''), ('#ifndef __EMSCRIPTEN__\n\t\t//A closed browser tab', '#if 0\n\t\t//A closed browser tab'),
  ('globalData.player1name = defaultPlayerName();', 'globalData.player1name = _("Player 1");'),
  ('globalData.bFullscreen = (bool)configSettings->getInt("fullscreen");', 'globalData.bFullscreen = true;'), ('globalData.bFullscreen = false;', 'globalData.bFullscreen = true; globalData.alwaysSixteenNine = true;'),
  ('int rendererFlags = 0;', 'int rendererFlags = SDL_RENDERER_PRESENTVSYNC;'), ('setDefault("volume_sound", "24")', 'setDefault("volume_sound", "90")'), ('setDefault("volume_music", "20")', 'setDefault("volume_music", "48")'),
  ('\t\tstate.Draw(globalData.screen);\n\n\t\tSDL_Delay(1);', '\t\tstate.Draw(globalData.screen);\n\n\t\tvv_repeat();'),
  ('\tbExit.Draw(globalData.screen,SDL_GetTicks(), xsize-bExitOffset, ysize-bExitOffset, &globalData.logicalResize);', '\t(void)xsize; (void)ysize; if (theGame->isGameOver() && theGame->GetGameEndedAt()) vv_say(stageButtonStatus != SBdontShow ? "B: back" : "START: once more       B: back");'),
# the game itself: who holds what, the halt, once more, the next stage
  ('\tdrawBalls = true;\n\tpuzzleLoaded = false;\n\tbool bNearDeath', '\tvv_alone(gametype != Gametype::TwoPlayerVs && gametype != Gametype::TwoPlayerTimeTrial); Uint32 ended = 0;\n\tdrawBalls = true;\n\tpuzzleLoaded = false;\n\tbool bNearDeath'),
  ('\t\tif (!(globalData.highPriority)) {\n\t\t\tSDL_Delay(1);\n\t\t}\n\n\t\tDrawBackground', '\t\tvv_repeat(); if (!theGame.isGameOver()) ended = SDL_GetTicks();\n\t\tDrawBackground'),
  ('\t\t\t\t\tif ( event.cbutton.button == SDL_CONTROLLER_BUTTON_BACK ) {\n\t\t\t\t\t\tdone=1;\n\t\t\t\t\t\tDrawBackground(globalData.screen);\n\t\t\t\t\t}\n',
   '''					int b = event.cbutton.button; bool over = theGame.isGameOver(), begun = b == SDL_CONTROLLER_BUTTON_START || b == SDL_CONTROLLER_BUTTON_BACK;
					if (!over && begun) { if (vv_pause()) done = 1; a.tick = SDL_GetTicks(); continue; }
					if (over && SDL_GetTicks() - ended > 600) {      // (not at once: they may still be at it)
						bool won = theGame.GetIsWinner(), last = theGame.getLevel() >= (theGame.isPuzzleMode() ? PuzzleGetNumberOfPuzzles() : 50) - 1;
						if (stageButtonStatus == SBdontShow) { if (b == SDL_CONTROLLER_BUTTON_START) mustsetupgame = true; }
						else if (!last && ((won && (b == SDL_CONTROLLER_BUTTON_A || b == SDL_CONTROLLER_BUTTON_START)) || b == SDL_CONTROLLER_BUTTON_Y)) { nextLevel(theGame, SDL_GetTicks()); continue; }
						else if (b == SDL_CONTROLLER_BUTTON_A || b == SDL_CONTROLLER_BUTTON_START || b == SDL_CONTROLLER_BUTTON_X) { retryLevel(theGame, SDL_GetTicks()); continue; }
					}
					if (over && b == SDL_CONTROLLER_BUTTON_BACK) done = 1;
'''),
  ('\t\t\t\tif (event.type == SDL_CONTROLLERBUTTONDOWN) {\n', '\t\t\t\tif (GameControllerIsConnectionEvent(event)) { UnInitGameControllers(); InitGameControllers(); }\n\t\t\t\tif (event.type == SDL_CONTROLLERBUTTONDOWN) {\n'))
s = open('main.cpp', encoding='utf-8').read(); i = s.index('\t\t\t\tstd::string controldBoxText = std::string(_("Movement keys:"))', s.index('theGame2.infostringName = gametypeName;')); j = s.index('\t\t\t\ttheGame2.controldBoxText = controldBoxText;', i)
s = s[:i] + '\t\t\t\tstd::string controldBoxText = std::string("Move: stick or cross\\nSwitch: A or B\\n") + (theGame.isPuzzleMode() ? "Restart: LB or RB" : "Push line: LB or RB") + "\\nHalt: START";\n' + s[j:]; open('main.cpp', 'w', encoding='utf-8').write(s)
# a mouse that is not there says nothing
s = open('main.cpp', encoding='utf-8').read(); i = s.index('\t\t\t// If the mouse button is released, make bMouseUp equal true\n'); j = s.index('\t\t} //if !bScreenBocked;', i); open('main.cpp', 'w', encoding='utf-8').write(s[:i] + s[j:])
edit('levelselect.cpp', ('\t\tSDL_Delay(1);\n\t\tauto ticks', '\t\tvv_repeat();\n\t\tauto ticks'), ('\t\tSDL_RenderPresent(globalData.screen); //draws it all to the screen', '\t\tvv_say("A: play       B: back");\n\t\tSDL_RenderPresent(globalData.screen);'))
# pads: the stick is a cross (vv_repeat makes it one); alone, every pad is the first player's
edit('gamecontroller.cpp', ('if (event.type == SDL_CONTROLLERAXISMOTION  && event.caxis.axis == axis ) {', '(void)axis; (void)axis_mod; if (false) {'),
  ('static bool GameControllerExtSkipThisPlayer(int playerNumber, const SDL_Event& event) {\n', 'static bool alone; void vv_alone(bool on) { alone = on; }\nstatic bool GameControllerExtSkipThisPlayer(int playerNumber, const SDL_Event& event) {\n\tif (alone) return playerNumber != 1;\n'))
# its boards' words
edit('BlockGameSdl.hpp', ('setButtonFont(holder, buttonNext, _("Next"));', 'setButtonFont(holder, buttonNext, "A: Next");'), ('setButtonFont(holder, buttonSkip, _("Skip"));', 'setButtonFont(holder, buttonSkip, "Y: Skip");'),
  ('\t\t\tplayer_name.SetText(name);', '\t\t\tplayer_name.SetText(infostring.empty() ? name : " ");      // (the board that only explains is nobody\'s)'),
  ('\t\tif (puzzleMode && stageButtonStatus == SBpuzzleMode) {', '\t\tbuttonRetry.SetText(hasWonTheGame ? "X: Again" : "A: Again");\n\t\tif (puzzleMode && stageButtonStatus == SBpuzzleMode) {'))
# its pages
cut('menudef.cpp', '\tButton bPlayer1Keys, bPlayer2Keys;', '\tbPlayer1Name.setAction'); cut('menudef.cpp', '\tbPlayer1Keys.setAction', '\tpcm.addButton(&bPlayer1Name);'); cut('menudef.cpp', '\tpcm.addButton(&bPlayer1Keys);', '\tRunGameState(pcm);')
cut('menudef.cpp', 'static void ChangeKeysMenu(long', 'static void PlayerConfigMenu() {'); cut('menudef.cpp', 'class Button_changekey : public Button {', 'class Button_confirmVolume')
cut('menudef.cpp', 'class AlwaysSoftwareRenderButton', 'class BlockVariantButton'); cut('menudef.cpp', 'static void SetAlwaysSoftwareLabel', 'static void SetBlockVariationLabel'); cut('menudef.cpp', 'void SafeModeMenu() {', 'void MainMenu() {'); cut('menudef.cpp', 'static void runHelpModInfo() {', 'static void runHelpGamepad() {')
cut('menudef.cpp', 'static void runHelpAbout() {', 'static void runCredits() {'); cut('menudef.cpp', '\tButton bModInfo;', '\tButton bCredits;'); cut('menudef.cpp', '\tButton bAbout;', '\tRunGameState(m);')
edit('menudef.cpp', ('\tAlwaysSoftwareRenderButton bSoftware;\n', ''), ('\tFullscreenButton buttonFullscreen;\n', ''), ('\tSetAlwaysSoftwareLabel(&bSoftware);\n\tSetFullscreenLabel(&buttonFullscreen);\n', ''), ('\tcm.addButton(&bSoftware);\n\tcm.addButton(&buttonFullscreen);\n', ''),
  ('\tRunGameState(cm);', '\tRunGameState(cm);\n\tConfig::getInstance()->save();'), ('_("Player configuration") );\n\tbPlayerConfig', '"Players\' names");\n\tbPlayerConfig'), ('_("Player configuration"),true', '"Players\' names",true'),
  ('\t\treturn;    //must save if true\n\t}\n}\n\nstatic void buttonActionPlayer2Name', '\t\tConfig::getInstance()->setString("player1name", globalData.player1name);\n\t}\n}\n\nstatic void buttonActionPlayer2Name'),
  ('\t\treturn;    //must save if true\n\t}\n}\n\nstatic void buttonActionHighscores', '\t\tConfig::getInstance()->setString("player2name", globalData.player2name);\n\t}\n}\n\nstatic void buttonActionHighscores'),
  ('bTT.setLabel(_("Two player - time trial"));', 'bool two = own_pads() > 1; bTT.setLabel(two ? _("Two player - time trial") : "Time trial (with a second pad)");'), ('bVs.setLabel(_("Two player - vs"));', 'bVs.setLabel(two ? _("Two player - vs") : "Versus (with a second pad)");'))
edit('main.cpp', ('\t\t\tif (!gameShutdownProperly) {\n\t\t\t\tSafeModeMenu();\n\t\t\t}\n', ''))
edit('MenuSystem.cpp', ('void Menu::drawSelf(SDL_Renderer* target) {\n\tDrawBackground(target);', 'void Menu::drawSelf(SDL_Renderer* target) {\n\tDrawBackground(target); vv_say(isSubmenu ? "A: choose       B: back" : "A: choose");'))
edit('HelpCommon.cpp', ('\tbExit.Draw(target, SDL_GetTicks(), globalData.xsize-buttonOffset, globalData.ysize-buttonOffset, &globalData.logicalResize);', '\t(void)target; vv_say("B: back");'))
edit('HelpGamepadState.cpp', ('_("Only SDL2 compatible controllers are supported!\\nSupported controllers: ");', '"";'), ('i<GetSupportedControllerNames().size()', 'false'), ('_("Back (Menu)")', '"Halt"'))
edit('ScoresDisplay.cpp', ('setButtonFont(holder, backLabel, _("Back"));', 'setButtonFont(holder, backLabel, "Left");'), ('setButtonFont(holder, nextLabel, _("Next"));', 'setButtonFont(holder, nextLabel, "Right");'))
edit('ShowFileState.cpp', ('filenameField.SetText(fmt::format(fmt::runtime(_("Showing content of: {}")), filename));', 'filenameField.SetText("");'))
edit('DialogBox.cpp', ('_("Enter to accept")', '"START: keep it"'), ('_("Esc to cancel")', '"B: leave it"'), ('\tDrawBackground(globalData.screen);\n', '\tDrawBackground(globalData.screen); vv_say("A: write       X: rub out       Y: a space       LB, RB: move");\n'))
