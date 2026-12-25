#!/usr/bin/env python3
"""tests/shelf_through.py <folder of packs> [game ...]: the packs themselves, the way a console gets them: tools/shelf.sh pack and list have laid them there, a server of the test's own gives them out, vesper-web fetches the list and each game,
and what has arrived is played (tests/shelf_games.py) from where it lies then, by the line it has got in the library."""
import http.server, os, subprocess, sys, tempfile, threading
from functools import partial
from pathlib import Path
R = Path(__file__).resolve().parent.parent; P = Path(sys.argv[1]).resolve(); T = Path(tempfile.mkdtemp(prefix='through-')); L = sys.argv[2:] or sorted(p.stem for p in P.glob('*.shelf')); bad = 0
def ok(what, good, more=''):
    global bad; bad += not good; print(f'{"ok   " if good else "FAULT"} {what}' + (f' ({more})' if more and not good else ''), flush=True)
class H(http.server.SimpleHTTPRequestHandler):
    def log_message(s, *a): pass
    def translate_path(s, path): return str(P / path.split('?')[0].rsplit('/', 1)[-1])          # (as it lies in a release: one folder)
srv = http.server.ThreadingHTTPServer(('127.0.0.1', 0), partial(H, directory=str(P))); threading.Thread(target=srv.serve_forever, daemon=True).start()
(T / 'share/library').mkdir(parents=True); (T / 'share/settings.default').write_text('updates=own/console\n'); (T / 'data').mkdir(); (T / 'run').mkdir()
env = {**os.environ, 'VV_DATA': str(T / 'data'), 'VV_RUN': str(T / 'run'), 'VV_SHARE': str(T / 'share'), 'VV_RELEASES': f'http://127.0.0.1:{srv.server_port}'}
def web(*a): r = subprocess.run([str(R / 'build/vesper-web'), *a], env=env, capture_output=True, text=True, timeout=300); return r.returncode, r.stderr[-300:]
r = web('shelf', 'list'); ok('the list comes', r[0] == 0, r)
for g in L:
    r = web('get', g); ok(f'{g} comes', r[0] == 0, r); k = dict(l.split('=', 1) for l in (T / f'data/library/{g}.game').read_text().splitlines()) if not r[0] else {}; ok(f'{g}: its line starts it where it lies, and its three pictures are there', k.get('exec', '').startswith(f"cd '{T}/data/shelf/{g}' && ") and all(Path(k.get(x, '/none')).is_file() for x in ('cover', 'hero', 'face')), k)
    a, b = (subprocess.run(f'cd {d} && find . -type f -print0 | sort -z | xargs -0 sha256sum; find . -type f -perm -1 | sort', shell=True, capture_output=True, text=True).stdout for d in (R / 'build/shelf' / g, T / 'data/shelf' / g)); ok(f'{g}: every file is what was built', a == b and len(a) > 100)
if bad: print(f'{bad} faults'); sys.exit(1)
r = subprocess.run([sys.executable, str(R / 'tests/shelf_games.py'), *L], env={**os.environ, 'SHELF': str(T / 'data/shelf')}); ok('and they play from there', r.returncode == 0); subprocess.run(['rm', '-rf', str(T)]); print(f'{bad} faults'); sys.exit(bad > 0)
