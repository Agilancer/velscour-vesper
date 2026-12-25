# Maelstrom: C++, SDL 3 told to our SDL 2 (shelf/pangea/SDL3 and more.h). No keyboard, mouse, touch, network, packs or Steam: its drawing class and its files are ours (screen.*, files.c), a cross picks on every page, the pads that are on are the players
src libsdl-org/Maelstrom 55d22d740f98e6caea3c6c03ced92a57c8cdd41a; M=$R/shelf/maelstrom; cp "$M/screen.h" screenlib/SDL_FrameBuf.h; cp "$M/screen.cpp" screenlib/SDL_FrameBuf.cpp; cp "$M/files.c" utils/files.c; rm -r mods game/mods.* screenlib/UIElementThumbstick.* Data/Steam Data/Icons Data/UI/mods.xml Data/UI/controls.xml Data/UI/dawn.xml
sed -i -e 's/event->key\.key\b/event->key.keysym.sym/' -e 's/event\.key\.key\b/event.key.keysym.sym/' -e 's/event->key\.mod\b/event->key.keysym.mod/' -e 's/\bkey->key\b/key->keysym.sym/' -e 's/\bkey->mod\b/key->keysym.mod/' -e 's/event->gbutton\.down/event->cbutton.state/' -e 's/event->gbutton\./event->cbutton./' -e 's/event->gaxis\./event->caxis./' game/*.cpp screenlib/UI*.cpp
python3 -I - . <<'P'
import sys, re; from pathlib import Path; S = Path(sys.argv[1])
def do(f, *l):
    p = S / f; s = p.read_text()
    for a, b in l: assert s.count(a) == 1, (f, a, s.count(a)); s = s.replace(a, b)
    p.write_text(s)
def cut(f, a, b, to=''): p = S / f; s = p.read_text(); assert s.count(a) == 1, (f, a); i = s.index(a); j = s.index(b, i); p.write_text(s[:i] + to + s[j:])
def lines(f, *l): p = S / f; t = p.read_text().split('\n'); n = [x for x in t if not any(a in x for a in l)]; assert len(t) - len(n) == len(l), (f, len(t) - len(n)); p.write_text('\n'.join(n))
# sound: our SDL asks for it itself
cut('maclib/Mac_Sound.cpp', 'static void SDLCALL FillAudio(', 'Sound:: Sound(', 'static SDL_AudioDeviceID out;\nstatic void SDLCALL FillAudio(void *s, Uint8 *to, int n) { Sound::FillAudioU8((Sound *)s, to, n); }\n\n')
cut('maclib/Mac_Sound.cpp', '	SDL_AudioSpec spec = {', '	/* Empty the channels', '	SDL_AudioSpec want = {}; want.freq = DSP_FREQUENCY; want.format = AUDIO_U8; want.channels = 1; want.samples = 256; want.callback = FillAudio; want.userdata = this; out = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);\n\n')
do('maclib/Mac_Sound.cpp', ('SDL_ResumeAudioStreamDevice(stream);', 'SDL_PauseAudioDevice(out, 0);'), ('SDL_DestroyAudioStream(stream);', 'if (out) SDL_CloseAudioDevice(out);')); lines('maclib/Mac_Sound.h', 'SDL_AudioStream* stream')
s = (S / 'maclib/Mac_FontServ.cpp').read_text(); s = re.sub(r'SDL_SetTextureBlendMode\(image, SDL_ComposeCustomBlendMode\(.*?\)\);', '', s, flags=re.S); (S / 'maclib/Mac_FontServ.cpp').write_text(s)
do('game/controls.cpp', ('PrefsVariable<int> gSoundLevel("SoundLevel", 4);', 'PrefsVariable<int> gSoundLevel("SoundLevel", 6);'))
# start
do('game/main.cpp', ('#define SDL_MAIN_USE_CALLBACKS 1\n', ''), ('#include <SDL3/SDL_main.h>\n', '')); cut('game/main.cpp', '	if (event->type == SDL_EVENT_RESTART_INITIALIZATION) {', '	if (event->type == SDL_EVENT_QUIT) {', '	PadsComeAndGo(event);\n\n')
do('game/init.cpp', ('surface->format != SDL_PIXELFORMAT_RGBA32', 'surface->format->format != SDL_PIXELFORMAT_RGBA32')); cut('game/init.cpp', '	/* Load the Maelstrom icon */', '	/* Initialize the screen */'); cut('game/init.cpp', '	if (LoadCursor(&cursor)) {', '	/* Load the Font Server'); cut('game/init.cpp', 'static bool LoadIcon(', 'static void ShowLoadingPanel(int stage)'); lines('game/init.cpp', 'SDL_Surface *cursor = nullptr;')
do('game/MaelstromUI.cpp', ('#include "mods.h"\n', ''), ('	if (IsPhone()) {\n', '	if (true) {\n'), (''' else if (SDL_strcasecmp(delegate, "ModsDialog") == 0) {
		return new ModsDialogDelegate(panel);
	}''', ''))
do('game/MaelstromUI.cpp', ('#include "../screenlib/UIElementThumbstick.h"\n', ''), ('''	} else if (SDL_strcasecmp(type, "Thumbstick") == 0) {
		element = new UIElementThumbstick(parent, name, new UIDrawEngine());
''', ''))
cut('game/netplay.cpp', '	SDL_PropertiesID props = ', '	gSocket = NET_CreateDatagramSocket('); do('game/netplay.cpp', ('NET_CreateDatagramSocket(NULL, port, props)', 'NET_CreateDatagramSocket(NULL, port, 0)')); lines('game/netplay.cpp', 'SDL_DestroyProperties(props);')
cut('game/replay.cpp', '		void *file_data = ', '		if (!result) {', '		result = false;\n')
# the game is always seen whole; no fingers
s = (S / 'Data/UI/game.xml').read_text(); (S / 'Data/UI/game.xml').write_text(s[:s.index('		<!-- Touch controls -->')] + '	</Elements>\n</Panel>\n')
cut('game/game.cpp', 'void\nGamePanelDelegate::UpdateZoom()', '/* ----------------------------------------------------------------- */\n/* -- Draw the status display */', 'void GamePanelDelegate::UpdateZoom() { gZoomGame = 0; }\nvoid GamePanelDelegate::StopZoomUI() {}\nvoid GamePanelDelegate::ToggleZoomGame() {}\nvoid GamePanelDelegate::StartZoomedDrawing() {}\nvoid GamePanelDelegate::StopZoomedDrawing() {}\n\n')
cut('game/game.cpp', 'bool SDLCALL\nGamePanelDelegate::EventWatch(', 'void\nGamePanelDelegate::ShowTouchControls()'); lines('game/game.cpp', 'SDL_AddEventWatch(EventWatch, this);', 'SDL_RemoveEventWatch(EventWatch, this);'); cut('game/game.cpp', '	if (m_texture) {\n		SDL_DestroyTexture(m_texture);', '}\n\n/* ----------------------------------------------------------------- */\n/* -- Convert from sprite')
do('game/game.cpp', ('SDL_strlcpy(label, "Paused", sizeof(label));', 'SDL_strlcpy(label, "Paused.   START: go on   BACK: give up", sizeof(label));'))
# pads: a pad that is there or comes is opened once; START and BACK are anybody's, and BACK gives up only what stands still (or is only watched)
cut('game/controls.cpp', 'static bool SDLCALL GamepadEventWatch(', 'void QuitPlayerControls(void)', '''void PadsComeAndGo(SDL_Event *event)
{
	if (event->type == SDL_EVENT_GAMEPAD_ADDED) {
		for (unsigned int i = 0; i < gamepads.length(); ++i) if (gamepads[i].id == event->gdevice.which) return;
		OpenGamepad(event->gdevice.which); gGameInfo.SetPauseReason(PAUSE_CONTROLLER, false);
	} else if (event->type == SDL_EVENT_GAMEPAD_REMOVED) {
		CloseGamepad(event->gdevice.which); gGameInfo.SetPauseReason(PAUSE_CONTROLLER, true);
	}
}

void InitPlayerControls(void) {}

'''); lines('game/controls.cpp', 'SDL_RemoveEventWatch(GamepadEventWatch, nullptr);'); (S / 'game/controls.h').open('a').write('\nextern void PadsComeAndGo(SDL_Event *event);\n')
do('game/controls.cpp', ('''		case SDL_EVENT_GAMEPAD_BUTTON_UP:
			player = GetJoystickPlayer(''', '''		case SDL_EVENT_GAMEPAD_BUTTON_UP:
			if (event->cbutton.button == SDL_GAMEPAD_BUTTON_START || event->cbutton.button == SDL_GAMEPAD_BUTTON_BACK || (gReplay.IsPlaying() && event->cbutton.button == SDL_GAMEPAD_BUTTON_EAST)) {
				if (event->type == SDL_EVENT_GAMEPAD_BUTTON_UP) break;
				if (event->cbutton.button == SDL_GAMEPAD_BUTTON_START) gGameInfo.TogglePauseRequest();
				else if ((gPaused & STATE_PAUSE) || gReplay.IsPlaying()) gGameInfo.SetLocalState(STATE_ABORT, true);
				break;
			}
			player = GetJoystickPlayer('''))
# every page: the cross
do('screenlib/UIManager.cpp', ('	// In case it\'s not called any other time...\n	Poll();\n', '	// In case it\'s not called any other time...\n	Poll();\n	if (PadOnPage(this, event)) return true;\n'), ('	m_screen->Update();\n', '	PageMark(this, m_screen);\n	m_screen->Update();\n'), ('static void\nhash_nuke_string(', 'bool PadOnPage(UIManager *u, const SDL_Event &e);\nvoid PageMark(UIManager *u, FrameBuf *s);\n\nstatic void\nhash_nuke_string('))
# the title: large buttons beside the high scores, each of which can be watched again
p = S / 'Data/UI/main.xml'; s = p.read_text(); a = s.index('		<!-- Desktop form factor UI -->'); b = s.index('		<!-- Mobile form factor UI -->'); s = s[:a] + s[b:]; a = s.index('				<!-- Instructions -->'); b = s.index('				<!-- Version -->'); t = ''; at = ''
for name, words, do_, snd in (('PlayButton', 'Play', 'play', 114), ('MultiplayerButton', 'Two or three players', 'multiplayer', 114), ('CheatButton', 'Start further in', 'cheat', 124), ('ZapButton', 'Zap the high scores', 'show_zap', 107), ('AboutButton', 'About Maelstrom', 'show_about_story', 122), ('QuitButton', 'Leave', 'quit', 106)):
    t += f'				<Button name="{name}" template="LargeMenuButton" text="{words}" action="{do_}" clickSound="{snd}">\n					<Size w="240" h="29"/>\n					' + (f'<Anchor anchorFrom="TOP" anchorTo="BOTTOM" anchor="{at}" y="5"/>' if at else '<Anchor anchorFrom="TOPLEFT" anchorTo="TOPRIGHT" anchor="vdivider" x="8" y="8"/>') + '\n				</Button>\n'; at = name
s = s[:a] + t + '\n' + s[b:]; a = s.index('				<!-- Mods -->'); b = s.index('			</Elements>', a); s = s[:a] + '				<Label template="SmallYellow" text="For kids:">\n					<Anchor anchorFrom="RIGHT" anchorTo="LEFT" anchor="KidMode" x="-6"/>\n				</Label>\n' + s[b:]; p.write_text(s)
do('game/main.cpp', ('	for (int index = 0; index < NUM_SCORES; index++) {\n		Uint8 R, G, B;\n', '	for (int index = 0; index < NUM_SCORES; index++) {\n		Uint8 R, G, B;\n		SDL_snprintf(name, sizeof(name), "play_%d", index); if ((label = m_panel->GetElement<UIElement>(name))) label->SetDisabled(!hScores[index].file);\n'), ('			label->SetText(text);\n		} else {\n			label->SetText("0");\n		}\n', '			label->SetText(text);\n		} else {\n			label->SetText("0");\n		}\n		if ((label = m_panel->GetElement<UIElement>("play_last"))) label->SetDisabled(!gReplay.GetFinalScore());\n'), ('		dialog->SetDialogInitHandler(CheatDialogInit);\n', '')); cut('game/main.cpp', 'static void CheatDialogInit(', 'static void CheatDialogDone(')
do('Data/UI/continue.xml', ('text="Cancel" default="true"', 'text="Cancel"'), ('text="Do it!" id="1"', 'text="Do it!" default="true" id="1"'))
# several players: the first pads that are on, in their order
s = (S / 'Data/UI/lobby.xml').read_text(); s = s.replace('text="Multiplayer Setup"', 'text="Two or three players, a pad each"').replace('<DialogRadioGroup name="hostOrJoin" bindValue="Network.HostOrJoin">', '<DialogRadioGroup name="hostOrJoin" show="false">').replace('text="PvE"', 'text="Together"').replace('text="PvP"', 'text="Against each other"').replace('text="Do it!"', 'text="Play"').replace('<Size w="466" h="254"/>', '<Size w="466" h="286"/>').replace('x="18" y="-13"/>', 'x="18" y="-47"/>'); a = s.index('		<DialogContainer name="control_dropdown"'); b = s.index('		<DialogButton name="playButton"'); s = s[:a] + s[b:]; n = s.count('<RoundedButton name="control">'); assert n == 3; s = s.replace('<RoundedButton name="control">', '<Area name="control">').replace('</RoundedButton>', '</Area>'); (S / 'Data/UI/lobby.xml').write_text(s)
cut('game/lobby.cpp', 'class SelectControlCallback', 'LobbyDialogDelegate::LobbyDialogDelegate('); cut('game/lobby.cpp', '		UIElement *controlButton = m_gameInfoPlayers[i]', '	}\n\n	return true;'); cut('game/lobby.cpp', '		// Set up the controls for this game\n', '	} else if (state == STATE_LISTING) {', '		Pads();\n'); cut('game/lobby.cpp', '		// Save the control preferences\n', '		prefs->Save();')
do('game/lobby.cpp', ('		m_game.UpdateUI();\n	}\n	return UIDialogDelegate', '		if (m_state == STATE_HOSTING) { Pads(); UpdateUI(); }\n		m_game.UpdateUI();\n	}\n	return UIDialogDelegate'), ('void\nLobbyDialogDelegate::SetState(', 'void LobbyDialogDelegate::Pads() { static const Uint8 pad[MAX_PLAYERS] = { CONTROL_JOYSTICK1, CONTROL_JOYSTICK2, CONTROL_JOYSTICK3 }; for (int i = 0; i < MAX_PLAYERS; ++i) m_game.SetPlayerSlot(i, NULL, i < (int)GetNumGamepads() ? pad[i] : CONTROL_NONE); }\n\nvoid\nLobbyDialogDelegate::SetState('))
s = (S / 'game/lobby.h').read_text(); i = s.index('void UpdateUI();'); (S / 'game/lobby.h').write_text(s[:i] + 'void Pads();\n	' + s[i:])
cut('game/gameinfo.cpp', 'static const char *GetGamepadName(int index)', 'void\nGameInfo::UpdateUI(GameInfoPlayer *player)', 'static const char *GetGamepadName(int i) { static const char *const n[] = { "The first pad", "The second pad", "The third pad" }; return n[i]; }\n\n'); do('game/gameinfo.cpp', ('desc = "Ship disabled";', 'desc = "Switch on another pad";'))
# a name for the high scores: up and down change the letter
do('Data/UI/gameover.xml', ('<Panel enterSound="113" ', '<Panel enterSound="113" cursor="false" '), ('		<Label name="name" bindText', '		<Label name="how" template="SmallYellow" text="Up, down: the letter     A: one more     B: one less     START: done">\n			<Anchor anchorFrom="TOP" anchorTo="CENTER" y="60"/>\n		</Label>\n		<Label name="name" bindText'))
cut('game/gameover.cpp', 'bool GameOverPanelDelegate::HandleEvent(', 'void GameOverPanelDelegate::BeginEnterName()', '''void GameOverPanelDelegate::Letter()
{
	static const char L[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.!?-"; const int n = sizeof L - 1;
	if (!m_handleSize) { m_handle[0] = turn > 0 ? L[n - 1] : ' '; m_handle[1] = 0; m_handleSize = 1; } char *c = &m_handle[m_handleSize - 1]; const char *at = SDL_strchr(L, *c); *c = L[((at ? at - L : 0) + turn + n) % n]; m_handleLabel->SetText(m_handle); sound->PlaySound(gShotSound, 1);
}

bool GameOverPanelDelegate::HandleEvent(const SDL_Event &event)
{
	if (!m_handleLabel || m_state != STATE_ENTERING_NAME) return false;
	if (event.type == SDL_EVENT_GAMEPAD_BUTTON_UP) { turn = 0; return true; } if (event.type != SDL_EVENT_GAMEPAD_BUTTON_DOWN) return false;
	switch (event.cbutton.button) {
	case SDL_GAMEPAD_BUTTON_DPAD_UP: case SDL_GAMEPAD_BUTTON_DPAD_DOWN: turn = event.cbutton.button == SDL_GAMEPAD_BUTTON_DPAD_UP ? 1 : -1; next = SDL_GetTicks() + 400; Letter(); return true;
	case SDL_GAMEPAD_BUTTON_SOUTH: case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: if (m_handleSize < MAX_NAMELEN) { m_handle[m_handleSize] = m_handleSize && m_handle[m_handleSize - 1] != ' ' ? 'a' : 'A'; m_handle[++m_handleSize] = 0; sound->PlaySound(gShotSound, 5); } else sound->PlaySound(gBonk, 5); break;
	case SDL_GAMEPAD_BUTTON_EAST: case SDL_GAMEPAD_BUTTON_WEST: case SDL_GAMEPAD_BUTTON_DPAD_LEFT: if (m_handleSize) { m_handle[--m_handleSize] = 0; sound->PlaySound(gExplosionSound, 5); } break;
	case SDL_GAMEPAD_BUTTON_START: if (!m_handleSize) { m_handle[0] = '-'; m_handle[1] = 0; } FinishEnterName(); return true;
	default: return true;
	}
	m_handleLabel->SetText(m_handle); return true;
}

''')
do('game/gameover.cpp', ('#include "gameover.h"\n', '#include "gameover.h"\n\nstatic int turn; static Uint64 next;      // a letter held\n'), ("		// Wait until we're done\n", '		if (turn && SDL_GetTicks() >= next) { next = SDL_GetTicks() + 90; Letter(); }\n'), ('	m_handleSize = (int)SDL_strlen(m_handle);\n', '	m_handleSize = (int)SDL_strlen(m_handle); if (!m_handleSize) { SDL_strlcpy(m_handle, "A", sizeof(m_handle)); m_handleSize = 1; m_handleLabel->SetText(m_handle); } turn = 0;\n	if ((label = m_panel->GetElement<UIElement>("how"))) label->Show();\n')); do('game/gameover.h', ('	void HandleShown();', '	void Letter();\n	void HandleShown();'))
P
swap utils/rapidxml.h 'extern inline void * operator new (size_t, void * p) throw() { return p ; }' '#include <new>'
compile maelstrom "-include $M/more.h -I$M -I$R/shelf/pangea -std=gnu++20" image $(ls game/*.cpp screenlib/*.cpp) maclib/Mac_FontServ.cpp maclib/Mac_Sound.cpp utils/*.cpp utils/*.c miniz/miniz.c; cp -r Data "$O/"; licence COPYING CREDITS
