# SDL Sopwith: C on SDL 2, no files but one map. screen.c is the console's in place of its own screen, keys, touch and network; console.py makes the picture wide, smooth and for two, and its pages for a pad
src fragglet/sdl-sopwith 044d9e60c58ea11728ce47454f3135d4b1c25c2a; cp "$R/shelf/sopwith/screen.c" "$R/shelf/sopwith/screen.h" src/; python3 -I "$R/shelf/sopwith/console.py" src
printf '#define PACKAGE_NAME "sopwith"\n#define PACKAGE_VERSION "2.9.0"\n#define PACKAGE_STRING "SDL Sopwith 2.9.0"\n#define HISCORES_PATH ""\n#define HAVE_ISATTY 1\n' >src/config.h
swap src/sdl/pcsound.c '#define VOLUME            4000' '#define VOLUME            15000'      # (as loud as its neighbours on the shelf)
compile sopwith "-std=gnu11 -DHAVE_CONFIG_H -include $PWD/src/config.h -Isrc" "" $(ls src/*.c | grep -v 'touch_area\|swasynio\|tcpcomm') src/sdl/pcsound.c src/sdl/timer.c
mkdir -p "$O/share"; cp maps/tank_strike.sop "$O/share/"
licence COPYING.md AUTHORS
