# Velscour Vesper. `make` builds into build/, `make install DESTDIR=...` lays it out as the console has it.
CC ?= cc
CFLAGS ?= -O2 -pipe
W = -std=c11 -Wall -Wextra -Wno-misleading-indentation -Wno-format-truncation -Wno-cast-function-type -Wno-unused-function -Wno-restrict
PC = $(shell pkg-config --cflags --libs $(1))
B = build
UI = main lid pages widgets gfx window sound net
all: $(B)/vesperd $(B)/vesper-web $(B)/vesper-ui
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
$(B)/vesper-web: src/web.c src/json.h $(B)/common.o
	$(CC) $(CFLAGS) $(W) src/web.c $(B)/common.o -o $@ $(LDFLAGS) $(call PC,libcurl libcrypto zlib) -lpthread
$(B)/ui-%.o: src/ui/%.c src/ui/ui.h src/ui/gfx.h src/common.h src/pads.h $(B)/xdg-shell.h
	$(CC) $(CFLAGS) $(W) -c $< -o $@
$(B)/vesper-ui: $(UI:%=$(B)/ui-%.o) $(B)/xdg-shell.c $(B)/common.o src/ui/keynames.c
	$(CC) $(CFLAGS) $(W) $^ -o $@ $(LDFLAGS) $(call PC,wayland-client wayland-egl egl glesv2 alsa libsystemd) -lm -lpthread
L = $(DESTDIR)/usr/lib/vesper
S = $(DESTDIR)/usr/share/vesper
install: all
	install -d $(L) $(S)/art/case $(S)/fonts $(S)/library
	install -m755 $(B)/vesperd $(B)/vesper-web $(B)/vesper-ui system/bin/* $(L)/
	install -m644 share/art/*.png $(S)/art/
	install -m644 share/art/case/* $(S)/art/case/
	install -m644 share/fonts/* $(S)/fonts/
	install -m644 share/library/* $(S)/library/
	install -m644 share/boot.html share/settings.default share/os $(S)/
	sed -n 's/^#define VV_VERSION "\(.*\)"/\1/p' src/common.h > $(S)/version
clean:
	rm -rf $(B)
.PHONY: all install clean
