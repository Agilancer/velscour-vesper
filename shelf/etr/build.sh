# Extreme Tux Racer: C++ on SFML and old OpenGL. sfml.h and sfml.cpp stand in for the little of SFML it asks for; pads.inc has its pages gone about with a pad. (The fork its Android and Apple versions are made of: the same game, kept up)
src drodin/extremetuxracer 23dea63c4c09f41a8ce9f0fcfc5873ed4c434b93; get "$W/ft" libsdl-org/freetype e68b75d34dc591a3f8e86962af329e5f1588a7d5; mkdir -p "$W/inc/SFML" "$W/inc/GL"
for f in System Window Graphics Audio; do echo '#include "sfml.h"' >"$W/inc/SFML/$f.hpp"; done; cp "$R/shelf/etr/sfml.h" "$W/inc/"; cp "$R/shelf/etr/sfml.cpp" src/; echo '#include <SDL_opengl.h>' >"$W/inc/GL/gl.h"; : >"$W/inc/GL/glx.h"
cat >"$W/inc/GL/glu.h" <<'G'
#pragma once
#include <GL/gl.h>
#include <cmath>
static inline void gluPerspective(double fov, double aspect, double n, double f) { double t = std::tan(fov * M_PI / 360) * n; glFrustum(-t * aspect, t * aspect, -t, t, n, f); }
static inline const char *gluErrorString(unsigned) { return "?"; }
static inline void gluLookAt(double, double, double, double, double, double, double, double, double) {}      // (its workshop for figures: not here)
G
cd src; swap game_config.cpp '	param.config_dir = pwent->pw_dir;' '	param.config_dir = getenv("HOME") ? getenv("HOME") : pwent->pw_dir;'
swap game_config.cpp '	param.data_dir = ETR_DATA_DIR;
	param.data_dir += SEP;
	param.data_dir += "etr";' '	param.data_dir = "share";'
sed -i 's/param\.ice_cursor = true;/param.ice_cursor = false;/; s/param\.ice_cursor = SPIntN(\*line, "ice_cursor", 1) != 0;/param.ice_cursor = false;/; s/"fullscreen", true)/"fullscreen", true) || true/; s/"res_type", 0)/"res_type", 0) * 0/' game_config.cpp; [ "$(grep -c 'param.ice_cursor = false;' game_config.cpp)" = 3 ]
swap winsys.cpp '	scale = CalcScreenScale();' '	resolution = TScreenRes(window->getSize().x, window->getSize().y); scale = CalcScreenScale();'
swap winsys.cpp '	if (resolution.height < 768) return 0.78f;
	else return (resolution.height / 768.f);' '	return resolution.height / 768.f;'
python3 -I - <<'P'
import re
def put(f, *all):
    s = open(f, encoding='utf-8').read()
    for a, b in all:
        assert s.count(a) == 1, (f, s.count(a), a); s = s.replace(a, b)
    open(f, 'w', encoding='utf-8').write(s)
def cut(f, a, b, to=''):      # from a up to b
    s = open(f, encoding='utf-8').read(); assert s.count(a) == 1, (f, s.count(a), a); i = s.index(a); j = s.index(b, i); open(f, 'w', encoding='utf-8').write(s[:i] + to + s[j:])
