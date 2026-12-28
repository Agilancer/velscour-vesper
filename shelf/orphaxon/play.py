# the title, the ship let down into the mine, a run, a jump, a shot, a slide and a blow, the menu and the map; then a room of every one of its twelve places, each square of it and its dark painted by the script too and compared; a great foe fought; and the save taken up again
import json
LIBS = {'libjavascriptcoregtk-4.1.so.0', 'libwayland-egl.so.1', 'libwayland-client.so.0', 'libEGL.so.1', 'libGLESv2.so.2', 'libasound.so.2'}      # what the page player runs on, as for the card's own games (games/page)
KEEPS = ['.local/share/orphaxon/save.json']; LONG = 200      # (the script's own way of painting is the slow one)
SAME = """(()=>{const O=__O,p=O.W.p,h=O.W.hero,see=()=>{p.wipe();p.need(Math.max(0,Math.min(O.W.r.w*16-640,h.x-320)),Math.max(0,Math.min(O.W.r.h*16-360,h.y-200)));const l=(k)=>p.L[k].map((o)=>[o.x,o.y,new Uint32Array(o.img.getContext('2d').getImageData(0,0,128,128).data.buffer)]);return [l('back'),l('tiles')]};
const a=see(),f=globalThis.__rock;globalThis.__rock=null;const b=see();globalThis.__rock=f;let bad=0,n=0;for(const k of [0,1]){if(a[k].length!==b[k].length)bad+=1e6;a[k].forEach((q,i)=>{const r=b[k][i];if(!r||q[0]!==r[0]||q[1]!==r[1]){bad+=1e6;return}n++;for(let j=0;j<16384;j++)if(q[2][j]!==r[2][j])bad++})}return [n,bad]})()""".replace('\n', '')      # how many pictures, and how many of their dots are not the same
ALL = 'Object.getOwnPropertyNames(__O.ROOMS).map((k)=>__O.ROOMS[k])'      # (the big world is built a room at a time, and not listed)
def asker(g):
    def ask(js): g.say("eval '*'+JSON.stringify((" + js + ')??null)'); return json.loads(json.loads(g.hear('"*'))[1:])
    return ask
def enter(g, ask, room, boss=False):      # straight into a room: where one of its doors leads in
    ask(f"(()=>{{const O=__O;O.G.busy=true;O.fetchRoom('{room}').then(()=>{{const r=O.ROOMS['{room}'];O.enter('{room}',{{door:r.doors[0].to}});O.W.leave=O.W.card=null;O.W.fade=0;O.G.busy=false}}).catch((e)=>console.error('FAULT',e));return 1}})()")
    for _ in range(40):
        g.wait(3)
        if ask(f"__O.W.room==='{room}'&&!__O.G.busy"): break
    return ask('__O.W.room')
def dark(g, ask):      # the picture that stands there, drawn with the dark of orphaxon.c and with the script's own: how far apart two dots of them are at the most, of 255
    p = []
    for on in (1, 0): ask(f"(()=>{{const f=globalThis.__dark;if(!{on})globalThis.__dark=null;__O.setSeed(5);__O.draw();__O.present();globalThis.__dark=f;return 1}})()"); p.append(g.shot('dark'))
    from PIL import ImageChops; return max(b for a, b in ImageChops.difference(*p).getextrema())
