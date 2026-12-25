# Azimuth: C, lines and sounds of its own, drawn with old OpenGL (shelf/oldgl.c). Its pages wanted a mouse: hop.inc
src mdsteele/azimuth b919661a0025d2dad931830ddcaaed545ba1ceae; cp "$R/shelf/azimuth/hop.inc" src/azimuth/gui/
E=src/azimuth/gui/event.c
python3 -I - $E <<'P'
import sys; f = sys.argv[1]; s = open(f).read(); a = s.index('bool az_get_mouse_position('); b = s.index('bool az_is_key_held('); s = s[:a] + s[b:]
a = 'bool az_poll_event('; assert s.count(a) == 1; s = s.replace(a, '#include <math.h>\n#include <stdlib.h>\n#include "azimuth/gui/hop.inc"\n' + a)
a = '  SDL_Event sdl_event;\n  while (SDL_PollEvent(&sdl_event)) {'; assert s.count(a) >= 1; i = s.rindex(a); s = s[:i] + '  if (hop_up) { hop_up = false; event->kind = AZ_EVENT_KEY_DOWN; event->key.id = AZ_KEY_UP_ARROW; event->key.command = event->key.shift = false; event->key.character = 0; return true; }\n' + s[i:]
a = '        event->kind = AZ_EVENT_KEY_DOWN;\n        event->key.id = sdl_key_to_az_key('; assert s.count(a) == 1; s = s.replace(a, '        if (hop_key(sdl_event.key.keysym.sym, event)) return true;\n' + a)
a = '  return (bool)SDL_GetKeyboardState(NULL)[SDL_GetScancodeFromKey(az_key_to_sdl_key(key))];'; assert s.count(a) == 1; s = s.replace(a, '  return SDL_GetKeyboardState(NULL)[SDL_GetScancodeFromKey(az_key_to_sdl_key(key))] || (key == AZ_KEY_UP_ARROW && SDL_GetKeyboardState(NULL)[SDL_SCANCODE_RETURN]);')
for w in ('SDL_MOUSEBUTTONDOWN', 'SDL_MOUSEBUTTONUP', 'SDL_MOUSEMOTION'): a = f'      case {w}:\n'; assert s.count(a) == 1; s = s.replace(a, a + '        continue;\n')
open(f, 'w').write(s)
P
swap src/azimuth/view/button.c 'void az_tick_button(' 'void hop_button(int x, int y);
void az_tick_button('; swap src/azimuth/view/button.c '  int x, y;
  if (is_active &&' '  int x, y;
  if (is_active) { double X = 0, Y = 0; for (int i = 0; i < button->polygon.num_vertices; ++i) X += button->polygon.vertices[i].x, Y += button->polygon.vertices[i].y; hop_button(xoff + button->x + X / button->polygon.num_vertices, yoff + button->y + Y / button->polygon.num_vertices); }
  if (is_active &&'
swap src/azimuth/view/cursor.c '  if (!az_get_mouse_position(&x, &y)) return;' '  return;'
swap src/azimuth/gui/screen.c '  SDL_GL_SwapWindow(window);' '  void hop_picture(void); hop_picture(); SDL_GL_SwapWindow(window);'; sed -i 's/  glLineWidth(current_screen_scale);/  glLineWidth(current_screen_scale < 2 ? current_screen_scale : 2);/' src/azimuth/gui/screen.c
# the guns: LB chooses the first, RB the second of the two that work together; BACK: rockets or bombs
P='void own_choose(az_player_t *p, int key) {
  if (key == AZ_KEY_B) { az_select_ordnance(p, p->ordnance == AZ_ORDN_ROCKETS ? AZ_ORDN_BOMBS : AZ_ORDN_ROCKETS); return; }
  az_gun_t *g = key == AZ_KEY_L ? &p->gun1 : &p->gun2, other = key == AZ_KEY_L ? p->gun2 : p->gun1; if (p->gun1 == AZ_GUN_NONE) return;
  for (int i = 1; i <= 9; i++) { int n = (*g + i) % 9; if (n == AZ_GUN_NONE ? key != AZ_KEY_R : n == (int)other || !az_has_upgrade(p, AZ_UPG_GUN_CHARGE + (n - AZ_GUN_CHARGE))) continue; *g = n; break; } }
'; swap src/azimuth/state/player.c 'void az_select_ordnance(az_player_t *player, az_ordnance_t ordn) {' '#include "azimuth/util/key.h"
void az_select_ordnance(az_player_t *player, az_ordnance_t ordn);
'"$P"'void az_select_ordnance(az_player_t *player, az_ordnance_t ordn) {'
sed -i 's|          // Handle the keystroke:|          { void own_choose(az_player_t *p, int key); if (event.key.id == AZ_KEY_B \|\| event.key.id == AZ_KEY_L \|\| event.key.id == AZ_KEY_R) { own_choose(\&state.ship.player, event.key.id); break; } }|' src/azimuth/control/space.c; grep -q own_choose src/azimuth/control/space.c
for k in 'ESCAPE:START' 'RETURN:A' 'C:X' 'X:B' 'Z:Y' 'B:BACK' 'L:LB' 'R:RB' 0:BACK 1:LB 2:LB 3:LB 4:LB 5:RB 6:RB 7:RB 8:RB 9:BACK; do sed -i "s/^    case AZ_KEY_${k%%:*}: return .*/    case AZ_KEY_${k%%:*}: return \"${k#*:}\";/" src/azimuth/util/key.c; done
swap src/azimuth/view/hud.c 'using the corresponding\n' 'with LB and RB.\n'; swap src/azimuth/view/hud.c 'keys, as shown below.  Combine up to two guns at once.' 'Combine up to two guns at once.'
swap data/rooms/planet.txt 'Use [$l] [$u] [$r] keys to fly.' 'Turn with the stick, fly with [A].'
f=$(ls data/music/*.txt | sort; ls data/rooms/*.txt | sort); f=$(sort <<<"$f"); mkdir blob; cat $f >blob/resources; sh src/azimuth/system/generate_blob_index.sh blob/index.c $f; (cd blob; ld -r -b binary resources -o ../blob.o)
OLDGL=1 EXTRA=$PWD/blob.o compile azimuth '-Isrc -std=gnu99 -DNDEBUG' "" $(find src/azimuth -name '*.c' | sort) blob/index.c; licence LICENSE
