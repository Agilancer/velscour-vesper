#!/bin/bash
# tools/sky_cost.sh <mesa's build folder>: how many steps the Raspberry Pi 3's graphics chip takes for one dot of each background (src/ui/skies.c), with no Pi.
# The chip's compiler is part of Mesa, and "drm-shim" lets it run where there is no such chip. Making it, once (Ubuntu 24.04; five minutes):
#   apt-get install meson ninja-build bison flex glslang-tools libdrm-dev libelf-dev python3-mako libexpat1-dev zlib1g-dev; the sources of mesa 25.2 (`apt-get source mesa`), and in them:
#   meson setup b -Dbuildtype=release -Dplatforms= -Dgallium-drivers=vc4 -Dvulkan-drivers= -Dglx=disabled -Degl=enabled -Dgbm=enabled -Dgles2=enabled -Dllvm=disabled -Dtools=drm-shim && ninja -C b
# A chip of this kind does about 14 thousand million steps a second. So 200 steps at 480 rows (854 x 480 dots) take 6 ms of the 16.7 a picture has; skies are drawn 30 times a second.
# Where a program has an `if` the count is of both ways together, and a dot takes one.
cd "$(dirname "$0")/.." || exit 2; M=$1; [ -d "$M/src/broadcom/drm-shim" ] || { sed -n '2,8s/^# \{0,1\}//p' "$0"; exit 2; }; M=$(cd "$M" && pwd); t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
gcc -O1 -w -Isrc -o "$t/cost" tools/sky_cost.c src/ui/gfx.c src/ui/skies.c src/common.c -lEGL -lGLESv2 -lgbm -lm -lpthread || exit 2
env LD_LIBRARY_PATH="$M/src/egl:$M/src/gbm:$M/src/mapi/es2api:$M/src/gallium/targets/dri" GBM_BACKENDS_PATH="$M/src/gbm/backends/dri" LIBGL_DRIVERS_PATH="$M/src/gallium/targets/dri" LD_PRELOAD="$M/src/broadcom/drm-shim/libvc4_noop_drm_shim.so" VC4_DEBUG=qpu VV_SHARE="$PWD/share" "$t/cost" >"$t/log" 2>&1
python3 -I - "$t/log" <<'P'
import re, sys
who = cur = None; n = {}; looks = {}
for l in open(sys.argv[1], errors='replace'):
    if l.startswith('=='): who = None if l.startswith('== end') else l[3:].strip(); cur = None; continue
    m = re.match(r'(\S+) prog (\S+) QPU:', l)
    if m: cur = (who, m.group(2)) if who and 'FRAGMENT' in m.group(1) else None; continue
    if cur and l.startswith('0x'): n[cur] = n.get(cur, 0) + 1; looks[cur] = looks.get(cur, 0) + ('load_tmu' in l)
best = {}
for (w, p), v in n.items(): best[w] = max(best.get(w, (0, 0)), (v, looks[(w, p)]))
for w, (v, k) in best.items(): print(f'{w:8}{v:5} steps, {k:2} looks at the noise')
if not best: sys.exit('nothing was compiled: ' + open(sys.argv[1], errors='replace').read()[-600:])
P
