#!/usr/bin/env python3
"""tests/shelf_games.py [game ...]: the games of the shelf (docs/SHELF.md), as tools/shelf.sh built them, played by pads of the test's own with no screen: by a clock of its own, as fast as the machine goes and the same way every time.
Every one: its programs need nothing the console has not; it starts in its own folder and draws; a pad gets it into its play (shelf/<game>/play.py says how, and what must be seen there); by the real clock it stops when it is told to; it leaves
nothing in its own folder. A play.py's SIZE is a smaller screen for a game in three dimensions, which has no graphics chip here (OWN_SIZE=1920x1080 overrides it). SEEN=<folder> keeps the pictures, JOBS=<n> at once, TELL=1 what the game says."""
import importlib.util, os, re, shutil, signal, subprocess, sys, tempfile, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from threading import Timer
from PIL import Image, ImageChops, ImageStat
R = Path(__file__).resolve().parent.parent; B = Path(os.environ.get('SHELF', R / 'build/shelf')); SEEN = os.environ.get('SEEN'); LONG = float(os.environ.get('LONG', 90))
HAS = {'libm.so.6', 'libc.so.6', 'ld-linux-aarch64.so.1', 'ld-linux-x86-64.so.2', 'libz.so.1', 'libpthread.so.0', 'libdl.so.2'}          # what every console out there has, and what a game may ask it for
ON = set()
def stop(*a): [os.killpg(p, 9) for p in list(ON)]; os._exit(1)
signal.signal(signal.SIGTERM, stop); signal.signal(signal.SIGINT, stop)
BUTTONS = {b: b for b in 'a b x y back guide start leftstick rightstick leftshoulder rightshoulder dpup dpdown dpleft dpright lx ly rx ry lt rt'.split()} | dict(lb='leftshoulder', rb='rightshoulder', ls='leftstick', rs='rightstick')
class Game:
    def __init__(g, id, real=False, home=None, args='', size=None):
        g.id, g.dir = id, B / id; g.home = home or tempfile.mkdtemp(prefix=f'shelf-{id}-'); g.kv = dict(l.split('=', 1) for l in (g.dir / 'game').read_text().splitlines() if '=' in l); g.log = open(g.home + '/.log', 'w'); g.n = 0; g.faults = []
        env = {**os.environ, 'OWN_DRIVE': '1' if real else '2', 'HOME': g.home, 'VV_RUN': g.home, 'XDG_RUNTIME_DIR': g.home, 'LIBGL_ALWAYS_SOFTWARE': '1'}; [env.pop(k, 0) for k in ('XDG_DATA_HOME', 'XDG_CONFIG_HOME')]; size and env.setdefault('OWN_SIZE', size)
        g.p = subprocess.Popen(['/bin/sh', '-c', g.kv['exec'] + args], cwd=g.dir, env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=g.log, text=True, bufsize=1, start_new_session=True); ON.add(g.p.pid); g.guard = Timer(LONG, lambda: os.killpg(g.p.pid, 9)); g.guard.daemon = True; g.guard.start()
    def say(g, *l):
        for x in l:
            if w := re.match(r'pad (\d) (\w+) (.*)', x): x = f'pad {w[1]} {BUTTONS[w[2]]} {w[3]}'      # (a button that no pad has stops the test)
            g.p.stdin.write(x + '\n')
        g.p.stdin.flush()
    def hear(g, what):
        while l := g.p.stdout.readline():
            if l.startswith(what): return l.rstrip('\n')
            if os.environ.get('TELL'): print(f'{g.id}: {l}', end='', file=sys.stderr)
        raise EOFError(f'it ended ({g.p.wait()}): ' + ' / '.join(open(g.home + '/.log').read().splitlines()[-4:])[:400])
    def state(g): g.say('state'); return {k: int(v) for k, v in re.findall(r'(\w+)=(-?\d+)', g.hear('state '))}
    def pads(g, n=1, wait=10): g.say(f'pads {n}', f'wait {wait}')
    def wait(g, n): g.say(f'wait {n}')
    def tap(g, *b, p=0, w=20, held=4):
        for x in b: g.say(f'pad {p} {x} 1', f'wait {held}', f'pad {p} {x} 0', f'wait {w}')
    def hold(g, b, n, p=0, v=1): g.say(f'pad {p} {b} {v}', f'wait {n}', f'pad {p} {b} 0')
    def shot(g, name=None):
        g.n += 1; f = f'{g.home}/{g.n}.bmp'; g.say('shot ' + f); g.hear('ok'); im = Image.open(f).convert('RGB'); im.load(); os.unlink(f)
        if SEEN: Path(SEEN).mkdir(parents=True, exist_ok=True); im.save(f'{SEEN}/{g.id}-{name or g.n}.png')
        return im
    def end(g):
        try: g.say('quit'); return g.p.wait(10)
        except (subprocess.TimeoutExpired, BrokenPipeError): return None
        finally: g.kill()
    def kill(g):
        g.guard.cancel()
        try: os.killpg(g.p.pid, 9)
        except ProcessLookupError: pass
        g.p.wait(); g.log.close(); ON.discard(g.p.pid)
