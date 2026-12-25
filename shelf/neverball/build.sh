# Neverball and Neverputt: one program in C, drawn with old OpenGL (shelf/oldgl.c). Its levels are made here, by its own mapc, from the maps they were drawn as. Pads: pads.c. No downloads from within the game, English only (no letters for the rest of the world: 5 MB of them)
src Neverball/neverball bdb570722895634f45d16930855ae907b8b3e2fd; cp "$R/shelf/neverball/pads.c" share/joy.c
swap ball/main.c '    int running = loop();' '    extern int joy_poll(void); int running = loop(); if (running && !joy_poll()) running = 0;'
F='-Ishare -Iball -Iputt -DNDEBUG -DENABLE_NLS=0 -DENABLE_FETCH=0 -std=gnu99 -Dread_line=ball_read_line'
sed -i -E 's/("width", +)[0-9]+/\11920/; s/("height", +)[0-9]+/\11080/; s/("aniso", +)[0-9]+/\10/; s/("reflection", +)[0-9]+/\10/; s/("online", +)[0-9]+/\10/; s/("player", +)""/\1"Player 1"/' share/config.c; [ "$(grep -cE '"(width", +1920|height", +1080|aniso", +0|reflection", +0|online", +0|player", +"Player 1)' share/config.c)" = 6 ]
# both games by name on both title pages; its words for a pad
swap ball/st_title.c '                    if (config_online())
                        gui_state(kd, _("Addons")' '                    gui_state(kd, "Neverputt", GUI_MED, TITLE_PUTT, 0);
                    if (config_online())
                        gui_state(kd, _("Addons")'
swap putt/st_all.c '                    gui_state(kd, gt_prefix("menu^Options"), GUI_MED, TITLE_CONF, 0);
                    gui_state(kd, gt_prefix("menu^Exit"),    GUI_MED, TITLE_EXIT, 0);' '                    gui_state(kd, "Neverball", GUI_MED, TITLE_BALL, 0);
                    gui_state(kd, gt_prefix("menu^Options"), GUI_MED, TITLE_CONF, 0);
                    gui_state(kd, gt_prefix("menu^Exit"),    GUI_MED, TITLE_EXIT, 0);'
swap putt/st_all.c '            return title_action(TITLE_EXIT);' '            return title_action(TITLE_BALL);'
sed -i 's/SDL_GetKeyName(k_\(exit\|restart\))/"START"/; s/SDL_GetKeyName(k_cam[123])/"X"/; s/SDL_GetKeyName(k_shot)/"-"/; s/"Move the mouse or joystick\\n"/"Move the left stick\\n"/; s/"or use keyboard arrows to\\n"/"or press the cross to\\n"/; s/"Left and right mouse buttons rotate the view\\n"/"LB, RB and the right stick rotate the view\\n"/; s/"Hold Shift for faster view rotation."/"LT and RT do so as well."/' ball/st_help.c; ! grep -n -i 'mouse b\|mouse or\|GetKeyName(k' ball/st_help.c
find data -name '*.map' -exec sed -i 's/Move the mouse to tilt the floor/Tilt the floor with the left stick/; s/Click to begin/Press A to begin/; s/Mouse buttons rotate the view\.\\Press Escape to pause or quit\./LB and RB rotate the view.\\START to pause or quit./; s/use the mouse buttons to keep/use LB and RB to keep/; s/Press 3 to stop the auto-rotation/Press X to stop the auto-rotation/; s/Use the mouse buttons to rotate/Use LB and RB to rotate/; s/Press 1 to return to/X again goes back to/' {} +; ! grep -rniE '"message".*(mouse|click|escape)' data --include='*.map'
cc -O2 $F -o mapc share/{vec3,base_image,solid_base,binary,log,base_config,common,fs_common,fs_png,fs_jpg,dir,array,list,mapclib,mapc,fs_stdio,zip}.c -l:libpng.a -l:libjpeg.a -l:libz.a -lm
echo "#define VERSION \"$(cat neverball-version.txt)\"" >share/version.h      # (its own script asks git)
export HOME=$W; find data -name '*.map' ! -name '*.autosave.map' -print0 | xargs -0 -P "$(nproc)" -I{} ./mapc {} data >"$W/maps.log" 2>&1 || { tail -5 "$W/maps.log"; false; }
[ "$(find data -name '*.sol' | wc -l)" -ge 430 ]
echo 'unsigned long FETCH_EVENT = (unsigned long) -1;' >>share/fetch_null.c
B=$(sed -n '/^BALL_OBJS := /,/[^\\]$/p' Makefile | grep -o '[a-z]*/[a-z0-9_]*\.o' | sed 's/o$/c/')
MORE="-l:libvorbisfile.a -l:libvorbis.a -l:libogg.a -l:libpng.a -l:libjpeg.a -l:libz.a" OLDGL=1 compile neverball "$F" ttf $B share/{solid_sim_sol,fs_stdio,zip,tilt_null,hmd_null,fetch_null}.c
tar -cf - --exclude='*.map' --exclude='data/lang' --exclude='wqy-microhei.ttc' --exclude='octocat' data | tar -xf - -C "$O"; sed -i '/octocat/d' "$O/data/"*.txt; licence LICENSE.md doc/authors.txt doc/legal/license-{GPL-2.0,GPL-3.0,DejaVu,miniz,libjpeg-turbo,vorbis,SDL2_ttf}.txt
