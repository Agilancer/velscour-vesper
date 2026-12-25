#!/bin/bash
# tools/shelf.sh: the games that can be had besides (docs/SHELF.md). Each has a folder, shelf/<game>: `about` (what the console says of it), `build.sh` (how it is made of its makers' source), its three pictures, `play.py` (its test), and
# where it needs them `console.patch` and `keys.h`.
#   tools/shelf.sh needs                   installs what building them takes (as root, on Debian or Ubuntu)
#   tools/shelf.sh build <game> ...        build/shelf/<game>: the whole of what a console gets, for the machine this runs on. One that is there already is left alone
#   tools/shelf.sh pack <folder> <game> ...  <folder>/<game>-<name>.tar.xz, and what there is to say of it: <game>.shelf, <game>.png. The name is that of its contents: made again and come out the same, it is no new version to any console
#   tools/shelf.sh list <folder>           <folder>/shelf.tar.xz of all the .shelf and .png there: what a console asks for first (src/web.c)
#   tools/shelf.sh due                     games=["...", ...]: those that are not out yet as they are here; `made` in a .shelf says what a pack was made of. For .github/workflows/shelf.yml, which makes, plays and puts out just these
#   tools/shelf.sh put <folder>            puts the packs there out, in the release `shelf`, beside those that are out and stay; then the list; then takes away what neither this list nor the one before it names
set -euo pipefail; cd "$(dirname "$0")/.."; export R=$PWD B=$PWD/build; export LIBS=$B/shelf-sdl J; J=$(nproc); CPU=; [ "$(uname -m)" != aarch64 ] || CPU=-mcpu=cortex-a53; export SOURCE_DATE_EPOCH=1766620800 FLAGS="-O2 -pipe -w $CPU -I$LIBS/include -I$LIBS/include/SDL2 -D_REENTRANT"
WRAP="-Wl,-s,--as-needed"; for f in PollEvent GetTicks GetTicks64 GetPerformanceCounter Delay CreateWindow CreateRenderer RenderPresent GL_SwapWindow GL_SetSwapInterval UpdateWindowSurface SetWindowFullscreen SetWindowSize CreateWindowAndRenderer NumJoysticks RenderReadPixels; do WRAP="$WRAP,--wrap=SDL_$f"; done; export WRAP
get() { local t=$B/shelf-tgz/${2//\//-}-$3.tgz; mkdir -p "$B/shelf-tgz"; [ -s "$t" ] || { curl -fsSL --retry 4 -o "$t.part" "https://codeload.github.com/$2/tar.gz/$3"; mv "$t.part" "$t"; }; [ "$({ zcat "$t" 2>/dev/null || true; } | git get-tar-commit-id)" = "$3" ] || { echo "error: that is not $2 at $3"; rm -f "$t"; return 1; }; rm -rf "${1:?}"; mkdir -p "$1"; tar -xzf "$t" -C "$1" --strip-components=1 --no-same-owner; }      # (what has been fetched is kept in build/shelf-tgz)
this() { awk -v f="$1" 'index($0, f "() {") == 1 || $1 == f || index($0, f "=") == 1 { on = 1 } on { print } on && /[^ ]/ && !/^libs\(\) \{/ && (f != "libs" || /^  find .*; }$/) { exit }' tools/shelf.sh; }      # one of the functions here, as it is written
libs() {                                                                      # SDL (tools/sdl.sh), and what goes with it: pictures, letters, a network
  tools/sdl.sh "$B/sdl-src" "$B/sdl"; local at; at=$(cat "$B/sdl/.at" <(this libs) | sha256sum | cut -c1-40); [ "$(cat "$LIBS/.at" 2>/dev/null)" = "$at" ] && return; local w=$B/shelf-sdl-src; rm -rf "$w" "$LIBS"; mkdir -p "$w"; cp -R "$B/sdl" "$LIBS"; sed -i "s|$B/sdl\b|$LIBS|g" "$LIBS"/lib/pkgconfig/*.pc "$LIBS"/lib/cmake/*/*.cmake "$LIBS/bin/sdl2-config"
  get "$w/image" libsdl-org/SDL_image c1bf2245b0ba63a25afe2f8574d305feca25af77; get "$w/net" libsdl-org/SDL_net 669e75b84632e2c6cc5c65974ec9e28052cb7a4e; get "$w/ttf" libsdl-org/SDL_ttf 2a891473eaf05ba1707a4b7913e6c4db7de7458a; get "$w/ttf/external/freetype" libsdl-org/freetype e68b75d34dc591a3f8e86962af329e5f1588a7d5
  local c="-DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=$LIBS -DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_PREFIX_PATH=$LIBS -DBUILD_SHARED_LIBS=OFF"
  # shellcheck disable=SC2086
  { cmake -S "$w/image" -B "$w/image/b" $c -DCMAKE_C_FLAGS="-O2 $CPU" -DSDL2IMAGE_SAMPLES=OFF -DSDL2IMAGE_TESTS=OFF -DSDL2IMAGE_BACKEND_STB=ON -DSDL2IMAGE_VENDORED=OFF -DSDL2IMAGE_DEPS_SHARED=OFF -DSDL2IMAGE_AVIF=OFF -DSDL2IMAGE_JXL=OFF -DSDL2IMAGE_TIF=OFF -DSDL2IMAGE_WEBP=OFF; cmake --build "$w/image/b" -j "$J"; cmake --install "$w/image/b"
    cmake -S "$w/ttf" -B "$w/ttf/b" $c -DCMAKE_C_FLAGS="-O2 $CPU" -DSDL2TTF_SAMPLES=OFF -DSDL2TTF_VENDORED=ON -DSDL2TTF_HARFBUZZ=OFF; cmake --build "$w/ttf/b" -j "$J"; cmake --install "$w/ttf/b"
    cmake -S "$w/net" -B "$w/net/b" $c -DCMAKE_C_FLAGS="-O2 $CPU" -DSDL2NET_SAMPLES=OFF; cmake --build "$w/net/b" -j "$J"; cmake --install "$w/net/b"; } >"$w/log" 2>&1 || { echo "the libraries: not built"; tail -30 "$w/log"; exit 1; }
  find "$w/ttf/b" -name 'libfreetype*.a' -exec cp {} "$LIBS/lib/libfreetype.a" \;; for l in image ttf net; do cp "$w/$l/LICENSE.txt" "$LIBS/licences/SDL2_$l.txt"; done; cp "$w/ttf/external/freetype/docs/FTL.TXT" "$LIBS/licences/FreeType.txt"; echo "$at" >"$LIBS/.at"; echo "the shelf's libraries: $(cd "$LIBS/lib"; ls -- *.a | tr '\n' ' ')"; }
sum() { { find "shelf/$1" $(sed -n 's|^with=|shelf/|p' "shelf/$1/about") -type f ! -name about ! -name play.py ! -name '*.png' | LC_ALL=C sort | xargs cat; grep -E '^(title|by|exec|tint|needs)=' "shelf/$1/about"; cat "shelf/$1"/*.png shelf/own.c src/common.[ch] tools/sdl.sh; for f in set WRAP libs own lib compile; do this $f; done; } | sha256sum | cut -c1-12; }
line() { sed -n "s/^$2=//p" "shelf/$1/about" | head -1; }
games() { for x in shelf/*/about; do x=${x%/about}; [ ! -f "$x/cover.png" ] || echo "${x#shelf/}"; done; }      # (one with no pictures yet is not ready)
say() { local t; t=$(grep -E '^(file|sha256|bytes|room|made)=' "$2/$1.shelf"); { grep -E '^(title|by|about|players|licence|from|order|needs)=' "shelf/$1/about"; echo "$t"; } >"$2/$1.shelf"; }      # <game> <folder>: what a console is told of it, as `about` has it now
REPO=${GITHUB_REPOSITORY:-Agilancer/velscour-vesper}
out_there() { local c; c=$(curl -sSL --retry 4 -o "$1/shelf.tar.xz" -w '%{http_code}' "${SHELF_AT:-https://github.com/$REPO/releases/download/shelf}/shelf.tar.xz"); case $c in 200) tar -xJf "$1/shelf.tar.xz" -C "$1" --no-same-owner; rm "$1/shelf.tar.xz" ;; 404) rm -f "$1/shelf.tar.xz" ;; *) echo "error: the shelf: $c" >&2; return 1 ;; esac; }      # the list that is out: none yet is no fault, no answer is
# ---- what a game's build.sh is given: $W, its own empty folder; $O, where the result goes; $LIBS, $FLAGS, $WRAP, $J, $R; and these ----
src() { get "$W/${3:-src}" "$1" "$2"; cd "$W/${3:-src}"; [ -n "${3:-}" ] || [ ! -f "$R/shelf/$ID/console.patch" ] || patch -p1 -s --no-backup-if-mismatch <"$R/shelf/$ID/console.patch"; }      # <owner/repo> <commit> [another folder than the game's own]
own() { local k=; [ ! -f "$R/shelf/$ID/keys.h" ] || k="-DKEYS=\"$R/shelf/$ID/keys.h\""; cc $FLAGS $k ${OWN:-} -c "$R/shelf/own.c" -o "$W/own.o"; cc $FLAGS -c "$R/src/common.c" -o "$W/common.o"; }
lib() { local l=; for x in "$@"; do case $x in mixer) l="$l $LIBS/lib/libSDL2_mixer.a $LIBS/lib/libxmp.a" ;; image) l="$l $LIBS/lib/libSDL2_image.a" ;; ttf) l="$l $LIBS/lib/libSDL2_ttf.a $LIBS/lib/libfreetype.a" ;; net) l="$l $LIBS/lib/libSDL2_net.a" ;; esac; done; echo "$W/own.o $W/common.o ${EXTRA:-} $l $LIBS/lib/libSDL2.a -lm -ldl -lpthread"; }
compile() { local out=$1 flags=$2 libs_=$3; shift 3; mkdir -p "$W/o"; rm -f "$W/o/"*.o; own; printf '%s\n' "$@" | xargs -P "$J" -I{} sh -c 'case $1 in *.c) c="cc -Wno-error=implicit-function-declaration -Wno-error=implicit-int -Wno-error=int-conversion -Wno-error=incompatible-pointer-types" ;; *) c="c++" ;; esac; $c '"$FLAGS $flags"' -c "$1" -o "'"$W"'/o/$(echo "$1" | tr / _).o"' _ {}; local l=cc; printf '%s\n' "$@" | grep -q '\.c$' && ! printf '%s\n' "$@" | grep -qv '\.c$' || l="c++ -static-libstdc++ -static-libgcc"; $l $CPU "$W/o/"*.o -o "$O/$out" $(lib $libs_) $WRAP ${MORE:-}; }      # <program> <more flags> <"mixer image ttf net"> <files ...>: every one by itself, then together. (Old C uses what it has not declared; since version 14 the compiler takes that for a fault)
swap() { python3 -I - "$@" <<'P'
import sys; f, a, b = sys.argv[1:4]; s = open(f, encoding='latin-1', newline='').read(); a, b = a.encode().decode('latin-1'), b.encode().decode('latin-1'); n = s.count(a)
if not n and '\n' in a and '\r\n' in s: a, b = a.replace('\n', '\r\n'), b.replace('\n', '\r\n'); n = s.count(a)      # (written on Windows)
if n != 1: sys.exit(f'error: {f}: {n} times: {a}')
open(f, 'w', encoding='latin-1', newline='').write(s.replace(a, b))
P
}      # <file> <what stands there, once> <what is to>: a small change of a game
share() { mkdir -p "$O/share"; cp -R "$@" "$O/share/"; }
licence() { mkdir -p "$O/licences"; cp "$@" "$O/licences/"; }
export CPU; export -f get src own lib compile swap share licence
build() {
  local id=$1 o=$B/shelf/$1 w=$B/shelf-src/$1 at; at=$(sum "$id"); [ "$(cat "$B/shelf/$id.at" 2>/dev/null)" = "$at" ] && { echo "$id: there already"; return; }; rm -rf "$o" "$w"; mkdir -p "$o/licences" "$w"
  ID=$id W=$w O=$o bash -euo pipefail -c '. "$R/shelf/$ID/build.sh"' >"$w.log" 2>&1 || { echo "$id: not built"; grep -m12 -iE 'error|undefined reference|no such file' "$w.log" || tail -20 "$w.log"; return 1; }
  cp "$LIBS"/licences/* "$o/licences/"; cp shelf/"$id"/{cover,wide,round}.png "$o/" 2>/dev/null || echo "$id: a picture is missing"; { grep -E '^(title|by|exec|tint)=' "shelf/$id/about"; echo "cover=cover.png"; echo "hero=wide.png"; echo "face=round.png"; } >"$o/game"
  { echo "$(line "$id" title), by $(line "$id" by). $(line "$id" licence)."; echo "Its source: https://$(line "$id" from), and what was changed in it for this console: https://github.com/Agilancer/velscour-vesper/tree/main/shelf/$id"; } >"$o/licences/README"; find "$o" -name .git -prune -o -type f -print | xargs -d '\n' chmod a+r; echo "$at" >"$B/shelf/$id.at"
  local x; for x in "$o"/*; do [ "$(head -c 4 "$x" 2>/dev/null | tr -d '\0')" = $'\x7fELF' ] && echo "$id: ${x##*/}, $(($(stat -c %s "$x") / 1024)) KB, needs $(objdump -p "$x" | sed -n 's/.*NEEDED *//p' | tr '\n' ' '); $(du -sm "$o" | cut -f1) MB in all"; done; return 0; }
