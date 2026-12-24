#!/usr/bin/env python3
"""tools/warm.py <root of the card>: what is to be read ahead of its need, as lists of "offset length path" in the order of need.
   share/warm      while the card's writable part is looked over (vesper-ember reads it, at the lowest priority): the compositor, the graphics driver, the screens
   share/warm-2    once the home screen has been up for a while (vesperd): the console's own games, then the browser of the Web Player
The first must be short: it shares the card with the start itself. So the screens are run here (drawn into memory, by Mesa's software driver, which is the same
library as the Pi's), and of every large file only the pieces are listed that they were seen to touch."""
import array, glob, os, signal, subprocess, sys, time
R = sys.argv[1].rstrip('/'); L = '/' + os.path.relpath(glob.glob(R + '/usr/lib/*-linux-gnu')[0], R or '/') + '/'; V = '/usr/lib/vesper/'; PAGE = os.sysconf('SC_PAGE_SIZE'); WHOLE = 256 << 10
def real(p): return os.path.realpath(R + p)[len(os.path.realpath(R or '/')):] if R else os.path.realpath(p)
def needs(p):
    t = subprocess.run(['chroot', R or '/', 'ldd', p], capture_output=True, text=True).stdout; return [w for l in t.splitlines() for w in l.split() if w.startswith('/')]
