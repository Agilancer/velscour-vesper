#!/usr/bin/env python3
"""The Web Player against a GitHub of our own making: finding, adding, playing, updating, keeping, being without a network.
   python3 tests/web_test.py            (after make; it needs nothing but Python and takes a few seconds)"""
import hashlib, http.client, http.server, io, json, os, shutil, signal, socket, subprocess, sys, tarfile, tempfile, threading, time
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); WEB = os.environ.get('VESPER_WEB') or os.path.join(ROOT, 'build', 'vesper-web'); T = tempfile.mkdtemp(prefix='vesper-test-')
PNG = bytes.fromhex('89504e470d0a1a0a') + b'\0' * 200
bad = 0
def ok(what, cond, extra=''):
    global bad; print(('ok    ' if cond else 'FAULT ') + what + (f'   {extra}' if extra and not cond else '')); bad += not cond
sha = lambda b: hashlib.sha1(b'blob %d\0' % len(b) + b).hexdigest()

# ---- the stand-in: repositories as {path: bytes}, a commit is the hash of them all ----
FILES = {'index.html': b'<!doctype html><title>Tomb &amp; Lantern</title><link rel="manifest" href="app.webmanifest"><script type=module src="src/main.js"></script>',
         'app.webmanifest': json.dumps({'name': 'Tomb & Lantern', 'theme_color': '#335577', 'icons': [{'src': 'icon.png', 'sizes': '192x192'}, {'src': 'big.png', 'sizes': '512x512'}]}).encode(),
         'icon.png': PNG, 'big.png': PNG + b'big', 'cover.png': PNG + b'cover', 'src/main.js': b'import "./b.js"; // one', 'src/b.js': b'// two', 'docs/long.md': b'x' * 5000, '.github/w.yml': b'on: push',
         'vesper.json': json.dumps({'cover': 'cover.png', 'face': 'big.png', 'query': 'console=1', 'query_low': 'lean=1', 'skip': 'docs'}).encode(), 'art/' + 'long-name-' * 12 + '/a.bin': bytes(range(256)) * 9, 'art/ü.txt': 'umlaut'.encode(), 'empty.txt': b''}
