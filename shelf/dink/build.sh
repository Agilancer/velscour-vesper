# Dink Smallwood: GNU FreeDink (C++ on SDL 2) with the game itself, whose maker gave it away; what of its sound was not his to give has been made anew by FreeDink's people. Its own drawing in software: 640 x 480, made larger by the graphics chip.
# Out: its OpenGL way, fontconfig, other languages. Its music is played here once, by a free orchestra, and goes along as recordings (midi.c)
N=http://archive.ubuntu.com/ubuntu/pool/universe/f; D=https://deb.debian.org/debian/pool/main/f
fetch freedink_109.6.orig.tar.gz 5e0b35ac8f46d7bb87e656efd5f9c7c2ac1a6c519a908fc5b581e52657981002 $D/freedink/freedink_109.6.orig.tar.gz $N/freedink/freedink_109.6.orig.tar.gz https://ftp.gnu.org/gnu/freedink/freedink-109.6.tar.gz
fetch freedink-data_1.08.20190120.orig.tar.gz 715f44773b05b73a9ec9b62b0e152f3f281be1a1512fbaaa386176da94cffb9d $D/freedink-data/freedink-data_1.08.20190120.orig.tar.gz $N/freedink-data/freedink-data_1.08.20190120.orig.tar.gz https://ftp.gnu.org/gnu/freedink/freedink-data-1.08.20190120.tar.gz
F=https://raw.githubusercontent.com/musescore/MuseScore/45924076871483cb96b859cc374c5fbdbf76ba53/share/sound
fetch FluidR3Mono_GM.sf3 cfcd66d89e8386823400eca64934b14fbea7bf48ba1f00d21189af1262794ec2 $F/FluidR3Mono_GM.sf3; fetch FluidR3Mono_License.md 09926f9451f751408abd65162c99343f840234d2a708584808fd46427633063f $F/FluidR3Mono_License.md
get "$W/tsf" schellingb/TinySoundFont a3621a19c6504885cd9583e6e26c35bc954fc8ec; get "$W/stb" nothings/stb 904aa67e1e2d1dec92959df63e700b166d5c1022
mkdir -p "$W/src" "$W/data"; tar -xzf "$W/freedink_109.6.orig.tar.gz" -C "$W/src" --strip-components=1 --no-same-owner; tar -xzf "$W/freedink-data_1.08.20190120.orig.tar.gz" -C "$W/data" --strip-components=1 --no-same-owner; cd "$W/src/src"
cat >"$W/config.h" <<'C'
#pragma once
#define PACKAGE "freedink"
#define PACKAGE_NAME "Dink Smallwood"
#define PACKAGE_STRING "Dink Smallwood"
#define PACKAGE_BUGREPORT "its makers"
#define VERSION "109.6"
#define LOCALEDIR "share/locale"
#define BUILD_DATA_DIR "share"
#define ENABLE_NLS 0
#define _GL_ATTRIBUTE_PURE
#define _GL_ATTRIBUTE_CONST
#define _GL_ATTRIBUTE_MALLOC
#define _GL_ATTRIBUTE_DEPRECATED
#define _GL_CONFIG_H_INCLUDED 1
#define _GL_INLINE static inline
#define _GL_INLINE_HEADER_BEGIN
#define _GL_INLINE_HEADER_END
#include <locale.h>
#include <stdlib.h>
C
swap gfx.cpp '#include "IOGfxDisplayGL2.h"' ''; swap gfx.cpp '	if (dinkgl)
		g_display = new IOGfxDisplayGL2(GFX_RES_W, GFX_RES_H, truecolor,
									   windowed ? SDL_WINDOW_RESIZABLE : SDL_WINDOW_FULLSCREEN_DESKTOP);
	else
' ''
sed -i 's/^  char \*familyname =/  const char *familyname =/; s/^  char \*stylename =/  const char *stylename =/' gfx_fonts.cpp; swap input.cpp 'SDL_SetHint(SDL_HINT_ANDROID_SEPARATE_MOUSE_AND_TOUCH, "0");' ''
swap input.cpp '  SDL_JoystickEventState(SDL_IGNORE);' ''; swap brain_mouse.cpp 'void run_through_mouse_list(' '#include "to_button.h"
void run_through_mouse_list('; swap brain_mouse.cpp '	int diag = 0;' '	if (to_button(h)) sjoy.right = sjoy.left = sjoy.up = sjoy.down = 0; int diag = 0;'
swap paths.cpp '#ifndef __EMSCRIPTEN__
  if (strchr(mode, '"'r'"') != NULL)
#endif
' ''      # saves go home, and never into the game's own folder
# B or START in a list of choices is its way out, where it has one
swap game_choice.cpp '	if (!game_choice.active)
		return;' '	static int been; if (!game_choice.active) { been = 0; return; }      // (not by the press that opened it)'
swap game_choice.cpp '	if (sjoy.button[ACTION_ATTACK] || mouse1) {' '	int out = 0; if (been++ && (sjoy.button[ACTION_TALK] || sjoy.button[ACTION_MENU])) for (int i = 1; i <= game_choice.last; i++) for (const char *w : {"Continue", "Nevermind", "Done", "Ok", "No, go back!"}) if (game_choice.line[i] && !strncmp(game_choice.line[i], w, strlen(w))) out = i;
	if (out) game_choice.cur = out;
	if (out || sjoy.button[ACTION_ATTACK] || mouse1) {'
E=$W/data/dink/Story/ESCAPE.c; swap "$E" '        "View/change gamepad buttons"
' ''; swap "$E" '"Keyboard commands"' '"The buttons"'; swap "$E" 'Ctrl = Attack/choose
Space = Talk/examine/skip text
Shift = Magic
Enter = Item/magic equip screen

Use the arrow keys to move.  Joystick and control pad are also supported.' 'A = Hit, and choose
B = Talk, look, skip what is said
X = Magic
Y = What you carry

START is this menu, BACK the map, once you own one.'
swap sfx.cpp 'log_error("Audio music decoder: no Ogg support");' ';'
cp ../gnulib/lib/hash.c .; compile dinksmallwood "-std=c++11 -fpermissive -include $W/config.h -I$W -I$R/shelf/dink -I../gnulib/lib -DNDEBUG" "mixer image ttf" "$R/shelf/dink/gfx.c" hash.c $(ls -- *.cpp | grep -vE '^(Test|test_|IOGfx(Display|Surface)GL2|IOGfxGLFuncs|IOTouch.*Test|freedinkedit)')
cc -O2 -w -I"$W/tsf" -I"$W/stb" "$R/shelf/dink/midi.c" -o "$W/midi" -lvorbisenc -lvorbis -logg -lm
mkdir -p "$O/share/dink" "$O/share/freedink"; cp -R "$W/data/dink" "$O/share/dink/dink"; cp ../share/freedink/LiberationSans-Regular.ttf "$O/share/freedink/"; cd "$O/share/dink/dink"; rm -rf l10n; find . -name '*.mid' -print0 | xargs -0 -P "$J" -I{} sh -c '"$1/midi" "$1/FluidR3Mono_GM.sf3" "$2" "${2%.mid}.ogg" && rm "$2"' _ "$W" {}
licence "$W/src/COPYING" "$W/data/README.txt" "$W/data/README-REPLACEMENTS.txt" "$W"/data/licenses/* "$W/FluidR3Mono_License.md"; cp "$W/tsf/LICENSE" "$O/licences/TinySoundFont.txt"
