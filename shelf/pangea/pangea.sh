# The games of Pangea Software (Brian Greenstone) in Iliyas Jorio's care: C, old OpenGL (shelf/oldgl.c), and Pomme, which stands for the Macintosh they were written on. Theirs is SDL 3, ours SDL 2: SDL3/ is what lies between
# pangea <repository> <commit> <Pomme's commit>: fetched, and its sound told to our SDL
pangea() { get "$W/pomme" jorio/Pomme "$3"; src "jorio/$1" "$2"; rm -rf extern/Pomme; mkdir -p extern; ln -s "$W/pomme" extern/Pomme; export OLDGL=1 CPLUS=1; python3 -I - "$W/pomme/src" <<'P'
import sys
f = sys.argv[1] + '/SoundMixer/cmixer.cpp'; s = open(f).read()
def cut(a, b, to): global s; assert s.count(a) == 1, a; i = s.index(a); j = s.index(b, i); s = s[:i] + to + s[j:]
cut('static void SDLCALL AudioCallback(', 'void cmixer::InitWithSDL()', 'static void SDLCALL AudioCallback(void *, Uint8 *stream, int len) { gMixer.Process((int16_t *)stream, len / 2); }\n\n')
cut('	SDL_AudioSpec spec = {', '	// Init library', '	SDL_AudioSpec want = {}, spec; want.freq = 48000; want.format = AUDIO_S16SYS; want.channels = 2; want.samples = 1024; want.callback = AudioCallback;\n	if (!(sdlDeviceID = SDL_OpenAudioDevice(NULL, 0, &want, &spec, 0))) throw std::runtime_error(SDL_GetError());\n\n')
for a, b in (('SDL_ResumeAudioDevice(sdlDeviceID)', 'SDL_PauseAudioDevice(sdlDeviceID, 0)'), ('	SDL_PutAudioStreamData(stream, pcmclipbuf, len * 2);', '	memcpy(stream, pcmclipbuf, len * 2);'), ('		Process(stream, BUFFER_SIZE);\n', '		Process(stream, BUFFER_SIZE); stream += BUFFER_SIZE;\n')): assert s.count(a) == 1, a; s = s.replace(a, b)
s = s.replace('Process(SDL_AudioStream* stream', 'Process(int16_t* stream'); open(f, 'w').write(s)
P
sed -i 's/fs::create_directory(path)/fs::create_directories(path)/' "$W/pomme/src/Files/HostVolume.cpp"; }
# cut <file> <from> <up to> [what is to stand there]: once, or it is a fault
cut() { python3 -I - "$@" <<'P'
import sys; f, a, b = sys.argv[1:4]; to = sys.argv[4] if len(sys.argv) > 4 else ''; s = open(f, encoding='utf-8').read(); n = s.count(a)
if n != 1: sys.exit(f'error: {f}: {n} times: {a}')
i = s.index(a); j = s.find(b, i)
if j < 0: sys.exit(f'error: {f}: no {b} after it')
open(f, 'w', encoding='utf-8').write(s[:i] + to + s[j:])
P
}
# version <folder> <short name> <name> <identifier> <major> <minor> <patch>: what their CMake writes
version() { printf '#pragma once\n#define GAME_NAME "%s"\n#define GAME_FULL_NAME "%s"\n#define GAME_IDENTIFIER "%s"\n#define GAME_VERSION "%s"\n#define GAME_VERSION_MAJOR %s\n#define GAME_VERSION_MINOR %s\n#define GAME_VERSION_PATCH %s\n' "$2" "$3" "$4" "$5.$6.$7" "$5" "$6" "$7" >"$1/version.h"; }
# still <headers> <MetaObjects.c>: what does not change stays with the graphics chip (still.h); the drawing itself each game does its own way. And no asking after every stroke whether it went well
still() { sed -i 's/^#define OGL_CheckError() .*/#define OGL_CheckError() 0/' "$1/ogl_support.h"; echo 'void still_keep(const void *), still_change(const void *), still_drop(const void *);' >>"$1/metaobjects.h"; swap "$2" '

/******************** MO: DRAW OBJECT' '
#include "still.h"
/******************** MO: DRAW OBJECT'
  swap "$2" '		SafeDisposePtr((Ptr)data->points);' '		still_drop(data->points); SafeDisposePtr((Ptr)data->points);'; sed -i 's/^\t*uvPtr = data->uvs\(\[0\]\)\?;.*/	uvPtr = data->uvs\1; still_change(data->points);/' "$2"; [ "$(grep -c 'still_change(data' "$2")" = 1 ] || { echo "error: $2: where the pictures of a shape are moved"; exit 1; }
  swap "${2%/*}/bg3d.c" '	data->points = pointList;' '	still_keep(pointList); data->points = pointList;'; }
# shorts: the corners of the QuickDraw 3D shapes as 16-bit numbers, the only ones the Pi's chip knows (32-bit ones are written anew by its driver for every shape of every picture)
shorts() { local Q=extern/Pomme/src/QD3D/QD3D; sed -i 's/^\tuint32_t\(\t*pointIndices\[3\];\)/\tuint16_t\1/' $Q.h; grep -q 'uint16_t.*pointIndices' $Q.h || { echo "error: no corners in $Q.h"; exit 1; }
  swap $Q.cpp '	mesh->triangles			= __Q3Alloc' '	if (numPoints > 65535) throw std::runtime_error("a shape of too many points"); mesh->triangles			= __Q3Alloc'
  sed -i 's/uint32_t\( *\* *[a-zA-Z]* = .*pointIndices;\)/uint16_t\1/' $(grep -l pointIndices -r src); sed -i '/glDrawElements/s/GL_UNSIGNED_INT/GL_UNSIGNED_SHORT/' src/QD3D/Renderer.c; }
# game <program> <sources> <more flags> [QD3D] [Graphics] [Video]: the game and as much of Pomme as it asks for
game() { local P=extern/Pomme/src p n=$1 s=$2 f=$3 d='Files Memory Text Time Utilities SoundMixer'; local w="-I$R/shelf/pangea -I$s/Headers -I$P"; shift 3
  for p in QD3D Graphics Video; do case " $* " in *" $p "*) d="$d $p"; w="$w -I$P/$p" ;; *) w="$w -DPOMME_NO_${p^^}" ;; esac; done
  compile "$n" "$w -DPOMME_CASE_SENSITIVE_FSSPEC=1 -DPOMME_NO_INPUT -DPOMME_NO_MP3 -std=gnu++20 $f" "" $(find "$s" -name '*.c' -o -name '*.cpp') $P/*.cpp $(for p in $d; do echo "$P/$p"/*.cpp; done) $P/SoundFormats/{AIFF,IMA4,MACE,SoundFormats,xlaw,Midi}.cpp; }