def there(*pats): return [p[len(R):] for x in pats for p in sorted(glob.glob(R + x, recursive=True))]
def touched(pid, to):                                    # the pages of files that a program holds: {path: {page, ...}}
    try:
        with open(f'/proc/{pid}/maps') as m, open(f'/proc/{pid}/pagemap', 'rb', buffering=0) as pm:
            for l in m:
                f = l.split(None, 5)
                if len(f) < 6 or not f[5].startswith(R + '/'): continue
                a, b = (int(x, 16) for x in f[0].split('-')); pm.seek(a // PAGE * 8); q = array.array('Q', pm.read((b - a) // PAGE * 8)); first = int(f[2], 16) // PAGE; to.setdefault(f[5].strip()[len(R):], set()).update(first + i for i, e in enumerate(q) if e >> 63)
    except (OSError, ProcessLookupError): pass
def children(pid):
    out = []
    for d in glob.glob('/proc/[0-9]*/stat'):
        try: t = open(d).read()
        except OSError: continue
        if int(t.rsplit(')', 1)[1].split()[1]) == pid: out.append(int(d.split('/')[2]))
    return out
def watch():
    seen = {}; made = []
    for d in ('/proc', '/dev/shm', '/tmp'):
        os.makedirs(R + d, exist_ok=True)
        if not os.path.ismount(R + d): subprocess.run(['mount', '-t', 'proc' if d == '/proc' else 'tmpfs', 'warm', R + d], check=True); made.append(R + d)
    try:
        for how, secs in (('boot', 9), ('home', 7)):
            os.makedirs(R + '/tmp/warm/run', exist_ok=True); os.makedirs(R + '/tmp/warm/data', exist_ok=True)
            env = dict(PATH='/usr/sbin:/usr/bin:/sbin:/bin', HOME='/tmp/warm', XDG_RUNTIME_DIR='/tmp/warm/run', VV_DATA='/tmp/warm/data', VV_RUN='/tmp/warm/run', VV_DEV='1', WLR_BACKENDS='headless', WLR_RENDERER='pixman', WLR_LIBINPUT_NO_DEVICES='1', LIBGL_ALWAYS_SOFTWARE='1', GALLIUM_DRIVER='softpipe', DRAW_USE_LLVM='0', LD_LIBRARY_PATH=V + 'gl')
            p = subprocess.Popen(['chroot', R or '/', '/usr/bin/cage', '--', V + 'vesper-ui', how], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, start_new_session=True); end = time.time() + secs
            while time.time() < end and p.poll() is None:
                time.sleep(.5); touched(p.pid, seen)
                for k in children(p.pid): touched(k, seen)
            fell = p.poll() is not None
            try: os.killpg(p.pid, signal.SIGKILL)
            except ProcessLookupError: pass
            t = p.stderr.read().decode(errors='replace'); p.wait()
            if fell or 'the first picture' not in t or any('/usr/lib/' in p and '/libLLVM' in p and not p.startswith(V) for p in seen): sys.exit(f'the screens did not come up here ({how}):\n{t[-3000:]}')
    finally:
        time.sleep(.3); [subprocess.run(['umount', '-l', m]) for m in reversed(made)]
    return seen
def pieces(p, pages):                                    # [(offset, length)]: in runs of 32 KB, small holes read over
    n = os.path.getsize(R + p)
    if n <= WHOLE or pages is None: return [(0, n)]
    out = []; b = 32 << 10
    for k in sorted({x * PAGE // b for x in pages}):
        if out and k * b - (out[-1][0] + out[-1][1]) <= b: out[-1][1] = (k + 1) * b - out[-1][0]
        else: out.append([k * b, b])
    return [(o, min(l, n - o)) for o, l in out if o < n]
def lay(out, want, done, seen):                          # seen: None: everything whole
    lines = []; total = 0; big = []
    for p in want:
        p = real(p)
        if p in done or not os.path.isfile(R + p): continue
        done.add(p); w = pieces(p, None if seen is None or not (p.endswith('.so') or '.so.' in p or p.startswith(V) or p.startswith('/usr/bin/')) else seen.get(p, set())); big.append((sum(n for _, n in w), os.path.getsize(R + p), p))
        for o, n in w: lines.append(f'{o} {n} {p}\n'); total += n
    os.makedirs(R + '/usr/share/vesper', exist_ok=True); open(f'{R}/usr/share/vesper/{out}', 'w').writelines(lines); print(f'{out}: {len(done)} files, {len(lines)} pieces, {total / 1048576:.1f} MB; most of ' + ', '.join(f'{os.path.basename(p)} {n / 1048576:.1f} of {z / 1048576:.1f}' for n, z, p in sorted(big)[:-7:-1])); return total
seen = watch(); first = []
for p in ['/usr/bin/seatd', V + 'vesperd', '/usr/bin/cage']: first += [p] + needs(p)
first += there('/usr/share/glvnd/egl_vendor.d/*', '/usr/share/libinput/*', '/usr/share/X11/xkb/rules/evdev', '/usr/share/X11/xkb/keycodes/evdev', '/usr/share/X11/xkb/types/*', '/usr/share/X11/xkb/compat/*', '/usr/share/X11/xkb/symbols/us', '/usr/share/X11/xkb/symbols/pc', '/usr/share/X11/xkb/symbols/inet')
first += there(L + 'libEGL_mesa.so*', L + 'libGLESv2.so*', L + 'gbm/*.so', L + 'dri/vc4_dri.so', L + 'libgallium*.so') + [p for p in seen if '/lib/' in p and '/libLLVM' not in p or p.startswith(V)] + [V + 'vesper-ui'] + there('/usr/share/vesper/fonts/*', '/usr/share/vesper/sounds/start-up*', '/usr/share/vesper/art/*', '/usr/share/vesper/library/*.game', '/usr/share/alsa/alsa.conf')
a = lay('warm', first, set(), seen); then = []
for p in (V + 'jwj', V + 'aces', V + 'vesperwrithe'): then += [p] + needs(p)
then += there('/usr/share/vesper/backgrounds/*', '/usr/share/vesper/library/*', '/usr/share/vesper/sounds/*', '/usr/share/jwj/**', '/usr/share/aces/**', '/usr/share/vesperwrithe/game.js', '/usr/share/vesperwrithe/assets/*.json') + [V + 'vesper-web'] + needs(V + 'vesper-web') + needs('/usr/lib/chromium/chromium') + there('/usr/lib/chromium/*.pak', '/usr/lib/chromium/*.bin', '/usr/lib/chromium/*.dat', '/usr/lib/chromium/locales/*') + ['/usr/lib/chromium/chromium']
b = lay('warm-2', [p for p in then if '/aces/music/' not in p and '/libLLVM' not in p], {real(p) for p in first if os.path.isfile(R + p) and os.path.getsize(R + p) <= WHOLE}, None)
if not (6 << 20) < a < (60 << 20): sys.exit('that is not what there should be to read')
