#!/bin/bash
# tools/sdl.sh <folder to work in> <folder for the result>: SDL 2 and its mixer, for games made elsewhere, to be linked INTO them: an update brings no libraries to a console that is out there. Wayland, OpenGL ES, ALSA and pads
# through evdev, nothing else; what it opens when it runs (libwayland-*, libxkbcommon, libEGL, libGLESv2, libasound) is on every card. One that is there already is left alone.
set -eu; cd "$(dirname "$0")/.."; W=$(mkdir -p "$1"; cd "$1"; pwd) O=$(mkdir -p "$2"; cd "$2"; pwd); J=$(nproc); F="-O2 -pipe"; [ "$(uname -m)" != aarch64 ] || F="$F -mcpu=${VV_CPU:-cortex-a53}"
SDL=98d1f3a45aae568ccd6ed5fec179330f47d4d356 MIX=b208916aed9250fe434360e6c6a95f0697bb7b01 XMP=1e4b00d677c217ba303ffaa4f5d4a0e6a0cbf22c      # (2.32.8; 2.8.2; the player of .xm and .mod songs that goes with it)
AT=$(sha256sum <tools/sdl.sh | cut -c1-40); [ "$(cat "$O/.at" 2>/dev/null)" = "$AT" ] && { echo "SDL: there already"; exit 0; }
fetch() { rm -rf "${W:?}/$1"; mkdir -p "$W/$1"; git init -q "$W/$1"; git -C "$W/$1" fetch -q --depth 1 "https://github.com/libsdl-org/$2" "$3"; git -C "$W/$1" checkout -q FETCH_HEAD; }
fetch sdl SDL $SDL & a=$!; fetch mix SDL_mixer $MIX; wait $a; fetch mix/external/libxmp libxmp $XMP
sed -i 's/^dep_option(SDL_VIRTUAL_JOYSTICK \(.*\) SDL_HIDAPI OFF)/dep_option(SDL_VIRTUAL_JOYSTICK \1 SDL_JOYSTICK OFF)/' "$W/sdl/CMakeLists.txt"      # (pads of its own making, for the tests; they have nothing to do with hidapi, which is out)
{ cmake -S "$W/sdl" -B "$W/sdl/b" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$O" -DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_C_FLAGS="$F" -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST=OFF -DSDL_X11=OFF -DSDL_KMSDRM=OFF -DSDL_VIVANTE=OFF -DSDL_RPI=OFF -DSDL_OPENGL=OFF -DSDL_OPENGLES=ON -DSDL_VULKAN=OFF \
    -DSDL_OFFSCREEN=ON -DSDL_WAYLAND=ON -DSDL_WAYLAND_SHARED=ON -DSDL_WAYLAND_LIBDECOR=OFF -DSDL_ALSA=ON -DSDL_ALSA_SHARED=ON -DSDL_PULSEAUDIO=OFF -DSDL_PIPEWIRE=OFF -DSDL_JACK=OFF -DSDL_SNDIO=OFF -DSDL_OSS=OFF -DSDL_ESD=OFF -DSDL_ARTS=OFF -DSDL_NAS=OFF -DSDL_FUSIONSOUND=OFF -DSDL_HIDAPI=OFF -DSDL_DBUS=OFF -DSDL_IBUS=OFF -DSDL_LIBUDEV=OFF -DSDL_SENSOR=OFF
  cmake --build "$W/sdl/b" -j "$J"; cmake --install "$W/sdl/b"
  cmake -S "$W/mix" -B "$W/mix/b" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$O" -DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_PREFIX_PATH="$O" -DCMAKE_C_FLAGS="$F" -DBUILD_SHARED_LIBS=OFF -DSDL2MIXER_VENDORED=ON -DSDL2MIXER_DEPS_SHARED=OFF -DSDL2MIXER_SAMPLES=OFF -DSDL2MIXER_CMD=OFF -DSDL2MIXER_FLAC=OFF -DSDL2MIXER_GME=OFF \
    -DSDL2MIXER_MOD=ON -DSDL2MIXER_MOD_XMP=ON -DSDL2MIXER_MP3=ON -DSDL2MIXER_MP3_MINIMP3=ON -DSDL2MIXER_MIDI=OFF -DSDL2MIXER_OPUS=OFF -DSDL2MIXER_VORBIS=STB -DSDL2MIXER_WAVPACK=OFF
  cmake --build "$W/mix/b" -j "$J"; cmake --install "$W/mix/b"; } >"$W/sdl.log" 2>&1 || { echo "SDL: not built"; tail -30 "$W/sdl.log"; exit 1; }
grep -q 'SDL_WAYLAND  *(Wanted: ON): ON' "$W/sdl.log" && grep -q 'SDL_ALSA  *(Wanted: ON): ON' "$W/sdl.log" && grep -q 'SDL_VIRTUAL_JOYSTICK  *(Wanted: ON): ON' "$W/sdl.log" || { echo "SDL: built without Wayland, ALSA or the tests' pads"; exit 1; }
[ -f "$O/lib/libxmp.a" ] || cp "$(find "$W/mix/b" -name 'libxmp*.a' | head -1)" "$O/lib/libxmp.a"
mkdir -p "$O/licences"; cp "$W/sdl/LICENSE.txt" "$O/licences/SDL2.txt"; cp "$W/mix/LICENSE.txt" "$O/licences/SDL2_mixer.txt"; cp "$W/mix/external/libxmp/docs/COPYING.LIB" "$O/licences/libxmp.txt" 2>/dev/null || cp "$W"/mix/external/libxmp/*COPYING* "$O/licences/libxmp.txt" 2>/dev/null || sed -n '/ermission/,$p' "$W/mix/external/libxmp/README" >"$O/licences/libxmp.txt"
echo "$AT" >"$O/.at"; echo "SDL: $(cd "$O/lib"; ls -- *.a | tr '\n' ' ')"
