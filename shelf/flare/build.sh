# Flare: C++ on SDL 2, at home with pads. Its art was drawn anew at twice the size in February 2026: that is 3.4 GB unpacked and made for 1080 lines, too much for a Raspberry Pi 3. This is the game as it stood the day before, 333 MB and 540 lines, on today's engine.
src flareteam/flare-engine fdc6f6a486c1c7be5cf55cbc51125ae1d87ab19d; src flareteam/flare-game 33c57ff45b07f85fc954ebd8f283244904449d82 game; cd "$W/src"
D=src/SDLHardwareRenderDevice; cp "$R/shelf/flare/pieces.inc" src/
swap $D.h '	SDL_Texture *surface;
' '	SDL_Texture *surface; struct Pieces *pieces;
'
swap $D.cpp 'SDLHardwareImage::SDLHardwareImage(RenderDevice *_device' '#include "pieces.inc"
SDLHardwareImage::SDLHardwareImage(RenderDevice *_device'
swap $D.cpp '	, surface(NULL)
	, pixel_batch_surface(NULL)' '	, surface(NULL)
	, pieces(NULL)
	, pixel_batch_surface(NULL)'
swap $D.cpp '	if (surface)
		SDL_DestroyTexture(surface);' '	if (surface)
		SDL_DestroyTexture(surface);
	if (pieces)
		pieces_go(pieces);'
swap $D.cpp '	int w, h;
	SDL_QueryTexture(surface, NULL, NULL, &w, &h);
	return (surface ? w : 0);' '	int w, h;
	if (pieces) return pieces->w;
	SDL_QueryTexture(surface, NULL, NULL, &w, &h);
	return (surface ? w : 0);'
swap $D.cpp '	int w, h;
	SDL_QueryTexture(surface, NULL, NULL, &w, &h);
	return (surface ? h : 0);' '	int w, h;
	if (pieces) return pieces->h;
	SDL_QueryTexture(surface, NULL, NULL, &w, &h);
	return (surface ? h : 0);'
swap $D.cpp '	image->surface = IMG_LoadTexture(renderer, mods->locate(filename).c_str());

	if(image->surface == NULL) {' '	take(image, IMG_Load(mods->locate(filename).c_str()));

	if(image->surface == NULL && !image->pieces) {'
swap $D.cpp '			image->surface = SDL_CreateTextureFromSurface(renderer, static_cast<SDL_Surface*>(image_queue[i].surface));
			SDL_FreeSurface(static_cast<SDL_Surface*>(image_queue[i].surface));' '			take(image, static_cast<SDL_Surface*>(image_queue[i].surface));'
swap $D.cpp '		if(image->surface == NULL) {
			delete image;' '		if(image->surface == NULL && !image->pieces) {
			delete image;'
python3 -I - $D.cpp <<'P'
import sys, re; f = sys.argv[1]; s = open(f).read()
def cut(a, b, new):      # from a to the end of b
    global s; i = s.index(a); j = s.index(b, i) + len(b); s = s[:i] + new + s[j:]
cut("	SDL_Texture *surface = static_cast<SDLHardwareImage *>(r.image)->surface;", "return SDL_RenderCopy(renderer, surface, &src, &_dest);", "	return copy(renderer, static_cast<SDLHardwareImage *>(r.image), &src, &_dest, r.blend_mode == Renderable::BLEND_ADD ? SDL_BLENDMODE_ADD : SDL_BLENDMODE_BLEND, r.color_mod, r.alpha_mod);")
cut("	SDL_Texture *surface = static_cast<SDLHardwareImage *>(r->getGraphics())->surface;", "->surface, &src, &dest);", "	return copy(renderer, static_cast<SDLHardwareImage *>(r->getGraphics()), &src, &dest, SDL_BLENDMODE_BLEND, r->color_mod, r->alpha_mod);")
open(f, 'w').write(s)
P
# a pad from the start, and no arrow, whatever is plugged in; no questions about language and mouse; as many lines as fit a television twice over
swap src/InputState.cpp '	, mode(MODE_KEYBOARD_AND_MOUSE)' '	, mode(MODE_JOYSTICK)'; swap src/CursorManager.cpp '	if (settings->hardware_cursor || !show_cursor) return;' '	return;'; swap src/SDLInputState.cpp '	while (SDL_PollEvent (&event)) {' '	while (SDL_PollEvent (&event)) {
		if (event.type >= SDL_MOUSEMOTION && event.type <= SDL_MOUSEWHEEL) continue;'
sed -i -E '/"(setup_language|setup_mousemove|no_mouse)"/s/"0", /"1", /; /"(mouse_aim|pause_on_focus_loss|mute_on_focus_loss)"/s/"1", /"0", /; /"joystick_prompts"/s/"0", /"1", /' src/Settings.cpp
f=$(sed -n 's|^	\./\(src/[A-Za-z0-9_]*\.cpp\)$|\1|p' CMakeLists.txt); [ "$(wc -l <<<"$f")" -gt 100 ]
MORE=-lz compile flare '-Isrc -std=c++11 -DDATA_INSTALL_DIR=\"share\"' "mixer image ttf" $f
mkdir -p "$O/share/mods"; cp -R mods/default ../game/mods/fantasycore ../game/mods/empyrean_campaign mods/mods.txt "$O/share/mods/"; cd "$O/share/mods"; sed -i -E 's/^virtual_height=.*/virtual_height=540/' fantasycore/engine/resolutions.txt
# the letters of these languages are not among its own: the console would have to bring 12 MB more
for l in hi_IN ja ko th_TH zh zh_TW; do sed -i "/^$l=/d" default/engine/languages.txt; sed -i "/^style=$l,/d" fantasycore/engine/font_settings.txt; rm -f ./*/languages/*."$l".po; done; rm -f ./*/languages/*.pot
licence "$W/src/COPYING" "$W/src/CREDITS.engine.txt" "$W/game/CREDITS.txt"; cp "$W/game/LICENSE.txt" "$O/licences/CC-BY-SA-3.0.txt"
