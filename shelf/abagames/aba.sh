# Kenta Cho's shooters (ABA Games), as M-HT has carried them to SDL 2 and to the D of today: BSD-2, code, pictures and sounds. Drawn with old OpenGL (shelf/oldgl.c); keys, given by keys.h
# aba <program> <"" or bulletml>: the D of sources/ (or the C of src/), what they ask of GLU and the pads (aba.c, own.d), and the library for their bullets
aba() { local f d=; mkdir -p "$W/o"; own; cp "$R/shelf/abagames/own.d" "$W/own.d"; cc $FLAGS -c "$R/shelf/abagames/aba.c" -o "$W/o/aba.o"
  if [ "${2:-}" = bulletml ]; then for f in "$R"/shelf/abagames/bulletml/*.cpp "$R"/shelf/abagames/bulletml/tinyxml/*.cpp; do echo "$f"; done | xargs -P "$J" -I{} sh -c 'c++ '"$FLAGS"' -I"$R/shelf/abagames/bulletml" -c "$1" -o "$W/o/bml-$(basename "$1").o"' _ {}; licence "$R/shelf/abagames/bulletml/LICENSE"; mv "$O/licences/LICENSE" "$O/licences/libBulletML.txt"; fi
  local more=; if [ -d sources ]; then for f in sources/src/*.c; do [ ! -f "$f" ] || cc $FLAGS -c "$f" -o "$W/o/$(basename "$f").o"; done; d=$(command -v gdc-14 || command -v gdc); { find sources/import sources/src -name '*.d'; echo "$W/own.d"; } | D=$d xargs -P "$J" -I{} sh -c '"$D" -c -O2 -pipe -w $CPU -frelease -fversion=BindSDL_Static -fversion=SDL_201 -fversion=SDL_Mixer_202 -fversion=VESPER '"${DMORE:-}"' -Isources/import -Isources/src -I"$W" "$1" -o "$W/o/$(echo "$1" | tr / _).o"' _ {}; more="$("$d" -print-file-name=libgphobos.a) $("$d" -print-file-name=libgdruntime.a) -lz"
  else mkdir -p "$W/GL"; printf '%s\n' '#include <GL/gl.h>' '#ifdef __cplusplus' 'extern "C" {' '#endif' 'void gluPerspective(double, double, double, double); void gluLookAt(double, double, double, double, double, double, double, double, double); int gluBuild2DMipmaps(GLenum, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *);' '#ifdef __cplusplus' '}' '#endif' >"$W/GL/glu.h"
    ls src/*.c src/*.cc | xargs -P "$J" -I{} sh -c 'case $1 in *.c) c=cc ;; *) c=c++ ;; esac; $c -Wno-error=implicit-function-declaration -Wno-error=int-conversion -Wno-error=incompatible-pointer-types '"$FLAGS"' -I"$W" -I"$R/shelf/abagames" -c "$1" -o "$W/o/$(basename "$1").o"' _ {}; fi
  more="$(oldgl) $more"; c++ -static-libstdc++ -static-libgcc $CPU "$W/o/"*.o -o "$O/$1" $(lib mixer) $WRAP $more
  { echo "Copyright Kenta Cho. All rights reserved."; sed -n '/^Redistribution and use/,$p' readme_e.txt | tr -d '\r'; } >"$W/LICENSE"; grep -q 'OF THE POSSIBILITY' "$W/LICENSE"; licence "$W/LICENSE"; [ -z "$d" ] || cp "$R/shelf/abagames/D.txt" "$O/licences/D.txt"; }
# what stands in all of the D ones: the whole screen, in step with it; sound that comes at once; the joystick left to us (keys.h)
ours() { python3 -I - $(find sources/src -iname screen3d.d -o -iname sound.d -o -iname pad.d -o -iname input.d -o -iname 'twinstick*.d') <<'P'
import re, sys
for f in sys.argv[1:]:
    s = open(f, encoding='latin-1', newline='').read().replace('\r\n', '\n'); n = f.rsplit('/', 1)[1].lower()
    if n == 'screen3d.d': s = re.sub(r'(_?windowMode) = true;', r'\1 = false;', s); s, k = re.subn(r'(    SDL_GetWindowSize\()', r'    SDL_GL_SetSwapInterval(1);\n\1', s); assert k == 1, f
    elif f.endswith('/sdl/sound.d') or f.endswith('/sdl/Sound.d'): s, k = re.subn(r'audio_buffers = 4096;', 'audio_buffers = 1024;', s); assert k == 1, f; s = s.replace('audio_rate = 44100;', 'audio_rate = 48000;')
    else: s = s.replace('SDL_JoystickOpen(0)', 'null')
    open(f, 'w', encoding='latin-1', newline='').write(s)
P
}
# wide: the world to the edges of the screen, the letters where they were in the middle of it
wide() { python3 -I - $(find sources/src -name '*.d') <<'P'
import re, sys; fr = ortho = 0; N, H, W = r'_?nearPlane', r'cast\(GLfloat\) ?_?height', r'cast\(GLfloat\) ?_?width'
for f in sys.argv[1:]:
    s = open(f, encoding='latin-1', newline='').read(); t = s.replace('\r\n', '\n')
    if f.lower().endswith('screen3d.d'):
        t, k = re.subn(r'int (_?)width = 640;', r'int \1width = 854;', t); assert k == 1, f
        t, k = re.subn(rf'glFrustum\(-({N}),\s*{N},\s*-{N} \* {H} / {W},\s*{N} \* {H} / {W},', r'glFrustum(-\1 * 854 / 640, \1 * 854 / 640, -\1 * 480 / 640, \1 * 480 / 640,', t); fr += k
    t, k = re.subn(r'glOrtho\(0, 640, 480, 0,', 'glOrtho(-107, 747, 480, 0,', t); ortho += k
    if t != s: open(f, 'w', encoding='latin-1', newline='').write(t)
if fr < 1 or ortho != 1: sys.exit(f'error: wide: {fr} {ortho}')
P
}
# home <file> <"what it opens">: it is opened there (own.d)
home() { python3 -I - "$@" <<'P'
import re, sys; f, a = sys.argv[1:3]; s = open(f, encoding='latin-1').read(); assert s.count(f'fd.open({a}'), f; b = a.split('~')[-1].strip()
s, k = re.subn(r'(?m)^(module [\w.]+;)', r'\1 private import own;', s.replace(f'fd.open({a}', f'fd.open(own.atHome({b})')); assert k == 1, f; open(f, 'w', encoding='latin-1').write(s)
P
}
# cgame <main .c>: the C ones. BACK stops the game first and then gives it up, START begins one too, a score is kept at once, sound comes at once, the joystick is left to us (keys.h)
cgame() { swap "src/$1" '    if ( keys[SDL_SCANCODE_ESCAPE] == SDL_PRESSED ) done = 1;' '    if ( keys[SDL_SCANCODE_ESCAPE] == SDL_PRESSED ) {
      static void leave(void);
      if ( !ePrsd ) { if ( status == IN_GAME ) status = PAUSE; else if ( status == TITLE ) done = 1; else leave(); }
      ePrsd = 1;
    } else ePrsd = 0;'
  python3 -I - "src/$1" <<'P'
import re, sys
def one(s, a, b): assert s.count(a) == 1, a; return s.replace(a, b)
m = sys.argv[1]; s = open(m).read(); s = one(s, '      static void leave(void);\n', ''); s = one(s, 'static int pPrsd = 1;', 'static int pPrsd = 1, ePrsd = 1;'); s = one(s, '  exit(1);\n}\n\nint status;', '  exit(0);\n}\n\nint status;')
s = one(s, 'int main(int argc', 'static void leave(void) { setHiScore(' + ('status == STAGE_CLEAR' if 'rr.c' in m else '') + '); initTitle(); }\nint main(int argc'); open(m, 'w').write(s)
s = open('src/attractmanager.c').read(); s, k = re.subn(r'#define PREF_FILE ("\w+\.prf")', r'char *at_home(const char *);\n#define PREF_FILE at_home(\1)', s); assert k == 1
s, k = re.subn(r'(?s)(void setHiScore\([^)]*\) \{.*?)\n\}', r'\1\n  savePreference();\n}', s, count=1); assert k == 1; open('src/attractmanager.c', 'w').write(s)
s = open('src/screen.c').read(); s = one(s, 'stick = SDL_JoystickOpen(0)', 'stick = NULL'); s = one(s, 'if ( keys[SDL_SCANCODE_Z] == SDL_PRESSED ||', 'if ( keys[SDL_SCANCODE_Z] == SDL_PRESSED || (status == TITLE && keys[SDL_SCANCODE_P]) ||'); open('src/screen.c', 'w').write(s)
s = open('src/soundmanager.c').read(); s = one(s, 'audio_rate = 44100;', 'audio_rate = 48000;'); s = one(s, 'audio_channels = 1;', 'audio_channels = 2;'); s = one(s, 'audio_buffers = 4096;', 'audio_buffers = 1024;'); open('src/soundmanager.c', 'w').write(s)
P
}
