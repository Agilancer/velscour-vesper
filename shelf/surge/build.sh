# Open Surge: C, on Allegro 5, which here stands on SDL (its own port for that), with its timers and events in the game's own thread; drawn with OpenGL ES 2. SurgeScript, its language, is linked in as well
get "$W/ft" libsdl-org/freetype e68b75d34dc591a3f8e86962af329e5f1588a7d5      # (the headers only: the letters' library is one of ours)
get "$W/physfs" icculus/physfs eb3383b532c5f74bfeb42ec306ba2cf80eed988c; get "$W/ss" alemart/surgescript 56bd599302bbca1eea91d0dc8353257845b314ea; get "$W/a5" liballeg/allegro5 9e58c5e03af16810e8cfecec719e69ce4a76b49b
src alemart/opensurge ce93744be4024ae8b3f92f2e032f442821daa706; mkdir -p "$W/inc/allegro5/platform" "$W/inc/allegro5/internal" "$W/inc/surgescript/util"
for d in ALLEGRO_{SDL,WAIT_EVENT_SLEEP,LITTLE_ENDIAN,CFG_OPENGL,CFG_OPENGLES,CFG_OPENGLES2,CFG_OPENGL_PROGRAMMABLE_PIPELINE,CFG_SHADER_GLSL,CFG_PTHREADS_TLS} ALLEGRO_HAVE_{DIRENT_H,INTTYPES_H,STDBOOL_H,STDINT_H,SYS_STAT_H,SYS_TIME_H,TIME_H,SYS_TYPES_H,MKSTEMP,MMAP,MPROTECT,SCHED_YIELD,SYSCONF,FSEEKO,FTELLO,VA_COPY}; do echo "#define $d"; done >"$W/inc/allegro5/platform/alplatf.h"
echo '#define ALLEGRO_CFG_TTF_FREETYPE' >"$W/inc/allegro5/internal/aintern_ttf_cfg.h"; printf '#define ALLEGRO_CFG_IIO_%s_PNG\n' HAVE SUPPORT >"$W/inc/allegro5/internal/aintern_image_cfg.h"; echo '#define ALLEGRO_CFG_KCM_SDL' >"$W/inc/allegro5/internal/aintern_audio_cfg.h"; echo '#define ALLEGRO_CFG_ACODEC_VORBIS' >"$W/inc/allegro5/internal/aintern_acodec_cfg.h"
sed 's/@PROJECT_VERSION_MAJOR@/0/; s/@PROJECT_VERSION_MINOR@/6/; s/@PROJECT_VERSION_PATCH@/1/; s/@PROJECT_VERSION@/0.6.1/; /cmakedefine/d' "$W/ss/src/surgescript/util/version.h.in" >"$W/inc/surgescript/util/version.h"; sed 's/^#cmakedefine.*/#define PROJECT_YEARS "2016-2025"/' "$W/ss/src/surgescript/misc/info.c.in" >"$W/ss/src/surgescript/misc/info.c"; cp "$W/inc/surgescript/util/version.h" "$W/ss/src/surgescript/util/"; cp "$R/shelf/surge/dialog.c" .
find "$W/ss/src" -name '*.[ch]' -exec sed -i -E 's:\b(fasthash_|u8_|hex_digit|octal_digit|read_escape_control_char):ss_\1:g' {} +      # (the game has others of the same names)
python3 -I - "$W" "$LIBS/include/SDL2/SDL_opengles2_gl2.h" <<'P'
import re, sys
W = sys.argv[1]
def put(f, *t):
    s = open(f).read()
    for a, b in t: assert s.count(a) == 1, (f, a, s.count(a)); s = s.replace(a, b)
    open(f, 'w').write(s)
# OpenGL ES comes from the system by name, when it is first asked for: a stand-in for each function
h = re.sub(r'\s+', ' ', open(sys.argv[2]).read()); out = '#include <SDL.h>\n#include <SDL_opengles2.h>\n'
for r, n, a in re.findall(r'GL_APICALL ([\w ]+?\*?) ?GL_APIENTRY (gl\w+) ?\(([^)]*)\);', h):
    names = '' if a.strip() == 'void' else ', '.join(re.search(r'(\w+)\s*$', x)[1] for x in a.split(','))
    out += f'{r} {n}({a}) {{ static {r} (*own_)({a}); if (!own_) own_ = ({r} (*)({a})) SDL_GL_GetProcAddress("{n}"); {"" if r.strip() == "void" else "return "}own_({names}); }}\n'
