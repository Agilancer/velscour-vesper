#!/bin/bash
# tools/cores.sh <folder to work in> <folder for the result> [name ...]: the emulators' cores, each from its own source at the commit named here, built for the machine this runs on. None of their code is in this repository.
# A core is a libretro core: one file, which games/retro/player.c opens. One that is there already is left alone. Raising a commit: put it here, build, `python3 tests/retro_play.py`.
set -eu; cd "$(dirname "$0")/.."; R=$PWD W=$(mkdir -p "$1"; cd "$1"; pwd) O=$(mkdir -p "$2"; cd "$2"; pwd); shift 2; J=$(nproc); A=$(uname -m)
[ "$A" = aarch64 ] && { M="-mcpu=cortex-a53"; P=rpi3_64; Y=HAVE_SSE=0; } || { M=""; P=unix; Y=HAVE_SSE=1; }; F="-O2 -pipe $M -fno-strict-aliasing"; S="-static-libgcc -static-libstdc++ -Wl,-s,--as-needed"
#   name            whose and which                                                                  licence, and where its text is
L='mgba             libretro/mgba            0756cfb071bf1031b60777cfa02efa360a015c32   MPL-2.0         LICENSE
   fceumm           libretro/libretro-fceumm 9b779f967dada19af0e059b43e54977eb607fcfa   GPL-2.0         Copying
   snes9x           libretro/snes9x          af870e0e46e02c64818d02db221040cc06d4aafc   not-for-sale    LICENSE
   snes9x2010       libretro/snes9x2010      7ed573616f6d2048634d9408d73b201fe51c0cb7   not-for-sale    LICENSE.txt
   genesis_plus_gx  libretro/Genesis-Plus-GX 51348f65738b0c75f4b8b4488fbc67645e3769af   not-for-sale    LICENSE.txt
   pcsx_rearmed     libretro/pcsx_rearmed    e18c57469424764a191275868fa292da5899cb42   GPL-2.0         COPYING
   yabause          libretro/yabause         80f30ebb54f5799b5eab577cef4fffb94c9f5ece   GPL-2.0         yabause/COPYING
   mrboom           Javanaise/mrboom-libretro 92d4edc59cfb2ee184c34bc7ebbe97eb3dbbefd2  MIT             LICENSE'      # (the last is no console: a whole game, which is a core)
fetch() { [ "$(cat "$W/$1/.at" 2>/dev/null)" = "$3" ] && return; rm -rf "${W:?}/$1"; git init -q "$W/$1"; git -C "$W/$1" fetch -q --depth 1 "https://github.com/$2" "$3"; git -C "$W/$1" checkout -q FETCH_HEAD; case $1 in pcsx_rearmed|mrboom) ;; *) false ;; esac && git -C "$W/$1" submodule update -q --init --depth 1; echo "$3" >"$W/$1/.at"; }
build() {      # (every one with the C++ library inside it: an update brings no libraries to a console that is out there)
  cd "$W/$1" || return; rm -f "$O/$1.so"; case $1 in
    mgba) cmake -S . -B b -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS="$F -O3" -DCMAKE_SHARED_LINKER_FLAGS="$S" -DBUILD_LIBRETRO=ON -DSKIP_LIBRARY=ON -DBUILD_QT=OFF -DBUILD_SDL=OFF -DUSE_EPOXY=OFF -DBUILD_GL=OFF -DBUILD_GLES2=OFF -DBUILD_GLES3=OFF -DUSE_LUA=OFF -DUSE_DEBUGGERS=OFF >/dev/null; cmake --build b -j "$J" --target mgba_libretro; cp b/mgba_libretro.so "$O/$1.so" ;;
    fceumm|genesis_plus_gx|snes9x2010) make -f Makefile.libretro platform=unix CC="cc $M $S" CXX="c++ $M $S" -j "$J"; cp ./*_libretro.so "$O/$1.so" ;;
    snes9x) make -C libretro platform=unix CC="cc $M $S" CXX="c++ $M $S" -j "$J"; cp libretro/snes9x_libretro.so "$O/$1.so" ;;
    pcsx_rearmed) make -f Makefile.libretro platform=$P -j "$J"; cp pcsx_rearmed_libretro.so "$O/$1.so" ;;
    mrboom) git checkout -q common.cpp; patch -p1 -s <"$R/games/mrboom/console.patch"; mkdir -p stb; curl -fsSL --retry 3 -o stb/stb_vorbis.h https://raw.githubusercontent.com/nothings/stb/21866938dc8288aec83f31bb02e655a0d3847cd7/stb_vorbis.c      # (its songs are others': games/mrboom/console.patch)
      make platform=unix clean >/dev/null; make platform=unix CC="cc $M $S -DHAVE_STB_VORBIS -DNO_NETWORK -I." CXX="c++ $M $S -DNO_NETWORK" -j "$J"; cp mrboom_libretro.so "$O/$1.so" ;;
    yabause) git checkout -q yabause; git apply --whitespace=nowarn "$R/games/retro/yabause.patch"; make -C yabause/src/libretro platform=unix clean >/dev/null      # (its drawing threads could miss their call, and the picture stood still for good)
      make -C yabause/src/libretro platform=unix "$Y" CC="cc $M $S" CXX="c++ $M $S" -j "$J"; cp yabause/src/libretro/yabause_libretro.so "$O/$1.so" ;; esac
  [ -f "$O/$1.so" ] && strip --strip-unneeded "$O/$1.so" && cp "$W/$1/$5" "$O/$1.licence"; }
patched() { cat "games/$1/console.patch" "games/retro/$1.patch" 2>/dev/null | cksum | sed 's/ .*//; s/^4294967295$//; s/^./ patch &/'; }      # (a core is built again when its patch has changed)
printf '%s\n' "$L" | while read -r n r c l t; do [ $# = 0 ] || case " $* " in *" $n "*) ;; *) continue ;; esac
  [ -f "$O/$n.so" ] && [ "$(cat "$O/$n.source" 2>/dev/null)" = "$n $c $l https://github.com/$r$(patched "$n")" ] && { echo "$n: there already"; continue; }
  fetch "$n" "$r" "$c"; (build "$n" "$r" "$c" "$l" "$t") >"$W/$n.log" 2>&1 || { echo "$n: not built"; tail -20 "$W/$n.log"; exit 1; }; echo "$n $c $l https://github.com/$r$(patched "$n")" >"$O/$n.source"; echo "$n: $(($(stat -c %s "$O/$n.so") / 1024)) KB, needs $(objdump -p "$O/$n.so" | sed -n 's/.*NEEDED *//p' | tr '\n' ' ')"; done