cut('winsys.cpp', '	sf::Texture tex;', '}\n\n#ifdef ANDROID\nTScreenRes&')
# its pages, with a pad
cut('tux.cpp', '	GLUquadricObj *qobj', '}\n\nvoid CCharShape::DrawNodes', '''	static GLuint made[64]; int n = clamp(3, num_divisions, 63); if (!made[n]) {      // (a ball of so many slices, kept by the driver)
		made[n] = glGenLists(1); glNewList(made[n], GL_COMPILE); auto at = [n](int i, int j) { double a = M_PI * i / n, b = M_PI * j / n; float x = std::sin(a) * std::cos(b), y = std::sin(a) * std::sin(b), z = std::cos(a); glNormal3f(x, y, z); glVertex3f(x, y, z); };
		glBegin(GL_TRIANGLES); for (int i = 0; i < n; i++) for (int j = 0; j < 2 * n; j++) { if (i) { at(i, j); at(i + 1, j); at(i, j + 1); } if (i < n - 1) { at(i, j + 1); at(i + 1, j); at(i + 1, j + 1); } } glEnd(); glEndList(); }
	glCallList(made[n]);
''')
put('gui.h', ('class TWidget {\nprotected:', 'class TWidget {\npublic:'), ('class TTextField final : public TWidget {\n', 'class TTextField final : public TWidget {\npublic: void Turn(int way); void Along(int way); void Written(bool begins); private:\n'), ('class TUpDown final : public TWidget {\n', 'class TUpDown final : public TWidget {\npublic:\n'))
cut('gui.cpp', 'TWidget* KeyGUI(', 'TWidget* TextEnterGUI(', '#include "pads.inc"\n')
put('gui.cpp', ('bool TWidget::Click(', 'void SetFocus(TWidget* widget);\nbool TWidget::Click('))
put('game_type_select.cpp', ('		case sf::Keyboard::Escape:\n			State::manager.RequestQuit();', '		case sf::Keyboard::Escape:\n			State::manager.RequestEnterState(Regist);'), ('#include "winsys.h"', '#include "winsys.h"\n#include "regist.h"'))
put('winsys.cpp', ('	Score.SaveHighScore();\n	SaveMessages();', '	Char.FreeCharacterPreviews();\n	Score.SaveHighScore();\n	SaveMessages();'))
put('regist.cpp', ('	Char.FreeCharacterPreviews(); // From here on, character previews are no longer required\n', ''), ('			State::manager.RequestQuit();\n', ''))
put('race_select.cpp', ('void SetRaceConditions() {', '''static bool Turned() {      // (A on one of the five small pictures)
	for (TIconButton* b : {light, snow, wind, mirror}) if (b->focus) { b->SetValue(b->GetValue() + 1); return true; }
	if (!random_btn->focus) return false; mirror->SetValue(IRandom(0, 1)); light->SetValue(IRandom(0, 3)); snow->SetValue(IRandom(0, 3)); wind->SetValue(IRandom(0, 3)); return true;
}

void SetRaceConditions() {'''), ('				State::manager.RequestEnterState(GameTypeSelect);\n			else\n				SetRaceConditions();', '				State::manager.RequestEnterState(GameTypeSelect);\n			else if (Turned()) UpdateInfo();\n			else\n				SetRaceConditions();'), ('		case sf::Keyboard::U:', '		case sf::Keyboard::F1:\n			SetRaceConditions();\n			break;\n		case sf::Keyboard::U:'), ('	DrawGUI();\n\n	Winsys.SwapBuffers();', '	DrawGUI(); pads_say("Left, right: another slope     A: race     A on a small picture: another light, snow, wind     B: back");\n\n	Winsys.SwapBuffers();'))
put('newplayer.cpp', ('AddTextField(emptyString,', 'AddTextField("Player " + Int_StrN((int)Players.numPlayers()),'), ('			if (textbuttons[0]->focussed()) State', '			if (pads_write(textfield)) {} else if (textbuttons[0]->focussed()) State'), ('	DrawGUI();', '	DrawGUI(); pads_say(pads_letters() ? "Up, down: the letter     Right: one more     Left: one less     A: done" : "A on the name: write another     Left, right on the picture: another");'), ('			State::manager.RequestEnterState(Regist);\n			break;\n		case sf::Keyboard::Return:', '			if (!pads_write(pads_letters() ? textfield : nullptr)) State::manager.RequestEnterState(Regist);\n			break;\n		case sf::Keyboard::Return:'))
open('gui.h', 'a').write('\nvoid pads_say(const char* what); bool pads_write(TWidget* w), pads_letters(); inline const char* pads_list(const std::string& n) { return n == "default" ? "Slopes" : "More slopes"; }\n')
# the settings: how loud, in steps of five; no window sizes
s = open('config_screen.cpp').read(); s = s.replace('mus_vol->GetValue()', 'mus_vol->GetValue() * 5').replace('sound_vol->GetValue()', 'sound_vol->GetValue() * 5'); open('config_screen.cpp', 'w').write(s)
put('config_screen.cpp', ('0, 100, param.music_volume,', '0, 20, param.music_volume / 5,'), ('0, 100, param.sound_volume,', '0, 20, param.sound_volume / 5,'), ('		case sf::Keyboard::Escape:\n			State::manager.RequestEnterState(*State::manager.PreviousState());', '		case sf::Keyboard::Escape:\n			SetConfig();'),
    ('#ifdef MOBILE\n	fullscreen->SetVisible(false);\n	resolution->SetVisible(false);\n#endif', '	fullscreen->SetVisible(false); resolution->SetVisible(false); descriptions[0]->SetVisible(false); SetFocus(mus_vol);'), ('	FT.DrawString(columnAnchor, area.top + dd + 3, res_names[resolution->GetValue()]);\n', ''), ('	FT.DrawString(CENTER, AutoYPosN(68), Trans.Text(41));\n	FT.DrawString(CENTER, AutoYPosN(72), Trans.Text(42));\n', ''))
