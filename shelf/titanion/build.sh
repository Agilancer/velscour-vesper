# Titanion: D, drawn with old OpenGL (OLDGL)
. "$R/shelf/abagames/aba.sh"; src M-HT/titanion f286b876a9ae03a0bc7f0553aa9ac8c1dfc88a8c; ours; wide; G=sources/src/abagames/ttn; home $G/preference.d PREF_FILE_NAME; home $G/replay.d 'DIR ~ "/" ~ fileName'
swap $G/frame.d '        if (scene == Scene.IN_GAME) {
          frame.loadLastReplay();' '        if (scene == Scene.IN_GAME && !_isGameOver && !_paused) { _paused = true; pauseCnt = 0; }
        else if (scene == Scene.IN_GAME) {
          frame.loadLastReplay();'
swap $G/frame.d '          Letter.drawString("PAUSE", 290, 420, 7);' '          Letter.drawString("PAUSE", 290, 420, 7);
        Letter.drawString("A SHOT   B BEAM", 233, 350, 7); Letter.drawString("START GO ON   BACK GIVE UP", 190, 380, 6);'
swap $G/title.d '"PUSH SHOT BUTTON TO START"' '" A START   UP DOWN MODE  "'
OLDGL=1 aba titanion; mv images sounds "$O/"
