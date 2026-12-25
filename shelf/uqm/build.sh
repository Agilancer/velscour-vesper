# The Ur-Quan Masters 0.8.0: Star Control II, whose makers gave away what they had made of it for the 3DO. Plain C on SDL 2, a picture of 320 x 240. With all that is said and the music of the 3DO.
# Out: playing over a network, the settings that mean nothing here (window, drivers, keys)
D=https://deb.debian.org/debian/pool; N=http://archive.ubuntu.com/ubuntu/pool/multiverse/u
fetch uqm.tar.xz 9be1f928332456e1add0cb80c9f0400598b38decdc64b5c8caaf05eb2f9d5941 "$N/uqm/uqm_0.8.0+dfsg.orig.tar.xz" "$D/contrib/u/uqm/uqm_0.8.0+dfsg.orig.tar.xz"
fetch content.tar.xz fd838ad3d3406feca21a0891ed12389512496b399357cd43ac3c63f732cca197 "$N/uqm-content/uqm-content_0.8.0+deb.orig.tar.xz" "$D/non-free/u/uqm-content/uqm-content_0.8.0+deb.orig.tar.xz"
mkdir -p "$W/src" "$W/content"; tar -xJf "$W/uqm.tar.xz" -C "$W/src" --strip-components=1 --no-same-owner; tar -xJf "$W/content.tar.xz" -C "$W/content" --no-same-owner; cd "$W/src/src"
cat >config_unix.h <<'C'
#ifndef CONFIG_UNIX_H_
#define CONFIG_UNIX_H_
#define CONTENTDIR "share/content"
#define USERDIR "~/.uqm/"
#define CONFIGDIR USERDIR
#define MELEEDIR "${UQM_CONFIG_DIR}/teams/"
#define SAVEDIR "${UQM_CONFIG_DIR}/save/"
#define HAVE_READDIR_R
#define HAVE_SETENV
#define HAVE_STRCASECMP_UQM
#define HAVE_GETOPT_LONG
#define HAVE_ISWGRAPH
#define HAVE_WCHAR_T
#define HAVE_WINT_T
#define HAVE__BOOL
#endif
C
# as it is to begin with: two pads, a loud and clear sound, the smooth way in and out of a fight
sed -i 's/PlayerControls\[1\] = CONTROL_TEMPLATE_JOY_1;/PlayerControls[1] = CONTROL_TEMPLATE_KB_2;/' uqm.c; ! grep -q CONTROL_TEMPLATE_JOY_1 uqm.c
swap uqm.c 'INIT_CONFIG_OPTION(  soundQuality,      audio_QUALITY_MEDIUM )' 'INIT_CONFIG_OPTION(  soundQuality,      audio_QUALITY_HIGH )'
swap uqm.c 'INIT_CONFIG_OPTION(  whichIntro,        OPT_PC )' 'INIT_CONFIG_OPTION(  whichIntro,        OPT_3DO )'
sed -i 's/SDL_Delay (\(.*\));/usleep ((useconds_t)(\1) * 1000);/; s/^#include "sdlthreads.h"/&\n#include <unistd.h>/' libs/threads/sdl/sdlthreads.c      # (its two threads sleep by themselves: shelf/own.c takes a wait for the end of a picture)
# large and sharp: each point four by four, and only that made as large as the screen
python3 -I - <<'P'
f = 'libs/graphics/sdl/sdl2_pure.c'; s = open(f).read()
def swap(a, b, n=1):
    global s
    if s.count(a) != n: raise SystemExit(f'error: {f}: {s.count(a)} times: {a}')
    s = s.replace(a, b)