case ${1:-} in
  build) shift; libs; bad=0; for g in "$@"; do build "$g" || bad=1; done; exit $bad ;;
  needs) apt-get install -y -qq --no-install-recommends gcc g++ make cmake pkgconf patch binutils curl git ca-certificates xz-utils python3-pil libc6-dev zlib1g-dev libwayland-dev libwayland-bin wayland-protocols libxkbcommon-dev libegl-dev libgles-dev libasound2-dev libcurl4-openssl-dev libssl-dev libdeflate-dev libboost-dev >/dev/null ;;
  sum) sum "$2" ;;
  pack) out=$2; shift 2; mkdir -p "$out"; for g in "$@"; do [ "$(cat "$B/shelf/$g.at" 2>/dev/null)" = "$(sum "$g")" ] || { echo "$g: build it first"; exit 1; }
      tar -C "$B/shelf/$g" --sort=name --mtime=@1766620800 --owner=0 --group=0 --numeric-owner --mode=u+rw,go=rX --format=gnu -cf "$out/$g.tar" .; f=$g-$(sha256sum "$out/$g.tar" | cut -c1-12).tar.xz; xz -T0 -6 <"$out/$g.tar" >"$out/$f"; rm "$out/$g.tar"
      { echo "file=$f"; echo "sha256=$(sha256sum "$out/$f" | cut -d' ' -f1)"; echo "bytes=$(stat -c %s "$out/$f")"; echo "room=$(du -sb "$B/shelf/$g" | cut -f1)"; echo "made=$(sum "$g")"; } >"$out/$g.shelf"; say "$g" "$out"; python3 - "shelf/$g/cover.png" "$out/$g.png" <<'P'
