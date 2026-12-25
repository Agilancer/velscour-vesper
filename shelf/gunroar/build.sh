# Gunroar: D, drawn with old OpenGL (OLDGL). It had a mode for a mouse: that one is out; two can play its double play, a ship each
. "$R/shelf/abagames/aba.sh"; src M-HT/gunroar e96376285c2d733a878ae9d2134a4e5080d3e973; ours; G=sources/src/abagames/gr; U=sources/src/abagames/util/sdl
home $G/prefmanager.d PREF_FILE; home $G/replay.d 'dir ~ "/" ~ fileName'
swap $G/gamemanager.d '  static int GAME_MODE_NUM = 4;' '  static int GAME_MODE_NUM = 3;'
swap $U/twinstick.d '    if (stick) {
      state.left.x = adjustAxis(SDL_JoystickGetAxis(stick, 0));
      state.left.y = -adjustAxis(SDL_JoystickGetAxis(stick, 1));' '    {
      state.left.x = adjustAxis(aba_axis(0, 0)); state.left.y = -adjustAxis(aba_axis(0, 1)); if (aba_held(0, 11)) state.left.y = 1; if (aba_held(0, 12)) state.left.y = -1; if (aba_held(0, 13)) state.left.x = -1; if (aba_held(0, 14)) state.left.x = 1;'
python3 -I - $U/twinstick.d <<'P'
import sys; f = sys.argv[1]; s = open(f).read(); a = s.index('        int rx = 0;\n        if (enableAxis5)'); b = s.index('      }\n      if (rx == 0 && ry == 0)', a)
s = s[:a] + '        int rx = aba_axis(0, 2), ry = aba_axis(0, 3); if (two && (aba_axis(1, 0) || aba_axis(1, 1) || aba_held(1, 11) || aba_held(1, 12) || aba_held(1, 13) || aba_held(1, 14))) { rx = aba_held(1, 14) ? 32767 : aba_held(1, 13) ? -32767 : aba_axis(1, 0); ry = aba_held(1, 12) ? 32767 : aba_held(1, 11) ? -32767 : aba_axis(1, 1); }\n' + s[b:]
a = '    } else {\n      state.left.x = state.left.y = state.right.x = state.right.y = 0;\n    }\n'; assert s.count(a) == 1; s = s.replace(a, '    }\n')
a = '  bool enableAxis5 = false;\n'; assert s.count(a) == 1; s = s.replace(a, a + '  static bool two = false;      // (the right stick is the second ship: another pad may have it)\n').replace('private import bindbc.sdl;', 'private import bindbc.sdl;\nprivate import own;', 1); a = s.index('    } else {\n      if (keys[SDL_SCANCODE_D]'); b = s.index('    return state;', a); s = s[:a] + '    }\n' + s[b:]; open(f, 'w').write(s)
P
swap $G/gamemanager.d '    _replayData.seed = rand.nextInt32();' '    TwinStick.two = _gameMode == GameMode.DOUBLE_PLAY; _replayData.seed = rand.nextInt32();'
# BACK stops the game first, and gives it up only then
swap $G/gamemanager.d '        if (state == inGameState) {
          startTitle();' '        if (state == inGameState) {
          if (inGameState.pauseCnt <= 0 && !inGameState.isGameOver) inGameState.pauseCnt = 1; else
          startTitle();'
swap $G/gamemanager.d '      Letter.drawString("PAUSE", 265, 210, 12);' '      Letter.drawString("PAUSE", 265, 210, 12);
    if (pauseCnt > 0) { Letter.drawString(_gameMode == GameMode.NORMAL ? "A GUNS   B LANCE" : _gameMode == GameMode.TWIN_STICK ? "LEFT STICK SAILS   RIGHT STICK FIRES" : "A STICK FOR EACH SHIP   OR A PAD", _gameMode == GameMode.NORMAL ? 240 : 145, 300, 5); Letter.drawString("START GO ON   BACK GIVE UP", 195, 330, 5); }'
swap $G/title.d '    Letter.drawString(InGameState.gameModeText[gameMode], 3, 400, 5);' '    Letter.drawString(InGameState.gameModeText[gameMode], 3, 400, 5); Letter.drawString("A START   UP DOWN MODE", 3, 440, 4);'
OLDGL=1 aba gunroar; mv images sounds "$O/"