for f in ('race_select.cpp', 'score.cpp'):      # (its two lists of slopes by better names than their folders have)
    s = open(f).read(); s, n = re.subn(r'(courseGroupName->SetString\(|colMBackgr, )((?:Course\.currentCourseList|CourseList)->name)', r'\1pads_list(\2)', s); assert n == 2, (f, n); open(f, 'w').write(s)
# a race that is halted says what can be done
put('paused.cpp', ('		case sf::Keyboard::S:\n			Winsys.TakeScreenshot();\n			break;', '''		case sf::Keyboard::Escape:
			g_game.raceaborted = true; g_game.race_result = -1; State::manager.RequestEnterState(GameOver);
			break;
		case sf::Keyboard::R:
			State::manager.RequestEnterState(Intro);
			break;
		case sf::Keyboard::Up: case sf::Keyboard::Down: case sf::Keyboard::Left: case sf::Keyboard::Right:
			break;'''), ('	DrawHud(ctrl);\n', '''	DrawHud(ctrl);
	{ ScopedRenderMode rm(GUI); int w = 620 * Winsys.scale, x = (width - w) / 2; DrawFrameX(x, AutoYPosN(34), w, AutoYPosN(26), 4, colWhite, sf::Color(178, 178, 255), 0.6f); FT.SetColor(colDBlue); FT.AutoSizeN(7); FT.DrawString(CENTER, AutoYPosN(35), "Halted"); FT.AutoSizeN(4); FT.DrawString(CENTER, AutoYPosN(46), "A - go on      X - from the top again"); FT.DrawString(CENTER, AutoYPosN(52), "B - give this race up"); } ResetRenderMode();
'''), ('CPaused Paused;', '#include "game_over.h"\n#include "intro.h"\n#include "gui.h"\n#include "font.h"\nCPaused Paused;'))
# its words
s = open('translation.cpp', encoding='utf-8').read(); a = s.index('void CTranslation::LoadTranslations('); s = s[:a] + '''static const struct { int at; const char *says; } own[] = {{0, "Press any button to start"}, {43, "How to play"}, {57, "How to play"}, {65, "Press any button to go back"}, {44, "Left stick, or the cross - steer"}, {45, "RT, RB or up - push off, faster (only while you are slow)"}, {46, "LT, LB, B or down - brake"}, {47, "A - jump. Hold it for a higher one"},
	{48, "X, held in the air, with a direction - a trick"}, {49, "Y - look from somewhere else"}, {50, "START - halt; go on, begin again or give up"}, {51, "BACK - put me back on the slope"}, {52, ""}, {53, "Herring are points. Ice is fast, rock and grass are slow, and trees do not give way."}, {54, "In the air a push on the wings carries you further."}, {55, ""}, {56, ""}};
''' + s[a:].replace('	SetDefaultTranslations();\n	if (langidx == 0', '	SetDefaultTranslations(); struct Own { CTranslation *t; ~Own() { for (const auto &o : own) t->texts[o.at] = o.says; } } last{this};\n	if (langidx == 0', 1); assert 'struct Own' in s; open('translation.cpp', 'w', encoding='utf-8').write(s)
P
cp "$R/shelf/etr/pads.inc" .; rm -f ogl_test.cpp.bak
OLDGL=1 CPLUS=1 compile etr "-std=c++14 -I. -I$W/inc -I$W/ft/include -DVERSION_NAME=\"\\\"0.9\\\"\"" "mixer image ttf" *.cpp
cd ..; mkdir -p "$O/share"; cp -R data/* "$O/share/"; find "$O/share" -name Makefile.am -delete; licence COPYING AUTHORS data/music/readme; mv "$O/licences/readme" "$O/licences/music.txt"