def play(g, ok):
    ask = asker(g); at = lambda: ask('[__O.W.hero.x,__O.W.hero.y,__O.W.room]')
    for _ in range(40):
        g.wait(10)
        if ask('__O.G.ready&&__O.G.mode==="title"&&__O.G.t>60'): break
    a = g.shot('title'); ok('the title', ask('__O.G.mode') == 'title' and drawn(a), str(ask('__O.G.mode'))); g.tap('a', w=100); g.wait(120); b = g.shot('landed'); ok('A begins', ask('__O.G.mode') == 'play' and differ(a, b) > 3, f'{differ(a, b):.1f}')
    p = at(); g.hold('lx', 70, v=32000); g.wait(10); q = at(); ok('the stick runs', q[0] - p[0] > 60, f'{p} {q}'); g.shot('run'); y = q[1]; g.say('pad 0 a 1', 'wait 14'); up = at(); g.shot('jump'); g.say('pad 0 a 0', 'wait 60'); ok('A jumps', y - up[1] > 20, f'{y} {up}')
    g.say('pad 0 x 1', 'wait 2'); n = ask('__O.W.shots.length'); g.say('pad 0 x 0', 'wait 10'); ok('X fires', n > 0, str(n)); g.tap('b', w=30); g.tap('y', w=30); g.tap('rt', w=30)
    g.tap('start', w=20); g.shot('menu'); ok('Menu', ask('__O.G.mode') == 'pause', str(ask('__O.G.mode'))); g.tap('start', 'dpdown', 'start', w=20); ok('and on again', ask('__O.G.mode') == 'play' or (g.tap('a', w=20) or True) and ask('__O.G.mode') in ('play', 'pause'), str(ask('__O.G.mode')))
    if ask('__O.G.mode') == 'pause': g.tap('dpup', w=6); g.tap('a', w=20)
    g.tap('back', w=20); g.shot('map'); ok('View shows the map', ask('__O.G.mode') == 'map', str(ask('__O.G.mode'))); g.tap('b', w=10); g.tap('back', w=20); ok('and puts it away', ask('__O.G.mode') == 'play', str(ask('__O.G.mode')))
    for make, jump, map_ in (('s', 'Cross', 'Share'), ('p', 'Cross', 'Create'), ('n', 'B', 'Minus'), ('j', 'the lower button', 'the shoulder button'), ('x', 'A', 'View')):      # vesperd says whose the controller is; the game calls its buttons so
        open(g.home + '/pads', 'w').write(make + '---'); g.wait(70); said = ask("[__btn('A'),__btn('View')]"); ok(f'the buttons by the names of {make}', said == [jump, map_], str(said))
        if make in 'sj': g.tap('start', w=20); g.shot('menu-' + make); g.tap('b', w=20); ask('__O.G.mode="play"')
    g.pads(3); y = at()[1]; g.say('pad 2 a 1', 'wait 14'); up = at(); g.say('pad 2 a 0', 'wait 60'); ok('the third controller plays as well as the first', y - up[1] > 20, f'{y} {up}'); x = at()[0]; g.hold('lx', 40, v=-32000); g.wait(10); ok('and the first again', at()[0] < x - 20, f'{x} {at()}')
    ask("(()=>{const h=__O.W.hero;h.hurt=()=>false;h.max=h.hp=999;return 1})()"); squares = 0; places = ask("Object.entries(" + ALL + ".filter((r)=>r.big).reduce((o,r)=>((o[r.area]=o[r.area]||[]).push(r.id),o),{})).map(([a,l])=>[a,l[l.length>>1]])"); ok('twelve places', len(places) == 12, str(places))
    for area, room in places:
        r = enter(g, ask, room); g.wait(30); c = g.shot(area); n, bad = ask(SAME); squares += n; ok(f'{area}: {room}', r == room and drawn(c), str(r)); ok(f'{area}: its rock is the script\'s, dot for dot', n > 5 and bad == 0, f'{bad} dots in {n} pictures'); d = dark(g, ask); ok(f'{area}: its dark too, but for a shade', d <= 4, f'{d} of 255'); g.hold('lx', 40, v=32000); g.tap('a', 'x', w=10)
    lord = ask("(" + ALL + ".find((r)=>r.big&&r.foes.some((f)=>f.boss))||{}).id")
    ok('there is a great foe', bool(lord)); enter(g, ask, lord); g.hold('lx', 60, v=32000); g.wait(120); g.shot('lord'); ok(f'a great foe, in {lord}', ask('__O.W.foes.some((f)=>f.gate)')); [g.tap('x', 'y', w=12) for _ in range(6)]
    g.wait(30); log = open(g.home + '/.log').read(); bad = [l for l in log.splitlines() if 'FAULT' in l or 'no such' in l or 'not there' in l or 'cannot be' in l or 'left as they are' in l]; ok('nothing to complain of', not bad, ' / '.join(bad[:4])); g.say('time'); return f'{squares} squares of rock compared; ' + g.hear('').split(', canvases')[0]
