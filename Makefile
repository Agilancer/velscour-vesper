# Velscour Vesper. `make` builds into build/, `make install DESTDIR=...` lays it out as the console has it.
CC ?= cc
CFLAGS ?= -O2 -pipe
W = -std=c11 -Wall -Wextra -Wno-misleading-indentation -Wno-format-truncation -Wno-cast-function-type -Wno-unused-function -Wno-restrict
PC = $(shell pkg-config --cflags --libs $(1))
B = build
UI = main scene boot pages widgets gfx window sound net
all: $(B)/vesper-ember $(B)/vesperd $(B)/vesper-web $(B)/vesper-ui $(B)/aces-game $(B)/jwj-game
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
$(B)/ui-%.o: src/ui/%.c src/ui/ui.h src/ui/gfx.h src/ui/window.h src/common.h src/pads.h $(B)/xdg-shell.h
	$(CC) $(CFLAGS) $(W) -c $< -o $@
$(B)/vesper-ui: $(UI:%=$(B)/ui-%.o) $(B)/xdg-shell.c $(B)/common.o src/ui/keynames.c
	$(CC) $(CFLAGS) $(W) $^ -o $@ $(LDFLAGS) $(call PC,wayland-client wayland-egl egl glesv2 alsa libsystemd) -lm -lpthread
# Aces of the Hollow, the console's own game (its pictures and sounds: tools/aces_pack.py, laid into /usr/share/aces)
ACES = main road fight look fx pad snd rules
$(B)/aces-%.o: games/aces/%.c games/aces/aces.h games/aces/rules.h games/aces/data.inc src/ui/gfx.h src/ui/window.h src/common.h | $(B)
	$(CC) $(CFLAGS) $(W) -c $< -o $@
$(B)/aces-game: $(ACES:%=$(B)/aces-%.o) $(B)/ui-gfx.o $(B)/ui-window.o $(B)/xdg-shell.c $(B)/common.o
	$(CC) $(CFLAGS) $(W) $^ -o $@ $(LDFLAGS) $(call PC,wayland-client wayland-egl egl glesv2 alsa libmpg123) -lm -lpthread
# Jump World Jamie, the browser game itself, in a small player of its own (its scripts: tools/jwj_pack.py, laid into /usr/share/jwj)
$(B)/browser.c: games/jwj/browser.js | $(B)
	{ echo 'const char browser_js[] = {'; od -An -v -tu1 $< | tr -s ' \n' ',' | sed 's/^,//'; echo '0};'; } > $@
$(B)/jwj-%.o: games/jwj/%.c games/jwj/jwj.h src/ui/window.h src/common.h $(B)/xdg-shell.h | $(B)
	$(CC) $(CFLAGS) -O3 $(W) -Wno-missing-field-initializers $(shell pkg-config --cflags javascriptcoregtk-4.1) -c $< -o $@
$(B)/jwj-game: $(B)/jwj-main.o $(B)/jwj-canvas.o $(B)/jwj-synth.o $(B)/browser.c $(B)/ui-gfx.o $(B)/ui-window.o $(B)/xdg-shell.c $(B)/common.o
	$(CC) $(CFLAGS) $(W) $^ -o $@ $(LDFLAGS) $(call PC,javascriptcoregtk-4.1 wayland-client wayland-egl egl glesv2 alsa) -lm -lpthread
L = $(DESTDIR)/usr/lib/vesper
S = $(DESTDIR)/usr/share/vesper
install: all
	install -d $(L) $(S)/art $(S)/fonts $(S)/library $(S)/sounds $(S)/backgrounds/thumb
	install -m755 $(B)/vesper-ember $(B)/vesperd $(B)/vesper-web $(B)/vesper-ui system/bin/* $(L)/
	install -m755 $(B)/aces-game $(L)/aces
	install -m755 $(B)/jwj-game $(L)/jwj
	install -m644 share/art/*.png $(S)/art/
	install -m644 share/sounds/* $(S)/sounds/
	install -m644 share/backgrounds/*.png $(S)/backgrounds/
	install -m644 share/backgrounds/thumb/*.png $(S)/backgrounds/thumb/
	install -m644 share/fonts/* $(S)/fonts/
	install -m644 share/library/* $(S)/library/
	install -m644 share/boot.html share/settings.default share/os $(S)/
	sed -n 's/^#define VV_VERSION "\(.*\)"/\1/p' src/common.h > $(S)/version
clean:
	rm -rf $(B)
.PHONY: all install clean
