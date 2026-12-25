# Project: Starfighter: plain C on SDL 2. It knows game controllers by itself; BACK leaves and both shoulders change over, where the left one left. It asks Pango, a large library, where a line of text may be broken: after a space will do (pango.h).
src pr-starfighter/starfighter 315d0456723e19a153dbc5ef37d5cfb27b4cb36c
swap src/cutscene.c 'Press [Escape] to skip' 'Press BACK to skip'; swap src/player.c 'case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:' 'case SDL_CONTROLLER_BUTTON_MISC1:'; swap src/player.c 'case SDL_CONTROLLER_BUTTON_BACK:' 'case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:'; swap src/player.c 'case SDL_CONTROLLER_BUTTON_MISC1:' 'case SDL_CONTROLLER_BUTTON_BACK:'; mkdir -p src/pango; cp "$R/shelf/starfighter/pango.h" src/pango/pango-break.h
compile starfighter '-DVERSION="\"2.5\"" -DPACKAGE_VERSION="\"2.5\"" -DDATADIR="\"share\"" -Isrc' "mixer image ttf" src/*.c
share data gfx music sound; licence COPYING LICENSES README.txt
