#!/bin/bash
# tests/aces_play.sh [seconds]: the console's Aces plays itself on a screen that is not there, forty times as fast: buttons, shops, fights, saves and all.
# Two journeys at once; each must be alive at the end, have come along the road, and have left a save that opens. SANE=1 with the sanitizers.
# Needs cage, wlr-randr, Pillow, and the game's pictures in build/aces (tools/aces_pack.py).
cd "$(dirname "$0")/.." || exit 2; T=${1:-40} W=$(mktemp -d); bad=0
if [ -n "$SANE" ]; then make -s B=build/asan CFLAGS="-g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer" build/asan/aces-game || exit 2; export BIN=build/asan/aces-game ASAN_OPTIONS=detect_leaks=0:detect_stack_use_after_return=0; else make -s build/aces-game || exit 2; fi
play() { SAVE=$W/$1 LINES_=2000 tools/aces_desk.sh 640x360 "run $1 $(($1 + 40)) 0 0 0" .3 pilot "$T" >"$W/$1.log" 2>&1 </dev/null; echo $? >"$W/$1.code"; LINES_=20 SAVE=$W/$1 tools/aces_desk.sh 640x360 .3 "say it opens" .3 >"$W/$1.again" 2>&1 </dev/null; echo $? >>"$W/$1.code"; }
play 0 & play 4 & wait
for c in 0 4; do
  n=$(grep -c "aces: stop\|aces: the throne" "$W/$c.log"); if [ "$(tr -d '\n' <"$W/$c.code")" = 00 ] && [ "$n" -ge 4 ] && ! grep -qE "ERROR: |runtime error" "$W/$c.log" "$W/$c.again"; then echo "ok    calling $c: $n stops in $T seconds, the last: $(grep "aces: stop\|throne" "$W/$c.log" | tail -1 | sed 's/.*aces: //')"
  else bad=$((bad + 1)); echo "FAULT calling $c: $n stops, ended with $(tr '\n' ' ' <"$W/$c.code")"; grep -vE "aces: (stop|ready)" "$W/$c.log" | tail -20; fi
done; rm -rf "$W"; echo "$bad faults"; [ $bad = 0 ]
