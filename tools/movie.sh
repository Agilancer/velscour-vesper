#!/bin/bash
# tools/movie.sh <out.mp4> <boot, home or menu> <seconds> ["2:right 3:a" ...]: a film of the screens with their sound, sixty pictures to the second however slow this machine is.
# Needs the desk (tools/desk.sh start 1920x1080: the film has its size) and ffmpeg. $BG: the background to have (src/ui/scene.c names them).
R=$(cd "$(dirname "$0")/.." && pwd); D=${DESK:-/tmp/vesper-desk}; T=$(mktemp -d); mkdir -p "$T/data"; [ -n "$BG" ] && echo "background=$BG" >"$T/data/settings.conf"
W=$(basename "$(ls "$D"/run/xdg/wayland-? | tail -1)"); export XDG_RUNTIME_DIR=$D/run/xdg WAYLAND_DISPLAY=$W VV_DEV=1 VV_RUN=$T VV_DATA=$T/data VV_SHARE=$D/root/usr/share/vesper VV_LIB=$D/root/usr/lib/vesper LIBGL_ALWAYS_SOFTWARE=1
VV_FILM=$T/f VV_FOR=$3 VV_KEYS=$4 "$R/build/vesper-ui" "$2" 2>"$T/log" || { cat "$T/log"; exit 1; }
ffmpeg -v error -y -i "$T/f.mp4" -f s16le -ar 48000 -ac 2 -i "$T/f.raw" -c:v copy -c:a aac -b:a 256k -shortest "$1"; e=$?; rm -rf "$T"; exit $e
