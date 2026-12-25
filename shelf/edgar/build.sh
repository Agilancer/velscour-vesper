# The Legend of Edgar: plain C on SDL 2, drawn for 640 x 480. Pads press its keys (keys.h), and it is told what those are called on a pad: it explains itself with them.
src riksweeney/edgar 94d76ebe6a1533caefc89d9201ac3fc4ee974703
grep -E '^_(MAIN|CORE)_OBJS' makefile | grep -oE '[a-z_0-9]+\.o' | sort -u | sed 's/\.o$/.c/' >"$W/names"; f=$(find src -name '*.c' | awk -F/ 'NR == FNR { n[$1]; next } $NF in n' "$W/names" - | sort)
printf '#include "../headers.h"\nvoid savePNG(SDL_Surface *s, char *f) { IMG_SavePNG(s, f); }\n' >src/graphics/save_png.c      # (what it keeps of a picture; libpng is not wanted for that)
swap src/input.c '		STRNCPY(text, SDL_GetKeyName(key), MAX_VALUE_LENGTH);' '		static const struct { int k; const char *n; } N[] = {{SDLK_SPACE, "A"}, {SDLK_LCTRL, "X"}, {SDLK_LALT, "B"}, {SDLK_c, "Y"}, {SDLK_a, "LS"}, {SDLK_z, "BACK"}, {SDLK_COMMA, "LB"}, {SDLK_PERIOD, "RB"}, {SDLK_p, "START"}}; const char *n = SDL_GetKeyName(key); for (int i = 0; i < 9; i++) if (N[i].k == key) n = N[i].n;
		STRNCPY(text, n, MAX_VALUE_LENGTH);'
swap data/scripts/tutorial_intro.dat 'press Escape and use the Up and Down arrow keys to choose an option. Press Return to select it.' 'press START and use Up and Down to choose an option. Press A to select it.'
OWN=-DLOGICAL MORE=-lz compile edgar '-DVERSION=1.37 -DRELEASE=1 -DDEV=0 -DINSTALL_PATH="\"share/\"" -DLOCALE_DIR="\"share/locale/\"" -DUNIX=1' "mixer image ttf" $f
share data font gfx icons music sound; licence doc/license; [ ! -f readme.txt ] || licence readme.txt
