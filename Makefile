# Velscour Vesper. `make` builds into build/, `make install DESTDIR=...` lays it out as the console has it.
CC ?= cc
CFLAGS ?= -O2 -pipe
W = -std=c11 -Wall -Wextra -Wno-misleading-indentation -Wno-format-truncation -Wno-cast-function-type -Wno-unused-function -Wno-restrict
PC = $(shell pkg-config --cflags --libs $(1))
B = build
UI = main resident scene skies shine show boot pages ports roms files shelf update widgets gfx window sound net
all: $(B)/vesper-ember $(B)/vesper-drop $(B)/vesper-files $(B)/vesperd $(B)/vesper-web $(B)/vesper-ui $(B)/aces-game $(B)/jwj-game $(B)/vesperwrithe-game $(B)/retro-game
$(B):
	mkdir -p $(B)
$(B)/xdg-shell.h: protocol/xdg-shell.xml | $(B)
	wayland-scanner client-header $< $@
$(B)/xdg-shell.c: protocol/xdg-shell.xml | $(B)
	wayland-scanner private-code $< $@
$(B)/common.o: src/common.c src/common.h | $(B)
	$(CC) $(CFLAGS) $(W) -c $< -o $@
$(B)/vesperd: src/vesperd.c src/pads.c src/pads.h $(B)/common.o
	$(CC) $(CFLAGS) $(W) src/vesperd.c src/pads.c $(B)/common.o -o $@ $(LDFLAGS)
$(B)/vesper-ember: src/ember.c $(B)/common.o
	$(CC) $(CFLAGS) $(W) src/ember.c $(B)/common.o -o $@ $(LDFLAGS) -lm
$(B)/vesper-web: src/web.c src/json.h $(B)/common.o
	$(CC) $(CFLAGS) $(W) src/web.c $(B)/common.o -o $@ $(LDFLAGS) $(call PC,libcurl libcrypto zlib) -lpthread
$(B)/ui-%.o: src/ui/%.c src/ui/ui.h src/ui/gfx.h src/ui/window.h src/common.h src/pads.h src/systems.h src/files.h $(B)/xdg-shell.h
	$(CC) $(CFLAGS) $(W) -c $< -o $@
$(B)/vesper-drop: src/drop.c $(B)/systems.o $(B)/common.o
	$(CC) $(CFLAGS) $(W) $^ -o $@ $(LDFLAGS) -lpthread
$(B)/vesper-files: src/files.c src/files.h $(B)/common.o
	$(CC) $(CFLAGS) $(W) src/files.c $(B)/common.o -o $@ $(LDFLAGS)
$(B)/vesper-ui: $(UI:%=$(B)/ui-%.o) $(B)/xdg-shell.c $(B)/common.o $(B)/systems.o src/ui/keynames.c
	$(CC) $(CFLAGS) $(W) $^ -o $@ $(LDFLAGS) $(call PC,wayland-client wayland-egl egl glesv2 alsa libsystemd) -lm -lpthread
# Aces of the Hollow, the console's own game (its pictures and sounds: tools/aces_pack.py, laid into /usr/share/aces)
ACES = main road fight look fx pad snd rules
$(B)/aces-%.o: games/aces/%.c games/aces/aces.h games/page/pace.h games/aces/rules.h games/aces/data.inc src/ui/gfx.h src/ui/window.h src/common.h | $(B)
	$(CC) $(CFLAGS) $(W) -c $< -o $@
$(B)/aces-game: $(ACES:%=$(B)/aces-%.o) $(B)/page-pace.o $(B)/ui-gfx.o $(B)/ui-window.o $(B)/xdg-shell.c $(B)/common.o
	$(CC) $(CFLAGS) $(W) $^ -o $@ $(LDFLAGS) $(call PC,wayland-client wayland-egl egl glesv2 alsa libmpg123) -lm -lpthread
# Browser games as they are, in a player of the console's own (games/page/): Jump World Jamie (its scripts: tools/jwj_pack.py, laid into /usr/share/jwj)
# and Vesperwrithe (system/bin/vesperwrithe-build, laid into /usr/share/vesperwrithe)
PAGE = page pace canvas chip shape text load synth music lists
TEXT = { echo 'const char $(1)[] = {'; od -An -v -tu1 $(2) | tr -s ' \n' ',' | sed 's/^,//'; echo '0};'; }
$(B)/page.js.c: games/page/page.js | $(B)
	$(call TEXT,page_js,$<) > $@