open('gles.c', 'w').write(out)
c = open('src/misc/credits.c.in').read(); assert c.count('@COPYRIGHT_DATA_CSV@') == 1; c = c.replace('@COPYRIGHT_DATA_CSV@', '\n'.join('"' + l.replace('\\', '\\\\').replace('"', '\\"') + '\\n"' for l in open('src/misc/copyright_data.csv').read().splitlines()))
c = c.replace('@GAME_YEARS@', '2008-2026'); assert not re.search(r'@[A-Z_]+@', c), re.findall(r'@[A-Z_]+@', c); open('src/misc/credits.c', 'w').write(c)
# Allegro: its events by SDL_PollEvent, its clocks go on in the same place; a picture lost is not one of our worries, so none is copied back for it; never an arrow
s = f'{W}/a5/src/sdl/sdl_system.c'
put(s, ('      case ALLEGRO_USER_HOME_PATH:\n         dir = SDL_GetBasePath();', '      case ALLEGRO_USER_HOME_PATH:\n         dir = id == ALLEGRO_USER_HOME_PATH ? SDL_strdup(getenv("HOME")) : SDL_GetBasePath();'), ('sdl_flags = SDL_INIT_EVERYTHING;', 'sdl_flags = SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER; own_first();'), ('   SDL_PumpEvents();\n   int n, i;\n   while ((n = SDL_PeepEvents(events, ALLEGRO_SDL_EVENT_QUEUE_SIZE, SDL_GETEVENT, SDL_FIRSTEVENT, SDL_LASTEVENT)) > 0) {', '   int n, i;\n   while ((n = SDL_PollEvent(events)) > 0) {'))
put(s, ('static void sdl_heartbeat(void)\n{\n', 'bool own_first(void) { static SDL_threadID me; if (!me) me = SDL_ThreadID(); return SDL_ThreadID() == me; }      // (is this the thread it all began in? asked there first)\nstatic void sdl_heartbeat(void)\n{\n   if (!own_first()) return;\n'), ('   double t = al_get_time();\n   double interval = t - s->timer_time;\n   _al_timer_thread_handle_tick(interval);\n   s->timer_time = t;\n', '''   extern bool own_flipped; double t = al_get_time();      // (one tick at a time, never a heap of them, and right after a picture is out: so the game goes with the screen)
   if (t - s->timer_time >= (own_flipped ? .012 : 1 / 60.)) { s->timer_time = t; own_flipped = false; _al_timer_thread_handle_tick(1 / 60. + 1e-6); }
'''))
for f in (s, f'{W}/a5/include/allegro5/platform/allegro_internal_sdl.h'): t = open(f).read(); assert '__EMSCRIPTEN__' in t; open(f, 'w').write(t.replace('__EMSCRIPTEN__', 'ALLEGRO_WAIT_EVENT_SLEEP'))
put(f'{W}/a5/src/timernu.c', ('      if (timer_thread == NULL) {\n', '      if (false) {      // (the clocks go on in sdl_heartbeat)\n'))
put(f'{W}/a5/src/sdl/sdl_mouse.c', ('   ALLEGRO_SYSTEM_INTERFACE *sdl = _al_sdl_system_driver();\n   sdl->heartbeat();\n', '')); put(f'{W}/a5/src/sdl/sdl_keyboard.c', ('   ALLEGRO_SYSTEM_INTERFACE *sdl = _al_sdl_system_driver();\n   sdl->heartbeat();\n', ''))      # (what was heard is known: a look at it is no reason to listen again)
put(f'{W}/a5/src/sdl/sdl_joystick.c', ('   event.joystick.timestamp = al_get_time();\n', '''   event.joystick.timestamp = al_get_time();
   if (e->type != SDL_CONTROLLERDEVICEADDED && e->type != SDL_CONTROLLERDEVICEREMOVED && e->type != SDL_JOYDEVICEADDED && e->type != SDL_JOYDEVICEREMOVED) {      // (a pad that is not known yet)
      bool known = false; for (int i = 0; i < (int)_al_vector_size(&joysticks); i++) known |= (*(ALLEGRO_JOYSTICK_SDL **)_al_vector_ref(&joysticks, i))->id == e->jaxis.which;
      if (!known) return;
   }
'''))
put(f'{W}/a5/src/sdl/sdl_display.c', ('   al_backup_dirty_bitmaps(d);\n', '   (void)d; own_flipped = true;\n'), ('static ALLEGRO_DISPLAY_INTERFACE *vt;\n', 'static ALLEGRO_DISPLAY_INTERFACE *vt; bool own_flipped;\n'))
e = f'{W}/a5/src/events.c'; t = open(e).read()
for f in ('bool al_is_event_queue_empty', 'bool al_peek_next_event', 'bool al_drop_next_event', 'void al_flush_event_queue'): i = t.index(f + '('); j = t.index('   heartbeat();\n', i); assert j - i < 260; t = t[:j] + t[j + 16:]      # (it listens where it waits)
a = '         al_rest(0.001);\n         heartbeat();\n'; assert t.count(a) == 1; t = t.replace(a, '         if (own_first()) { al_rest(0.001); heartbeat(); } else _al_cond_wait(&queue->cond, &queue->mutex);      // (the thread that feeds the music sleeps until it is wanted)\n').replace('static void heartbeat(void)\n', 'bool own_first(void);\nstatic void heartbeat(void)\n')
open(e, 'w').write(t)
put(f'{W}/a5/addons/audio/sdl_audio.c', ('   want.samples = 4096;\n', '   want.samples = 1024;      // (heard sooner)\n'))
# the game: a layer that repeats may say how far apart (sheet.py cuts the air off the pictures); no browser, no other games to load, no window to set: those lines go from the menus
put('src/entities/background.c', ('    bool repeat_x, repeat_y; /* repeat layer? */\n', '    bool repeat_x, repeat_y; /* repeat layer? */\n    v2d_t every; /* how far apart, where it is not its own size */\n'), ('    layer->repeat_y = false;\n', '    layer->repeat_y = false;\n    layer->every = v2d_new(0.0f, 0.0f);\n'),
    ('    else if(str_icmp(identifier, "repeat_x") == 0) {\n', '    else if(str_icmp(identifier, "every") == 0) {\n        layer->every = v2d_new(atof(nanoparser_get_string(nanoparser_get_nth_parameter(param_list, 1))), atof(nanoparser_get_string(nanoparser_get_nth_parameter(param_list, 2))));\n    }\n    else if(str_icmp(identifier, "repeat_x") == 0) {\n'),
    ('        /* compute the position the layer in screen space */\n', '        float every_x = layer->every.x > 0.0f ? layer->every.x : frame_width, every_y = layer->every.y > 0.0f ? layer->every.y : frame_height;\n\n        /* compute the position the layer in screen space */\n'),
    ('fmodf(position.x, frame_width) - frame_width;\n            cols = 3 + (int)(screen_size.x / frame_width);', 'fmodf(position.x, every_x) - every_x;\n            cols = 3 + (int)(screen_size.x / every_x);'), ('fmodf(position.y, frame_height) - frame_height;\n            rows = 3 + (int)(screen_size.y / frame_height);', 'fmodf(position.y, every_y) - every_y;\n            rows = 3 + (int)(screen_size.y / every_y);'),
    ('v2d_new(position.x + x * frame_width, position.y + y * frame_height)', 'v2d_new(position.x + x * every_x, position.y + y * every_y)'))
