# SDL 1.2 for a game that was written for it; say with=sdl12 in its `about`. SDL's own sdl12-compat turns the old calls into those of our SDL 2. It is made to find SDL 2 in a file of its own: here both are linked in, so the old functions
# are called S1_... (names.h, put before every source file) and the new ones are found in a table (two.c). Old SDL_mixer, SDL_image and SDL_ttf are the new ones behind a thin wall (one.c); pads as they are, for a game that is taught them, in pads.h.
# (-isystem: SDL 2 has headers of the same names, and is so put behind them.) After `sdl12`: compile <out> "$SDL12 <more flags>" "mixer image ttf" <files...>, with OLDGL=1 as ever for old OpenGL
sdl12() {
  get "$W/sdl12" libsdl-org/sdl12-compat a8d5668c8eacb7a6a944e43c73cf76fb4292a9d5; local s=$W/sdl12/src/SDL12_compat.c k=$R/shelf/sdl12 f; cp "$k/SDL/"*.h "$W/sdl12/include/SDL/"; cp "$k/pads.h" "$W/sdl12/include/SDL/"
  python3 -I - "$W/sdl12" "$LIBS/lib/libSDL2.a" <<'P'
import re, subprocess, sys
d, lib = sys.argv[1:]; s = open(d + '/src/SDL12_compat.c').read()
for a, b in (('((Loaded_SDL20 = dlopen(SDL20_LIBNAME, RTLD_LOCAL|RTLD_NOW)) != NULL)\n    #define LookupSDL20Sym(sym) dlsym(Loaded_SDL20, sym)\n    #define CloseSDL20Library() { if (Loaded_SDL20) { dlclose(Loaded_SDL20); Loaded_SDL20 = NULL; } }\n#else\n    #error',
              '((Loaded_SDL20 = (void *)1) != NULL)\n    extern void *vv_two(const char *);\n    #define LookupSDL20Sym(sym) vv_two(sym)\n    #define CloseSDL20Library() { Loaded_SDL20 = NULL; }\n#else\n    #error'),
             ('/* Things that _should_ be binary compatible pass right through... */', 'extern int vv_still;\n#include "SDL/names.h"      /* (SDL20_include_wrapper.h has just undone them) */'),
             ('static void dllinit(void) __attribute__((constructor));', 'static void dllinit(void) __attribute__((constructor(101)));      /* (before a game in C++ builds what it keeps outside of main) */'),
             ('    SwapInterval = 0;\n', '    SwapInterval = 1;      /* (in step with the screen, unless a game says otherwise) */\n'),
             ('static SDL_bool ShouldUseOpenGL(void)\n{', 'static SDL_bool ShouldUseOpenGL(void)\n{\n    return SDL_FALSE;      /* (a window for OpenGL is one where the game says so: own.c) */'),
             ('(surface12 == VideoSurface12) && (flags & SDL12_PHYSPAL)) {', '(surface12 == VideoSurface12) && (flags & SDL12_PHYSPAL) && !vv_still) {')): assert s.count(a) == 1, a; s = s.replace(a, b)
open(d + '/src/SDL12_compat.c', 'w').write(s)
old = sorted(set(re.findall(r"'\.'(SDL_\w+)'$", open(d + '/src/SDL12.exports').read(), re.M))); assert len(old) > 200, len(old)
more = ['Mix_LoadWAV_RW', 'Mix_LoadMUS_RW', 'Mix_FreeMusic', 'IMG_Load', 'IMG_Load_RW', 'IMG_LoadTyped_RW', 'TTF_OpenFontRW'] + ['TTF_Render' + e + m for e in ('Text', 'UTF8', 'UNICODE') for m in ('_Solid', '_Shaded', '_Blended')]
open(d + '/include/SDL/names.h', 'w').write('/* the old functions, out of the way of the new ones */\n' + ''.join(f'#define {n} S1_{n}\n' for n in old + more) )
has = set(re.findall(r' T (SDL_\w+)$', subprocess.run(['nm', lib], capture_output=True, text=True).stdout, re.M)); want = sorted(set('SDL_' + n for n in re.findall(r'^SDL20_SYM\w*\([^,]+,(\w+),', open(d + '/src/SDL20_syms.h').read(), re.M)))
open(d + '/two.h', 'w').write(''.join(f'G({n})\n' for n in want if n in has)); print('not in our SDL 2:', *[n for n in want if n not in has])
P
  SDL12="-include $W/sdl12/include/SDL/names.h -I$W/sdl12/include -I$W/sdl12/include/SDL -isystem $LIBS/include/SDL2"; export SDL12
  cc $FLAGS -include "$W/sdl12/include/SDL/names.h" -I"$W/sdl12/include" -DNDEBUG -c "$s" -o "$W/sdl12.o"; cc $FLAGS -I"$W/sdl12" -c "$k/two.c" -o "$W/two.o"; cc $FLAGS $SDL12 -c "$k/one.c" -o "$W/one.o"
  export EXTRA="${EXTRA:-} $W/one.o $W/sdl12.o $W/two.o $LIBS/lib/libSDL2_image.a $LIBS/lib/libSDL2_ttf.a $LIBS/lib/libfreetype.a $LIBS/lib/libSDL2_mixer.a $LIBS/lib/libxmp.a"; licence "$W/sdl12/LICENSE.txt"; mv "$O/licences/LICENSE.txt" "$O/licences/sdl12-compat.txt"; }
