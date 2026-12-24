#!/usr/bin/env python3
# tests/jwj_play.py [seconds of play in each place]: the console's Jump World Jamie, all of it, played by a controller that knows no better: forty levels, every boss, every
# shooter stage and minigame, the map and the title. No fault in its scripts, no picture that stands still, no memory that only grows. No screen needed; build/jwj-game and build/jwj are.
import os, random, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
sec = int(sys.argv[1]) if len(sys.argv) > 1 else 20; d = tempfile.mkdtemp(); A, B, X, Y, LB, RB, BACK, START, UP, DOWN, LEFT, RIGHT = 0, 1, 2, 3, 4, 5, 8, 9, 12, 13, 14, 15
places = [f'level={n}&unlock=45' for n in range(1, 41)] + [f'arena={b}&power=flame&power2=dash' for b in ('gloomhorn', 'thornelia', 'phantasmo', 'jangles', 'zorb', 'kraken', 'velscour')] + [f'scene=shmup&i={i}' for i in range(1, 6)] + [f'scene=minigame&i={i}' for i in range(10)] + ['scene=map&unlock=45', 'scene=title', '']
def play(q):
    r = random.Random(q); cmd, held, t = ['pad 0 0 0'], set(), 0; last = 0
    def b(k, v): cmd.append(f'pad 0 {k} {v}'); (held.add if v else held.discard)(k)
    while t < sec * 60:
        k = r.choices([RIGHT, LEFT, DOWN, UP, A, X, B, Y, RB, START if 'map' in q or 'title' in q or not q else A], [9, 2, 1, 1, 9, 3, 2, 1, 1, 1])[0]; b(k, 0 if k in held else 1); n = r.randint(4, 40); cmd.append(f'frames {n}'); t += n
        if k == START: b(START, 0)
        if len(cmd) - last > 6: last = len(cmd); cmd.append('hash')
    cmd += ['time', 'quit']; p = subprocess.run(['build/jwj-game'], input='\n'.join(cmd) + '\n', capture_output=True, text=True, timeout=600, env={**os.environ, 'JWJ': 'build/jwj', 'JWJ_DRIVE': '1', 'JWJ_SEED': '7', 'JWJ_QUERY': q, 'XDG_DATA_HOME': tempfile.mkdtemp(dir=d)})
    out = p.stdout.split('\n'); looks = {l for l in out if len(l) == 16 and all(c in '0123456789abcdef' for c in l)}; time = next((l for l in out if ' pictures, ' in l), 'it ended early'); ok = p.returncode == 0 and ' 0 faults' in time and len(looks) > 3 and float(time.split('canvases ')[1].split(' ')[0]) < 60 and 'no such' not in p.stderr
    return ok, f"{'ok   ' if ok else 'FAULT'} {q or 'from the title on':<40} {time}" + ('' if ok else f'\n(ended with {p.returncode}; {len(looks)} different pictures)\n' + p.stderr[:1200])
with ThreadPoolExecutor(int(os.environ.get('JOBS', max(1, (os.cpu_count() or 2) - 1)))) as ex: res = list(ex.map(play, places))
for ok, l in res: print(l)
bad = sum(not ok for ok, _ in res); print(f'{len(res)} places, {bad} faults'); sys.exit(bad > 0)
