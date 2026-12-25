# A7Xpg: D, drawn with old OpenGL (OLDGL)
. "$R/shelf/abagames/aba.sh"; src M-HT/a7xpg df72844f69fe519f9edc5d864ab7abffede11a89; ours; G=sources/src/abagames/a7xpg; home $G/A7xPrefManager.d PREF_FILE
swap sources/src/abagames/util/sdl/MainLoop.d '            if (event.key.keysym.sym == SDLK_ESCAPE) {
              done = 1;
            }' ''
swap sources/src/abagames/util/sdl/MainLoop.d '  public void loop() {' '  public void breakLoop() { done = 1; }
  private int done;
  public void loop() {'; sed -i 's/^    int done = 0;/    done = 0;/' sources/src/abagames/util/sdl/MainLoop.d
swap $G/A7xGameManager.d '  public override void move() {
' '  private bool backPrsd = true;
  public override void move() {
    if (input.keys[SDL_SCANCODE_ESCAPE] == SDL_PRESSED) { if (!backPrsd) { backPrsd = true; if (state == IN_GAME) startPause(); else if (state == TITLE) mainLoop.breakLoop(); else startTitle(); } return; } backPrsd = false;
'
swap $G/A7xGameManager.d '      LetterRender.drawString("PAUSE", 280, 220, 12);' '      LetterRender.drawString("PAUSE", 280, 220, 12);
    LetterRender.drawString("A BOOST", 290, 280, 6); LetterRender.drawString("START GO ON   BACK GIVE UP", 210, 305, 6);'
swap $G/A7xGameManager.d '"PUSH BUTTON TO START"' '"PRESS A TO START"'
OLDGL=1 aba a7xpg; mv images sounds "$O/"