swap('	SDL_RenderPresent (renderer);\n}', '''	if (large)
	{
		SDL_SetRenderTarget (renderer, NULL);
		SDL_SetRenderDrawBlendMode (renderer, SDL_BLENDMODE_NONE); SDL_SetRenderDrawColor (renderer, 0, 0, 0, 255); SDL_RenderClear (renderer);
		SDL_RenderCopy (renderer, large, NULL, NULL);
	}
	SDL_RenderPresent (renderer);
}''')
swap('''	SDL_SetRenderDrawBlendMode (renderer, SDL_BLENDMODE_NONE);
	SDL_SetRenderDrawColor (renderer, 0, 0, 0, 255);
	SDL_RenderClear (renderer);
}''', '''	if (!large)
	{
		SDL_SetHint (SDL_HINT_RENDER_SCALE_QUALITY, "1");
		large = SDL_CreateTexture (renderer, SDL_PIXELFORMAT_RGBX8888, SDL_TEXTUREACCESS_TARGET, ScreenWidth * 4, ScreenHeight * 4);
		SDL_SetHint (SDL_HINT_RENDER_SCALE_QUALITY, "0");
	}
	if (large)
	{
		SDL_SetRenderTarget (renderer, large); SDL_RenderSetScale (renderer, 4, 4);
	}
	SDL_SetRenderDrawBlendMode (renderer, SDL_BLENDMODE_NONE);
	SDL_SetRenderDrawColor (renderer, 0, 0, 0, 255);
	SDL_RenderClear (renderer);
}''')
swap('static SDL_Surface *\nCreate_Screen', 'static SDL_Texture *large;\n\nstatic SDL_Surface *\nCreate_Screen')
swap('	SDL_RenderSetLogicalSize (renderer, ScreenWidth * 2, ScreenHeight * 2);\n', '	SDL_RenderSetScale (renderer, 2, 2);\n')
swap('	SDL_RenderSetLogicalSize (renderer, ScreenWidth, ScreenHeight);\n}', '	SDL_RenderSetScale (renderer, 4, 4);\n}')
open(f, 'w').write(s)
# the settings: only what one can change here, and a page that says what the buttons do
f = 'uqm/setupmenu.c'; s = open(f).read()
for n in ('choices[0]', 'choices[23]', 'choices[10]', 'sliders[3]', 'choices[14]', 'choices[21]', 'buttons[5]', 'buttons[7]', 'choices[18]', 'choices[19]', 'buttons[8]'): swap(f'	(WIDGET *)(&{n}),\n', '')
open(f, 'w').write(s)
P
M=''; for f in $(find . -name '*.c' | sed 's|^\./||' | grep -vE '^(darwin|symbian|regex|getopt|res/(darwin|win))|/(network|netplay|cdp|openal|pthread|mikmod)/|abxadec|_win\.c|macosx|uio/(hashtable|memdebug)\.c|/temp\.c|lzencode' | LC_ALL=C sort); do M="$M $f"; done
export EXTRA="$(find /usr/lib -name libvorbisfile.a | head -1) $(find /usr/lib -name libvorbis.a | head -1) $(find /usr/lib -name libogg.a | head -1) $(find /usr/lib -name libpng16.a | head -1)" MORE="-lz"
compile uqm "-DGFXMODULE_SDL -DSDL_DIR=SDL2 -DHAVE_ZIP=1 -DTHREADLIB_SDL -DUSE_INTERNAL_MIKMOD -DUSE_PLATFORM_ACCEL -I. -Ilibs -Ilibs/mikmod" "" $M $(ls libs/mikmod/*.c)
S="$O/share/content"; mkdir -p "$S/packages" "$S/addons"; echo 0.8.0 >"$S/version"; cp "$W/content/uqm-0.8.0-3domusic.uqm" "$W/content/uqm-0.8.0-voice.uqm" "$S/addons/"
python3 -I - "$W/content/uqm-0.8.0-content.uqm" "$S/packages/uqm-0.8.0-content.uqm" <<'P'
import sys, zipfile
a = zipfile.ZipFile(sys.argv[1]); b = zipfile.ZipFile(sys.argv[2], 'w', zipfile.ZIP_DEFLATED)
one, two = dict(up='Up', down='Down', left='Left', right='Right', a='a', b='b', x='x', y='y', back='k', lt='l', rt='r', lb='o', rb='p'), dict(up='t', down='g', left='f', right='h', a='1', b='2', x='3', y='4', back='5', lt='6', rt='9', lb='7', rb='8')
menu = dict(up='up', down='down', left='left', right='right', select='a', cancel='b', special='y', next='y', delete='x', search='x', pageup='lb', pagedown='rb', zoomout='lb', zoomin='rb', editcancel='b')
flight = dict(up=('up', 'rt'), down=('down',), left=('left',), right=('right',), weapon=('a', 'x'), special=('b', 'lt'), escape=('back',))
def keys(name, pad): return ''.join(f'{name}.{what}.{i + 1} = STRING:key {pad[k]}\n' for what, ks in flight.items() for i, k in enumerate(ks))
new = {'menu.key': ''.join(f'{what}.{i + 1} = STRING:key {p[k]}\n' for what, k in menu.items() for i, p in enumerate((one, two))) + 'pause.1 = STRING:key s\n',
       'uqm.key': ''.join(f'{i}.name = STRING:Controller {i}\n' + keys(i, p) for i, p in ((1, one), (2, two)))}
t = a.read('base/ui/setupmenu.txt').decode('latin-1')
def swap(x, y):
    global t
    if t.count(x) != 1: sys.exit(f'error: setupmenu.txt: {t.count(x)} times: {x}')
    t = t.replace(x, y)
swap('To view or edit key controls,\nselect the option below:', '''CROSS OR STICK   Turn, move
UP OR RT   Thrust
A OR X   Fire, choose
B OR LT   Second weapon, back
B   Among the stars: the menu
BACK   Flee from a fight
LB, RB   Pages, the chart nearer
X, Y   On the chart: search, next
START   Pause''')
swap('Configure Controls\n', 'Controls\n'); swap('Set up keyboard and joystick controls.\n\nCurrently partially implemented.', 'What the buttons do.'); swap('Graphics drivers, resolution, and scalers.', 'Scalers and scanlines.')
t = t.replace('Requires a restart of UQM to take effect.', 'Takes effect when the game is started again.').replace('you restart UQM.', 'the game is started again.'); new['base/ui/setupmenu.txt'] = t
t = a.read('base/gamestrings.txt').decode('latin-1'); swap('Use the keyboard or joystick instead.', 'Use the controller instead.'); swap('Please press ENTER or SPACE to return.', 'Please press A or B to return.'); new['base/gamestrings.txt'] = t
for i in a.infolist():
    if not i.is_dir(): b.writestr(i, new[i.filename].encode('latin-1') if i.filename in new else a.read(i), zipfile.ZIP_DEFLATED if not i.filename.endswith('.png') else zipfile.ZIP_STORED)
b.close()
P
licence "$W/src/COPYING" "$W/src/AUTHORS" "$W/src/README"