S = {'files': dict(FILES), 'down': False, 'limit': False, 'pages': True, 'hits': [], 'spoil': set(), 'bundled': False}
commit = lambda: hashlib.sha1(b''.join(k.encode() + v for k, v in sorted(S['files'].items()))).hexdigest()
class H(http.server.BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.1'
    def log_message(self, *a): pass
    def say(self, code, body=b'', kind='application/octet-stream', **h):
        self.send_response(code); self.send_header('Content-Type', kind); self.send_header('Content-Length', str(len(body))); [self.send_header(k.replace('_', '-'), v) for k, v in h.items()]; self.end_headers(); self.wfile.write(body)
    def do_GET(self):
        from urllib.parse import unquote; p = unquote(self.path.split('?')[0]); S['hits'].append(p); f = S['files']
        if S['down']: self.close_connection = True; self.connection.shutdown(socket.SHUT_RDWR); return
        if p.startswith('/api/') and S['limit']: return self.say(403, b'{"message":"API rate limit exceeded"}')
        if p == '/api/users/ann/repos': return self.say(200, json.dumps([{'full_name': 'Ann/tomb', 'description': 'A "dark" place \u2014 with\ttabs', 'has_pages': True, 'owner': {'login': 'ann', 'has_pages': False}}, {'full_name': 'ann/dots', 'description': None, 'has_pages': False}, {'full_name': 'ann/other', 'description': None, 'has_pages': True, 'topics': ['a', {'b': []}]}]).encode())
        if p == '/api/repos/ann/tomb': return self.say(200, b'{"id":1,"owner":{"default_branch":"wrong"},"default_branch":"main"}')
        if p == '/api/repos/ann/tomb/commits/main': return self.say(200, commit().encode())
        if p.startswith('/api/repos/ann/tomb/git/trees/'): return self.say(200, json.dumps({'sha': commit(), 'tree': [{'path': 'src', 'type': 'tree', 'sha': '0' * 40}] + [{'path': k, 'mode': '100644', 'type': 'blob', 'sha': sha(v), 'size': len(v), 'url': 'x'} for k, v in f.items()], 'truncated': False}).encode())
        if p.startswith('/raw/ann/tomb/'):
            k = p.split('/', 5)[5]; return self.say(200, f[k] + (b'!' if k in S['spoil'] else b'')) if k in f else self.say(404)
        if p.startswith('/pack/ann/tomb/tar.gz/'):
            b = io.BytesIO(); t = tarfile.open(fileobj=b, mode='w:gz', format=tarfile.PAX_FORMAT if len(f) % 2 else tarfile.GNU_FORMAT)
            for k, v in f.items(): i = tarfile.TarInfo(f'tomb-{commit()}/{k}'); i.size = len(v); t.addfile(i, io.BytesIO(v))
            t.close(); return self.say(200, b.getvalue())
        if p.startswith('/pages/ann/tomb/') and S['pages']:
            k = p[len('/pages/ann/tomb/'):] or 'index.html'
            if S['bundled'] and k == 'index.html': return self.say(200, b'<title>Made by a bundler</title>', 'text/html', ETag='"b1"')
            return self.say(200, f[k]) if k in f else self.say(404)
        if p.startswith('/alone/'):
            k = p[len('/alone/'):] or 'index.html'; d = {'index.html': (b'<title>Alone</title>', 'text/html'), 'game.wasm': (b'\0asm1234', 'application/wasm')}
            if k not in d: return self.say(404)
            if self.headers.get('If-None-Match') == '"v1"': return self.say(304)
            return self.say(200, d[k][0], d[k][1], ETag='"v1"')
        self.say(404)
srv = http.server.ThreadingHTTPServer(('127.0.0.1', 0), H); srv.daemon_threads = True; threading.Thread(target=srv.serve_forever, daemon=True).start(); BASE = f'http://127.0.0.1:{srv.server_port}'
free = socket.socket(); free.bind(('127.0.0.1', 0)); PORT = free.getsockname()[1]; free.close()
os.makedirs(T + '/share/library'); os.makedirs(T + '/share/art/case'); os.makedirs(T + '/share/fonts'); os.makedirs(T + '/data')
[shutil.copy(os.path.join(ROOT, 'share', f), f'{T}/share/{f}') for f in ('boot.html', 'fonts/NewRocker.ttf', 'art/blank.png', 'art/case/ring.png', 'art/case/grille.png')]
ENV = {k: v for k, v in os.environ.items() if 'proxy' not in k.lower()} | {'VV_DATA': T + '/data', 'VV_RUN': T + '/run', 'VV_SHARE': T + '/share', 'VV_API': BASE + '/api', 'VV_RAW': BASE + '/raw', 'VV_PACK': BASE + '/pack', 'VV_PAGES': BASE + '/pages', 'VV_PORT': str(PORT), 'VV_RAM': '4000', 'VV_LIB': T + '/lib'}
def web(*a, **env): return subprocess.run([WEB, *a], env=ENV | env, capture_output=True, text=True, timeout=40)
def status(i): return dict(l.split('=', 1) for l in open(f'{T}/run/web/{i}.status').read().splitlines() if '=' in l)
def game(i): return dict(l.split('=', 1) for l in open(f'{T}/data/library/{i}.game').read().splitlines() if '=' in l)
class serving:
    def __init__(s, i, **env): s.i, s.env = i, env
    def __enter__(s): s.p = subprocess.Popen([WEB, 'serve', s.i], env=ENV | s.env, stdout=subprocess.PIPE, stderr=open(T + '/serve.log', 'a'), text=True); s.go = s.p.stdout.readline().strip(); return s
    def __exit__(s, *a): s.p.send_signal(signal.SIGTERM); s.p.wait(5)
    def get(s, path, **h):
        c = http.client.HTTPConnection('127.0.0.1', PORT, timeout=15); c.request('GET', path, headers={'Host': f'{s.i}.localhost:{PORT}'} | h); r = c.getresponse(); b = r.read(); return r.status, b, dict(r.getheaders())

try:
    r = web('scan', 'ann'); l = open(T + '/run/web/scan.list').read().splitlines()
    ok('scan: the repositories that publish a page, and no others', r.returncode == 0 and [x.split('\t')[0] for x in l] == ['Ann/tomb', 'ann/other'], l); ok('scan: a tab in a description does no harm', all(x.count('\t') == 1 for x in l), l)
    r = web('scan', 'nobody'); ok('scan: no such name', r.returncode and 'No such name' in status('scan')['error']); S['limit'] = True; r = web('scan', 'ann'); ok('scan: GitHub says wait', r.returncode and 'wait' in status('scan')['error']); S['limit'] = False
    r = web('scan', '../etc'); ok('scan: a name that is none', r.returncode and status('scan')['phase'] == 'failed')

    r = web('add', 'ann/tomb'); g = game('tomb') if r.returncode == 0 else {}
    ok('add: owner/repo', r.stdout.strip() == 'tomb' and g.get('title') == 'Tomb & Lantern' and g.get('repo') == 'ann/tomb' and g.get('tint') == '#335577', (r, g)); ok('add: its round picture', open(f"{T}/data/library/{g.get('face')}", 'rb').read() == PNG + b'big', g); ok('add: what vesper.json says', g.get('query') == 'console=1' and g.get('skip') == 'docs' and open(f'{T}/data/library/{g.get("cover")}', 'rb').read() == FILES['cover.png'], g); ok('add: the largest icon', open(f'{T}/data/library/{g.get("icon")}', 'rb').read() == FILES['big.png'])
    r = web('add', 'https://github.com/ann/tomb.git'); ok('add: twice is once', r.stdout.strip() == 'tomb', r.stdout); r = web('add', 'ann/nothing'); ok('add: publishes no page', r.returncode and 'no page' in status('add')['error'])

    with serving('tomb') as s:
        ok('play: the address, with what the game asks for', s.go.endswith('/pages/ann/tomb/?console=1'), s.go); B = '/pages/ann/tomb/'
        ok('play: files as they are in the commit', all(s.get(B + k)[1] == v for k, v in FILES.items() if k.isascii() and not k.startswith(('docs', '.'))), [k for k, v in FILES.items() if k.isascii() and s.get(B + k)[1] != v])
        ok('play: scripts say they are scripts', s.get(B + 'src/main.js')[2].get('Content-Type', '').startswith('text/javascript')); ok('play: a name in other letters', s.get(B + 'art/%C3%BC.txt')[1] == b'umlaut'); ok('play: what is not there', s.get(B + 'no.png')[0] == 404)
        a = s.get(B + 'src/main.js', Range='bytes=2-5'); ok('play: a part of a file', a[0] == 206 and a[1] == FILES['src/main.js'][2:6], a); ok('play: no way out of the folder', s.get(B + '../../../../etc/passwd')[0] == 404 and s.get(B + '%2e%2e/%2e%2e/%2e%2e/etc/passwd')[0] == 404); ok('play: no other name gets in', s.get(B, Host='evil.example')[0] == 403)
        ok('play: the pieces it is made of', s.get('/.vesper/case/ring.png')[0] == 200 and s.get('/.vesper/face')[0] == 200 and s.get('/.vesper/font')[0] == 200 and s.get('/.vesper/case/../../settings.default')[0] == 404 and s.get('/.vesper/case/none.png')[0] == 404)
        ok('play: the loading page', b'Tomb &amp; Lantern' in s.get('/.vesper/boot')[1] and b'%T' not in s.get('/.vesper/boot')[1] and s.get('/.vesper/ready')[1] == b'/pages/ann/tomb/?console=1')
    with serving('tomb', VV_RAM='900') as s: ok('play: little memory is told to the game', s.go.endswith('?console=1&lean=1'), s.go)
    S['files']['src/b.js'] = b'// two, made better'; S['hits'].clear()
    with serving('tomb') as s: ok('update: a new commit is played at once', s.get(B + 'src/b.js')[1] == b'// two, made better'); ok('update: only what changed is fetched', [h for h in S['hits'] if h.endswith(('.js', '.png'))].count('/pages/ann/tomb/src/main.js') == 0 and not any('raw' in h and 'main.js' in h for h in S['hits']), S['hits'])
    S['pages'] = False; S['files']['src/b.js'] = b'// three'
    with serving('tomb') as s: ok('update: before the site has it, from the commit itself', s.get(B + 'src/b.js')[1] == b'// three')
    S['pages'] = True; S['down'] = True; t = time.time()
    with serving('tomb') as s: ok('no network: it starts at once', time.time() - t < 3); ok('no network: plays what it has', s.get(B + 'src/main.js')[1] == FILES['src/main.js']); ok('no network: and says so of the rest', s.get(B + 'art/%C3%BC.txt')[0] in (200, 502, 503, 504))
    r = web('keep', 'tomb'); S['down'] = False; ok('keep: no network', r.returncode != 0 or status('tomb')['phase'] in ('done', 'failed'))
    r = web('keep', 'tomb'); st = status('tomb'); ok('keep: everything but what is skipped', r.returncode == 0 and st['phase'] == 'done' and st['files'] == st['of'] and 'kept' in game('tomb'), (r, st)); S['down'] = True
    with serving('tomb') as s: ok('keep: all of it plays with no network', all(s.get(B + k)[1] == v for k, v in S['files'].items() if k.isascii() and not k.startswith(('docs', '.')))); 
    S['down'] = False; h = sha(FILES['src/main.js']); p = f'{T}/data/web/store/{h[:2]}/{h}'; open(p, 'wb').write(b'cut'); r = web('keep', 'tomb'); ok('store: a file cut short is fetched again', open(p, 'rb').read() == FILES['src/main.js'])
    S['files']['src/new.js'] = b'// new'; S['spoil'].add('src/new.js'); S['pages'] = False; r = web('keep', 'tomb'); ok('store: what is not what git says is never kept', r.returncode and '1 files' in status('tomb')['error'], (r.returncode, status('tomb'))); S['spoil'].clear(); S['pages'] = True
    for i in range(1700): S['files'][f'many/{i}.txt'] = b'%d' % i
    S['hits'].clear(); r = web('keep', 'tomb'); ok('keep: very many files come as one pack', r.returncode == 0 and any(h.startswith('/pack') for h in S['hits']) and len(S['hits']) < 60, (r.stderr[-300:], len(S['hits'])))
    S['files'] = dict(FILES); web('drop', 'tomb'); ok('drop: gone from the library', not os.path.exists(T + '/data/library/tomb.game') and not os.path.exists(T + '/data/web/tomb/listing'))

    S['bundled'] = True; web('add', 'ann/tomb')
    with serving('tomb') as s: ok('a site its bundler built is read from the site', b'Made by a bundler' in s.get(B)[1], s.get(B))
    S['bundled'] = False
    r = web('add', BASE + '/alone/'); i = r.stdout.strip(); ok('add: any address at all', bool(i) and game(i)['title'] == 'Alone', r)
    with serving(i) as s: a = s.get('/alone/game.wasm'); ok('address: read through, its kind kept', a[1] == b'\0asm1234' and a[2]['Content-Type'] == 'application/wasm', a); s.get('/alone/')
    S['down'] = True
    with serving(i) as s: ok('address: what was seen plays with no network', s.go != '' and s.get('/alone/')[1] == b'<title>Alone</title>' and s.get('/alone/game.wasm')[0] == 200, s.go)
finally:
    if os.environ.get('LOG'): print(open(T + '/serve.log').read()[-6000:])
    srv.shutdown(); shutil.rmtree(T, ignore_errors=True)
print(f'{bad} faults'); sys.exit(bad > 0)
