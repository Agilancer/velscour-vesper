#!/usr/bin/env python3
"""A long evening of Secret Handshake Z: four heroes, played by the game itself, four times through the town and the three maps, and what the game holds after each.

    python3 tests/shz_soak.py      (build/shelf/shz must be there: tools/shelf.sh build shz; about 3 min)

It is played twice at once: as on a Pi, drawn by the graphics chip (here Mesa's software in its place, which takes some 160 MB that a Pi has no use for), and all by the processor, where every megabyte is the game's own. The first round fills what the game keeps
on purpose; from then on it must come out level: the last round may hold no more than an eighth more than the second. A Pi 3 has 1 GB for everything, and three quarters of it again as compressed memory (zram).
"""
import json, re, sys, threading
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent)); import shelf_games as s
ROUNDS = 4; bad = 0; J = dict(x.split('=') for x in re.findall(r'JSC_\w+=\w+', (s.B / 'shz/game').read_text()))
def ok(w, good, more=''):
    global bad; bad += not good; print(('ok   ' if good else 'FAULT'), w, more, flush=True)
def evening(name, env, level, most, who='soldier,engineer,ninja,sniper'):
    g = s.Game('shz', long=420, more={**J, **env}); g.pads(4); seen = []
    def ask(js): g.say("eval '*'+JSON.stringify((" + js + ')??null)'); return json.loads(json.loads(g.hear('"*'))[1:])
    for _ in range(80):
        g.wait(5)
        if ask('!!(SHZ.ready&&SHZ.scene)'): break
    ask("(SHZ.people=SHZ.quick({c:'" + who + "',bucks:9999}),1)")
    for r in range(ROUNDS):
        now = []
        for m in ('town', 'rooftops', 'suburb', 'mall'):
            if m == 'town': ask('(SHZ.home(),1)')
            else: ask(f"(SHZ.run({{map:'{m}',diff:'normal',wave:25}}),SHZ.scene.world.players.forEach((p)=>p.cash=60000),SHZ.bots(SHZ.scene),1)"); g.wait(80); ask("(SHZ.scene.world.players.forEach((p)=>SHZ.scene.world.act(p.i,{c:'ready'})),1)")
            g.wait(200); ask('1'); now.append(int(re.search(r'VmRSS:\s+(\d+)', Path(f'/proc/{g.p.pid}/status').read_text())[1]) >> 10)
        seen.append(now); print(f'     {name}, round {r + 1}: town, rooftops, suburb, mall: {now} MB', flush=True)
    top = s.held(g.p.pid, True); ok(f'{name}: no place holds more than {level} MB, and never more than {most} for a moment', max(map(max, seen)) <= level and top <= most, f'({max(map(max, seen))}, {top})'); ok(f'{name}: the last round holds no more than the second', sum(seen[-1]) <= sum(seen[1]) * 9 / 8, f'({sum(seen[1]) // 4}, then {sum(seen[-1]) // 4})')
    w = [l for l in Path(g.home + '/.log').read_text().splitlines() if re.search('FAULT|no such|cannot be', l)]; ok(f'{name}: nothing to complain of', not w, ' / '.join(w)[:300]); ok(f'{name}: it ends when it is told to', g.end() == 0)
def safe(*a):
    try: evening(*a)
    except BaseException as e: ok(f'{a[0]}: it plays', False, f'({type(e).__name__}: {e})')
t = [threading.Thread(target=safe, args=a) for a in (('by the chip', {'SHZ_CHIP': '1'}, 560, 700), ('by the processor, as on a Pi 3, with the witch, the chef and the headliner', {'JSC_forceRAMSize': '536870912'}, 400, 540, 'witch,chef,rocker,engineer'))]; [x.start() for x in t]; [x.join() for x in t]; print(f'{bad} faults'); sys.exit(bad > 0)