def differ(a, b): return sum(ImageStat.Stat(ImageChops.difference(a, b)).mean) / 3                      # how unlike two pictures are, 0 to 255
def drawn(a): return len(a.resize((160, 90), Image.NEAREST).getcolors(14400)) > 3
def one(id):
    said, bad, mem = [], [0], 0
    def ok(what, good, more=''): said.append(f'{"ok   " if good else "FAULT"} {id}: {what}' + (f' ({more})' if more and not good else '')); bad[0] += not good; return good
    before = {p: p.stat().st_mtime_ns for p in (B / id).rglob('*')}; t = time.time(); home = tempfile.mkdtemp(prefix=f'shelf-{id}-'); g = None
    for f in [*(B / id).iterdir(), *(B / id).glob('share/**/*.so')]:
        if f.is_file() and os.access(f, os.X_OK) and f.read_bytes()[:4] == b'\x7fELF': need = set(re.findall(r'NEEDED +(\S+)', subprocess.run(['objdump', '-p', f], capture_output=True, text=True).stdout)); ok(f'{f.name} needs nothing the console has not', need <= HAS, str(need - HAS))
    try:
        s = importlib.util.spec_from_file_location('play', R / f'shelf/{id}/play.py'); m = importlib.util.module_from_spec(s); s.loader.exec_module(m); m.differ, m.drawn = differ, drawn; z = getattr(m, 'SIZE', None); g = Game(id, real=getattr(m, 'REAL', False), home=home, args=getattr(m, 'ARGS', ''), size=z); g.pads(getattr(m, 'PADS', 1)); m.play(g, ok); s = g.state(); mem = int(re.search(r'VmHWM:\s+(\d+)', Path(f'/proc/{g.p.pid}/status').read_text())[1]) >> 10; ok('it lives in 400 MB (a Pi 3 has 1 GB for everything)', mem < 400, f'{mem} MB'); ok('it has a whole screen', f"{s['w']}x{s['h']}" == os.environ.get('OWN_SIZE', z or '1920x1080'), str(s)); r = g.end(); ok('it ends when it is told to', r == 0 and 'told to end and did not' not in open(home + '/.log').read(), str(r)); [ok(f'it has kept {k}', any(Path(home).glob(k))) for k in getattr(m, 'KEEPS', [])]
        g = Game(id, real=True, home=home, size=z); g.pads(1); time.sleep(2); a = g.state(); g.tap(getattr(m, 'FIRST', 'a')); time.sleep(3); b = g.state(); ok('by the real clock it draws', b['pics'] - a['pics'] > 5, f"{b['pics'] - a['pics']} in 3 s"); q = time.time(); r = g.end(); ok('and stops in time', r == 0 and time.time() - q < 4, f'{r}, {time.time() - q:.1f} s')
    except Exception as e: ok('it plays', False, f'{type(e).__name__}: {e}'); g and g.kill()
    after = {p: p.stat().st_mtime_ns for p in (B / id).rglob('*')}; ok('it leaves nothing in its own folder', {k for k in after if k not in before} == set() and all(after.get(k) == v for k, v in before.items() if not k.is_dir()), str([str(k.relative_to(B)) for k in after if k not in before][:5]))
    said.append(f'      {id}: {time.time() - t:.0f} s, {mem} MB'); shutil.rmtree(home, ignore_errors=True); return said, bad[0]
if __name__ == '__main__':
    L = sys.argv[1:] or sorted(p.name for p in B.iterdir() if (p / 'game').exists()); n = 0
    with ThreadPoolExecutor(int(os.environ.get('JOBS', max(1, (os.cpu_count() or 2) - 1)))) as x:
        for s, b in x.map(one, L): print('\n'.join(s), flush=True); n += b
    print(f'{n} faults in {len(L)} games'); sys.exit(n > 0)
