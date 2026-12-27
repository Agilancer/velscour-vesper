#!/usr/bin/env python3
"""A long evening of Velscour in five minutes: one hero, by himself, three times through three places, and what the game holds after each.

    python3 tests/velscour_soak.py [place,place,...]      (build/shelf/velscour must be there: tools/shelf.sh build velscour; about 25 s a place)

The play test (shelf/velscour/play.py) sees one town and one cellar. What a game never lets go of shows only when places are left again and again. The first
round fills what the game keeps on purpose (the hero's looks, the windows, one castle's sheets); from then on it must come out level: the last round may not end
more than an eighth higher than the one before (no two castles are of one size: they differ by a tenth among themselves). MOST is the whole program at its very highest, for a moment, while a castle is built: a hundred megabytes of that are
libraries and a picture driver that a Pi has no use for. A Pi 3 has 1 GB for everything, and three quarters of it again as compressed memory (zram).
"""
import os, re, sys, time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent)); import shelf_games as s
MOST = 800; places = (sys.argv[1] if len(sys.argv) > 1 else ','.join(['castle,dark_forest,castle_keep'] * 3)).split(','); bad = 0
def ok(w, good, more=''):
    global bad; bad += not good; print(('ok   ' if good else 'FAULT'), w, more if more else '', flush=True)
s.LONG = 60 * len(places) + 60; g = s.Game('velscour', more={'VS_CHIP': '1', 'VS_LINES': '720', 'VS_EXTRA': '1'}); g.pads(1); began = time.time()
def ask(x): g.say(f'eval "*"+({x})'); return g.hear('"*')[2:-1]
def now():      # megabytes of its own, without the picture driver's compiler, which a Pi has no use for
    g.say('gc', 'wait 2'); ask('1'); return int(re.search(r'RssAnon:\s+(\d+)', Path(f'/proc/{g.p.pid}/status').read_text())[1]) >> 10
CLEAR = 'document.querySelectorAll(".screen").forEach((s)=>s.remove());VV.G.ui.modalCount=0;'
g.say('wait 60', 'eval (async()=>{await VELSCOUR.game.newChar("barbarian","Tester");' + CLEAR + 'VV.G.char.level=30})()', 'wait 200'); seen = []
for b in places:      # by the game's own way in (buildDungeon by itself keeps all that was ever asked for: it says so)
    g.say('eval (async()=>{window.__ok=0;const g=VELSCOUR.game,b=VV.BIOME_BY_ID.%s;await g.teleportToBiome(b);%sVV.Auto.on||VV.Auto.toggle();VV.G.player.hp=VV.G.player.maxHp;window.__ok=1})()' % (b, CLEAR), 'wait 100')
    for _ in range(4): g.say('wait 100'); ask('1')
    m = now(); seen.append(m); ok(f'{b}: he is there', ask('window.__ok') == '1' and ask('VV.G.mode') == 'game', f'{m} MB, at most {s.held(g.p.pid, True)}, {ask("VV.G.char.kills")} slain, {time.time() - began:.0f} s')
ok(f'never more than {MOST} MB', s.held(g.p.pid, True) <= MOST, f'({s.held(g.p.pid, True)})'); n = 3; a, b = seen[-2 * n:-n], seen[-n:]
if len(seen) >= 3 * n: ok('the last round holds no more than the one before', max(b) <= max(a) * 9 / 8, f'({max(a)}, then {max(b)})')
log = Path(g.home + '/.log').read_text(); w = [l for l in log.splitlines() if re.search('FAULT|no such|too many|cannot be', l)]; ok('nothing to complain of', not w, ' / '.join(w)[:300]); ok('it ends when it is told to', g.end() == 0); print(f'{bad} faults'); sys.exit(bad > 0)
