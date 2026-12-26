#!/bin/bash
# tools/bake_thumbs.sh: the backgrounds' small pictures (share/backgrounds/thumb), each taken from the console's own drawing of it. Needs the desk (tools/desk.sh start).
R=$(cd "$(dirname "$0")/.." && pwd); D=${DESK:-/tmp/vesper-desk}; W=$(basename "$(ls "$D"/run/xdg/wayland-? | tail -1)"); O=$R/share/backgrounds/thumb; mkdir -p "$O"
one() { t=$(mktemp -d); mkdir -p "$t/data/vesper"; echo "background=$1" | tee "$t/data/settings.conf" >"$t/data/vesper/settings.conf"
  XDG_RUNTIME_DIR=$D/run/xdg WAYLAND_DISPLAY=$W VV_RUN=$t VV_DATA=$t/data VV_SHARE=$D/root/usr/share/vesper VV_LIB=$D/root/usr/lib/vesper VV_BARE=1 VV_FILM=$t/f VV_FOR=1.2 "$R/build/vesper-ui" home 2>"$t/log"; ffmpeg -v error -y -sseof -0.1 -i "$t/f.mp4" -frames:v 1 -vf scale=320:180:flags=area "$O/$1.png"; [ "$1" = road ] && ffmpeg -v error -y -sseof -0.1 -i "$t/f.mp4" -frames:v 1 -vf scale=640:360:flags=area "$R/share/library/vesperwrithe-dots.png"; rm -rf "$t"; }
for s in ${*:-castle road phobos willow oak bellmourn dawn cloister lights sun moon eye rift rose silk drive forge fall clock nave chart wyrm}; do one $s & done; wait; ls "$O" | wc -l
