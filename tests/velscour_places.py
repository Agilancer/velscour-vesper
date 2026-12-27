#!/usr/bin/env python3
"""Every place of Velscour, as a Pi 3 draws it: python3 tests/velscour_places.py [id,id,...]   (all 52: about 4 minutes; build/shelf/velscour must be built)
The hero is set down in each, somebody talks, and he fights by himself for sixty pictures. It says what the chip was sent for each picture
(a Pi 3 takes a few hundred KB gladly; megabytes are a canvas of the whole screen made anew every picture, which is always a mistake) and what
the processor painted aside; a place that falls over, a fault or a picture that is not there is one too. JOBS=n: how many at once (2)."""
import sys, os, re, json
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, str(Path(__file__).resolve().parent)); import shelf_games as s
MOST = 1000; ASIDE = 12; TRIES = 3      # KB sent and ms painted for a picture (here: a Pi 3's processor takes about ten times as long); a cupboard or a face shown for the first time may cost one stretch more, not three running
CLEAR = 'document.querySelectorAll(".screen").forEach((s)=>s.remove());VV.G.ui.modalCount=0;'
def ask(g, x): g.say('eval "*"+(' + x + ')'); return g.hear('"*')[2:-1]
def start():
    g = s.Game('velscour', more={'VS_CHIP': '1', 'VS_LINES': '720', 'VS_EXTRA': '1', 'VS_SEED': '7'}, long=900); g.pads(1)
    g.say('wait 60', 'eval (async()=>{await VELSCOUR.game.newChar("barbarian","Tester");' + CLEAR + 'VV.G.char.level=60;VV.G.player.die=()=>{VV.G.player.hp=VV.G.player.maxHp}})()', 'wait 60'); return g
def look(g):
    g.say('eval (()=>{const p=VV.G.player;p.hp=p.maxHp;p.talkText="The night is long, and the road is longer.";p.talkAge=1;p.talkT=99})()', 'toll', 'time', 'wait 60', 'toll', 'time', 'eval "#"'); t = []; n = 0
    while not (l := g.p.stdout.readline()).startswith('"#"'):
        if not l: raise EOFError
        t.append(l)
    t = ' '.join(t); k = re.findall(r'sent up \((\d+) KB', t); m = re.findall(r'canvas -1 \([^)]*\) ([\d.]+) ms', t); return int(k[-1]) if k else -1, float(m[-1]) if m else 0
def run(L):
    g = start(); bad = 0
    for b in L:
        try:
            g.say('eval (async()=>{window.__ok=0;await VELSCOUR.game.teleportToBiome(VV.BIOME_BY_ID.' + b + ');' + CLEAR + 'VV.Auto.on||VV.Auto.toggle();window.__ok=1})()', 'wait 200'); ask(g, '1'); r = []
            for _ in range(TRIES):
                r.append(look(g))
                if 0 <= r[-1][0] <= MOST and r[-1][1] <= ASIDE: break
            there = ask(g, 'window.__ok+" "+VV.G.mode'); ok = there == '1 game' and 0 <= r[-1][0] <= MOST and r[-1][1] <= ASIDE; bad += not ok
            print('ok   ' if ok else 'FAULT', f'{b:20}', ', '.join(f'{k} KB, {m} ms' for k, m in r), '' if there == '1 game' else there, flush=True)
        except EOFError: bad += 1; print('FAULT', b, 'it ended:', g.p.wait(), flush=True); g = start()
    lost = sorted(set(re.findall('.*(?:FAULT|no such|too many|cannot be read).*', open(g.home + '/.log').read()))); g.end(); [print('FAULT', l[:300]) for l in lost]; return bad + len(lost)
if len(sys.argv) > 1: L = sys.argv[1].split(',')
else: g = start(); L = json.loads(ask(g, 'JSON.stringify(VV.BIOMES.map((b)=>b.id))').replace('\\"', '"')); g.end()
J = min(int(os.environ.get('JOBS', 2)), len(L))
with ThreadPoolExecutor(J) as ex: n = sum(ex.map(run, [L[i::J] for i in range(J)]))
print(f'{n} faults in {len(L)} places'); sys.exit(n > 0)
