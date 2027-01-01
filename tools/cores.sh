#!/bin/bash
# tools/cores.sh <folder to work in> <folder for the result> [name ...]: the emulators' cores, each from its own source at the commit named here, built for the machine this runs on. None of their code is in this repository.
# A core is a libretro core: one file, which games/retro/player.c opens. One that is there already is left alone. Raising a commit: put it here, build, `python3 tests/retro_play.py`.
# VV_CPU names the processor they are made for (cortex-a76: the card for the Raspberry Pi 5 alone). Without it they are made for a Pi 3's, which every later one understands; those that only a Pi 4 or 5 can
# carry anyway (the last six) are then tuned for a Pi 4's, which speaks the same language. A folder of results made for another processor is emptied first.
set -eu; cd "$(dirname "$0")/.."; R=$PWD W=$(mkdir -p "$1"; cd "$1"; pwd) O=$(mkdir -p "$2"; cd "$2"; pwd); shift 2; J=$(nproc); A=$(uname -m)
CPU=${VV_CPU:-cortex-a53}; [ "$A" = aarch64 ] && { M="-mcpu=$CPU"; H="-mcpu=${VV_CPU:-cortex-a72}"; P=rpi3_64; Y=HAVE_SSE=0; N="platform=rpi4_64 MESA=1"; [ "$CPU" != cortex-a76 ] || N="platform=rpi5_64 MESA=1 FORCE_GLES3=1"; D="JIT_ARCH=aarch64"; } || { CPU=any; M=""; H=""; P=unix; Y=HAVE_SSE=1; N="platform=unix FORCE_GLES3=1"; D=""; }; F="-O2 -pipe $M -fno-strict-aliasing"; S="-static-libgcc -static-libstdc++ -Wl,-s,--as-needed"
[ "$(cat "$O/.cpu" 2>/dev/null || echo "$CPU")" = "$CPU" ] || rm -rf "${O:?}"/*; echo "$CPU" >"$O/.cpu"
big() { cmake -S . -B b -DCMAKE_BUILD_TYPE=Release -DLIBRETRO=ON -DCMAKE_C_FLAGS="$H" -DCMAKE_CXX_FLAGS="$H" -DCMAKE_SHARED_LINKER_FLAGS="$S" -DCMAKE_MODULE_LINKER_FLAGS="$S" "$@" >/dev/null; }      # the three that are built with CMake: no library of theirs may be asked of the card, which an update cannot bring
#   name            whose and which                                                                  licence, and where its text is
L='mgba             libretro/mgba            0756cfb071bf1031b60777cfa02efa360a015c32   MPL-2.0         LICENSE
   fceumm           libretro/libretro-fceumm 9b779f967dada19af0e059b43e54977eb607fcfa   GPL-2.0         Copying
   snes9x           libretro/snes9x          af870e0e46e02c64818d02db221040cc06d4aafc   not-for-sale    LICENSE
   snes9x2010       libretro/snes9x2010      7ed573616f6d2048634d9408d73b201fe51c0cb7   not-for-sale    LICENSE.txt
   genesis_plus_gx  libretro/Genesis-Plus-GX 51348f65738b0c75f4b8b4488fbc67645e3769af   not-for-sale    LICENSE.txt
   pcsx_rearmed     libretro/pcsx_rearmed    e18c57469424764a191275868fa292da5899cb42   GPL-2.0         COPYING
   yabause          libretro/yabause         80f30ebb54f5799b5eab577cef4fffb94c9f5ece   GPL-2.0         yabause/COPYING
   mrboom           Javanaise/mrboom-libretro 92d4edc59cfb2ee184c34bc7ebbe97eb3dbbefd2  MIT             LICENSE
   wswan            libretro/beetle-wswan-libretro 77d26500ac23f7d30ecfd4014a9ce2bdcbe67963 GPL-2.0      COPYING
   ngp              libretro/beetle-ngp-libretro a50d5ac288a81f2104ddf43195a4efdd15c72227 GPL-2.0        COPYING
   melonds          libretro/melonDS         e67278ed388452bce6d41b54180d26065fd65e21   GPL-3.0         LICENSE
   mupen64plus_next libretro/mupen64plus-libretro-nx 8623e490a8773fcb6c10f424cebbdb0ac44e88ea GPL-2.0   LICENSE
   flycast          flyinghead/flycast       fca27f0acddac84e997ecf4bfb2e6e12a8df8ecc   GPL-2.0         LICENSE
   ppsspp           hrydgard/ppsspp          ab9a03461816a02d56abe3f62a17453b9986b5cc   GPL-2.0-or-later LICENSE.TXT
   ps2              libretro/ps2             b71745a3ff88b13db3d46e54024ce21d5e8a8e8b   GPL-3.0         COPYING.GPLv3
   dolphin          libretro/dolphin         fb4a2cb10ef9c7044611aeb4bbcd0f0a2eeae82f   GPL-2.0-or-later COPYING'      # (mrboom is no console: a whole game, which is a core. The last six are the machines of three dimensions and the two-screened one: for a Pi 4 or 5)
fetch() { [ "$(cat "$W/$1/.at" 2>/dev/null)" = "$3" ] && return; rm -rf "${W:?}/$1"; git init -q "$W/$1"; git -C "$W/$1" fetch -q --depth 1 "https://github.com/$2" "$3"; git -C "$W/$1" checkout -q FETCH_HEAD; case $1 in pcsx_rearmed|mrboom) git -C "$W/$1" submodule update -q --init --depth 1 ;; flycast|ppsspp|ps2|dolphin) git -C "$W/$1" submodule update -q --init --recursive --depth 1 ;; esac; echo "$3" >"$W/$1/.at"; }
build() {      # (every one with the C++ library inside it: an update brings no libraries to a console that is out there)
  cd "$W/$1" || return; rm -f "$O/$1.so"; if [ "$1" != yabause ] && [ -f "$R/games/retro/$1.patch" ]; then git checkout -q .; git apply --whitespace=nowarn "$R/games/retro/$1.patch" || return; fi      # (what is changed in a core, and why: docs/OLD_CONSOLES.md)
  case $1 in
    mgba) cmake -S . -B b -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS="$F -O3" -DCMAKE_SHARED_LINKER_FLAGS="$S" -DBUILD_LIBRETRO=ON -DSKIP_LIBRARY=ON -DBUILD_QT=OFF -DBUILD_SDL=OFF -DUSE_EPOXY=OFF -DBUILD_GL=OFF -DBUILD_GLES2=OFF -DBUILD_GLES3=OFF -DUSE_LUA=OFF -DUSE_DEBUGGERS=OFF >/dev/null; cmake --build b -j "$J" --target mgba_libretro; cp b/mgba_libretro.so "$O/$1.so" ;;
    fceumm|genesis_plus_gx|snes9x2010) make -f Makefile.libretro platform=unix CC="cc $M $S" CXX="c++ $M $S" -j "$J"; cp ./*_libretro.so "$O/$1.so" ;;
    wswan|ngp) make platform=unix CC="cc $M $S" CXX="c++ $M $S" -j "$J"; cp "mednafen_$1_libretro.so" "$O/$1.so" ;;
    melonds) make platform=unix DISABLE_OPENGL=1 $D CC="cc $H $S" CXX="c++ $H $S" -j "$J"; cp melonds_libretro.so "$O/$1.so" ;;      # (it draws by itself, on threads of its own: no chip is asked)
    mupen64plus_next) make $N CC="cc $S" CXX="c++ $S" -j "$J"; cp mupen64plus_next_libretro.so "$O/$1.so" ;;
    flycast) big -DUSE_GLES=ON -DUSE_VULKAN=OFF -DUSE_OPENMP=OFF -DUSE_HOST_LIBZIP=OFF -DUSE_LUA=OFF -DUSE_BREAKPAD=OFF -DUSE_ALSA=OFF -DUSE_LIBAO=OFF -DUSE_PULSEAUDIO=OFF -DUSE_DREAMLINK_DEVICES=OFF -DUSE_HOST_SDL=OFF; cmake --build b -j "$J" --target flycast_libretro; cp b/flycast_libretro.so "$O/$1.so" ;;
    ppsspp) big -DUSING_GLES2=ON -DUSE_DISCORD=OFF -DUSE_MINIUPNPC=OFF -DUSING_X11_VULKAN=OFF -DUSE_WAYLAND_WSI=OFF -DUSE_SYSTEM_LIBPNG=OFF -DUSE_CCACHE=OFF -DHEADLESS=OFF -DATLAS_TOOL=OFF -DUNITTEST=OFF; cmake --build b -j "$J" --target ppsspp_libretro; cp "$(find b -name ppsspp_libretro.so | head -1)" "$O/$1.so"
      rm -rf "$O/$1.sys"; mkdir -p "$O/$1.sys"; cp -r assets "$O/$1.sys/PPSSPP" ;;      # (its own fonts and the like, which it looks for beside the makers' start-up files: the player lays a way there)
    ps2) cmake -S . -B b -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.18 -DCMAKE_C_FLAGS="$H" -DCMAKE_CXX_FLAGS="$H" -DCMAKE_SHARED_LINKER_FLAGS="$S" -DUSE_VULKAN=OFF $([ "$A" != aarch64 ] || echo -DWEBOS=ON); cmake --build b -j "$J" --target pcsx2_libretro; cp "$(find b -name pcsx2_libretro.so | head -1)" "$O/$1.so" ;;      # (WEBOS: what its makers call an ARM machine with OpenGL ES and nothing else)
    dolphin) big -DENABLE_X11=OFF -DENABLE_EVDEV=OFF -DENABLE_BLUEZ=OFF -DENABLE_ALSA=OFF -DENABLE_PULSEAUDIO=OFF -DENABLE_SDL=OFF -DENABLE_QT=OFF -DENABLE_NOGUI=OFF -DENABLE_TESTS=OFF -DENABLE_LLVM=OFF -DENABLE_VULKAN=OFF -DUSE_DISCORD_PRESENCE=OFF -DENABLE_ANALYTICS=OFF -DENABLE_AUTOUPDATE=OFF -DUSE_UPNP=OFF -DENABLE_CUBEB=OFF -DUSE_MGBA=OFF -DUSE_RETRO_ACHIEVEMENTS=OFF -DENCODE_FRAMEDUMPS=OFF -DUSE_SYSTEM_LIBS=OFF; cmake --build b -j "$J" --target dolphin_libretro; cp "$(find b -name dolphin_libretro.so | head -1)" "$O/$1.so"
      rm -rf "$O/$1.sys"; mkdir -p "$O/$1.sys/dolphin-emu"; cp -r Data/Sys "$O/$1.sys/dolphin-emu/Sys" ;;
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
