# rRootage: C and C++, drawn with old OpenGL (OLDGL)
. "$R/shelf/abagames/aba.sh"; src M-HT/rrootage b6218b31f18470bf07c8d0ddf9021e0aa30784e5; cgame rr.c
# to the edges of the screen: the same height, its boards at the sides grown
swap src/screen.c '#define SCREEN_WIDTH 640' '#define SCREEN_WIDTH 854'
swap src/screen.c '  glOrtho(0, 640, 480, 0, -1, 1);' '  glOrtho(-107, 747, 480, 0, -1, 1);'
swap src/screen.c '  drawBoard(0, 0, 160, 480);
  drawBoard(480, 0, 160, 480);' '  drawBoard(-108, 0, 268, 480);
  drawBoard(480, 0, 268, 480);'
swap src/attractmanager.c '    drawString(psChr, 252, LAYER_HEIGHT/3, 20, 0, 200, 200, 180);
  }' '    drawString(psChr, 252, LAYER_HEIGHT/3, 20, 0, 200, 200, 180);
  }
  { static char *what[] = {"A LASER   B BOMB", "A LASER   B ROLL", "A LASER   B COLOUR", "A LASER   B REFLECT"}; int l = strlen(what[mode]);
    drawString(what[mode], 320 - (l-1)*7*1.7f/2, 230, 7, 0, 200, 200, 180); drawString("START GO ON   BACK GIVE UP", 215, 262, 5, 0, 200, 200, 180); }'
swap src/attractmanager.c '  drawString(mdChr[mode], mdChrX[mode], 455, 12, 0, 150, 150, 200);' '  drawString(mdChr[mode], mdChrX[mode], 455, 12, 0, 150, 150, 200); drawString("A START", 560, 430, 6, 0, 150, 150, 200); drawString("B MODE", 560, 452, 6, 0, 150, 150, 200);'
OLDGL=1 aba rrootage bulletml; mv images sounds morph morph_heavy normal psy reversible simple "$O/"
