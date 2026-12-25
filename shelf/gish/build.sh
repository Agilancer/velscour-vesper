# FreeGish: C, drawn with old OpenGL (shelf/oldgl.c), its sound from OpenAL. Its songs may not be sold nor changed; in their place are those of C-Dogs SDL, which may. Pads: pads.c
src freegish/freegish a4538a8c8df1ceaa735206d0d2e55d9664c2134c; get "$W/dogs" cxong/cdogs-sdl 3b0d8f52bbd8d5942a8a48d21349c36174399d4b; cd "$W/src"
cp "$R/shelf/gish/pads.c" src/input/joystick.c
swap src/menu/menu.c 'void checkmenuitems(void)
  {
  int count,count2;' 'extern int pads_page;
void checkmenuitems(void)
  {
  int count,count2; pads_page=numofmenuitems==1 && !menuitem[0].label[0]?0:3;      // (in play there is one, unseen: START)'
swap src/game/config.c '  // the game reads control[0] before any presets are bound to players
  control[0] = keyboardpresets[0];' '  numjoystickpresets=4;      // (four pads, four players; nobody has to set anything up)
  for (count=0;count<4;count++)
    {
    static const int b[KEYALIAS_LENGTH]={-1,-1,-1,-1,2,0,3,1,8};
    memset(&joystickpresets[count],0,sizeof(joystickpresets[0])); sprintf(joystickpresets[count].name,"PAD %d",count+1); joystickpresets[count].joysticknum=count; joystickpresets[count].axis[0]=0; joystickpresets[count].axis[1]=1;
    for (count2=0;count2<16;count2++) joystickpresets[count].button[count2]=count2<KEYALIAS_LENGTH?b[count2]:-1;
    versus_is_joystick[count]=count+1; versus_presets[count]=count;
    }
  versus_numplayers=2;
  control[0] = joystickpresets[0];'
swap src/main.c '  if (SDL_BITSPERPIXEL(mode.format)==16)
    config.bitsperpixel=16;' '  config.bitsperpixel=windowinfo.bitsperpixel=32;'
swap src/main.c '  windowicon = SDL_LoadBMP("freegish.bmp");
  SDL_SetColorKey(windowicon, SDL_TRUE, SDL_MapRGB(windowicon->format, 255, 255, 255));
  SDL_SetWindowIcon(globalwindow, windowicon);' ''
swap src/main.c '  if(globalwindow == NULL)' '  if (globalwindow) SDL_GetWindowSize(globalwindow,&windowinfo.resolutionx,&windowinfo.resolutiony);
  if(globalwindow == NULL)'
swap src/input/mouse.c '  mouse.x=mouse.x*640/windowinfo.resolutionx;' '  buttons=0; mouse.x=mouse.y=-9999;      // (no mouse on a console)
  mouse.x=mouse.x*640/windowinfo.resolutionx;'
# its picture was made for 4:3 and pulled wide: now the game is seen as wide as the television is, and pages and signs stand in the middle, as they were drawn
swap src/video/text.c '  glFrustum(-1.0f,1.0f,-0.75f,0.75f,1.0f,1000.0f);' '  glFrustum(-WIDE,WIDE,-0.75f,0.75f,1.0f,1000.0f);'
sed -i 's/glVertex3f(-1\.0f,\(-\?\)0\.75f,-1\.0f)/glVertex3f(-WIDE,\10.75f,-1.0f)/; s/glVertex3f(1\.0f,\(-\?\)0\.75f,-1\.0f)/glVertex3f(WIDE,\10.75f,-1.0f)/; s/^    view\.zoomx=view\.zoom+0\.5f;/    view.zoomx=view.zoom*WIDE+0.5f;/; s/^    setuporthoviewport(0,0,640,480,view\.zoom,/    setuporthoviewport(0,0,640,480,view.zoom*WIDE,/' src/game/game.c; [ "$(grep -c WIDE src/game/game.c)" = 18 ]
swap src/config.h '#define PATH_MAX 256' '#define PATH_MAX 256
#endif
#define WIDE (0.75f*windowinfo.resolutionx/windowinfo.resolutiony)
#if 0'
swap src/game/render.c '  vec[0]/=10.0f;' '  vec[0]/=10.0f*WIDE;'
swap src/game/render.c '  count=(windowinfo.resolutiony>>1)+vec[1]*(windowinfo.resolutionx>>1);' '  count=(windowinfo.resolutiony>>1)+vec[1]*(windowinfo.resolutiony>>1)/0.75f;'
swap src/game/player.c '      if (numofmenuitems>3)
        {' '      if (!deleteplayer && player[playernum].name[0]==0) sprintf(player[playernum].name,"Tar ball %d",playernum+1);      // (no keyboard to name him with)
      if (numofmenuitems>3)
        {'
swap src/game/mainmenu.c 'void displaybackground(int texturenum)
  {' 'void displaybackground(int texturenum)
  {
  if (texturenum==660) { glMatrixMode(GL_PROJECTION); glLoadIdentity(); glFrustum(-1.0f,1.0f,-0.75f,0.75f,1.0f,1000.0f); glMatrixMode(GL_MODELVIEW); }      // (a level: all over the screen)
  else { int w=windowinfo.resolutiony*4/3; glScissor((windowinfo.resolutionx-w)/2,0,w,windowinfo.resolutiony); glEnable(GL_SCISSOR_TEST); }      // (a page: its picture is wider than what is to be seen of it)'
swap src/game/mainmenu.c '  drawbackground(texturenum+11,768,512,256,256,800,600);' '  drawbackground(texturenum+11,768,512,256,256,800,600); glDisable(GL_SCISSOR_TEST);'
sed -i 's/keyboard\[SCAN_Y\]/joystick[0].button[2]/' src/game/player.c
sed -i 's/^\( *\)storyscreen();/\1;      \/\/ (nobody has drawn its story yet: every page of it is an empty one)/' src/game/player.c
sed -i 's/"Press jump button to join"/"Press A. Player 1 last."/' src/game/english.h
sed -i "s/'\/s' key/\/s button/" src/game/english.h
swap src/game/options.c '    if (preset->key[keyalias_]!=SDL_SCANCODE_UNKNOWN)
        return(keyboardlabel[preset->key[keyalias_]]);' '    static char *own[KEYALIAS_LENGTH]={"<",">","v","^","X","A","Y","B","START"}; if (preset->joysticknum!=-1) return own[keyalias_];
    if (preset->key[keyalias_]!=SDL_SCANCODE_UNKNOWN)
        return(keyboardlabel[preset->key[keyalias_]]);'
sed -i 's/^    drawbackground(64[0-5],.*$//' src/game/game.c      # (a frame for a 4:3 screen)
sed -i 's/drawbackground(52[1-6],(320|TEXT_CENTER),48,192,192,640,480);/;/' src/game/gamemenu.c      # (pictures nobody has drawn yet: one violet dot each)
sed -i '0,/^#include "/s||#include "../game/custom.h"\n#include "|' src/game/gamemenu.c
swap src/game/gamemenu.c '      changelevelbypass:;' '      changelevelbypass:;
      if (!mappack.active && game.levelnum>7) { game.levelnum=1; menuitem[0].active=1; }      // (its story has seven levels so far)'
M=$W/dogs/music; mkdir "$W/songs"
while read -r to from; do cp "$M/$from.ogg" "$W/songs/$to.ogg"; { echo "$to.ogg:"; cat "$M/$from.txt" 2>/dev/null || cat "$M/$from.ogg.txt"; echo; } >>"$W/songs/License.txt"; done <<'S'
intro menu/metamorphosis2
versus victory/Party Sector
boss menu/Battle_2
sewer game/space_dimensions_8bit
cave game/red_doors2
hell end/The 9th Circle V2
egypt briefing/Futuristic_junk
church briefing/A Really Tense Moment FULL
S
openal
for i in src/video/text.c src/game/game.c src/game/render.c; do grep -q 'sdl/event.h' $i || sed -i '0,/^#include "/s||#include "../sdl/event.h"\n#include "|' $i; done
sed -i 's|Press P to continue|Press START|; s|Delete /s? (Y//N)|Delete /s? X yes, B no|' src/game/english.h
MORE="-l:libvorbisfile.a -l:libvorbis.a -l:libogg.a -l:libpng.a -l:libz.a" OLDGL=1 compile gish "-Isrc -I$W/al/include" "" $(cd src; find . -name '*.c' | sed 's|^\./|src/|' | sort)
mkdir -p "$O/datapacks/freegish"; (cd datapacks/freegish; cp -R $(ls | grep -v '^music$') "$O/datapacks/freegish/"); cp -R "$W/songs" "$O/datapacks/freegish/music"; licence License.txt COPYING.txt; cp "$W/songs/License.txt" "$O/licences/songs.txt"