$(B)/%-own.js.c: games/%/own.js | $(B)
	$(call TEXT,game_js,$<) > $@
$(B)/page-%.o: games/page/%.c games/page/page.h games/page/pace.h games/page/canvas.h src/ui/window.h src/common.h $(B)/xdg-shell.h | $(B)
	$(CC) $(CFLAGS) -O3 $(W) -Wno-missing-field-initializers $(shell pkg-config --cflags javascriptcoregtk-4.1) -c $< -o $@
PLAYER = $(PAGE:%=$(B)/page-%.o) $(B)/page.js.c $(B)/ui-gfx.o $(B)/ui-window.o $(B)/xdg-shell.c $(B)/common.o
PLAY = $(CC) $(CFLAGS) -O3 $(W) -Wno-missing-field-initializers $(filter-out %.h,$^) -o $@ $(LDFLAGS) $(call PC,javascriptcoregtk-4.1 wayland-client wayland-egl egl glesv2 alsa $(MORE)) -l:libdeflate.a -lm -lpthread      # (libdeflate inside: a card that was made before it was used has it not)
$(B)/jwj-game: games/jwj/jwj.c $(B)/jwj-own.js.c $(PLAYER) games/page/page.h
	$(PLAY)
$(B)/vesperwrithe-game: MORE = libmpg123
$(B)/vesperwrithe-game: games/vesperwrithe/vw.c $(B)/vesperwrithe-own.js.c $(PLAYER) games/page/page.h
	$(PLAY)
$(B)/orphaxon-game: games/orphaxon/orphaxon.c $(B)/orphaxon-own.js.c $(PLAYER) games/page/page.h      # (on the shelf: shelf/orphaxon)
	$(PLAY)
# Secret Handshake Z (on the shelf: shelf/shz) has its own copy of the chip's part, with larger pages (games/shz/chip.patch), so that the other games' packs stay as they are
$(B)/shz/chip.o: games/page/chip.c games/shz/chip.patch games/page/canvas.h games/page/page.h games/page/pace.h | $(B)
	rm -rf $(@D) && mkdir -p $(@D) && cp $< $(@D)/ && patch -s -F0 -p3 -d $(@D) < games/shz/chip.patch || { rm -f $@; exit 1; }
	$(CC) $(CFLAGS) -O3 $(W) -Wno-missing-field-initializers -Igames/page $(shell pkg-config --cflags javascriptcoregtk-4.1) -c $(@D)/chip.c -o $@
$(B)/shz-game: games/shz/shz.c $(B)/shz-own.js.c $(B)/shz/chip.o $(filter-out $(B)/page-chip.o,$(PLAYER)) games/page/page.h
	$(PLAY)
# Velscour: the same player, and in its page a whole 2D context, a document with styles and layout, and pads (docs/VELSCOUR.md)
VSJS = $(addprefix games/velscour/,ctx.js css.js dom.js motion.js layout.js paint.js frame.js)
$(B)/velscour-page.js.c: games/page/page.js $(VSJS) | $(B)
	{ sed '/^\/\/@full/,$$d' $<; cat $(VSJS); sed '1,/^\/\/@full/d' $<; } > $(B)/velscour-page.js
	$(call TEXT,page_js,$(B)/velscour-page.js) > $@
$(B)/velscour-game: LDFLAGS += -l:libwebpdecoder.a      # (its pictures: inside, like libdeflate)
$(B)/velscour-game: games/velscour/velscour.c $(B)/velscour-page.js.c $(filter-out $(B)/page.js.c,$(PLAYER)) games/page/page.h games/page/canvas.h
	$(PLAY)
# Velscour Defense (on the shelf: shelf/velscourdefense) has Velscour's page and hooks, with what games/defense/page.patch adds to them: pictures for borders, animations told by half
$(B)/defense/velscour.c: games/velscour/velscour.c $(VSJS) games/defense/page.patch | $(B)
	rm -rf $(@D) && mkdir -p $(@D) && cp $(VSJS) $< $(@D)/ && patch -s -F0 -p3 -d $(@D) < games/defense/page.patch || { rm -f $@; exit 1; }
$(B)/defense/page.js.c: games/page/page.js $(B)/defense/velscour.c
	{ sed '/^\/\/@full/,$$d' $<; cat $(VSJS:games/velscour/%=$(@D)/%); sed '1,/^\/\/@full/d' $<; } > $(@D)/page.js
	$(call TEXT,page_js,$(@D)/page.js) > $@
