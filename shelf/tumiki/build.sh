# TUMIKI Fighters: D, drawn with old OpenGL (OLDGL)
. "$R/shelf/abagames/aba.sh"; src M-HT/TUMIKI_Fighters e05fc53ff16b2e61b0e486fba3407e87d7a95d9e; ours; G=sources/src/abagames/tf; home $G/prefmanager.d PREF_FILE
swap $G/gamemanager.d '      mainLoop.breakLoop();
      return;
    }' '      if (!backPrsd) { backPrsd = true; if (state == State.IN_GAME) startPause(); else if (state == State.TITLE) mainLoop.breakLoop(); else startTitle(); }
      return;
    }
    backPrsd = false;'; swap $G/gamemanager.d '  private bool pPrsd = true;' '  private bool pPrsd = true, backPrsd = true;'
swap $G/gamemanager.d '      LetterRender.drawString("PAUSE", 280, 220, 12, LetterRender.Direction.TO_RIGHT, -5);' '      LetterRender.drawString("PAUSE", 280, 220, 12, LetterRender.Direction.TO_RIGHT, -5);
    LetterRender.drawString("A SHOT   B HOLD: SLOW, PIECES PULLED IN", 130, 290, 6, LetterRender.Direction.TO_RIGHT, 3); LetterRender.drawString("START GO ON   BACK GIVE UP", 190, 320, 6, LetterRender.Direction.TO_RIGHT, 3);'
sed -i 's/"PUSH SHOT BUTTON TO START"/"PRESS A TO START"/' $G/attractmanager.d
swap $G/tumikiset.d 'TUMIKI_DIR_NAME = "tumiki"' 'TUMIKI_DIR_NAME = "toys"'; mv tumiki toys      # (the program has that name)
OLDGL=1 aba tumiki bulletml; mv sounds barrage enemy field stage toys "$O/"
