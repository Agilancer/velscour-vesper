# the warning, the title, a hero of nineteen, the town, a skill learnt, the way down through the portal, a fight fought by the game's own auto-play, the menu, saved; and he is there when the game is started again
import json, math
LIBS = {'libjavascriptcoregtk-4.1.so.0', 'libwayland-egl.so.1', 'libwayland-client.so.0', 'libEGL.so.1', 'libGLESv2.so.2', 'libasound.so.2'}      # what the page player runs on, as for the card's own games (games/page)
ENV = {'VS_CHIP': '1', 'VS_LINES': '720'}; SIZE = '1280x720'; CHIP = True; KEEPS = ['.local/share/velscour/save.json']      # as a Pi 3 has it: 720 lines, drawn by the graphics chip (here: Mesa's software in its place)
LONG = 200      # GitHub's ARM machine draws every picture by its processor: 70 to 100 s
MOST = 600      # by far the largest game here (6 MB of scripts, and every hero, floor and foe a painted sheet), and a hundred of it are the driver that draws in the graphics chip's place here. 540 (`UNTIL`) for the town and what lies below it; 600 in a castle, the largest place there is. From there it is level (tests/velscour_soak.py). What it has not touched for long, a console keeps compressed (zram)
UNTIL = 540     # Both on fixed ground: what the portal leads to was luck, and with it the figure (446 to 590 MB, 27 December 2026): it says little then, and says it late. All other places: tests/velscour_places.py
LUCK = "(()=>{let a=11;Math.random=()=>{a|=0;a=(a+0x6d2b79f5)|0;let t=Math.imul(a^(a>>>15),1|a);t=(t+Math.imul(t^(t>>>7),61|t))^t;return((t^(t>>>14))>>>0)/4294967296};return 1})()"
def play(g, ok):
    def ask(js): g.say("eval '*'+JSON.stringify((" + js + ')??null)'); return json.loads(json.loads(g.hear('"*'))[1:])
    pad = lambda: ask('VV.Pad.state()')
    def walk(to, near=1.4):      # by the stick, to where something stands: every town is laid out anew
        last, stuck, round_, side = 1e9, 0, 0, 1
        for _ in range(200):
            p = ask(f'(()=>{{const p=VV.G.player,t={to};return t&&[t.x-p.x,t.y-p.y]}})()'); x, y = p[0] - p[1], (p[0] + p[1]) / 2; m = max(abs(x), abs(y)); far = math.hypot(*p)
            if far < near and (far < .5 or 'Portal' in str(pad()['near'])): break      # (somebody may stand closer to him than it does)
            stuck = stuck + 1 if last - far < .1 else 0; last = far; round_ -= 1
            if stuck > 1 and round_ < 0: round_ = 6 + 3 * (side < 0); side = -side      # a house or somebody stands there: past it, to one side and then to the other
            if round_ >= 0: a = math.atan2(y, x) + side * 1.3; x, y, m = math.cos(a), math.sin(a), 1
            g.say(f'pad 0 lx {int(x / m * 32000)}', f'pad 0 ly {int(y / m * 32000)}'); g.wait(6)
        g.say('pad 0 lx 0', 'pad 0 ly 0'); g.wait(12)
    ask(LUCK); g.wait(60); g.tap('a', w=60); t = g.shot('warning'); ok('the warning', drawn(t) and 'CONTINUE' in str(pad()['text']).upper(), str(pad())); g.tap('a', w=60); g.tap('a', w=90); a = g.shot('title'); ok('the title burns', differ(a, t) > 5, f'{differ(a, t):.1f}')
    g.tap('a', w=60) if not (pad()['text'] or '').startswith('Heroes') else None; ok('it leads to the heroes', (pad()['text'] or '').startswith('Heroes'), str(pad())); g.tap('a', w=40)
    for _ in range(4): g.tap('dpright', w=6)
    g.wait(15); a = g.shot('heroes'); ok('whoever the frame rests on is shown', ask("document.querySelector('.class-text h2,.class-text h3').textContent") == 'Barbarian'); g.tap('a', w=10); ok('A goes on to Begin', pad()['text'] == 'Begin', str(pad())); g.tap('a', w=90)
    b = g.shot('town'); ok('the town', ask('VV.G.mode') == 'game' and differ(a, b) > 5, ask('VV.G.mode')); g.tap('back', w=20); ok('View shows every window', pad()['wheel'], str(pad())); g.tap('dpright', w=6); g.tap('dpright', w=6); c = g.shot('wheel'); g.tap('a', w=30); c = g.shot('skills')
    had = ask('VV.G.char.skillPoints'); g.tap('x', w=20); ok('X learns a skill', had == 1 and ask('VV.G.char.skillPoints') == 0, f"{had}, {ask('VV.G.char.skillPoints')}, {pad()}"); g.tap('b', w=10); g.tap('b', w=10); ok('B closes it', pad()['root'] is None, str(pad()))
    walk('VV.G.world.portals[0]'); ok('he walks to the portal', 'Portal' in str(pad()['near']), str(pad())); ask('VV.G.char.nextBiome="catacombs"'); g.tap('a', w=20); ok('the frame lies on Enter', (pad()['text'] or '').startswith('Enter'), str(pad())); g.tap('a', w=60); c = g.shot('below'); ok('down', ask('!VV.G.world.isTown&&VV.G.char.depth') == 1 and differ(b, c) > 5, f'{differ(b, c):.1f}')
    g.hold('leftstick', 45); g.wait(10); ok('the left stick held in: he goes by himself', ask('VV.Auto.on'))
    for i in range(24):
        g.wait(50)
        if ask('VV.G.char.kills||0') > 2 or ask('VV.G.player.dead'): break
    a = g.shot('fight'); ok('and fights', ask('VV.G.char.kills||0') > 0, f"{ask('VV.G.char.kills')} killed, {i}"); g.hold('a', 20); g.hold('x', 20); g.tap('lb', w=10); g.shot('strike')
    first = ask('VV.G.world.biome.id'); n = held(g.p.pid, True); ok(f'until here it lives in {UNTIL} MB', n < UNTIL, f'{n} MB')
    g.say('eval VV.G.castleVariant=7;VV.G.player.die=()=>{VV.G.player.hp=VV.G.player.maxHp};window.there=0;VELSCOUR.game.teleportToBiome(VV.BIOME_BY_ID.castle).then(()=>{there=1});1')      # Goldspire, the largest of the ten castles (526 MB from the town straight into it, the others 496 to 522)
    for i in range(80):
        g.wait(5)
        if ask('there'): break
    g.wait(30); c = g.shot('castle'); ok('the castle', ask('VV.G.world.biome.id') == 'castle' and drawn(c), str(ask('VV.G.world.biome.id'))); g.wait(120); g.shot('castle_fight')
    g.tap('start', w=20); a = g.shot('menu'); ok('Menu', pad()['root'] is not None, str(pad()))
    for _ in range(12):
        if 'Quit' in (pad()['text'] or ''): break
        g.tap('dpdown', w=6)
    ok('Save & Quit', 'Quit' in (pad()['text'] or ''), str(pad())); g.tap('a', w=60); g.shot('kept'); log = open(g.home + '/.log').read(); bad = [l for l in log.splitlines() if 'FAULT' in l or 'no such' in l or 'too many' in l or 'cannot be' in l]; ok('nothing to complain of', not bad, ' / '.join(bad[:4])); return f'{n} of them until {first}, the rest a castle'
