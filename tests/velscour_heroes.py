#!/usr/bin/env python3
"""Every skill of every one of Velscour's nineteen heroes, cast once at a foe, drawn by the graphics chip's painter (here: Mesa's software in its place).

    python3 tests/velscour_heroes.py [hero ...]      (JOBS=<n> at once, SEEN=<folder> keeps a picture of each skill; build/shelf/velscour must be there)

What is looked for: a skill that throws a fault in the script, one that asks the painter for something it cannot do ("cannot be", "no such", "too many"), and one that cannot be cast at all.
"""
import json, os, re, sys, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent)); import shelf_games as s
HEROES = 'paladin ranger wizard necromancer barbarian dragoon totem_master death_knight arcane_sorcerer carrion_witch bard slime_lord boomerang_knight lancer dragon_knight gunner monk rogue ninja'.split(); SEEN = os.environ.get('SEEN')
CLEAR = 'document.querySelectorAll(".screen").forEach((s)=>s.remove());VV.G.ui.modalCount=0;'
def hero(who):
    out, bad = [], 0; g = s.Game('velscour', more={'VS_CHIP': '1', 'VS_LINES': '720', 'VS_EXTRA': '1'}); g.pads(1); began = time.time()
    def ask(x): g.say(f'eval "*"+({x})'); return g.hear('"*')[2:-1]
    log = lambda: [l for l in Path(g.home + '/.log').read_text().splitlines() if re.search(r'FAULT|no such|too many|cannot be', l)]
    try:
        g.say('wait 30', 'eval (async()=>{const g=VELSCOUR.game,b=VV.BIOME_BY_ID.castle_keep;await g.newChar("%s","Tester");%swindow.__ok=0;await g.loadLevelArt(b);VV.G.char.level=60;VV.G.char.depth=3;await g.buildDungeon(3,b);%s' % (who, CLEAR, CLEAR) +
              'const c=VV.G.char,p=VV.G.player;window.__l=Object.values(VV.SKILLS).filter((s)=>s.classId==="%s");for(const k of __l)c.skills[k.id]=5;p.recompute();' % who +
              'const w=VV.G.world,m=w.creatures.filter((q)=>!q.dead&&q.team!=="player"&&w.portals.every((r)=>Math.hypot(r.x-q.x,r.y-q.y)>6))[0];p.x=m.x+2;p.y=m.y;p.portalT=0;p.die=()=>{p.hp=p.maxHp};window.__ok=1})()', 'wait 120')
        for _ in range(40):
            if ask('window.__ok') == '1': break
            g.wait(20)
        n = int(ask('__l.length')); before = len(log()); no = []
        for i in range(n):
            r = ask('(()=>{const p=VV.G.player,w=VV.G.world,k=__l[%d];p.dead=false;p.hp=p.maxHp;p.mana=p.maxMana;p.rage=100;p.castLock=0;p.channel=null;p.queued=null;p.cooldowns={};let m=null,d=1e9;for(const q of w.creatures)if(!q.dead&&q.team!=="player"){const e=Math.hypot(q.x-p.x,q.y-p.y);if(e<d){d=e;m=q}}if(m&&d>6){p.x=m.x+2;p.y=m.y;d=2}' % i +
                    'if(k.kind==="corpse"&&m)m.hp=1;if(k.kind==="melee"&&m){p.x=m.x+.8;p.y=m.y}const x=m?m.x:p.x+3,y=m?m.y:p.y;let r;try{r=p.tryUseSkill(k,x,y,m)}catch(e){r="THROWN "+e.message+" "+String(e.stack).split("\\n")[0]}return k.id+" "+k.kind+" "+r})()')
            g.wait(9); SEEN and g.shot(f'{who}-{i:02}'); g.wait(9); ask('1'); l = log()
            if len(l) > before or 'THROWN' in r: bad += 1; out.append(f'FAULT {who}: {r}: ' + ' / '.join(l[before:])[:300]); before = len(l)
            if not r.endswith('true'): no.append(r)
        if len(no) > n / 4: bad += 1
        out.append(f'{"FAULT" if len(no) > n / 4 else "ok   "} {who}: {n} skills, {len(no)} not cast{": " + ", ".join(no)[:260] if no else ""} ({time.time() - began:.0f} s)')
    except EOFError as e: bad += 1; out.append(f'FAULT {who}: {e}')
    g.kill(); print('\n'.join(out), flush=True); return bad
s.LONG = 400; l = sys.argv[1:] or HEROES
with ThreadPoolExecutor(int(os.environ.get('JOBS', 3))) as p: bad = sum(p.map(hero, l))
print(f'{bad} faults, {len(l)} heroes'); sys.exit(bad > 0)
