# Torus Trooper: D, drawn with old OpenGL (OLDGL)
. "$R/shelf/abagames/aba.sh"; src M-HT/Torus_Trooper 39269318886571f0603d19482431630612add9cd; ours; wide; G=sources/src/abagames/tt; home $G/prefmanager.d PREF_FILE; home $G/replay.d 'dir ~ "/" ~ fileName'
swap $G/gamemanager.d '        if (state == inGameState) {
          startTitle();' '        if (state == inGameState && inGameState.pauseCnt <= 0 && !ship.isGameOver) inGameState.pauseCnt = 1; else
        if (state == inGameState) {
          startTitle();'
swap $G/gamemanager.d '      Letter.drawString("PAUSE", 240, 185, 17);' '      Letter.drawString("PAUSE", 240, 185, 17);
    if (pauseCnt > 0) { Letter.drawString("A SHOT   B HOLD: CHARGE", 180, 260, 7); Letter.drawString("START GO ON   BACK GIVE UP", 185, 290, 6); }'
OLDGL=1 aba torustrooper bulletml; mv images sounds barrage "$O/"
