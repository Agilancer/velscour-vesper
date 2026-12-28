# an evening of four on one couch, each with a controller of their own: seats, a name by the letters, heroes, the town, a backpack, the map table that only its opener moves, blocks and towers, everybody ready, a fight; a controller lost and found, somebody leaving and coming back, the end and the way home. And the city below the rooftops as the script itself paints it, compared
import json, threading
LIBS = {'libjavascriptcoregtk-4.1.so.0', 'libwayland-egl.so.1', 'libwayland-client.so.0', 'libEGL.so.1', 'libGLESv2.so.2', 'libasound.so.2'}      # what the page player runs on, as for the card's own games (games/page)
KEEPS = ['.local/share/shz/save.json']; LONG = 600; PADS = 4; CHIP = True; ENV = {'SHZ_CHIP': '1'}
MOST = 700      # four heroes, every place, and here Mesa's software in the graphics chip's place, which is some 160 of it: without it the same evening is 260 to 350, and 485 for a moment while a place is built. It is level from the second round on (tests/shz_soak.py)
CITY = """(()=>{const S=SHZ.scene.stage.sc,mk=(w,h)=>{const c=document.createElement('canvas');c.width=w;c.height=h;return c};let s=5,n=0,bad=0;const r=(n)=>(s=(s*16807)%2147483647)%n,was=globalThis.__below;globalThis.__exact=1;for(let k=0;k<8;k++){const w=k%3==2?1280:960,h=w*9/16,cam={x:r(1700)-200,y:r(1100)-200,w,h},t=r(900)/7,o=[];for(const f of [was,null]){globalThis.__below=f;const c=mk(w,h),g=c.getContext('2d');g.fillStyle='#0d0718';g.fillRect(0,0,w,h);S.drawBackdrop(g,cam,t);o.push(new Uint32Array(g.getImageData(0,0,w,h).data.buffer))}globalThis.__below=was;const Z=S.pit.Z;for(let i=0;i<w*h;i++)if(Z[i]){n++;if(o[0][i]!==o[1][i])bad++}}globalThis.__exact=0;return [n,bad]})()"""
STICK = {(1, 0): 'dpright', (-1, 0): 'dpleft', (0, 1): 'dpdown', (0, -1): 'dpup'}
def play(g, ok):
    def ask(js): g.say("eval '*'+JSON.stringify((()=>{try{return (" + js + ")??null}catch(e){return 'FAULT '+e}})())"); return json.loads(json.loads(g.hear('"*'))[1:])
    def until(js, n=60, w=5):
        for _ in range(n):
            if v := ask(js): return v
            g.wait(w)
    def pick(im, p, id, press='a'):      # walks what is chosen in a menu to this entry with the little cross, then A
        for k in range(50):
            at = ask(f"(()=>{{const im={im},L=im.items,t=L.find((q)=>q.id==='{id}'),c=L.find((q)=>q.id===im.focus)||L[0];return t?[im.focus==='{id}',t.x+t.w/2-c.x-c.w/2,t.y+t.h/2-c.y-c.h/2]:L.map((q)=>q.id)}})()")
            if not at or type(at[0]) is not bool: return f'no {id} among {at}'
            if at[0]: g.tap(press, p=p, w=8); return True
            dx, dy = at[1:]; v = abs(dy) <= abs(dx) if k % 7 == 6 else abs(dy) > 6; g.tap(STICK[(0, 1 if dy > 0 else -1) if v else (1 if dx > 0 else -1, 0)], p=p, w=3, held=3)
        return f'{id} not reached'
    S = 'SHZ.scene'; W = S + '.world'; seen = {}
    def couch():      # (beside the other, to save time)
        h = type(g)('shz', long=LONG, more={**ENV, 'SHZ_SEATS': '2'}); h.pads(4)      # as on a Pi 3
        def two(js): h.say(f"eval '*'+JSON.stringify(({js})??null)"); return json.loads(json.loads(h.hear('"*'))[1:])
        for _ in range(60):
            if two(f'SHZ.ready&&!!{S}&&{S}.demo!==undefined'): break
            h.wait(5)
        for p in (2, 0, 1, 3): h.tap('a', p=p, w=6)
        h.wait(10); h.shot('two'); q = two(f'{S}.seats.map((q)=>q.dev.id)'); ok('two seats on a Pi 3, for the two who came first', q == ['pad2', 'pad0'], str(q))
        two("(globalThis.__exact=1,SHZ.people=SHZ.quick({c:'soldier'}),SHZ.run({map:'rooftops',diff:'normal',wave:3}),1)"); h.wait(60); n, bad = two(CITY); ok("the city below the rooftops is the script's own, dot for dot", n > 100000 and bad == 0, f'{bad} of {n} dots'); seen['n'] = n; h.end()      # (its painter in shz.c, and the one it stands for)
    def safe():
        try: couch()
        except BaseException as e: ok('two on a couch', False, f'({type(e).__name__}: {e})')
    side = threading.Thread(target=safe); side.start()
    spot = lambda p: ask(f'(()=>{{const q={W}.players[{p}];return [q.x,q.y]}})()')
    ok('the title', until(f'SHZ.ready&&{S}&&{S}.demo!==undefined') is not None); g.wait(60); a = g.shot('title'); ok('it draws', drawn(a)); ok('the tune of the title plays', ask('SHZ.ears.music') == ['title'], str(ask('SHZ.ears')))
    for p in range(4): g.tap('a', p=p, w=6)
    q = ask(f'{S}.seats.map((q)=>[q.dev.id,q.dev.pid,q.st])'); ok('four controllers, four seats', [x[0] for x in q] == ['pad0', 'pad1', 'pad2', 'pad3'] and len({x[1] for x in q}) == 4 and all(x[2] == 'spell' for x in q), str(q)); g.wait(20); g.shot('seats')
    for c in (12, 4, 6): ok('a letter', pick(f'{S}.seats[1].im', 1, f'l{c}') is True)
    ok('a name by the letters', ask(f'{S}.seats[1].sp.v') == 'Meg', str(ask(f'{S}.seats[1].sp.v'))); [g.tap('start', p=p, w=8) for p in range(4)]; g.wait(20); g.shot('heroes'); r = [pick(f'{S}.seats[{p}].im', p, 'ok') for p in range(4)]; ok('four heroes', all(x is True for x in r) and ask(f'{S}.seats.every((q)=>q.st==="in")'), str(r)); g.tap('a', p=1, w=20)
    ok('to the town together', until(f'{S}.pilots&&{S}.pilots.length===4&&{W}.isTown')); g.wait(60); g.shot('town'); a = [spot(p) for p in range(4)]; way = [('lx', 1), ('lx', -1), ('ly', 1), ('ly', -1)]
    for p, (b, v) in enumerate(way): g.say(f'pad {p} {b} {v * 32000}')
    g.wait(25); [g.say(f'pad {p} {b} 0') for p, (b, v) in enumerate(way)]; g.wait(5); d = [(y[0] - x[0], y[1] - x[1]) for x, y in zip(a, [spot(p) for p in range(4)])]; ok('each stick moves its own hero', d[0][0] > 15 and d[1][0] < -15 and d[2][1] > 15 and d[3][1] < -15, str(d))
    g.tap('back', p=0, w=30); m = ask(f'{S}.pilots.map((t)=>t.mode)'); g.shot('backpack'); ok('View opens the backpack of one', m == ['bag', 'play', 'play', 'play'], str(m)); g.tap('b', p=0, w=10)
    g.tap('dpup', p=2, w=20); ok('the third opens the map table', ask(f'{S}.overlay?.dev.id') == 'pad2'); f = ask(f'{S}.overlay.im.focus'); g.tap('dpdown', 'a', p=0); ok('the first cannot meddle', ask(f'{S}.overlay?.im.focus') == f); g.shot('maps'); r = pick(f'{S}.overlay.im', 2, 'go'); ok('off to a map', r is True and until(f'!{W}.isTown&&{W}.phase==="build"&&{S}.pilots.length===4'), str(r)); g.wait(260); ask(f'({W}.players.forEach((q)=>q.cash=4000),1)')
    for p in range(4): g.tap('x', p=p, w=5)
    ok('four people hold a block each', ask(f'{S}.pilots.every((t)=>t.mode==="block")'), str(ask(f'{S}.pilots.map((t)=>t.mode)'))); g.shot('blocks')
    FREE = f"((i)=>{{const W={W},t={S}.pilots[i],c=W.players[i].deck.hand[0];for(let d=1;d<14;d++)for(let y=-d;y<=d;y++)for(let x=-d;x<=d;x++){{if(Math.max(Math.abs(x),Math.abs(y))!==d)continue;const a=t.at0(c),v=W.test(c.s,t.rot,a[0]+x,a[1]+y,c.b,1);if(v.ok&&v.cells.every(([m,n])=>!W.blockAt(m,n)))return [t.cx+x,t.cy+y]}}return null}})"
    def walk(p, to):
        for _ in range(70):
            c = ask(f'[{S}.pilots[{p}].cx,{S}.pilots[{p}].cy]'); dx, dy = to[0] - c[0], to[1] - c[1]
            if not dx and not dy: return True
            g.tap(STICK[(1 if dx > 0 else -1, 0) if dx else (0, 1 if dy > 0 else -1)], p=p, w=2, held=2)
    laid = 0
    for p in range(4):
        to = ask(f'{FREE}({p})'); laid += bool(to and walk(p, to)); g.tap('a', p=p, w=10)
    ok('and lay it', laid == 4 and ask(f'new Set({W}.blocks.map((b)=>b.own)).size') == 4, str(ask(f'{W}.blocks.map((b)=>b.own)')))
    for p in range(4): g.tap('b', p=p, w=6); g.tap('y', p=p, w=6); walk(p, ask(f'{W}.blocks.find((b)=>b.own==={p}).cells[0]')); g.tap('a', p=p, w=10)
    ok('a tower on each', ask(f'new Set({W}.towers.map((t)=>t.own)).size') == 4, str(ask(f'{W}.towers.map((t)=>t.k+t.own)'))); g.shot('towers'); [g.tap('b', 'dpup', p=p, w=8) for p in range(3)]; ok('three are ready: it waits', ask(f'{W}.phase') == 'build'); g.tap('b', 'dpup', p=3, w=8); ok('the fourth is: the wave comes', until(f'{W}.phase==="fight"', 10), str(ask(f'{W}.players.map((q)=>q.ready)')))
    g.wait(200); g.say('gone 1'); g.wait(10); t = ask(f'{W}.time'); g.wait(40); ok('a controller goes: everything waits', ask(f'{S}.overlay?.constructor.name') == 'Lost' and ask(f'{W}.time') == t, str(ask(f'{S}.overlay?.constructor.name'))); g.shot('lost'); g.say('pads 4', 'wait 12'); x = spot(1); g.hold('lx', 25, p=1, v=-32000); ok('it comes back to the same person', not ask(f'!!{S}.overlay') and spot(1)[0] < x[0] - 8, f'{x} {spot(1)}')
    g.tap('start', p=0, w=15); g.shot('menu'); r = pick(f'{S}.overlay.im', 0, 'out'); g.wait(10); ok('one leaves', r is True and ask(f'{S}.pilots.length') == 3, str(r)); g.tap('a', p=0, w=15); who = ask(f'{W}.players[0].spec.id'); r = [pick(f'{S}.seat.im', 0, 'p.' + str(who)), pick(f'{S}.seat.im', 0, 'go')]; g.wait(10); ok('and comes back in', all(x is True for x in r) and ask(f'{S}.pilots.length') == 4, str(r))
    ask(f'({W}.players.forEach((q)=>q.cash=60000),SHZ.bots({S}),1)'); g.wait(900); ask(f"({W}.players.forEach((q)=>{W}.act(q.i,{{c:'ready'}})),1)"); g.wait(500); g.shot('fight'); g.say('time'); g.wait(200); g.say('time'); g.hear(''); cost = g.hear('').split(', canvases')[0]; ok('a long fight for four', ask(f'{W}.players.every((q)=>q.on)'))
    ask(f"((w)=>{{w.stash.hp=0.001;w.phase='over';w.events.push(['over',w.wave]);return 1}})({W})"); ok('the end', until(f'{S}.overlay?.constructor.name==="Over"', 40)); g.wait(90); g.shot('over'); r = pick(f'{S}.overlay.im', 2, 'home'); ok('anybody leads home', r is True and until(f'{W}.isTown&&{S}.pilots.length===4'), str(r))
    for m in ('rooftops', 'suburb', 'mall'): ask(f"(SHZ.run({{map:'{m}',diff:'normal',wave:3}}),1)"); g.wait(260); ok(m, drawn(g.shot(m)) and ask(f'{W}.mapId') == m)
    side.join(); n = seen.get('n', 0)
    q = ask('SHZ.ears'); ok('many different recordings were heard', len(q['played']) > 20 and q['late'] == 0, str(len(q['played'])))
    log = open(g.home + '/.log').read(); bad = [l for l in log.splitlines() if any(x in l for x in ('FAULT', 'no such', 'not there', 'cannot be', 'left as they are', 'no picture'))]; ok('nothing to complain of', not bad, ' / '.join(bad[:4])); return f'{n} dots of the city compared; ' + cost
