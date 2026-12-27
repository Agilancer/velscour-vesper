#!/usr/bin/env python3
"""tests/vw_bench.py [every n-th room] [only=<room>,...] [bin=<program>] [jobs=2] [pace=10]: what Vesperwrithe costs, room by room: how long going in takes, then what a picture asks of the script and of the drawing under a mashed pad
(the middle, the slowest of twenty, the slowest of all), in ms of this machine. A Pi 3 takes eight to twelve times as long and has 16.7 for the longer of the two. For comparing one build with another: same rooms, same luck, same buttons.
pace: the game sees a clock that goes so many times as fast inside a picture, as it would on such a machine: what it does "while there is time" (the flags) then stops where it would there."""
import json, os, random, re, statistics, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
A = sys.argv[1:]; O = dict(a.split('=', 1) for a in A if '=' in a); every = next((int(a) for a in A if a.isdigit()), 24); D = os.environ.get('GAME', 'build/vesperwrithe'); B = O.get('bin', 'build/vesperwrithe-game'); J = int(O.get('jobs', 2))
rooms = O['only'].split(',') if 'only' in O else [r for r in sorted({*json.load(open(D + '/assets/art.json'))['rooms'], *json.load(open(D + '/assets/whole.json'))}) if not r.endswith('_dawn')][::every]
def pad(r, held, n):
    c = []
    while n > 0: k = r.choices([15, 14, 13, 12, 0, 2, 1, 3, 7, 5], [9, 3, 1, 1, 6, 6, 2, 1, 1, 1])[0]; c.append(f'pad 0 {k} {0 if k in held else 1}'); (held.discard if k in held else held.add)(k); m = min(n, r.randint(4, 20)); n -= m; c.append(f'frames {m}')
    return c + [f'pad 0 {k} 0' for k in held]
def run(R):      # several rooms in one process, as an evening has them
    c = ['pad 0 0 0', 'frames 60', 'slow 0.0001 ' + O.get('pace', '10')]
    for id in R: c += [f"eval (() => {{ try {{ __game.go('{id}'); return 'in {id}'; }} catch (e) {{ return 'no'; }} }})()", 'frames 40', 'eval "play"', *pad(random.Random(id), set(), 200), 'eval "end"']
    p = subprocess.run([B], input='\n'.join(c + ['quit']) + '\n', capture_output=True, text=True, timeout=600, env={**os.environ, 'VW': D, 'VW_DRIVE': '1', 'VW_SEED': '7', 'VW_QUERY': 'play=new&room=road&name=X&abil=all', 'XDG_DATA_HOME': tempfile.mkdtemp()}); res = {}; at = None; took = 0
    for l in p.stdout.split('\n'):
        if m := re.match(r'eval ([\d.]+)', l): took = float(m[1])
        elif m := re.match(r'"in (\w+)"', l): at = res.setdefault(m[1], {'go': took, 'in': [], 'play': []}); what = 'in'
        elif l == '"play"' and at: what = 'play'
        elif l in ('"end"', '"no"'): at = None
        elif at and (m := re.match(r'slow \d+: script ([\d.]+), drawing ([\d.]+)', l)): at[what].append((float(m[1]), float(m[2])))
    if 'FAULT' in p.stderr: print(p.stderr[:600])
    return res
with ThreadPoolExecutor(J) as ex: P = [x for r in ex.map(run, [rooms[i::J] for i in range(J)]) for x in r.items()]
q = lambda v, k: sorted(v)[min(len(v) - 1, int(len(v) * k))]; print(f"{'':22}going in   then first   | script: middle  1 in 20  most | drawing: middle  1 in 20  most"); T = []
for id, r in sorted(P, key=lambda x: -max(q([a for a, _ in x[1]['play']], .95), q([b for _, b in x[1]['play']], .95))):
    s, d = [a for a, _ in r['play']], [b for _, b in r['play']]; first = max(a + b for a, b in r['in']); T.append((r['go'], first, q(s, .5), q(s, .95), max(s), q(d, .5), q(d, .95), max(d))); print(f'{id:22}{T[-1][0]:7.0f}  {first:9.0f}    |       {T[-1][2]:7.2f} {T[-1][3]:8.2f} {T[-1][4]:6.1f} |        {T[-1][5]:7.2f} {T[-1][6]:8.2f} {T[-1][7]:6.1f}')
m = [statistics.mean(x) for x in zip(*T)]; print(f"{'the mean of ' + str(len(T)):22}{m[0]:7.0f}  {m[1]:9.0f}    |       {m[2]:7.2f} {m[3]:8.2f} {m[4]:6.1f} |        {m[5]:7.2f} {m[6]:8.2f} {m[7]:6.1f}")
