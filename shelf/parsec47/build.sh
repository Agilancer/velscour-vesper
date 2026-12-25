# PARSEC47: D, drawn with old OpenGL (OLDGL)
. "$R/shelf/abagames/aba.sh"; src M-HT/parsec47 5ed5ed3be58f8f69e154d98e69938d56c6029f4f; ours; G=sources/src/abagames/p47; home $G/P47PrefManager.d PREF_FILE
swap $G/P47GameManager.d '      mainLoop.breakLoop();
      return;
    }
    switch' '      if (!backPrsd) { backPrsd = true; if (state == IN_GAME) startPause(); else if (state == TITLE) mainLoop.breakLoop(); else startTitle(); }
      return;
    }
    backPrsd = false;
    switch'; swap $G/P47GameManager.d '  private bool pPrsd = true;' '  private bool pPrsd = true, backPrsd = true;'
swap $G/P47GameManager.d '      LetterRender.drawString("PAUSE", 280, 220, 12, LetterRender.TO_RIGHT);' '      LetterRender.drawString("PAUSE", 280, 220, 12, LetterRender.TO_RIGHT);
    LetterRender.drawString(mode == ROLL ? "A SHOT   B SLOW, ROLL" : "A SHOT   B SLOW, LOCK", 205, 280, 6, LetterRender.TO_RIGHT); LetterRender.drawString("START GO ON   BACK GIVE UP", 205, 305, 6, LetterRender.TO_RIGHT);'
OLDGL=1 aba parsec47 bulletml; mv images sounds large largemove middle middlebackmove middlemove middlesub middlesub_lock morph morph_lock small small_lock smallmove smallsidemove "$O/"
