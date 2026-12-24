#!/bin/bash
# tests/show_play.sh [act ...]: the screensaver's acts (share/show/skits.txt), each played a minute long, four at a time, by the screens built with the address and undefined-behaviour sanitizers.
# About a minute and a half for all of them. The three games must have been packed (tools/setup.sh games).
cd "$(dirname "$0")/.." || exit 2; [ -f build/show/cast.txt ] || { echo "the cast is not baked: docs/DEVELOPING.md says how"; exit 2; }
DESK=$(mktemp -d); export DESK; trap 'tools/desk.sh stop; sleep 1; rm -rf "$DESK"' EXIT; tools/desk.sh start 640x360 >/dev/null 2>&1; sleep 5
make B=build/asan CFLAGS="-g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer" build/asan/vesper-ui 2>&1 | grep -E 'error|warning'
W=$(basename "$(ls "$DESK"/run/xdg/wayland-? | tail -1)"); S=$DESK/root/usr/share/vesper; export UI=$PWD/build/asan/vesper-ui ASAN_OPTIONS=detect_leaks=0 XDG_RUNTIME_DIR=$DESK/run/xdg WAYLAND_DISPLAY=$W VV_DEV=1 VV_SHARE=$S VV_LIB=$DESK/root/usr/lib/vesper LIBGL_ALWAYS_SOFTWARE=1 VV_RATE=4 VV_FOR=62
one() { T=$(mktemp -d); mkdir "$T/data"; VV_RUN=$T VV_DATA=$T/data VV_SHOW=$1 VV_FILM=$T/f timeout 150 "$UI" home 2>"$T/log"; e=$?; n=$(( $(stat -c %s "$T/f.raw" 2>/dev/null || echo 0) / 48000 )); if [ $e = 0 ] && [ $n -gt 240 ] && ! grep -qE 'runtime error|Sanitizer|the show' "$T/log"; then echo "ok    $1  $n pictures"; else echo "FAULT $1  ended with $e after $n pictures"; grep -E 'runtime error|Sanitizer|the show' "$T/log" | sort -u | head -5; fi; rm -rf "$T"; }
export -f one; if [ $# = 0 ]; then mapfile -t A < <(sed -n 's/^act \([a-z]*\).*/\1/p' share/show/skits.txt); else A=("$@"); fi
printf '%s\n' "${A[@]}" | xargs -P 4 -I{} bash -c 'one {}' | tee "$DESK/said"; n=$(grep -c '^FAULT' "$DESK/said"); echo "$n faults in ${#A[@]} acts"; exit $((n > 0))
