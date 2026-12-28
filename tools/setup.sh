#!/bin/bash
# tools/setup.sh [games]: everything it takes to build, try and test the console on an empty Debian 13 or Ubuntu 24.04 (a Claude session in the cloud is one). May be run again.
# With `games` it also fetches and packs the three native games, and fetches and builds C-Dogs and the emulators, into build/ (about ten minutes, once; `make clean` throws them away).
# The card itself (image/build.sh) is made on GitHub: it needs a 64-bit ARM machine that may chroot.
set -eu; cd "$(dirname "$0")/.."; S=; [ "$(id -u)" = 0 ] || S=sudo; export DEBIAN_FRONTEND=noninteractive
$S apt-get update -qq || echo "(some package lists could not be fetched: going on with the others)"
$S apt-get install -y -qq --no-install-recommends gcc make pkgconf git curl ca-certificates procps xz-utils libc6-dev libcurl4-openssl-dev libssl-dev zlib1g-dev libwayland-dev libwayland-bin wayland-protocols libegl-dev libgles-dev libasound2-dev libsystemd-dev libmpg123-dev libdeflate-dev libjavascriptcoregtk-4.1-dev libwebp-dev mpg123 vorbis-tools openssl \
  g++ cmake patch cc65 bison flex libxkbcommon-dev shellcheck cage grim wlr-randr libgl1-mesa-dri libegl-mesa0 libgles2 ffmpeg >/dev/null
command -v rustup >/dev/null || $S apt-get install -y -qq --no-install-recommends rustup >/dev/null      # (two of the free games are written in Rust)
command -v node >/dev/null || $S apt-get install -y -qq --no-install-recommends nodejs >/dev/null
python3 -c 'import PIL, fontTools' 2>/dev/null || python3 -m pip install -q pillow fonttools 2>/dev/null || $S apt-get install -y -qq --no-install-recommends python3-pil python3-fonttools >/dev/null
# Ubuntu 24.04's compositor (cage 0.1.5) falls when the picture changes its size: it puts an output that is there already into its layout again. Its own source with two lines more does not.
if [ ! -x /usr/local/bin/cage ] && cage -v 2>&1 | grep -q '0\.1\.'; then
  $S apt-get install -y -qq --no-install-recommends meson ninja-build libwlroots-dev libxkbcommon-dev >/dev/null; t=$(mktemp -d); curl -fsSL --retry 3 -o "$t/cage.tar.gz" 'http://archive.ubuntu.com/ubuntu/pool/universe/c/cage/cage_0.1.5+20240127.orig.tar.gz'
  echo "cc0ac53e2b5827c41084f085f4850d12fdbd58dcea29ee5fb3cc039fd17b860e  $t/cage.tar.gz" | sha256sum -c --quiet; mkdir "$t/src"; tar -xzf "$t/cage.tar.gz" -C "$t/src" --strip-components=1 --no-same-owner
  python3 -I - "$t/src/output.c" <<'P'
import sys; s = open(sys.argv[1]).read(); k = "\tstruct wlr_output_layout_output *layout_output =\n\t\twlr_output_layout_add(output->server"; assert s.count(k) == 1
s = s.replace(k, "\tbool exists = wlr_output_layout_get(output->server->output_layout, output->wlr_output);\n" + k); j = s.index("\n", s.index("wlr_output_layout_add(output->server")); open(sys.argv[1], "w").write(s[:j] + "\n\tif (exists) return;" + s[j:])
P
  (cd "$t/src" && meson setup build -Dman-pages=disabled >/dev/null && ninja -C build >/dev/null) && $S install -m755 "$t/src/build/cage" /usr/local/bin/cage; rm -rf "$t"
fi
make -j"$(nproc)" >/dev/null; echo "built: $(ls build/vesperd build/vesper-ui build/vesper-web build/vesper-ember build/aces-game build/jwj-game build/vesperwrithe-game build/retro-game build/vesper-drop | wc -l) of 9 programs"
if [ "${1:-}" = games ]; then
  tools/cores.sh build/cores-src build/cores & c=$!
  tools/cdogs.sh build/cdogs-src build/cdogs & d=$!; tools/homebrew.sh build/homebrew-src build/homebrew & h=$!
  for g in aces jwj vesperwrithe; do rm -rf "build/$g-src"; tools/game_fetch.sh $g "build/$g-src"; done
  python3 tools/aces_pack.py "$PWD/build/aces-src" build/aces | tail -1 & a=$!; python3 tools/jwj_pack.py build/jwj-src build/jwj && python3 tools/jwj_bake.py build/jwj; tools/vw_pack.sh build/vesperwrithe-src build/vesperwrithe; wait $a
  (python3 tools/show_bake.py build/vesperwrithe build/jwj build/show build/aces | tail -1; python3 tools/show_guests.py build/guests-src build/show) & a=$!; python3 tools/sound_bake.py build/vesperwrithe build/jwj build/aces build/sounds | tail -1; wait $a      # (the screensaver's cast, and the sounds to choose from)
  wait $c; wait $d; wait $h
fi
echo "ready. Try: tools/desk.sh start 1280x720; tools/press.sh =14 +build/home.png; tools/desk.sh stop"