t = open('src/core/web.c').read(); i = t.index('bool launch_url(const char *url)\n{\n') + 35; t = t[:i] + '    return false; (void)encode_uri;\n}\n' + t[t.index('\n}\n', i) + 3:]; open('src/core/web.c', 'w').write(t)
t = open('src/scenes/settings.c').read()
for k in 'RESOLUTION FULLSCREEN GAMEPADOPACITY DEVELOPERMODE PLAYMOD MODSTORAGE COMPATIBILITYMODE BACKTOBASEGAME SHARE DONATE REPORTISSUE RATEAPP DOWNLOAD_DESKTOP SUBMITFEEDBACK DOWNLOAD_MOBILE COLORED_CONTROLS COLORED_MODS'.split(): t, n = re.subn(r'\n    \{ TYPE_\w+, "\$OPTIONS_' + k + '".*', '', t); assert n == 1, (k, n)
open('src/scenes/settings.c', 'w').write(t)
put('scripts/setup/scenes/title_screen.ss', ('        items.push(spawn("Title Screen - Menu Item - Create"));\n', ''), ('        if(!SurgeEngine.mobile)\n            items.push(spawn("Title Screen - Menu Item - Mobile"));\n', ''))
put('src/core/engine.c', ('    engine_add_event_listener(ALLEGRO_EVENT_KEY_DOWN, NULL, a5_handle_hotkey);\n', ''))
for q, l in (('intro', 'levels/scenes/allegro_splash.lev'), ('intro', 'levels/scenes/thanks_for_playing.lev'), ('default', 'levels/scenes/thanks_for_playing.lev'), ('surge', 'levels/scenes/rate_game.lev'), ('classic', 'levels/scenes/rate_game.lev')): t = open(f'quests/{q}.qst').read(); t, n = re.subn(r'\nlevel +"' + l + '"', '', t); assert n, (q, l); open(f'quests/{q}.qst', 'w').write(t)
# a second pad brings the second player: Neon, whom the classic levels keep as a secret, and in the new ones too
put('src/scripting/surgeengine.c', ('    surgescript_vm_bind(vm, "SurgeEngine", "get_mobile", fun_getmobile, 0);\n', '    surgescript_vm_bind(vm, "SurgeEngine", "get_mobile", fun_getmobile, 0);\n    surgescript_vm_bind(vm, "SurgeEngine", "get_pads", fun_getpads, 0);\n'), ('static const char code_in_surgescript[];\n', 'static const char code_in_surgescript[];\nint al_get_num_joysticks(void);      /* how many pads are on */\nstatic surgescript_var_t* fun_getpads(surgescript_object_t* object, const surgescript_var_t** param, int num_params) { return surgescript_var_set_number(surgescript_var_create(), al_get_num_joysticks()); }\n'))
put('scripts/surge_the_rabbit/activate_neon_as_player2.ss', ('using SurgeEngine.Player;\n', 'using SurgeEngine;\nusing SurgeEngine.Player;\n'), ('        return Settings.wantNeonAsPlayer2 ||\n', '        return Settings.wantNeonAsPlayer2 || SurgeEngine.pads > 1 ||\n'))
for i in '123': put(f'levels/waterworks-zone-{i}.lev', ('"Waterworks Zone"\nplayers "Surge"\n', '"Waterworks Zone" "Activate Neon as Player 2"\nplayers "Surge" "None"\n'))
P
A=$W/a5; L=$(cd "$A"; { sed -n '/^set(ALLEGRO_SRC_\(FILES\|OPENGL_FILES\|SDL_FILES\)/,/)/p' cmake/FileList.cmake | grep -o 'src/.*\.c'; ls addons/{audio/audio.c,audio/audio_io.c,audio/kcm_*.c,audio/recorder.c,audio/sdl_audio.c,acodec/{acodec,helper,ogg,voc,wav}.c,font/*.c,image/{bmp,dds,identify,iio,pcx,png,tga}.c,memfile/memfile.c,physfs/*.c,primitives/*.c,ttf/ttf.c,color/color.c}; } | sed "s|^|$A/|")
I="-I$W/inc -I$A/include -I$W/physfs/src -I$W/ft/include -I$W/ss/src -I$LIBS/include/SDL2"; for a in audio acodec font image memfile physfs primitives ttf color native_dialog; do I="$I -I$A/addons/$a"; done
(cd "$W/physfs/src"; for f in physfs*.c; do cc $FLAGS -DPHYSFS_SUPPORTS_7Z=0 -DPHYSFS_SUPPORTS_DEFAULT=0 -DPHYSFS_SUPPORTS_ZIP=1 -c "$f" -o "$W/physfs/$f.o"; done; ar rcs "$W/libphysfs.a" "$W"/physfs/*.o); export EXTRA="$W/libphysfs.a"
MORE="-l:libvorbisfile.a -l:libvorbis.a -l:libogg.a -l:libpng.a -l:libz.a" compile opensurge "$I -Isrc -DALLEGRO_STATICLINK -DALLEGRO_LIB_BUILD -DALLEGRO_INTERNAL_UNSTABLE -DGAME_DATADIR=\\\"share\\\" -DWANT_GLES=1 -DWANT_FASTDRAW=1 -DWANT_BETTER_GAMEPAD=1 -std=gnu11 -fno-strict-aliasing" "ttf" gles.c dialog.c $(find src -name '*.c' ! -path 'src/misc/artwork/*') $L $(find "$W/ss/src/surgescript" -name '*.c')
python3 -I "$R/shelf/surge/sheet.py" themes/waterworks-zone-indoors.bg images/backgrounds/waterworks-zone-indoors.png
rm levels/scenes/allegro_splash.lev themes/scenes/allegro_splash.bg scripts/setup/scenes/allegro_splash.ss sprites/legacy/cutscenes/allegro.spr scripts/legacy/cutscenes/allegro.obj images/scenes/allegro_splash.png      # (2640 high: more than a Pi 3 can hold)
share characters fonts images inputs languages levels musics quests samples scripts sprites themes surge.cfg; licence LICENSE licenses/*.txt src/misc/copyright_data.csv "$A/LICENSE.txt"
