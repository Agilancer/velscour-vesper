#!/usr/bin/env python3
"""A game that comes with the console, renewed from a GitHub of our own making (vesper-web renew, back; system/bin/vesperwrithe-build): python3 tests/renew_test.py [game]
   Without `game` it is a tiny one with a `build` of its own, a few seconds. With it, it is Vesperwrithe itself out of build/vesperwrithe, put together and tried by the real player."""
import hashlib, http.server, io, json, os, shutil, subprocess, sys, tarfile, tempfile, threading, time
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); B = ROOT + '/build'; T = tempfile.mkdtemp(prefix='vesper-renew-'); REAL = 'game' in sys.argv[1:]; bad = 0
def ok(what, cond, extra=''):
    global bad; print(('ok    ' if cond else 'FAULT ') + what + (f'   {extra}' if extra and not cond else ''), flush=True); bad += not cond
sha = lambda b: hashlib.sha1(b'blob %d\0' % len(b) + b).hexdigest()
S = {'files': {}, 'down': False, 'hits': []}; seen = {}
def commit():
    c = hashlib.sha1(''.join(k + sha(v) for k, v in sorted(S['files'].items())).encode()).hexdigest(); seen[c] = dict(S['files']); return c
class H(http.server.BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.1'
    def log_message(self, *a): pass
    def say(self, code, body=b''): self.send_response(code); self.send_header('Content-Length', str(len(body))); self.end_headers(); self.wfile.write(body)
    def do_GET(self):
        p = self.path.split('?')[0]; S['hits'].append(p)
        if S['down']: return self.say(503)
        if p == '/api/repos/ann/tomb/commits/main': return self.say(200, commit().encode())
        if p.startswith('/api/repos/ann/tomb/git/commits/'): return self.say(200, json.dumps({'sha': p[-40:], 'author': {'date': '2001-01-01T00:00:00Z'}, 'committer': {'name': 'x', 'date': '2026-12-31T09:00:00Z'}, 'message': 'a "word"'}).encode())
        if p.startswith('/api/repos/ann/tomb/git/trees/'): return self.say(200, json.dumps({'sha': p[-40:], 'tree': [{'path': k, 'type': 'blob', 'sha': sha(v), 'size': len(v)} for k, v in seen[p[-40:]].items()], 'truncated': False}).encode())
        if p.startswith('/pack/ann/tomb/tar.gz/'):
            b = io.BytesIO(); t = tarfile.open(fileobj=b, mode='w:gz', compresslevel=1)
            for k, v in seen[p[-40:]].items(): i = tarfile.TarInfo('tomb/' + k); i.size = len(v); t.addfile(i, io.BytesIO(v))
            t.close(); return self.say(200, b.getvalue())
        if p.startswith('/raw/ann/tomb/'): c, k = p.split('/', 5)[4:]; v = seen[c].get(k); return self.say(404) if v is None else self.say(200, v)
        self.say(404)
srv = http.server.ThreadingHTTPServer(('127.0.0.1', 0), H); srv.daemon_threads = True; threading.Thread(target=srv.serve_forever, daemon=True).start(); U = f'http://127.0.0.1:{srv.server_port}'
gid = 'vesperwrithe' if REAL else 'tomb'; own = f'{T}/share/{gid}'; G = f'{T}/data/games/{gid}'; os.makedirs(T + '/share/vesper/library'); os.makedirs(T + '/data'); os.makedirs(T + '/lib')
if REAL:
    os.symlink(B + '/vesperwrithe', own); [shutil.copy(a, T + '/lib/' + b) for a, b in ((B + '/vesperwrithe-game', 'vesperwrithe'), (B + '/esbuild', 'esbuild'), (ROOT + '/system/bin/vesperwrithe-build', 'vesperwrithe-build'), (ROOT + '/system/bin/vesper-lib', 'vesper-lib'))]; shutil.copy(ROOT + '/games/vesperwrithe/slab.js', T + '/share/vesper/vesperwrithe-slab.js')
    g = open(ROOT + '/share/library/vesperwrithe.game').read().replace('repo=Agilancer/vesperwrithe', 'repo=ann/tomb').replace('url=https://agilancer.github.io/vesperwrithe/', f'url={U}/nothing/')
    for l in open(own + '/listing').read().splitlines()[1:]: k = l.split(' ', 2)[2]; S['files'][k] = open(f'{own}/{k}', 'rb').read()
else:
    S['files'] = {'src/main.js': b'one', 'src/b.js': b'b', 'assets/a.png': b'A' * 3000, 'assets/b.png': b'B' * 3000}
    for k, v in S['files'].items(): os.makedirs(os.path.dirname(f'{own}/{k}'), exist_ok=True); open(f'{own}/{k}', 'wb').write(v)
    S['files'] |= {'README.md': b'r' * 900, 'docs/x.md': b'd' * 900, 'assets/big/z.bin': b'z' * 900, 'assets/song.mp3': b'm' * 900}; first = commit()
    open(own + '/listing', 'w').write(f'vesper-listing 1 {first} main\n' + ''.join(f'{sha(v)} {len(v)} {k}\n' for k, v in sorted(S['files'].items()) if os.path.exists(f'{own}/{k}'))); open(own + '/version', 'w').write(f'commit={first}\nbranch=main\ndate=2026-12-24\n')
    open(T + '/lib/make', 'w').write('#!/bin/sh\necho "Putting it together"; m=$1/src/main.js; [ -f "$m" ] || m=$2/src/main.js; cat "$m" >"$1/game.js"; echo "Trying it out"; case $(cat "$m") in *unplayable*) exit 2 ;; *broken*) exit 1 ;; esac\n'); os.chmod(T + '/lib/make', 0o755)
    g = f'title=Tomb\ntype=native\nexec=true\nbuild=exec "$VV_LIB/make"\ntakes=src assets\nskip=docs assets/big *.mp3\nrepo=ann/tomb\nurl={U}/nothing/\nbranch=main\n'
open(f'{T}/share/vesper/library/{gid}.game', 'w').write(g)
ENV = {k: v for k, v in os.environ.items() if 'proxy' not in k.lower()} | {'VV_DATA': T + '/data', 'VV_RUN': T + '/run', 'VV_SHARE': T + '/share/vesper', 'VV_LIB': T + '/lib', 'VV_API': U + '/api', 'VV_RAW': U + '/raw', 'VV_PACK': U + '/pack'}
def web(*a): S['hits'].clear(); r = subprocess.run([B + '/vesper-web', *a, gid], env=ENV, capture_output=True, text=True, timeout=240); st = dict(l.split('=', 1) for l in open(f'{T}/run/web/{gid}.status').read().splitlines()); return r.returncode, st, [h.split('/', 5)[5] for h in S['hits'] if h.startswith('/raw/')], r.stderr
now = lambda: os.path.realpath(G + '/current') if os.path.exists(G + '/current') else None
def play(q='', orders='frames 60\n', say='eval 1'):        # what the player itself makes of it (REAL)
    r = subprocess.run([T + '/lib/vesperwrithe'], env=ENV | {'VW_DRIVE': '1', 'VW_QUERY': q, 'XDG_DATA_HOME': T + '/home'}, input=orders + say + '\nquit\n', capture_output=True, text=True, timeout=120); return r.returncode, r.stdout.splitlines()[-1] if r.stdout else '', r.stderr
if REAL:
    main = S['files']['src/main.js']; t0 = time.time(); S['files']['src/main.js'] = main + b'\nwindow.__newer = 7;\n'; S['files']['assets/sprites/brand_new.png'] = S['files']['assets/ringviews.png']; two = commit(); r, st, got, err = web('renew')
    ok(f'a newer Vesperwrithe is fetched, put together and tried ({time.time() - t0:.1f} s)', r == 0 and st['phase'] == 'done', err[-800:]); ok('only what is new was asked for', sorted(got) == ['assets/sprites/brand_new.png', 'src/main.js'], got[:9])
    r, v, err = play(say="eval [window.__newer, document.title].join()"); ok('and it is the one that is played, its pictures from the card', r == 0 and v.startswith('"7,'), v + err[-300:]); ok('it takes little room', sum(os.path.getsize(os.path.join(d, f)) for d, _, fs in os.walk(now()) for f in fs) < 9e6)
    keep = now(); S['files']['src/main.js'] = main + b'\nthrow new Error("it wants what is not there");\n'; r, st, got, err = web('renew'); ok('one that faults here is not taken', r == 5 and now() == keep and 'newer console' in st['error'], (r, st)); r, v, err = play(say="eval window.__newer"); ok('and the one before plays on', r == 0 and v == '7', v)
    start = b'async function boot() {'; assert main.count(start) == 1      # (its start is a promise: what goes wrong in it is said to nobody)
    for how, bad_ in (('whose start stops without a word', b' throw new Error("nobody hears this");'), ('that draws nothing', b' return;')): S['files']['src/main.js'] = main.replace(start, start + bad_); r, st, got, err = web('renew'); ok('nor one ' + how, r == 5 and now() == keep, (r, st, err[-300:]))
    S['files']['src/main.js'] = main + b'\nlet let = ;\n'; r, st, got, err = web('renew'); ok('nor one that cannot be put together', r == 5 and now() == keep, (r, st)); r, st, *_ = web('back'); r2, v, err = play(say="eval typeof window.__newer"); ok("back to the card's own", r == 0 and v == '"undefined"', (r, v))
    os.unlink(own); shutil.rmtree(G); shutil.rmtree(T + '/data/web'); S['files'] = {k: v for k, v in S['files'].items() if '/music/' not in k and '/packs/' not in k or 'gate' in k} | {'src/main.js': main + b'\nwindow.__newer = 8;\n'}; t0 = time.time(); r, st, got, err = web('renew'); r2, v, err2 = play(say="eval window.__newer"); ok(f'a console that never had it fetches all of it ({len(S["files"])} files, {time.time() - t0:.0f} s) and plays', r == 0 and r2 == 0 and v == '8', (r, st, v, err2[-300:]))
else:
    r, st, got, err = web('renew'); ok('nothing newer: nothing is done', r == 10 and st['phase'] == 'newest' and not got and not os.path.exists(G), (r, st, err)); r, st, *_ = web('back'); ok('and there is nothing to go back to', r == 2)
    S['files'] |= {'src/main.js': b'two', 'assets/c.png': b'C' * 2000, 'README.md': b'other', 'assets/song.mp3': b'new'}; del S['files']['src/b.js']; two = commit(); r, st, got, err = web('renew')
    ok('a newer one: only what the game takes and the card has not', r == 0 and sorted(got) == ['assets/c.png', 'src/main.js'] and st['phase'] == 'done' and st['files'] == st['of'] == '2', (r, st, got, err)); ok('it lies beside the card\'s own, with its day', os.path.basename(now()) == two[:12] and open(now() + '/game.js').read() == 'two' and 'date=2026-12-31' in open(now() + '/version').read() and not os.path.exists(now() + '/assets/a.png') and open(own + '/src/main.js').read() == 'one')
    r, st, got, _ = web('renew'); ok('asked again: it is the newest', r == 10 and not got); r, *_ = web('back'); ok("back to the card's own", r == 0 and now() is None); r, st, got, _ = web('renew'); ok('and forward again, with nothing to fetch', r == 0 and os.path.basename(now()) == two[:12] and not got, (r, got))
    S['files']['src/main.js'] = b'unplayable'; r, st, got, _ = web('renew'); ok('one that does not run here is not taken', r == 5 and os.path.basename(now()) == two[:12] and st['phase'] == 'failed' and 'newer console' in st['error'], (r, st)); S['files']['src/main.js'] = b'broken'; r, st, *_ = web('renew'); ok('nor one that cannot be put together', r == 5 and os.path.basename(now()) == two[:12] and 'Nothing was changed' in st['error'])
    S['files']['src/main.js'] = b'three'; three = commit(); r, *_ = web('renew'); ok('the next one, and the one before it stays', r == 0 and sorted(os.listdir(G)) == sorted(['current', 'before', two[:12], three[:12]]), os.listdir(G)); r, *_ = web('back'); ok('back to that one', r == 0 and open(now() + '/game.js').read() == 'two'); r, *_ = web('back'); ok('and back again', r == 0 and open(now() + '/game.js').read() == 'three')
    S['files']['src/main.js'] = b'four'; S['files']['assets/c.png'] = b'D'; four = commit(); r, *_ = web('renew'); ok('older ones go', r == 0 and sorted(os.listdir(G)) == sorted(['current', 'before', three[:12], four[:12]]), os.listdir(G)); S['down'] = True; r, st, *_ = web('renew'); ok('no network: it says so and changes nothing', r == 3 and 'network' in st['error'] and os.path.basename(now()) == four[:12]); S['down'] = False
    open(own + '/version', 'w').write('commit=' + four + '\ndate=2027-01-01\n'); r, st, *_ = web('renew'); ok('a card with a newer one of its own is what counts', r == 10, (r, st)); S['files']['src/main.js'] = b'five'; r, *_ = web('renew'); ok('and what was laid over the old card goes with the next', r == 0 and sorted(os.listdir(G)) == sorted(['current', 'before', commit()[:12]]), os.listdir(G))
    S['files'] = dict(seen[four]); r, *_ = web('renew'); ok("the branch gone back to the card's own", r == 0 and now() is None)
    shutil.rmtree(own); shutil.rmtree(G); shutil.rmtree(T + '/data/web'); S['files']['src/main.js'] = b'six'; r, st, got, err = web('renew'); ok('a console that never had the game: all of it is fetched, and nothing else', r == 0 and sorted(got) == ['assets/a.png', 'assets/b.png', 'assets/c.png', 'src/main.js'] and 'over=none' in open(now() + '/version').read() and open(now() + '/game.js').read() == 'six', (r, st, got, err))
    r, *_ = web('renew'); ok('and it is the newest', r == 10); r, *_ = web('back'); ok('with nothing before it', r == 2 and now()); S['files']['src/main.js'] = b'seven'; r, st, got, _ = web('renew'); ok('and it is renewed like any other', r == 0 and got == ['src/main.js'] and open(now() + '/game.js').read() == 'seven' and os.path.exists(now() + '/assets/a.png')); r, *_ = web('back'); ok('and gone back from', r == 0 and open(now() + '/game.js').read() == 'six')
shutil.rmtree(T, ignore_errors=True); print(f'{bad} faults'); sys.exit(bad > 0)
