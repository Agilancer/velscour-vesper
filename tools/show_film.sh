#!/bin/bash
# tools/show_film.sh <act> <seconds> <out.png or out.mp4> [pictures a second, 20]: one act of the screensaver (share/show/skits.txt), as a sheet of pictures one a second and a half, or as a film. Needs the desk, as tools/movie.sh does.
R=$(cd "$(dirname "$0")/.." && pwd); D=${DESK:-/tmp/vesper-desk}; T=$(mktemp -d); mkdir -p "$T/data"; F=${4:-20}
W=$(basename "$(ls "$D"/run/xdg/wayland-? | tail -1)"); export XDG_RUNTIME_DIR=$D/run/xdg WAYLAND_DISPLAY=$W VV_DEV=1 VV_RUN=$T VV_DATA=$T/data VV_SHARE=$D/root/usr/share/vesper VV_LIB=$D/root/usr/lib/vesper LIBGL_ALWAYS_SOFTWARE=1
VV_SHOW=$1 VV_RATE=$F VV_FILM=$T/f VV_FOR=$2 "$R/build/vesper-ui" home 2>"$T/log"; grep "the show" "$T/log"
case $3 in *.png) ffmpeg -v error -y -ss "${FROM:-0}" -i "$T/f.mp4" -vf "fps=1/${EVERY:-1.5},scale=${WIDE:-480}:-1,tile=${COLS:-4}x${ROWS:-10}" -frames:v 1 "$3" ;; *) mv "$T/f.mp4" "$3" ;; esac; e=$?; rm -rf "$T"; exit $e
