#!/bin/bash
# The console on a desk, with no screen at all: the real supervisor, compositor and screens on a virtual display.
#   tools/desk.sh start [WxH]        tools/desk.sh stop
#   tools/desk.sh do <words>         say something to vesperd ("press a", "launch vesperwrithe", "state")
#   tools/desk.sh shot <out.png>     what is on the screen
# SANE=1 builds with the sanitizers, which say in the log what is wrong.
# Needs cage, grim, wlr-randr. $DESK is where it keeps itself (default /tmp/vesper-desk); $BROWSER the browser to use.
D=${DESK:-/tmp/vesper-desk}; R=$(cd "$(dirname "$0")/.." && pwd)
export VV_DEV=1 VV_DATA=$D/data VV_RUN=$D/run VV_LIB=$D/root/usr/lib/vesper VV_SHARE=$D/root/usr/share/vesper LIBGL_ALWAYS_SOFTWARE=1
show() { XDG_RUNTIME_DIR=$D/run/xdg WAYLAND_DISPLAY=$(basename "$(ls "$D"/run/xdg/wayland-? 2>/dev/null | tail -1)") "$@"; }
case $1 in
  start) mkdir -p "$D/run/xdg" "$D/data"; M=(); [ -n "$SANE" ] && M=(B=build/asan CFLAGS="-g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer") && export ASAN_OPTIONS=detect_leaks=0
    make -s -C "$R" "${M[@]}" install DESTDIR="$D/root" >/dev/null || exit 1
    [ -d "$R/build/aces" ] && ln -sfn "$R/build/aces" "$D/root/usr/share/aces"                    # the native game's pictures and sounds, if they have been packed (tools/aces_pack.py)
    [ -d "$R/build/jwj" ] && ln -sfn "$R/build/jwj" "$D/root/usr/share/jwj"                       # (and the other: tools/jwj_pack.py)
    [ -d "$R/build/vesperwrithe" ] && ln -sfn "$R/build/vesperwrithe" "$D/root/usr/share/vesperwrithe"   # (and the third: tools/vw_pack.sh)
    export BROWSER=${BROWSER:-/opt/pw-browsers/chromium} WLR_BACKENDS=headless WLR_RENDERER=pixman WLR_HEADLESS_OUTPUTS=1; nohup "$VV_LIB/vesperd" 2>&1 >/dev/null | grep --line-buffered -v DEBUG >"$D/log" & sleep .1; pgrep -nf "$VV_LIB/vesperd$" >"$D/pid"
    for _ in $(seq 60); do ls "$D"/run/xdg/wayland-? >/dev/null 2>&1 && show wlr-randr >/dev/null 2>&1 && break; sleep .05; done
    show wlr-randr --output HEADLESS-1 --custom-mode "${2:-1920x1080}@60" ;;
  stop) [ -f "$D/pid" ] && kill "$(cat "$D/pid")" 2>/dev/null; rm -f "$D/pid" ;;
  do) shift; "$VV_LIB/vesperd" ctl "$@" ;;
  shot) show grim "$2" ;;
  *) sed -n 2,9p "$0"; exit 2 ;;
esac
