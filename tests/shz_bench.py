#!/usr/bin/env python3
"""tests/shz_bench.py [scene ...] [n=600] [rep=3] [pic=1] [at=<folder>,<folder of another build>] [chip=0] [prof=<file>] [toll=1] [slow=1]: what a picture of Secret Handshake Z costs, in ms of this machine: the script's two halves (the world, and what it has drawn) by its own
thread's clock, so that others on the machine count for little (and without what the bots that play here think), and the drawing's thread; the middle, one in twenty, one in a hundred, the most. Scenes: town, two, four, late, full (below). Same seed, same luck, played `rep` times over: of each picture the least counts. The chip's orders are made and not carried out (pic=1: they are, and there is a picture of it, SEEN=<folder>). For comparing one build with another.
A Pi 3 takes eight to twelve times as long, a Pi 5 two to three, and each has 16.7 for the longer of script and drawing."""
import json, os, re, sys, tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent)); import shelf_games as s
O = dict(a.split('=', 1) for a in sys.argv[1:] if '=' in a); L = [a for a in sys.argv[1:] if '=' not in a] or ['town', 'lay', 'two', 'four', 'late', 'full']; N = int(O.get('n', 600)); REP = int(O.get('rep', 3)); pic = 'pic' in O; s.LONG = 900
AT = O.get('at', str(s.B)).split(',')
J = dict(x.split('=') for x in re.findall(r'JSC_\w+=\w+', (Path(AT[0]) / 'shz/game').read_text()))
ALL = 'soldier,engineer,ninja,sniper'; NEW = 'witch,chef,rocker,engineer'
SCENES = {'town': (ALL, 'town', 0, 0, 0), 'lay': (ALL, 'suburb', 1, 0, -1), 'two': ('soldier,sniper', 'rooftops', 25, 0, 45), 'four': (ALL, 'suburb', 25, 0, 70), 'late': (ALL, 'mall', 60, 0, 120), 'full': (NEW, 'rooftops', 90, 1, 120)}      # who, where, from which wave, whether every tower has all its talents and six cards, and how many foes there are all the time (-1: none; four people carry their blocks about, a field every tenth of a second)
LOOK = "{n:31,p:['0n','0k','1n','1k','2n','2k'],cards:[['powder',2,1],['oil',3,0],['match',4,0],['plug',2,0],['watch',5,0],['frag',1,0]]}"
def run(k, where):
    s.B = Path(where)
    who, where, wave, grown, foes = SCENES[k]; rich = {'VV_MODEL': O['model']} if 'model' in O else {}; g = s.Game('shz', long=900, more={**J, **rich, 'SHZ_CHIP': O.get('chip', '1'), 'SHZ_SEED': '7', **({} if pic else {'GALLIUM_NOOP': '1'})}); g.pads(4)
    def ask(js): g.say("eval '*'+JSON.stringify((" + js + ')??null)'); return json.loads(json.loads(g.hear('"*'))[1:])
    for _ in range(100):
        g.wait(5)
        if ask('!!(SHZ.ready&&SHZ.scene)'): break
    ask('(__cost.deaf(),1)')      # (here a recording is unpacked the moment it is wanted; on a console a thread does it)
    ask(f"(SHZ.people=SHZ.quick({{c:'{who}',bucks:9999}}),1)")
    if where == 'town': ask('(SHZ.home(),1)'); g.wait(120)
    else:
        ask(f"(SHZ.run({{map:'{where}',diff:'normal',wave:{wave},seed:7,sandbox:1}}),SHZ.scene.fly=0,SHZ.scene.stage.zoom=0,SHZ.scene.world.players.forEach((p)=>p.cash={60000 * max(1, wave // 20)}),SHZ.bots(SHZ.scene),1)"); g.wait(10)
        if foes < 0: ask("(SHZ.scene.drive=null,SHZ.scene.pilots.forEach((t)=>t.set('block',SHZ.scene.world)),1)")
        if grown: ask(f"(SHZ.scene.world.players.forEach((p)=>{{for(const k in p.spec.towers)p.spec.towers[k].look={LOOK}}}),1)")
        for _ in range(12 if foes > 0 else 0): ask("(()=>{const r=SHZ.scene,w=r.world;for(let i=0;i<120;i++)if(w.phase==='build'&&w.timer>3){w.players.forEach((p)=>p.ready=false);r.update(1/60)}return 1})()"); g.wait(2)
        if foes > 0: ask("(SHZ.scene.world.startWave(),1)")
        g.wait(30); foes > 0 and ask("(()=>{const r=SHZ.scene,w=r.world,G=w.grid,K=['shambler','runner','brute','shambler','spitter','crawler','trooper','shambler','bloater'],P=w.map.spawns.map((s)=>G.path(G.i(s.x,s.y)));let n=0;w.queue=[{t:1e9}];SHZ.more=()=>{while(w.foes.length<%d){const R=P[n%%P.length],i=R[Math.floor(R.length*((n*.37)%%.8))],f=w.addFoe(K[n%%K.length],(i%%G.w)*32+16+n*7%%11,((i/G.w)|0)*32+16,{hp:2,elite:n%%12===5?'golden':null});n++}};SHZ.more();return 1})()" % foes); g.wait(60)
    at = ask("((w)=>[w.phase,w.towers.length,w.foes.length,w.players.length,SHZ.scene.stage.scale])(SHZ.scene.world)")
    ask("(()=>{const T=SHZ.scene,c=__cost,S=SHZ.M={u:[],d:[],w:[],f:0,q:0,s:0,n:0},u=T.update.bind(T),d=T.draw.bind(T),v=T.drive;let B=0;if(v)T.drive=(I,t)=>{const a=c.cpu();v(I,t);B+=c.cpu()-a};c.worked();T.update=(t)=>{SHZ.more?.();B=0;const a=c.cpu();u(t);S.u.push(c.cpu()-a-B)};T.draw=(...a)=>{const b=c.cpu();d(...a);S.d.push(c.cpu()-b);S.w.push(c.worked());const w=T.world;S.f+=w.foes.length;S.q+=T.stage.fx.p.length;S.s+=w.shots.length;S.n++};return 1})()")
    if 'prof' in O: g.say('prof'); g.hear('ok')
    g.say('toll'); g.hear('ok')
    if foes < 0:
        for i in range(N // 6): [g.say(f'pad {p} {b} {int(j == (i // 5 + p) % 4)}') for p in range(4) for j, b in enumerate(('dpleft', 'dpup', 'dpright', 'dpdown'))]; g.wait(3); [g.say(f'pad {p} {b} 0') for p in range(4) for b in ('dpleft', 'dpup', 'dpright', 'dpdown')]; g.wait(3)
    else: g.wait(N)
    g.say('toll')
    chip = g.hear('chip') if O.get('chip', '1') != '0' else ''
    if 'toll' in O: [print('     ', g.p.stdout.readline().strip()[:220]) for _ in range(7)]      # what each canvas costs the drawing's thread, order by order
    if 'prof' in O: g.say('prof ' + O['prof'] + '-' + k); g.hear('ok')
    M = ask('SHZ.M'); M['held'] = s.held(g.p.pid, True); M['at'] = at; M['chip'] = chip; pic and g.shot('bench-' + k); g.end(); M['bad'] = [l for l in Path(g.home + '/.log').read_text().splitlines() if re.search('FAULT|no such|cannot be', l)]; return M
q = lambda v, f: sorted(v)[min(len(v) - 1, int(len(v) * f))]; row = lambda v: ' '.join(f'{q(v, f):6.2f}' for f in (.5, .95, .99, 1))
def one(k):      # several times the same, the builds by turns: what a picture costs is the least it ever took
    R = [[run(k, w) for w in AT] for _ in range(REP)]
    for i, w in enumerate(AT):
        M = R[0][i]; at = M['at']; u, d, w_ = ([min(x) for x in zip(*(r[i][n] for r in R))] for n in 'udw'); T = [a + b for a, b in zip(u, d)]; n = M['n']
        print(f"{k:5} {at[0]}, {at[3]} heroes, {at[1]} towers, {M['f'] // n} foes, {M['s'] // n} shots, {M['q'] // n} sparks, scale {at[4]}; {M['held']} MB{'  (' + w + ')' if i else ''}\n      world {row(u)} | drawn {row(d)} | script {row(T)} | drawing {row(w_)}\n      {M['chip'][:150]}", flush=True)
        if 'slow' in O: [print(f'      slowest, {n}:', ' '.join(f'{j}:{v[j]:.1f}' for j in sorted(range(len(v)), key=lambda j: -v[j])[:14])) for n, v in (('script', T), ('drawing', w_))]
        if M['bad']: print('     ', len(M['bad']), 'complaints:', M['bad'][0][:300])
if __name__ == '__main__':
    print(f"{'':5} each: the middle, 1 in 20, 1 in 100, the most"); [one(k) for k in L]
