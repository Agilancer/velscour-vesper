#!/bin/bash
# tests/home_test.sh: the whole console on a virtual screen, driven by its buttons: a game started from its tile, held, let go, ended; and home with the last played game first.
# Needs what tools/desk.sh needs, and the native games packed (build/aces, build/jwj, build/vesperwrithe). A minute and a half.
cd "$(dirname "$0")/.." || exit 2; DESK=$(mktemp -d); export DESK; bad=0; trap 'tools/desk.sh stop; sleep 1; rm -rf "$DESK"' EXIT
ok() { if [ "$2" = 1 ]; then echo "ok    $1"; else echo "FAULT $1   ($(tools/desk.sh do state 2>&1))"; tail -15 "$DESK/log"; bad=$((bad + 1)); fi; }
press() { for k in "$@"; do tools/desk.sh do press "$k" >/dev/null 2>&1; sleep .4; done; }
until_() { for _ in $(seq "${2:-60}"); do tools/desk.sh do state 2>/dev/null | grep -qE "$1" && { echo 1; return; }; sleep .5; done; echo 0; }
[ -f build/aces/names.txt ] && [ -f build/jwj/map.png ] && [ -f build/vesperwrithe/game.js ] || { echo "the native games are not packed: docs/DEVELOPING.md says how"; exit 2; }
tools/desk.sh start 1280x720 >/dev/null 2>&1; ok "home is up" "$(until_ 'home - ui=[1-9]')"; sleep 14      # (the start-up film; a button would only skip it)
press right a; ok "the second tile, Jump World Jamie, is started with A, and the screens leave" "$(until_ 'playing jwj ui=0')"; sleep 1
press guide; ok "the guide button holds it under the menu" "$(until_ 'held jwj ui=[1-9]')"; sleep 1.5
press a; ok "Resume lets it go on" "$(until_ 'playing jwj ui=0')"; tools/desk.sh do quit >/dev/null; ok "it ends, and home is back" "$(until_ 'home jwj ui=[1-9]')"; sleep 4
grep -qs '^played=[0-9]' "$DESK/data/library/jwj.game"; ok "it is remembered as played" $((!$?))
press right a; ok "so it stands first now, and Aces of the Hollow second" "$(until_ 'playing aces ui=0')"; tools/desk.sh do quit >/dev/null; ok "that ends as well" "$(until_ 'home aces ui=[1-9]')"
sleep 4; press right right a; ok "and Vesperwrithe third: it plays with no browser" "$(until_ 'playing vesperwrithe ui=0')"; sleep 3; pgrep -f vesper-web >/dev/null; ok "(none is there)" $?; tools/desk.sh do quit >/dev/null; ok "it ends too" "$(until_ 'home vesperwrithe ui=[1-9]')"
sleep 4; press right right right a; sleep 1.5; press a; ok "the ports lie in a folder behind them; C-Dogs is the first in it" "$(until_ 'playing cdogs ui=0')"; sleep 1; tools/desk.sh do quit >/dev/null; ok "it ends" "$(until_ 'home cdogs ui=[1-9]')"
sleep 4; press right a; ok "the folder is there again, on the game that was played: Mr. Boom lies beside it" "$(until_ 'playing mrboom ui=0')"; sleep 1; tools/desk.sh do quit >/dev/null; until_ 'home mrboom ui=[1-9]' >/dev/null; sleep 4; press a; ok "and stands first in it when one comes back" "$(until_ 'playing mrboom ui=0')"; sleep 1; tools/desk.sh do quit >/dev/null; until_ 'home mrboom ui=[1-9]' >/dev/null
sleep 4; press b; sleep 1; press left left left a; ok "it was played last, but the owner's own games stay on the left" "$(until_ 'playing vesperwrithe ui=0')"; tools/desk.sh do quit >/dev/null; until_ 'home vesperwrithe ui=[1-9]' >/dev/null
sleep 4; press down right right a down down a down down down down down right down right b b; grep -qs '^own_first=off' "$DESK/data/settings.conf"; ok "that can be turned off in Settings" $((!$?)); grep -qs '^ports_folder=off' "$DESK/data/settings.conf"; ok "and the folder too" $((!$?)); sleep 1; press up right a; ok "then what was played last stands first, whoever made it, on home itself" "$(until_ 'playing mrboom ui=0')"; tools/desk.sh do quit >/dev/null; until_ 'home mrboom ui=[1-9]' >/dev/null
velvet() { tools/desk.sh shot "$DESK/v.png" >/dev/null 2>&1; python3 -c 'import sys; from PIL import Image; b = Image.open(sys.argv[1]).convert("RGB").crop((0, 0, 1280, 45)).resize((64, 3)).tobytes(); print(int(sum(b[i] > 40 and b[i] > 3 * b[i + 1] and b[i] > 2 * b[i + 2] for i in range(0, len(b), 3)) > 100))' "$DESK/v.png"; }      # is the theatre's valance across the top?
[ -f build/show/cast.txt ] || { echo "the screensaver's cast is not baked: docs/DEVELOPING.md says how"; exit 2; }
sleep 4; press down right right a down down a down down down down down down down down down; ok "in Settings there is no theatre" $((1 - $(velvet))); press a; sleep 4; ok "See it now: the theatre's curtain is there" "$(velvet)"
press a; sleep 4; ok "a button ends it, and does nothing else (it was A, on See it now)" $((1 - $(velvet))); press a; sleep 4; ok "the next one does" "$(velvet)"; press b
echo "$bad faults"; exit $((bad > 0))
