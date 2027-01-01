#!/usr/bin/env python3
"""tests/update_test.py [ui]: the console's own update, from a GitHub of our own making: looked for, fetched, cut off and gone on with, stopped, spoilt, without a network; and what it says of itself on the way.
With `ui` the same through the screens, on a desk (tools/desk.sh): it is said on home by itself, asked for, shown on its way, and lies ready.   python3 tests/update_test.py            (after make; a few seconds; ui: a minute)"""
import hashlib, http.server, io, json, os, pathlib, random, signal, subprocess, sys, tarfile, tempfile, threading, time
ROOT = pathlib.Path(__file__).resolve().parent.parent; T = pathlib.Path(tempfile.mkdtemp(prefix='vesper-update-')); bad = 0; F = 'vesper-system-arm64.tar.xz'; G = 'vesper-rest-arm64.tar.xz'
def ok(what, cond, extra=''):
    global bad; print(('ok    ' if cond else 'FAULT ') + what + (f'   {extra}' if extra != '' and not cond else ''), flush=True); bad += not cond
S = {'files': {}, 'cut': 0, 'hits': [], 'slow': 0, 'down': False, 'latest': None}
class H(http.server.BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.1'
    def log_message(self, *a): pass
    def do_GET(self):
        r = self.headers.get('Range'); S['hits'].append((self.path.rsplit('/', 1)[-1], r)); b = json.dumps(S['latest']).encode() if S['latest'] and self.path in ('/repos/own/console/releases/latest', '/repos/own/console/releases/tags/' + S['latest']['tag_name']) else S['files'].get(self.path); a = int(r[6:].split('-')[0]) if r else 0
        if S['down']: self.close_connection = True; self.connection.close(); return
        if b is None or (r and a >= len(b)): self.send_response(416 if b else 404); self.send_header('Content-Length', '0'); self.end_headers(); return
        self.send_response(206 if r else 200); self.send_header('Content-Length', str(len(b) - a)); r and self.send_header('Content-Range', f'bytes {a}-{len(b) - 1}/{len(b)}'); self.end_headers(); b = b[a:]
        try:
            if S['cut'] and len(b) > S['cut']: self.wfile.write(b[:S['cut']]); self.wfile.flush(); self.close_connection = True; self.connection.close(); return
            for i in range(0, len(b), 65536):
                self.wfile.write(b[i:i + 65536])
                if S['slow'] and len(b) > 1e5: time.sleep(S['slow'])
        except OSError: self.close_connection = True
def release(v, needs=0, size=3 << 20, body='**A test.**', spoil=False, small=0):
    o = io.BytesIO(); files = {'lib/vesperd': b'#!/bin/sh\n', 'share/version': f'{v}\n'.encode(), 'share/settings.default': b'updates=own/console\n', 'needs_os': f'{needs}\n'.encode(), 'share/art': random.Random(v).randbytes(size), **{f'share/many/{i}': random.Random(i).randbytes(9000) for i in range(small)}}
    with tarfile.open(fileobj=o, mode='w:xz', preset=0) as t:
        for n, b in files.items(): i = tarfile.TarInfo(n); i.size = len(b); i.mode = 0o755; t.addfile(i, io.BytesIO(b))
    b = o.getvalue(); at = f'/own/console/releases/download/v{v}/'; S['files'] = {at + F: b[:-9] + b'spoilt it' if spoil else b, at + F + '.sha256': f'{hashlib.sha256(b).hexdigest()}  {F}\n'.encode()}
    S['latest'] = {'tag_name': f'v{v}', 'name': f'Vesper {v}', 'assets': [{'url': 'x', 'name': f'vesper-{v}.img.xz', 'uploader': {'login': 'a', 'id': 3}, 'size': 777}, {'url': 'x', 'name': F, 'uploader': {'login': 'a', 'id': 3}, 'content_type': 'application/x-xz', 'state': 'uploaded', 'size': len(b)}], 'body': body}; return len(b)
def rest(v, spoil=False):                                    # the second file of a release: what an old updater could not have carried
    o = io.BytesIO(); files = {'lib/cores/late.so': random.Random(v).randbytes(400000), 'share/library/late.game': b'title=Late\ntype=system\n', 'share/library/late.jpg': b'a picture', 'share/rest.here': f'{v}\n'.encode()}
    with tarfile.open(fileobj=o, mode='w:xz', preset=0) as t:
        for n, b in files.items(): i = tarfile.TarInfo(n); i.size = len(b); i.mode = 0o644; t.addfile(i, io.BytesIO(b))
    b = o.getvalue(); at = f'/own/console/releases/download/v{v}/'; S['files'].update({at + G: b[:-9] + b'spoilt it' if spoil else b, at + G + '.sha256': f'{hashlib.sha256(b).hexdigest()}  {G}\n'.encode()}); S['latest']['assets'].append({'url': 'x', 'name': G, 'uploader': {'login': 'a', 'id': 3}, 'state': 'uploaded', 'size': len(b)}); return len(b)
srv = http.server.ThreadingHTTPServer(('127.0.0.1', 0), H); srv.daemon_threads = True; threading.Thread(target=srv.serve_forever, daemon=True).start(); url = f'http://127.0.0.1:{srv.server_port}'
os.environ.update(VV_API=url, VV_RELEASES=url, VV_SYSTEM=str(T / 'sys'), no_proxy='127.0.0.1', NO_PROXY='127.0.0.1')
def status(run):
    try: return dict(l.split('=', 1) for l in (run / 'update.status').read_text().splitlines() if '=' in l)
    except OSError: return {}
def until(f, n=60, step=.1):
    for _ in range(n):
        if f(): return True
        time.sleep(step)
    return False
def alone():
    own = T / 'own/share'; own.mkdir(parents=True); (own / 'version').write_text('0.5.0\n'); (own / 'settings.default').write_text('updates=own/console\n'); run = T / 'run'; run.mkdir(); (T / 'data').mkdir(); env = {**os.environ, 'VV_SHARE': str(own), 'VV_DATA': str(T / 'data'), 'VV_RUN': str(run)}; sys_ = T / 'sys'
    start = lambda *a: subprocess.Popen([str(ROOT / 'system/bin/vesper-update'), *a], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)
    def up(*a):
        p = start(*a); seen = []
        while p.poll() is None:
            s = status(run); s and s.get('phase') != (seen[-1]['phase'] if seen else '') and seen.append(s); time.sleep(.03)
        return p.returncode, [s['phase'] for s in seen], status(run)
    S['down'] = True; c, _, s = up('look'); ok('no network: it says so', c == 3 and s['phase'] == 'failed' and 'network' in s['words'], (c, s)); S['down'] = False
    release('0.5.0'); c, _, s = up('look'); ok('the newest is what it has', c == 10 and s['phase'] == 'newest', (c, s))
    n = release('0.5.1', small=600); c, _, s = up('look'); ok('a newer one is found, and how big it is', c == 0 and (s['phase'], s['version'], s['has'], s['ofbytes']) == ('new', '0.5.1', '0.5.0', str(n)), (c, s, n)); ok('and nothing is fetched yet', not any(h[0] == F for h in S['hits']) and not (sys_ / 'coming').exists()); ok('what GitHub says of it is kept', json.loads((run / 'update.json').read_text())['body'] == '**A test.**')
    S.update(slow=.02, cut=1 << 20, hits=[]); c, ph, s = up(); at = [int(r[6:-1]) for p, r in S['hits'] if p == F and r]; ok('a line that breaks again and again is taken up where it broke', c == 0 and s['phase'] == 'ready' and at == sorted(at) and len(at) >= 3 and at[0] == 1 << 20, (c, s, at)); ok('it says how far it is on the way', 'fetching' in ph and 'installing' in ph, ph)
    ok('it lies ready beside the old one', os.readlink(sys_ / 'current') == '0.5.1' and (sys_ / '0.5.1/lib/vesperd').exists() and not (sys_ / 'coming').exists()); ok('and is not fetched twice', up()[0] == 0 and up('look')[2]['phase'] == 'ready')
    n = release('0.5.2'); S.update(cut=0, slow=.05); p = start(); until(lambda: status(run).get('phase') == 'fetching' and int(status(run)['bytes']) > 5e5); os.killpg(p.pid, signal.SIGTERM); c = p.wait(10); s = status(run); ok('stopped half way: what has come stays', c == 143 and s['phase'] == 'new' and 5e5 < int(s['bytes']) < n, (c, s)); time.sleep(.3); ok('and nothing goes on behind it', status(run) == s and (sys_ / 'coming' / F).stat().st_size == int(s['bytes']))
    S.update(slow=0, hits=[]); c, _, s = up(); r = [r for p, r in S['hits'] if p == F]; ok('and it goes on from there', c == 0 and len(r) == 1 and r[0], (c, r))
    release('0.5.3'); S['slow'] = .05; p = start(); until(lambda: status(run).get('phase') == 'fetching' and int(status(run)['bytes']) > 5e5); os.killpg(p.pid, signal.SIGKILL); p.wait(); release('0.5.4'); S.update(slow=0, hits=[]); c, _, s = up(); ok('half of one is never the start of the next', c == 0 and s['version'] == '0.5.4' and [r for p, r in S['hits'] if p == F] == [None], (c, s, S['hits']))
    release('0.5.5', spoil=True); c, _, s = up(); ok('a spoilt one is thrown away, and it says so', c == 5 and s['phase'] == 'failed' and s['words'] and not (sys_ / 'coming').exists() and os.readlink(sys_ / 'current') == '0.5.4', (c, s)); release('0.5.6', needs=99); c, _, s = up(); ok('one for a newer card is not taken, and it says why', c == 11 and 'card' in s['words'] and os.readlink(sys_ / 'current') == '0.5.4', (c, s))
    release('0.5.7'); S['files'].pop(f'/own/console/releases/download/v0.5.7/{F}'); c, _, s = up(); ok('one whose file is not there yet', c == 3 and s['phase'] == 'failed' and 'not there' in s['words'], (c, s)); S['latest'] = {'tag_name': 'shelf', 'body': ''}; ok('something else than a number is no update', up('look')[0] == 10)
    n = release('0.6.0'); m = rest('0.6.0'); c, _, s = up('look'); ok('a version in two files: both are counted', c == 0 and s['ofbytes'] == str(n + m), (c, s, n, m)); S['hits'] = []; c, _, s = up(); new = sys_ / '0.6.0'
    ok('and both are fetched and laid down as one', c == 0 and s['phase'] == 'ready' and (new / 'lib/vesperd').exists() and (new / 'lib/cores/late.so').stat().st_size == 400000 and (new / 'share/rest.here').exists() and {h[0] for h in S['hits']} >= {F, G}, (c, s))
    three = T / 'three'; three.write_text('Raspberry Pi 3 Model B Rev 1.2'); n = release('0.6.0.1'); rest('0.6.0.1'); env['VV_MODEL'] = str(three); S['hits'] = []; of = up('look')[2]['ofbytes']; c, _, s = up(); ok('a Pi 3 is given the first file and not made to fetch the second', c == 0 and of == str(n) and not any(h[0] == G for h in S['hits']), (c, of, s)); ok('nor asks for it afterwards', up('rest')[0] == 10); del env['VV_MODEL']
    release('0.6.1'); rest('0.6.1', spoil=True); c, _, s = up(); ok('a spoilt second file spoils the whole, and nothing is taken', c == 5 and s['phase'] == 'failed' and os.readlink(sys_ / 'current') == '0.6.0.1' and not (sys_ / '0.6.1').exists(), (c, s))
    # a console that an old updater brought to 0.7.0: it has the first file only, and knows that a second is due
    old = sys_ / '0.7.0'; (old / 'share').mkdir(parents=True); (old / 'lib').mkdir(); (old / 'share/version').write_text('0.7.0\n'); (old / 'share/settings.default').write_text('updates=own/console\n'); (old / 'share/rest.due').write_text('0.7.0\n'); env['VV_SHARE'] = str(old / 'share'); (run / 'update.status').unlink(missing_ok=True)
    release('0.7.0'); rest('0.7.0'); S.update(cut=150000, hits=[]); c, _, s = up('rest'); ok('the rest of the version that is running is fetched, over a line that breaks, and laid into it', c == 0 and (old / 'lib/cores/late.so').stat().st_size == 400000 and (old / 'share/library/late.game').exists() and (old / 'share/rest.here').exists() and not (sys_ / 'rest').exists(), c)
    ok('without a word on the screens', not s, s); S.update(cut=0, hits=[]); ok('and not twice', up('rest')[0] == 10 and not S['hits'], S['hits']); (old / 'share/rest.here').unlink(); (old / 'lib/cores/late.so').unlink(); S['files'].pop(f'/own/console/releases/download/v0.7.0/{G}'); ok('a rest that is not there yet is asked for again another day', up('rest')[0] != 0 and not (old / 'share/rest.here').exists())
def ui():
    seen = os.environ.get('SEEN'); D = T / 'desk'; env = {**os.environ, 'DESK': str(D)}; body = (ROOT / 'docs/RELEASE_NOTES.md').read_text(); n = release('8.8.8', size=12 << 20, body=body, small=int(os.environ.get('SMALL', 300))); (D / 'data').mkdir(parents=True); (D / 'data/settings.conf').write_text('updates=own/console\nseen=1\n'); run = D / 'run'
    desk = lambda *a: subprocess.run([str(ROOT / 'tools/desk.sh'), *a], env=env, stdout=subprocess.DEVNULL if a[0] == 'start' else subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, timeout=60).stdout; state = lambda: (desk('do', 'state') or '').strip(); shot = lambda name: seen and desk('shot', f'{seen}/{name}.png')
    def press(*k):
        for x in k: desk('do', 'press', x); time.sleep(.4)
    try:
        desk('start', os.environ.get('SIZE', '1280x720')); ok('home is up', until(lambda: state().startswith('state home'))); ok('it looks for an update by itself', until(lambda: status(run).get('phase') == 'new', 400), status(run)); shot('toast'); time.sleep(5); shot('home'); ok('and fetches nothing unasked', not any(h[0] == F for h in S['hits']))
        ok('it is said once', until(lambda: 'told=8.8.8' in (D / 'data/settings.conf').read_text(), 30)); press('x'); time.sleep(1.5); shot('new'); S['slow'] = .06; press('a'); ok('A installs it', until(lambda: status(run).get('phase') == 'fetching' and int(status(run)['bytes']) > n * .2, 100), status(run)); shot('fetching')
        press('x'); ok('X stops it', until(lambda: status(run).get('phase') == 'new', 40), status(run)); time.sleep(.8); shot('stopped'); press('a'); ok('A goes on with it', until(lambda: status(run).get('phase') == 'fetching' and int(status(run)['bytes']) > n * .4, 100), status(run)); press('b'); time.sleep(1.4); shot('meanwhile'); ok('it goes on behind home', status(run).get('phase') == 'fetching', status(run)); press('x'); S['slow'] = 0
        ok('it is checked and laid in its place', until(lambda: status(run).get('phase') == 'ready', 300), status(run)); time.sleep(1.2); shot('ready'); ok('ready for the next start', os.readlink(T / 'sys/current') == '8.8.8'); press('b'); time.sleep(1.2); shot('home_ready'); press('x'); time.sleep(1); press('a'); time.sleep(.7); shot('farewell'); ok('A restarts the console into it', until(lambda: 'reboot' in (D / 'log').read_text() or not state().startswith('state home'), 60), state())
    finally: desk('stop'); time.sleep(.5)
try: (ui if 'ui' in sys.argv else alone)()
finally: srv.shutdown(); subprocess.run(['rm', '-rf', str(T)])
print(f'{bad} faults'); sys.exit(bad > 0)
