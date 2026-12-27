#!/usr/bin/env python3
"""tests/shelf_test.py [ui]: games that do not come with the console, from a shelf of our own making: what there is, one fetched, cut off on the way and gone on with, one that is not what it should be, a newer one, one put back.
With `ui` the same through the screens, on a desk (tools/desk.sh): looked at, asked for, played, stopped, and a queue that goes on by itself.   python3 tests/shelf_test.py            (after make; a few seconds)"""
import hashlib, http.server, io, os, pathlib, random, signal, subprocess, sys, tarfile, tempfile, threading, time
ROOT = pathlib.Path(__file__).resolve().parent.parent; T = pathlib.Path(tempfile.mkdtemp(prefix='vesper-shelf-')); WEB = os.environ.get('VESPER_WEB') or str(ROOT / 'build/vesper-web'); bad = 0; DATA, RUN = T / 'data', T / 'run'
def ok(what, cond, extra=''):
    global bad; print(('ok    ' if cond else 'FAULT ') + what + (f'   {extra}' if extra != '' and not cond else ''), flush=True); bad += not cond
S = {'files': {}, 'cut': 0, 'hits': [], 'slow': 0, 'down': False}
class H(http.server.BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.1'
    def log_message(self, *a): pass
    def do_GET(self):
        n = self.path.rsplit('/', 1)[-1]; S['hits'].append((n, self.headers.get('Range'))); b = S['files'].get(n)
        if S['down']: self.close_connection = True; return
        if b is None or not self.path.startswith('/own/console/releases/download/shelf/'): self.send_response(404); self.send_header('Content-Length', '0'); self.end_headers(); return
        r = self.headers.get('Range'); a = int(r[6:].split('-')[0]) if r else 0
        if r and a >= len(b): self.send_response(416); self.send_header('Content-Length', '0'); self.end_headers(); return
        self.send_response(206 if r else 200); self.send_header('Content-Length', str(len(b) - a)); r and self.send_header('Content-Range', f'bytes {a}-{len(b) - 1}/{len(b)}'); self.end_headers(); b = b[a:]
        if S['cut'] and len(b) > S['cut']: self.wfile.write(b[:S['cut']]); self.wfile.flush(); self.close_connection = True; self.connection.close(); return
        for i in range(0, len(b), 65536):
            self.wfile.write(b[i:i + 65536])
            if S['slow']: time.sleep(S['slow'])
sha = lambda b: hashlib.sha256(b).hexdigest()
def tar(files):
    o = io.BytesIO()
    with tarfile.open(fileobj=o, mode='w:xz', preset=0) as t:
        for n, b in files.items(): i = tarfile.TarInfo(n); i.size = len(b); i.mode = 0o755; t.addfile(i, io.BytesIO(b))
    return o.getvalue()
def png(i):
    try: from PIL import Image, ImageDraw
    except ImportError: return b'\x89PNG'
    m = Image.new('RGB', (400, 225), ((40 + i * 67) % 200, (90 + i * 41) % 180, (70 + i * 93) % 220)); ImageDraw.Draw(m).ellipse((120, 30, 280, 190), fill=(240, 220, 160)); o = io.BytesIO(); m.save(o, 'PNG'); return o.getvalue()
def put(games):      # {id: (title, version, extra)}
    L = {}; S['files'] = {k: v for k, v in S['files'].items() if not k.startswith('shelf.')}
    for k, (i, (title, v, more)) in zip(games, enumerate(games.values())):
        body = random.Random(i).randbytes(900000 + 400000 * i); pack = tar({'game': f'title={title}\nby=Somebody\nexec=exec ./run.sh {v}\ncover=cover.png\ntint=#557799\n'.encode(), 'run.sh': b'#!/bin/sh\necho "$1 $PWD" >>"$XDG_RUNTIME_DIR/ran"; exec sleep 60\n' if 'ui' in sys.argv else b'#!/bin/sh\necho "$1 $PWD"\n', 'cover.png': png(i), 'share/much.bin': body}); f = f'{k}-{v}.tar.xz'; S['files'][f] = pack
        L[f'{k}.shelf'] = '\n'.join(f'{a}={b}' for a, b in {'title': title, 'by': 'Somebody and friends', 'about': 'What it is, in a sentence or two that a person can read from a sofa: run, jump, and mind the bats.', 'players': 'One to four players', 'licence': 'GPL-2.0, pictures CC BY 4.0', 'from': f'github.com/somebody/{k}', 'order': i, 'file': f, 'sha256': sha(pack), 'bytes': len(pack), 'room': len(body) + 5000, **more}.items()).encode() + b'\n'; L[f'{k}.png'] = png(i)
    S['files']['shelf.tar.xz'] = b = tar(L); S['files']['shelf.tar.xz.sha256'] = f'{sha(b)}  shelf.tar.xz\n'.encode()
srv = http.server.ThreadingHTTPServer(('127.0.0.1', 0), H); threading.Thread(target=srv.serve_forever, daemon=True).start(); url = f'http://127.0.0.1:{srv.server_port}'
GAMES = {'bats': ('Bats in the Belfry', '1', {}), 'frogs': ('Frog and Company', '1', {}), 'later': ('Of a Later Day', '1', {'needs': '99.0.0'})}
def web():
    (T / 'share').mkdir(); (T / 'share/settings.default').write_text('updates=own/console\n'); (T / 'share/library').mkdir(); env = {**os.environ, 'VV_DATA': str(DATA), 'VV_RUN': str(RUN), 'VV_SHARE': str(T / 'share'), 'VV_RELEASES': url}
    def w(*a, **k): return subprocess.run([WEB, *a], env=env, capture_output=True, text=True, timeout=50, **k).returncode
    st = lambda i: dict(l.split('=', 1) for l in (RUN / f'web/{i}.status').read_text().splitlines()); lib = lambda i: dict(l.split('=', 1) for l in (DATA / f'library/{i}.game').read_text().splitlines()); D = DATA / 'shelf'
    ok('a shelf that is not there yet is no fault of the network', w('shelf', 'list') == 3 and 'nothing' in st('shelf')['error']); put(GAMES); ok('what there is comes', w('shelf', 'list') == 0 and sorted(p.name for p in (D / '.list').iterdir()) == sorted(['sum'] + [f'{g}.{e}' for g in GAMES for e in ('png', 'shelf')]))
    S['hits'].clear(); ok('asked again, only its sum is looked at', w('shelf', 'list') == 0 and [h[0] for h in S['hits']] == ['shelf.tar.xz.sha256'], S['hits']); good = S['files']['shelf.tar.xz']; S['files']['shelf.tar.xz'] = good[:-9]; S['files']['shelf.tar.xz.sha256'] = b'0' * 64 + b'  x\n'
    ok('one that is not whole changes nothing', w('shelf', 'list') == 5 and (D / '.list/bats.shelf').exists()); put(GAMES)
    ok('a game comes', w('get', 'bats') == 0 and st('bats')['phase'] == 'done', st('bats')); k = lib('bats'); r = subprocess.run(['sh', '-c', k['exec']], capture_output=True, text=True); ok('its line in the library starts it, in its own folder', r.stdout == f'1 {D}/bats\n' and k['type'] == 'native' and k['cover'] == f'{D}/bats/cover.png' and k['title'] == 'Bats in the Belfry', (r, k)); ok('nothing of the way is left', not [p for p in (D / '.coming').iterdir()], list((D / '.coming').iterdir()))
    S['cut'] = 500000; S['hits'].clear(); ok('a line that breaks again and again: it goes on where it stopped', w('get', 'frogs') == 0 and len([h for h in S['hits'] if h[1]]) >= 2, S['hits']); S['cut'] = 0
    ok('what it reads is whole', (D / 'frogs/share/much.bin').read_bytes() == random.Random(1).randbytes(1300000)); ok('what is not on the shelf is refused', w('get', 'nobody') == 2 and w('get', '../x') == 2)
    f = 'bats-2.tar.xz'; put({**GAMES, 'bats': ('Bats in the Belfry', '2', {})}); w('shelf', 'list'); keep = S['files'][f]; S['files'][f] = keep[:-1] + bytes([keep[-1] ^ 1]); (DATA / 'library/bats.game').write_text((DATA / 'library/bats.game').read_text() + 'played=77\n')
    ok('one that is not what it should be is thrown away, and the one that is here stays', w('get', 'bats') == 5 and lib('bats')['shelf'] == 'bats-1.tar.xz' and not (D / '.coming' / f).exists(), st('bats')); S['files'][f] = keep; ok('the newer one takes its place, and when it was last played is not forgotten', w('get', 'bats') == 0 and lib('bats')['shelf'] == f and lib('bats')['played'] == '77' and lib('bats')['exec'].endswith('run.sh 2') and not (D / 'bats.old').exists())
    S['down'] = True; t = time.time(); r = subprocess.Popen([WEB, 'get', 'later'], env=env, stderr=subprocess.DEVNULL); time.sleep(1); r.send_signal(signal.SIGTERM); ok('no network: it can be stopped', r.wait(5) != 0); S['down'] = False
    ok('put back: its files and its line go', w('drop', 'bats') == 0 and not (D / 'bats').exists() and not (DATA / 'library/bats.game').exists() and (D / 'frogs/game').exists())
def ui():
    env = {**os.environ, 'DESK': str(T / 'desk'), 'VV_RELEASES': url}; put({**{f'g{i:02}': (n, '1', {}) for i, n in enumerate(('Frog and Company', 'Lanterns', 'The Long Stair', 'Nine Bells', 'Moth King', 'Salt and Iron', 'Hollow Hill'))}, **GAMES}); D = T / 'desk'; (D / 'data').mkdir(parents=True); (D / 'data/settings.conf').write_text('updates=own/console\n'); seen = os.environ.get('SEEN')
    desk = lambda *a: subprocess.run([str(ROOT / 'tools/desk.sh'), *a], env=env, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, timeout=60).stdout.strip() if a[0] != 'start' else subprocess.run([str(ROOT / 'tools/desk.sh'), *a], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=60)
    def press(*k):
        for x in k: desk('do', 'press', x); time.sleep(.4)
    def until(f, s=20):
        t = time.time()
        while time.time() - t < s:
            if f(): return True
            time.sleep(.2)
        return False
    want = lambda: (G / 'want').read_text() if (G / 'want').exists() else ''; state = lambda: desk('do', 'state'); shot = lambda n: seen and desk('shot', f'{seen}/{n}.png'); G = D / 'data/shelf'
    try:
        desk('start', '1280x720'); ok('home is up', until(lambda: state().startswith('state home'))); time.sleep(14); press('down', 'a'); ok('More games asks what there is', until(lambda: (G / '.list/sum').exists())); time.sleep(2.5); shot('shop'); S['slow'] = .5; press('a'); ok('A gets the first', until(lambda: (G / '.coming/g00-1.tar.xz').exists())); time.sleep(1); press('right', 'a'); time.sleep(.7); shot('coming')
        ok('the next one waits for its turn', want() == 'g00\ng01\n', want()); press('a'); ok('A again stops it', until(lambda: want() == 'g00\n')); S['slow'] = 0; ok('the first is here', until(lambda: (D / 'data/library/g00.game').exists()) and until(lambda: not want())); time.sleep(1); shot('here')
        press('left', 'a'); ok('A plays it', until(lambda: 'playing g00 ui=0' in state()), state()); ok('in its own folder', until(lambda: any(p.read_text() == f'1 {G}/g00\n' for p in D.glob('**/ran')))); S['slow'] = .5; desk('do', 'quit'); ok('and the folder of the ports comes back', until(lambda: 'home g00 ui=' in state() and 'ui=0' not in state())); time.sleep(3); press('x'); time.sleep(1); press('start'); time.sleep(.8); shot('all'); press('right', 'a'); time.sleep(1); press('b'); time.sleep(1); ok('START gets them all, but the one of a later day', len(want().split()) == 8, want()); shot('home')
        S['slow'] = 0; ok('they come by themselves, whatever page is there', until(lambda: not want(), 40) and len([p for p in (D / 'data/library').glob('*.game') if 'shelf=' in p.read_text()]) == 9); time.sleep(1); press('x'); time.sleep(1.5); shot('done'); press('y'); time.sleep(.6); press('right', 'a'); ok('Y puts one back', until(lambda: not (G / 'g00').exists()) and until(lambda: not (D / 'data/library/g00.game').exists())); time.sleep(.6); shot('back')
        ok('nothing fell over', 'fell' not in (D / 'log').read_text(errors='replace'))
    finally: desk('stop')
try: (ui if 'ui' in sys.argv else web)()
finally: srv.shutdown(); print(f'{bad} faults')
sys.exit(bad > 0)
