#!/usr/bin/env python3
"""A long evening of Velscour Defense: every page, the whole album of cards from top to bottom, ten cards at once and a battle, five times over, and what the game holds after each.

    python3 tests/defense_soak.py      (build/shelf/velscourdefense must be there: tools/shelf.sh build velscourdefense; about 4 min)

Drawn by the graphics chip as on a Pi 3 (here Mesa's software in its place, whose own memory is counted along). The first two rounds fill what is kept on purpose; it must come out level: the last round
may hold no more than an eighth more than the third.
"""
import json, re, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent)); import shelf_games as s
bad = 0; J = dict(x.split('=') for x in re.findall(r'JSC_\w+=\w+', (s.B / 'velscourdefense/game').read_text())); LEVEL, MOST = 720, 740
def ok(w, good, more=''):
    global bad; bad += not good; print(('ok   ' if good else 'FAULT'), w, more, flush=True)
g = s.Game('velscourdefense', long=540, size='1280x720', more={**J, 'VD_CHIP': '1', 'VD_LINES': '720'}); g.pads(1); seen = []
def ask(js): g.say("eval '*'+JSON.stringify((()=>{try{return (" + js + ")??null}catch(e){return 'FAULT '+e}})())"); return json.loads(json.loads(g.hear('"*'))[1:])
def rss(): ask('1'); return int(re.search(r'VmRSS:\s+(\d+)', Path(f'/proc/{g.p.pid}/status').read_text())[1]) >> 10
g.wait(130); ask('(VDEF.D.save.settings.skipDialogs=true,1)')
for r in range(5):
    now = []; ask('(VDEF.D.save.shards=99999,1)')
    for p in ('hub', 'squad', 'modes', 'rewards'): ask(f'(VDEF.show("{p}"),1)'); g.wait(40)
    now.append(rss()); ask('(VDEF.show("collection"),1)')
    for y in range(0, 3600, 600): ask(f'(document.querySelector("#ui .screen").scrollTop={y},1)'); g.wait(50)
    now.append(rss()); ask('(VDEF.show("summon"),1)'); g.wait(40); ask('(document.querySelectorAll(".pack .row .btn")[2].click(),1)'); g.wait(70); g.tap('x', w=250); now.append(rss()); g.tap('b', 'b', w=40)
    ask('(VDEF.show("campaign"),1)'); g.wait(40); g.tap('a', w=30); g.tap('a', w=60); fights = ask('!!VDEF.ctl()'); ok(f'round {r + 1}: a battle', fights); ask('(VDEF.ctl().auto=true,VDEF.ctl().speed=3,1)'); g.wait(500); now.append(rss()); ask('(VDEF.ctl()&&!VDEF.ctl().b.done&&VDEF.ctl().b.finish(true),1)'); g.wait(150)
    seen.append(now); print(f'     round {r + 1}: pages, cards, a pack, a battle: {now} MB', flush=True)
top = s.held(g.p.pid, True); ok(f'no place holds more than {LEVEL} MB, and never more than {MOST} for a moment', max(map(max, seen)) <= LEVEL and top <= MOST, f'({max(map(max, seen))}, {top})'); ok('the last round holds no more than the third', sum(seen[-1]) <= sum(seen[2]) * 9 / 8, f'({sum(seen[2]) // 4}, then {sum(seen[-1]) // 4})')
w = [l for l in Path(g.home + '/.log').read_text().splitlines() if re.search('FAULT|no such|cannot be|too many', l)]; ok('nothing to complain of', not w, ' / '.join(w)[:300]); ok('it ends when it is told to', g.end() == 0); print(f'{bad} faults'); sys.exit(bad > 0)