import sys; from PIL import Image; Image.open(sys.argv[1]).convert('RGB').resize((400, 225), Image.LANCZOS).quantize(200, dither=Image.Dither.FLOYDSTEINBERG).save(sys.argv[2], optimize=True)
P
      echo "$f: $(($(stat -c %s "$out/$f") / 1024)) KB"; done ;;
  list) cd "$2"; tar --sort=name --mtime=@1766620800 --owner=0 --group=0 --numeric-owner --format=gnu -cJf shelf.tar.xz -- *.shelf $(for f in *.shelf; do echo "${f%.shelf}.png"; done); sha256sum shelf.tar.xz >shelf.tar.xz.sha256; echo "the shelf: $(ls -- *.shelf | wc -l) games, $(($(stat -c %s shelf.tar.xz) / 1024)) KB" ;;
  due) t=$(mktemp -d); out_there "$t"; l=; for g in $(games); do [ "$(sed -n 's/^made=//p' "$t/$g.shelf" 2>/dev/null)" = "$(sum "$g")" ] || l="$l,\"$g\""; done; rm -rf "$t"; echo "games=[${l#,}]" ;;
  put) out=$2; t=$(mktemp -d); out_there "$t"; for f in "$t"/*.shelf; do g=${f##*/}; g=${g%.shelf}; [ -f "$f" ] && [ -d "shelf/$g" ] && [ ! -f "$out/$g.shelf" ] || continue; cp "$f" "$t/$g.png" "$out/"; done; for f in "$out"/*.shelf; do f=${f##*/}; say "${f%.shelf}" "$out"; done; "$0" list "$out"      # (what is said of one that stays may have changed)
      gh release view shelf >/dev/null 2>&1 || gh release create shelf --target "$(git rev-parse HEAD)" --prerelease --latest=false --title "The games' shelf" --notes "Games for the Velscour Vesper that do not come with it. The console fetches them by itself: *More games*, on its Home screen; nothing here is for downloading by hand. What each is, who made it and on what terms: [docs/SHELF.md](https://github.com/$REPO/blob/main/docs/SHELF.md)."
      had=$(gh release view shelf --json assets --jq '.assets[].name'); for f in "$out"/*-*.tar.xz; do [ -f "$f" ] || continue; grep -qxF "${f##*/}" <<<"$had" && { echo "${f##*/}: out already"; continue; }; gh release upload shelf "$f"; echo "${f##*/}: out"; done
      for f in "$out"/*.shelf; do n=$(sed -n 's/^file=//p' "$f"); [ -f "$out/$n" ] || grep -qxF "$n" <<<"$had" || { echo "error: $n is on the list and not out"; exit 1; }; done; gh release upload shelf --clobber "$out/shelf.tar.xz" "$out/shelf.tar.xz.sha256"
      named=$(cat "$out"/*.shelf "$t"/*.shelf 2>/dev/null || true); for n in $had; do case $n in shelf.tar.xz*) continue ;; esac; grep -qxF "file=$n" <<<"$named" || { gh release delete-asset shelf "$n" -y; echo "$n: gone"; }; done; rm -rf "$t" ;;
  *) sed -n '2,12p' "$0"; exit 2 ;;
esac
