#!/bin/bash
# tests/resident_play.sh [who ...]: the residents of Home do all they can, one thing after another and a hundred and twenty times as fast, each on a screen of its own, built with the address and undefined-behaviour sanitizers.
# Two minutes. Needs cage and ffmpeg (docs/DEVELOPING.md).
cd "$(dirname "$0")/.." || exit 2; R=$(mktemp -d); trap 'rm -rf "$R"' EXIT; make -s install DESTDIR="$R" >/dev/null 2>&1; mkdir -p "$R/usr/share/vesper/resident"; cp share/resident/* "$R/usr/share/vesper/resident/"
make B=build/asan CFLAGS="-g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer" build/asan/vesper-ui 2>&1 | grep -E ' error|\*\*\*'
export UI=$PWD/build/asan/vesper-ui ASAN_OPTIONS=detect_leaks=0 VV_DEV=1 VV_SHARE=$R/usr/share/vesper VV_LIB=$R/usr/lib/vesper LIBGL_ALWAYS_SOFTWARE=1 WLR_BACKENDS=headless WLR_RENDERER=pixman WLR_HEADLESS_OUTPUTS=1 VV_RATE=20 VV_FOR=45 VV_DOING=all
one() { T=$(mktemp -d); mkdir -m 700 "$T/data" "$T/x"; printf 'resident=%s\nrest=0\nmotion=on\n' "$1" >"$T/data/settings.conf"; XDG_RUNTIME_DIR=$T/x VV_RUN=$T VV_DATA=$T/data VV_FILM=$T/f VV_KEYS="8:right 16:right 24:down 30:up 36:left" timeout 400 cage -- "$UI" home >"$T/log" 2>&1
  if grep -q 'the resident: all done' "$T/log" && ! grep -qE 'runtime error|Sanitizer|the resident: lost' "$T/log"; then echo "ok    $1"; else echo "FAULT $1  not all done, or not well"; grep -E 'runtime error|Sanitizer|the resident' "$T/log" | sort -u | head -5; fi; rm -rf "$T"; }
export -f one; A=("$@"); [ $# = 0 ] && A=(wick grimble nyx tumble pym); printf '%s\n' "${A[@]}" | xargs -P 5 -I{} bash -c 'one {}' | tee "$R/said"; n=$(grep -c '^FAULT' "$R/said"); echo "$n faults in ${#A[@]} residents"; exit $((n > 0))
