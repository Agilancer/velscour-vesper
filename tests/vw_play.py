#!/usr/bin/env python3
# tests/vw_play.py [every n-th room, 1: all] [lords|rooms]: the console's Vesperwrithe played by a controller that knows no better: its rooms one after another in the same game, as a long evening
# would have them, and every lord's fight. No fault in its scripts, no file it asks for in vain, no picture that stands still, no memory that only grows. No screen needed; build/vesperwrithe-game
# and build/vesperwrithe (tools/vw_pack.sh) are.
import glob, json, os, random, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
A = sys.argv[1:]; every = int(A[0]) if A and A[0].isdigit() else 4; what = [a for a in A if not a.isdigit()] or ['lords', 'rooms']; D = os.environ.get('GAME', 'build/vesperwrithe'); J = int(os.environ.get('JOBS', max(1, (os.cpu_count() or 2) - 1)))
rooms = [r for r in list(json.load(open(D + '/assets/art.json'))['rooms']) + sorted(json.load(open(D + '/assets/whole.json'))) if not r.endswith('_dawn')][::every]; atl = json.load(open(D + '/assets/art.json'))['atlases']; lords = sorted(b for b in (os.path.basename(f)[:-3] for f in glob.glob(D + '/src/bosses/*.js')) if any(k == 'boss_' + b or k.startswith('boss_' + b + '_') for k in atl))
def run(name, q, cmd, long):
    p = subprocess.run(['build/vesperwrithe-game'], input='\n'.join(cmd + ['time', 'quit']) + '\n', capture_output=True, text=True, timeout=900, env={**os.environ, 'VW': D, 'VW_DRIVE': '1', 'VW_SEED': '7', 'VW_QUERY': q, 'XDG_DATA_HOME': tempfile.mkdtemp()}); out = p.stdout.split('\n'); T = [l for l in out if ' pictures, ' in l]; looks = {l for l in out if re.fullmatch('[0-9a-f]{16}', l)}
    mb = [float(re.search(r'canvases ([\d.]+)', t)[1]) for t in T]; no = [l for l in out if l.startswith('"no room')]; lost = 'cannot be read' in p.stderr; ok = p.returncode == 0 and 'quick: ' not in p.stderr and T and ' 0 faults' in T[-1] and len(looks) > 3 and not lost and max(mb) < int(os.environ.get('MOST', 330))
    return ok, f"{'ok   ' if ok else 'FAULT'} {name:<26} {T[-1] if T else 'it ended early'}" + (f' (canvases at most {max(mb):.0f} MB, {len(no)} rooms not to be entered)' if long else '') + ('' if ok else f'\n(ended with {p.returncode}; {len(looks)} different pictures)\n' + p.stderr[:1500])
def pad(r, held, n):
    c = []
    while n > 0: k = r.choices([15, 14, 13, 12, 0, 2, 1, 3, 7, 5], [9, 3, 1, 1, 6, 6, 2, 1, 1, 1])[0]; c.append(f'pad 0 {k} {0 if k in held else 1}'); (held.discard if k in held else held.add)(k); m = min(n, r.randint(4, 20)); n -= m; c.append(f'frames {m}')
    return c
def walk(i):
    r = random.Random(i); held = set(); c = ['pad 0 0 0', 'frames 30']
    for n, id in enumerate(rooms[i::J]): c.append(f"eval (() => {{ try {{ __game.go('{id}'); return 1; }} catch (e) {{ return 'no room: ' + e; }} }})()"); c += pad(r, held, 36); c += ['hash'] + (['time'] if n % 12 == 11 else [])
    return run(f'{len(rooms[i::J])} rooms', 'play=new&room=road&name=X&abil=all', c, True)
def fight(b):
    r = random.Random(b); c = ['pad 0 0 0', 'frames 30']
    for _ in range(5): c += pad(r, set(), 100) + ['hash']
    return run(b, f'practice={b}&film=0', c, False)
with ThreadPoolExecutor(J) as ex: a = [ex.submit(walk, i) for i in range(J)] if 'rooms' in what else []; a += [ex.submit(fight, b) for b in lords] if 'lords' in what else []; res = [x.result() for x in a]
for ok, l in res: print(l)
bad = sum(not ok for ok, _ in res); print(f'{len(rooms) if "rooms" in what else 0} rooms, {len(lords) if "lords" in what else 0} lords, {bad} faults'); sys.exit(bad > 0)
