#!/usr/bin/env python3
"""tools/warm.py <root of the card>: what is to be read ahead of its need, as lists of "offset length path" in the order of need.
   share/warm      while the card's writable part is looked over (vesper-ember reads it, at the lowest priority): the compositor, the graphics driver, the screens
   share/warm-2    once the home screen has been up for a while (vesperd): the console's own games, then the browser of the Web Player
Of the very large libraries (LLVM, which the graphics driver is bound to and hardly uses) only what the loader itself must touch."""
import glob, os, struct, subprocess, sys
R = sys.argv[1].rstrip('/'); BIG = 48 << 20
def real(p):                                             # a path inside the card, its links followed inside the card
    for _ in range(20):
        parts, at = p.split('/'), ''
        for i, x in enumerate(parts):
            if not x: continue
            at += '/' + x
            if os.path.islink(R + at): l = os.readlink(R + at); p = os.path.normpath((l if l.startswith('/') else os.path.dirname(at) + '/' + l) + '/' + '/'.join(parts[i + 1:])); break
        else: return p
    return p
def needs(p):
    t = subprocess.run(['chroot', R, 'ldd', p], capture_output=True, text=True).stdout; return [w for l in t.splitlines() for w in l.split() if w.startswith('/')]
def parts(p):                                            # [(offset, length)]
    n = os.path.getsize(R + p)
    if n < BIG or '.so' not in p: return [(0, n)]
    f = open(R + p, 'rb'); h = f.read(64); off, = struct.unpack_from('<Q', h, 40); ent, num, sx = struct.unpack_from('<HHH', h, 58); f.seek(off); S = [struct.unpack('<IIQQQQIIQQ', f.read(ent)[:64]) for _ in range(num)]
    f.seek(S[sx][4]); names = f.read(S[sx][5]); name = lambda s: names[s[0]:names.index(b'\0', s[0])].decode(); text = next(s for s in S if name(s) == '.text'); rw = [s for s in S if s[2] & 1 and s[1] != 8]      # writable, and in the file: what is bound at the start
    return [(0, text[4]), (min(s[4] for s in rw), max(s[4] + s[5] for s in rw) - min(s[4] for s in rw))]
def lay(out, want, seen):
    L = []; total = 0
    for p in want:
        p = real(p)
        if p in seen or not os.path.isfile(R + p) or os.path.islink(R + p): continue
        seen.add(p)
        for o, n in parts(p): L.append(f'{o} {n} {p}\n'); total += n
    open(f'{R}/usr/share/vesper/{out}', 'w').writelines(L); print(f'{out}: {len(L)} pieces, {total / 1048576:.1f} MB'); return total
def there(*pats): return [p[len(R):] for x in pats for p in sorted(glob.glob(R + x, recursive=True))]
L = '/usr/lib/aarch64-linux-gnu/'; V = '/usr/lib/vesper/'; seen = set()
first = []
for p in ['/usr/bin/seatd', V + 'vesperd', '/usr/bin/cage']: first += [p] + needs(p)
drv = there(L + 'libEGL_mesa.so*', L + 'libGLESv2.so*', L + 'gbm/*.so', L + 'dri/vc4_dri.so', L + 'libgallium*.so')
for p in drv: first += needs(p)
first += there('/usr/share/glvnd/egl_vendor.d/*', '/usr/share/libinput/*', '/usr/share/X11/xkb/rules/evdev', '/usr/share/X11/xkb/keycodes/evdev', '/usr/share/X11/xkb/types/*', '/usr/share/X11/xkb/compat/*', '/usr/share/X11/xkb/symbols/us', '/usr/share/X11/xkb/symbols/pc', '/usr/share/X11/xkb/symbols/inet') + [V + 'vesper-ui'] + needs(V + 'vesper-ui') + there('/usr/share/vesper/fonts/*', '/usr/share/vesper/art/*', '/usr/share/vesper/backgrounds/*', '/usr/share/vesper/sounds/*', '/usr/share/alsa/alsa.conf', '/usr/share/alsa/cards/vc4-hdmi.conf') + drv + there('/usr/share/vesper/library/*')
a = lay('warm', first, seen)
then = []
for p in (V + 'jwj', V + 'aces'): then += [p] + needs(p)
then += there('/usr/share/jwj/**', '/usr/share/aces/**', '/usr/bin/bluetoothd') + [V + 'vesper-web'] + needs(V + 'vesper-web') + needs('/usr/lib/chromium/chromium') + there('/usr/lib/chromium/*.pak', '/usr/lib/chromium/*.bin', '/usr/lib/chromium/*.dat', '/usr/lib/chromium/locales/*') + ['/usr/lib/chromium/chromium']
b = lay('warm-2', then, seen)
if not (15 << 20) < a < (140 << 20) or b < (100 << 20): sys.exit('that is not what there should be to read')
