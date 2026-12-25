#!/usr/bin/env python3
"""tests/shelf_put.py: how the shelf is put out (tools/shelf.sh due, put), with a GitHub of the test's own: a folder, and a `gh` that knows the five things it is asked. Packs of nothing much; the real ones: tests/shelf_through.py."""
import http.server, os, subprocess, sys, tarfile, tempfile, threading
from functools import partial
from pathlib import Path
R = Path(__file__).resolve().parent.parent; T = Path(tempfile.mkdtemp(prefix='put-')); OUT = T / 'release'; bad = 0
def ok(what, good, more=''):
    global bad; bad += not good; print(f'{"ok   " if good else "FAULT"} {what}' + (f' ({more})' if not good else ''))
class H(http.server.SimpleHTTPRequestHandler):
    def log_message(s, *a): pass
srv = http.server.ThreadingHTTPServer(('127.0.0.1', 0), partial(H, directory=str(OUT))); threading.Thread(target=srv.serve_forever, daemon=True).start(); (T / 'bin').mkdir()
(T / 'bin/gh').write_text(f'''#!/bin/bash
D={OUT}; echo "$*" >>{T}/said; [ "$1" = release ] || exit 9; shift; c=$1; shift
case $c in
  view) [ -d $D ] || exit 1; case "$*" in *--json*) ls $D ;; esac ;;
  create) case "$*" in *--prerelease*--latest=false*) mkdir $D ;; *) exit 8 ;; esac ;;
  upload) shift; o=; [ "$1" != --clobber ] || {{ o=1; shift; }}; for f in "$@"; do [ -n "$o" ] || [ ! -e "$D/$(basename "$f")" ] || exit 7; cp "$f" $D/; done ;;
  delete-asset) rm "$D/$2" ;;
  *) exit 6 ;;
esac'''); (T / 'bin/gh').chmod(0o755)
env = {**os.environ, 'PATH': f'{T}/bin:' + os.environ['PATH'], 'SHELF_AT': f'http://127.0.0.1:{srv.server_port}'}
def sh(*a): r = subprocess.run([str(R / 'tools/shelf.sh'), *a], env=env, capture_output=True, text=True, timeout=60); return r.returncode, (r.stdout + r.stderr).strip()
games = eval(sh('due')[1].split('=', 1)[1]); a, b = games[:2]; ok('nothing is out: all are due', len(games) > 2 and sh('due')[0] == 0, games); made = {g: sh('sum', g)[1] for g in (a, b)}
def pack(d, **v):
    (T / d).mkdir()
    for g, n in v.items(): (T / d / f'{g}-{n}.tar.xz').write_text(n); (T / d / f'{g}.png').write_text('png'); (T / d / f'{g}.shelf').write_text(f'file={g}-{n}.tar.xz\nsha256=1\nbytes=1\nroom=1\nmade={made[g]}\n')
    return sh('put', str(T / d))
def there(): return sorted(p.name for p in OUT.iterdir() if not p.name.startswith('shelf.'))
def says(g):
    with tarfile.open(OUT / 'shelf.tar.xz') as t: return dict(l.split('=', 1) for l in t.extractfile(f'{g}.shelf').read().decode().splitlines())
r = pack('one', **{a: 'v1', b: 'v1'}); ok('the first two go out, in a release that is not the newest version of the console', r[0] == 0 and there() == sorted([f'{a}-v1.tar.xz', f'{b}-v1.tar.xz']), r); k = says(a); ok('the list says what they are, and where', k['file'] == f'{a}-v1.tar.xz' and all(k.get(x) for x in ('title', 'by', 'about', 'licence', 'from')), k)
ok('what is out is not due any more', eval(sh('due')[1].split('=', 1)[1]) == games[2:]); r = pack('two', **{a: 'v2'}); ok('a newer one goes out beside the older, which a console may be fetching by the list it has', r[0] == 0 and there() == sorted([f'{a}-v1.tar.xz', f'{a}-v2.tar.xz', f'{b}-v1.tar.xz']) and says(a)['file'] == f'{a}-v2.tar.xz' and says(b)['file'] == f'{b}-v1.tar.xz', (r, there()))
r = pack('three', **{a: 'v2'}); ok('the same again: nothing new, and the one no list names is gone', r[0] == 0 and there() == sorted([f'{a}-v2.tar.xz', f'{b}-v1.tar.xz']), (r, there())); r = pack('four'); ok('nothing at all to put out: all stays', r[0] == 0 and there() == sorted([f'{a}-v2.tar.xz', f'{b}-v1.tar.xz']) and says(b)['made'] == made[b], (r, there()))
srv.shutdown(); srv.server_close(); ok('GitHub does not answer: nothing is touched', sh('put', str(T / 'four'))[0] != 0 and len(there()) == 2); subprocess.run(['rm', '-rf', str(T)]); print(f'{bad} faults'); sys.exit(bad > 0)