$(B)/defense-game: override CFLAGS += -I$(B)/defense -Igames/velscour
$(B)/defense-game: LDFLAGS += -l:libwebpdecoder.a
$(B)/defense-game: games/defense/defense.c $(B)/defense/page.js.c $(filter-out $(B)/page.js.c,$(PLAYER)) games/page/page.h games/page/canvas.h
	$(PLAY)
# The consoles of old: a player for libretro cores (the cores themselves: tools/cores.sh, laid into /usr/lib/vesper/cores)
$(B)/systems.o: src/systems.c src/systems.h src/common.h | $(B)
	$(CC) $(CFLAGS) $(W) -c $< -o $@
$(B)/retro-game: games/retro/player.c $(B)/systems.o $(B)/ui-gfx.o $(B)/ui-window.o $(B)/xdg-shell.c $(B)/common.o src/systems.h
	$(CC) $(CFLAGS) -O3 $(W) $(filter-out %.h,$^) -o $@ $(LDFLAGS) $(call PC,wayland-client wayland-egl egl glesv2 alsa zlib) -lm -lpthread -ldl
L = $(DESTDIR)/usr/lib/vesper
S = $(DESTDIR)/usr/share/vesper
install: all
	install -d $(L) $(S)/art $(S)/fonts $(S)/library $(S)/sounds $(S)/backgrounds/thumb
	install -m755 $(B)/vesper-ember $(B)/vesper-drop $(B)/vesper-files $(B)/vesperd $(B)/vesper-web $(B)/vesper-ui system/bin/* $(L)/
	install -m755 $(B)/aces-game $(L)/aces
	install -m755 $(B)/jwj-game $(L)/jwj
	install -m755 $(B)/vesperwrithe-game $(L)/vesperwrithe
	install -m755 $(B)/retro-game $(L)/retro
	if [ -f build/cores/mgba.so ]; then rm -rf $(L)/cores; mkdir -p $(L)/cores; cp -r build/cores/* $(L)/cores/; fi
	if [ -x build/cdogs/cdogs ]; then install -m755 build/cdogs/cdogs $(L)/cdogs; rm -rf $(S)/cdogs; cp -R build/cdogs/share $(S)/cdogs; fi      # (C-Dogs SDL: tools/cdogs.sh)
	[ ! -x build/esbuild ] || install -m755 build/esbuild $(L)/esbuild      # (tools/esbuild.sh; the console puts newer versions of Vesperwrithe together with it)
	install -m644 share/art/*.png $(S)/art/
	install -m644 share/sounds/* $(S)/sounds/
	install -m644 share/backgrounds/*.png $(S)/backgrounds/
	install -m644 share/backgrounds/thumb/*.png $(S)/backgrounds/thumb/
	install -m644 share/fonts/* $(S)/fonts/
	rm -rf $(S)/cursors; cp -R share/cursors $(S)/cursors
	if [ -f build/sounds/list.txt ]; then rm -rf $(S)/sounds/more; cp -R build/sounds $(S)/sounds/more; fi      # (what there is to choose from: tools/sound_bake.py)
	mkdir -p $(S)/show; cp share/show/skits.txt $(S)/show/; if [ -f build/show/cast.png ]; then cp build/show/cast*.png build/show/cast*.txt $(S)/show/; fi      # (the screensaver, and its cast if it has been baked: tools/show_bake.py)
	mkdir -p $(S)/resident; install -m644 share/resident/* $(S)/resident/      # (who lives on Home: tools/make_residents.py)
	install -m644 share/library/* $(S)/library/
	rm -rf $(S)/roms; if [ -f build/homebrew/.at ]; then cp -R build/homebrew $(S)/roms; rm -f $(S)/roms/.at; fi      # (the free games of the consoles of old: tools/homebrew.sh)
	[ -f $(L)/cores/mrboom.so ] || rm -f $(S)/library/mrboom*      # (and so with Mr. Boom: a core of tools/cores.sh)
	[ -x $(L)/cdogs ] || rm -f $(S)/library/cdogs*      # (where C-Dogs has not been built it has no tile either)
	install -m644 share/boot.html share/drop.html share/settings.default share/os share/pads.txt $(S)/
	install -m644 games/vesperwrithe/slab.js $(S)/vesperwrithe-slab.js
	sed -n 's/^#define VV_VERSION "\(.*\)"/\1/p' src/common.h > $(S)/version
clean:
	rm -rf $(B)
.PHONY: all install clean
