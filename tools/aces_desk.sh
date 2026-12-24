#!/bin/bash
# Aces of the Hollow on a desk with no screen: plays a line of words to it and takes its picture.
#   tools/aces_desk.sh <WxH> <word> ...      a b x y lb rb lt rt back start up down left right   a button
#                                            1.5 a number: wait so many seconds      shot:<file.png>
#                                            "run 3 7 2 5 200" (class seed land stop gold), auto (the hero's turn plays itself), tips, end
# $ACES its pictures (default build/aces, from tools/aces_pack.py), $BIN the program, $SAVE a folder for its save (default: a new one), PACE=0.1 quicker.
R=$(cd "$(dirname "$0")/.." && pwd); D=$(mktemp -d); Z=$1; shift; mkfifo "$D/keys"; mkdir -m700 "$D/run"
export XDG_RUNTIME_DIR=$D/run XDG_DATA_HOME=${SAVE:-$D/save} ACES=${ACES:-$R/build/aces} ACES_KEYS=$D/keys ACES_PACE=${PACE:-1} LIBGL_ALWAYS_SOFTWARE=1 WLR_BACKENDS=headless WLR_RENDERER=pixman WLR_HEADLESS_OUTPUTS=1 WLR_LIBINPUT_NO_DEVICES=1
unset WAYLAND_DISPLAY; cage -- "${BIN:-$R/build/aces-game}" >"$D/log" 2>&1 </dev/null & P=$!
for _ in $(seq 100); do W=$(ls "$D"/run/wayland-? 2>/dev/null | head -1); [ -n "$W" ] && WAYLAND_DISPLAY=$(basename "$W") wlr-randr --output HEADLESS-1 --custom-mode "$Z@60" 2>/dev/null && break; sleep .05; done
for _ in $(seq 100); do grep -q "aces: ready" "$D/log" && break; kill -0 $P 2>/dev/null || break; sleep .1; done; exec 3<>"$D/keys"; sleep .6
for w in "$@"; do case $w in
  [0-9]*) sleep "$w" ;;
  shot:*) f=${w#shot:}; echo "shot $D/s.ppm" >&3; for _ in $(seq 60); do [ -f "$D/s.ppm" ] && break; sleep .05; done; python3 -I -c 'import sys; from PIL import Image; Image.open(sys.argv[1]).save(sys.argv[2])' "$D/s.ppm" "$f"; rm -f "$D/s.ppm" ;;
  *) echo "$w" >&3; sleep .15 ;;
esac; done
A=0; kill -0 $P 2>/dev/null && A=1; pkill -TERM -P $P 2>/dev/null; for _ in $(seq 40); do kill -0 $P 2>/dev/null || break; sleep .05; done; kill $P 2>/dev/null; wait $P 2>/dev/null; grep -vE "wlr|EGL|DEBUG|INFO|libEGL|MESA" "$D/log" | tail -${LINES_:-12}; rm -rf "$D"; [ $A = 1 ]
