# an evening of four on one couch, each with a controller of their own: seats, a name by the letters, heroes, the town, a backpack, the map table that only its opener moves, blocks and towers, everybody ready, a fight; a controller lost and found, somebody leaving and coming back, the end and the way home. And the city below the rooftops as the script itself paints it, compared
import json, re, shutil, tempfile, threading
from pathlib import Path
from types import SimpleNamespace
LIBS = {'libjavascriptcoregtk-4.1.so.0', 'libwayland-egl.so.1', 'libwayland-client.so.0', 'libEGL.so.1', 'libGLESv2.so.2', 'libasound.so.2'}      # what the page player runs on, as for the card's own games (games/page)
KEEPS = ['.local/share/shz/save.json']; LONG = 600; PADS = 4; CHIP = True; ENV = {'SHZ_CHIP': '1'}
MOST = 700      # four heroes, every place, and here Mesa's software in the graphics chip's place, which is some 160 of it: without it the same evening is 260 to 350, and 485 for a moment while a place is built. It is level from the second round on (tests/shz_soak.py)
CITY = """(()=>{const S=SHZ.scene.stage.sc,mk=(w,h)=>{const c=document.createElement('canvas');c.width=w;c.height=h;return c};let s=5,n=0,bad=0;const r=(n)=>(s=(s*16807)%2147483647)%n,was=globalThis.__below;globalThis.__exact=1;for(let k=0;k<8;k++){const w=k%3==2?1280:960,h=w*9/16,cam={x:r(1700)-200,y:r(1100)-200,w,h},t=r(900)/7,o=[];for(const f of [was,null]){globalThis.__below=f;const c=mk(w,h),g=c.getContext('2d');g.fillStyle='#0d0718';g.fillRect(0,0,w,h);S.drawBackdrop(g,cam,t);o.push(new Uint32Array(g.getImageData(0,0,w,h).data.buffer))}globalThis.__below=was;const Z=S.pit.Z;for(let i=0;i<w*h;i++)if(Z[i]){n++;if(o[0][i]!==o[1][i])bad++}}globalThis.__exact=0;return [n,bad]})()"""
# lines, bands, rings, pools of light, ropes, round lights and lamps, as shz.c lays them out and as the script does; then sixty figures, towers and heroes, coloured and laid together by either
SAME = """(()=>{const K=SHZ.kit,A=SHZ.atlas,mk=(w,h)=>{const c=document.createElement('canvas');c.width=w;c.height=h;return c},dots=(c)=>new Uint32Array(c.getContext('2d').getImageData(0,0,c.width,c.height).data.buffer),out={};let s=11;const r=(a,b)=>{s=(s*16807)%2147483647;return a+(b-a)*(s/2147483647)},{round,floor,sqrt,max,min,abs,sin,cos,PI,hypot}=Math;
const same=(k,a,b)=>{const q=dots(a),z=dots(b);let n=0,bad=0;for(let i=0;i<q.length;i++){if(q[i]||z[i])n++;if(q[i]!==z[i])bad++}const o=(out[k]??=[0,0]);o[0]+=n;o[1]+=bad};
const two=(k,mine,its)=>{for(let j=0;j<12;j++){const c=[mk(300,200),mk(300,200)];for(let i=0;i<9;i++){const v=[];const keep=s;[mine,its].forEach((f,q)=>{s=keep;const g=c[q].getContext('2d');g.globalAlpha=k==='ring'||k==='line'?1:i%3?0.5:1;f(g)});}same(k,c[0],c[1])}};
const col=()=>['#ff4fa3','#3fe0ff','#ffd84c'][floor(r(0,3))],ends=()=>[r(-40,340),r(-40,240),r(-40,340),r(-40,240)];
two('line',(g)=>K.line(g,...ends(),col(),floor(r(1,16))),(g)=>K.line_(g,...ends(),col(),floor(r(1,16))));two('band',(g)=>K.band(g,...ends(),col(),r(1,26)),(g)=>K.band_(g,...ends(),col(),r(1,26)));
const ring=(f)=>(g)=>f(g,r(0,300),r(0,200),r(-2,130),col(),r(.2,1),r(0,1)<.5?1:0,r(0,9),r(.4,1));two('ring',ring(K.ring),ring(K.circle));
const disc=(f)=>(g)=>{const x=r(0,300),y=r(0,200),R=floor(r(3,70)),q=r(0,1)<.5;g.fillStyle=col();f(g,x,y,R,q?.6:.8,q?1:0)};two('pool',disc(__mark.pool),disc((g,x,y,R,q,z)=>{const F=z?round:floor;for(let j=-F(R*q);j<=R*q;j++){const w=F(R*sqrt(max(0,1-(j/(R*q))**2)));g.fillRect(round(x)-w,round(y)+j,w*2,1)}}));
const rope=(f)=>(g)=>{const e=ends(),L=hypot(e[2]-e[0],e[3]-e[1]),a=r(0,40),b=r(-2,2),X=floor(r(-50,50)),Y=floor(r(-50,50));g.globalAlpha=1;g.fillStyle=col();f(g,...e,a,b,L,X,Y)};two('rope',rope(__mark.rope),rope((g,x0,y0,x1,y1,sag,sw,L,CX,CY)=>{let px=null,py=0;for(let i=0;i<=L;i+=2){const u=i/L,X=round(x0+(x1-x0)*u+sin(u*PI)*sw-CX),Y=round(y0+(y1-y0)*u+sin(u*PI)*sag-CY);if(px!==null&&abs(Y-py)>1)g.fillRect(px,min(Y,py),1,abs(Y-py));g.fillRect(X,Y,2,1);px=X;py=Y}}));
for(const R of [6,30,66]){const c=mk(R*2,R*2),g=c.getContext('2d');g.fillStyle='#ffb04a';g.globalAlpha=.15;for(let i=0;i<6;i++){const q=R*(1-(i/6)**1.15*.98);g.beginPath();for(let y=-floor(q);y<=q;y++){const w=floor(sqrt(q*q-y*y));g.rect(R-w,R+y,w*2,1)}g.fill()}same('light',K.light(R,'#ffb04a',.9),c)}
for(const R of [5,24,71]){const c=mk(R*2,R*2),g=c.getContext('2d'),im=g.createImageData(R*2,R*2);for(let y=0;y<R*2;y++)for(let x=0;x<R*2;x++){const d=hypot(x+.5-R,y+.5-R)/R;if(d>=1)continue;const a=floor((1-d)**1.7*13+.5)/13,o=(y*R*2+x)*4;im.data[o]=255;im.data[o+1]=176;im.data[o+2]=74;im.data[o+3]=min(1,max(0,a))*255}g.putImageData(im,0,0);same('lamp',SHZ.scenery.glowSprite(R,'#ffb04a',13,1.7,0),c)}
const P=SHZ.colours,names=Object.keys(A.kinds),lay=(s,F)=>{const c=mk(s.c.width,s.c.height),g=c.getContext('2d'),id=g.createImageData(c.width,c.height),o=new Uint32Array(id.data.buffer);F.forEach((p,i)=>{const X=s.f[i*6],Y=s.f[i*6+1];if(s.f[i*6+2]!==p.w||s.f[i*6+3]!==p.h||s.f[i*6+4]!==p.ox||s.f[i*6+5]!==p.oy)(out.place??=[1,0])[1]++;for(let b=0;b<p.h;b++)for(let a=0;a<p.w;a++)if(p.px[b*p.w+a])o[(Y+b)*c.width+X+a]=p.px[b*p.w+a]});g.putImageData(id,0,0);return c};
for(let q=0;q<48;q++){const k=names[floor(r(0,names.length))],K=A.kinds[k],v=floor(r(0,K.variants)),all=q%5===0?'ice':null,s=A.dress(k,{$a:'teal',$b:'gold',$skin:'rot'},v,all),F=[];for(let i=0;i<K.per;i++){const w=A.raw(k,v*K.per+i),px=new Uint32Array(w.w*w.h),lut=w.ramps.map((n)=>P[all&&n!=='ink'?all:n[0]==='$'?{$a:'teal',$b:'gold',$skin:'rot'}[n]||K.look[n]||'concrete':n]||P.concrete);for(let e=0;e<px.length;e++){const d=w.d[e];if(d>>>24)px[e]=lut[d&255][(d>>8)&7]??0}F.push({...w,px})}same('figures',s.c,lay(s,F));if(q%6===0){const c=mk(s.c.width,s.c.height),g=c.getContext('2d');g.drawImage(s.c,0,0);g.globalCompositeOperation='source-in';g.fillStyle='#ff8a4a';g.fillRect(0,0,c.width,c.height);same('outlines',A.flat(s,'#ff8a4a'),c)}}
const was=__wear.lay;let got=null;__wear.lay=(F)=>{got=F;return was(F)};const check=(k,f)=>{got=null;const s=f();if(got)same(k,s.c,lay(s,got.map((L)=>SHZ.hero.composeFrame(L.map((l)=>({...l,d:__wear.raw(l.k,l.i,l.w*l.h),W:l.w,x0:0,y0:0}))))))};
for(const l of Object.values(SHZ.hero.CLASS_LOOKS))check('heroes',()=>SHZ.hero.heroSheet({...l,mood:(l.mood+1)%3,hairC:'hairWhite'}));let t=0;for(const k of names)if(k.endsWith('_base')||k.endsWith('_head'))if(t++%3===0)check('towers',()=>SHZ.dresser.towerSheet(k.slice(0,-5),k.slice(-4),t%4,{n:31,p:['0n','0k','1n','1k','2n','2k'],cards:[]},{$a:'cyan'}));__wear.lay=was;return out})()"""
STICK = {(1, 0): 'dpright', (-1, 0): 'dpleft', (0, 1): 'dpdown', (0, -1): 'dpup'}
S = 'SHZ.scene'; W = S + '.world'
def hands(g):      # what the tests do with a game: ask it something, wait for something, walk through a menu or over the ground with the little cross
    def ask(js): g.say("eval '*'+JSON.stringify((()=>{try{return (" + js.replace('\n', ' ') + ")??null}catch(e){return 'FAULT '+e}})())"); return json.loads(json.loads(g.hear('"*'))[1:])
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
    def walk(p, to):
        for _ in range(70):
            c = ask(f'[{S}.pilots[{p}].cx,{S}.pilots[{p}].cy]'); dx, dy = to[0] - c[0], to[1] - c[1]
            if not dx and not dy: return True
            g.tap(STICK[(1 if dx > 0 else -1, 0) if dx else (0, 1 if dy > 0 else -1)], p=p, w=2, held=2)
    def free(p): return ask(f"((i)=>{{const W={W},t={S}.pilots[i],c=t.card(W.players[i]);if(!c)return null;for(let d=1;d<14;d++)for(let y=-d;y<=d;y++)for(let x=-d;x<=d;x++){{if(Math.max(Math.abs(x),Math.abs(y))!==d)continue;const a=t.at0(c),v=W.test(c.s,t.rot,a[0]+x,a[1]+y,c.b,1);if(v.ok&&v.cells.every(([m,n])=>!W.blockAt(m,n)))return [t.cx+x,t.cy+y]}}return null}})({p})")      # where the card somebody holds may lie
    def ready(seed=7):
        for _ in range(80):
            if ask(f'SHZ.ready&&!!{S}&&{S}.demo!==undefined'): return True
            g.wait(5)
    return SimpleNamespace(g=g, ask=ask, until=until, pick=pick, walk=walk, free=free, ready=ready)
def complaints(g): return [l for l in open(g.home + '/.log').read().splitlines() if any(x in l for x in ('FAULT', 'no such', 'not there', 'cannot be', 'left as they are', 'no picture'))]
LOOK = "{n:31,p:['0n','0k','1n','1k','2n','2k'],cards:[['powder',2,1],['oil',3,0],['match',4,0],['plug',2,0],['watch',5,0],['frag',1,0]]}"
def classes(h, ok):      # the witch, the chef and the headliner: a hero of each made by its own controller, all six of their towers, one of them raised to its last level by the button, all four guns, both of their arts; a handshake with its warning, its counting and its moves; and the book, page by page
    g = h.g; ask = h.ask; h.ready(); [g.tap('a', p=p, w=6) for p in range(4)]; [g.tap('start', p=p, w=8) for p in range(4)]; g.wait(10)
    for p, c in enumerate(('witch', 'chef', 'rocker', 'sniper')):
        for _ in range(30):
            if ask(f'{S}.seats[{p}].im.focus') == 'cls': break
            g.tap('dpup' if ask(f"(()=>{{const L={S}.seats[{p}].im.items,f=L.find((q)=>q.id==={S}.seats[{p}].im.focus),t=L.find((q)=>q.id==='cls');return f.y>t.y||f.id==='ok'||f.id==='rnd'}})()") else 'dpdown', p=p, w=3, held=3)
        for _ in range(8):
            if ask(f'{S}.seats[{p}].d.cls') == c: break
            g.tap('dpright', p=p, w=3, held=3)
    ok('each picks a class with the cross', ask(f'{S}.seats.map((q)=>q.d.cls)') == ['witch', 'chef', 'rocker', 'sniper'], str(ask(f'{S}.seats.map((q)=>[q.d.cls,q.im.focus])')))
    for what in ('guns', 'towers'):
        for _ in range(16):
            if ask(f'{S}.seats[0].im.focus') == what: break
            g.tap('dpdown', p=0, w=3, held=3)
        g.tap('dpright', 'dpright', p=0, w=4); ok(f'going through its {what} one by one', ask(f'[{S}.seats[0].im.focus,{S}.seats[0].kit?.{what}]') == [what, 2], str(ask(f'[{S}.seats[0].im.focus,{S}.seats[0].kit]')))
    g.wait(20); g.shot('maker'); r = [h.pick(f'{S}.seats[{p}].im', p, 'ok') for p in range(4)]; g.wait(10); g.tap('a', p=1, w=20); ok('three new heroes and an old one in town', h.until(f'{S}.pilots&&{S}.pilots.length===4&&{W}.isTown') is True and ask(f'{W}.players.map((q)=>q.cls)') == ['witch', 'chef', 'rocker', 'sniper'], str(r))
    # the book: every pack ripped by the button, then every page
    g.wait(30); g.tap('back', p=0, w=20); n0 = ask(f'{S}.pilots[0].P.inv.length')
    for _ in range(120):
        if not ask(f'{S}.pilots[0].P.packs.length+({S}.pilots[0].page.rip?1:0)'): break
        g.tap('a', p=0, w=9)
    got = ask(f'{S}.pilots[0].P.inv.length') - n0; ok('three packs ripped, and what was in them is in the bag', got > 9 and ask(f'{S}.pilots[0].P.packs.length') == 0, str(got)); tabs = []
    for k in range(6): tabs.append(ask(f'{S}.pilots[0].page.tab')); g.wait(12); g.shot('book-' + str(tabs[-1])); g.tap('dpdown', 'dpright', 'rb', p=0, w=6)
    ok('all six pages of the book', sorted(set(tabs)) == ['deck', 'gear', 'packs', 'quests', 'skills', 'towers'], str(tabs)); g.tap('b', p=0, w=10)
    for p, who in enumerate(('garrick', 'stevie', 'jamie', 'lily')): ask(f"((t)=>{{const f={S}.folk.find((q)=>q.id==='{who}');if(f){{const p={W}.players[t.i];p.x=f.x+20;p.y=f.y+12}}return 1}})({S}.pilots[{p}])")
    g.wait(6); [g.tap('a', p=p, w=6) for p in range(4)]; g.wait(20); ok('four people in four shops', ask(f"{S}.pilots.filter((t)=>t.mode==='bag').length") >= 3, str(ask(f'{S}.pilots.map((t)=>t.mode)'))); g.shot('shops'); [g.tap('b', p=p, w=6) for p in range(4)]
    [g.hold('lx', 6, p=p, v=30000) for p in range(4)]      # (a controller whose stick has never moved has none, to the game: its cross walks)
    # a fight that lasts, laid on: every tower of the three, and a crowd
    ask(f"(SHZ.run({{map:'suburb',diff:'normal',wave:12,seed:5,sandbox:1}}),{S}.fly=0,{S}.stage.zoom=0,{W}.timer=1e9,1)"); g.wait(20)
    n = ask(f"""((w)=>{{const r={S};r.seen_={{}};const f=r.flush.bind(r);r.flush=()=>{{for(const e of r.world.events){{const k=e[0]+(typeof e[2]==='string'?'.'+e[2]:'');r.seen_[k]=(r.seen_[k]||0)+1}}f()}};const G=w.grid,L=[];for(let y=2;y<G.h-3;y++)for(let x=2;x<G.w-3;x++)if(!G.c[G.i(x,y)]&&!G.b[G.i(x,y)]&&Math.hypot(x-w.stash.x,y-w.stash.y)>2.5)L.push([x,y]);L.sort((a,b)=>Math.hypot(a[0]-w.stash.x,a[1]-w.stash.y)-Math.hypot(b[0]-w.stash.x,b[1]-w.stash.y));let n=0;
w.players.slice(0,3).forEach((p)=>{{p.cash=1e13;for(const k in p.spec.towers)p.spec.towers[k].look={LOOK};for(const k of Object.keys(p.spec.towers)){{while(L.length){{const [x,y]=L.shift();if(!w.test('one',0,x,y).ok)continue;w.addBlock({{cells:[[x,y]],b:'brick',lv:1,own:p.i}});w.rebuild();if(w.act(p.i,{{c:'tower',k,x,y}}).ok)n++;break}}}}}});return n}})({W})"""); ok('eighteen towers stand', n == 18, str(n)); one = ask(f'{W}.towers[0].lv'); g.tap('y', p=0, w=6); h.walk(0, ask(f'[{W}.towers[0].x,{W}.towers[0].y]'))
    for k in range(64):
        if ask(f'{W}.towers[0].lv') >= 60: break
        g.tap('a', p=0, w=1, held=2)
        if k in (2, 6, 11): g.wait(8); g.shot(f'grown-{k + 2}')
    ok('a tower raised by the button to its last level', one == 1 and ask(f'{W}.towers[0].lv') == 60, str(ask(f'{W}.towers[0].lv'))); g.wait(20); g.shot('grown'); g.tap('b', p=0, w=6)
    ask(f"((w)=>{{w.towers.forEach((t)=>{{t.lv=Math.max(t.lv,13);t.dirty=true}});w.startWave();w.queue=[{{t:1e9}}];const K=['shambler','runner','brute','shambler','spitter'];SHZ.crowd=()=>{{while(w.foes.length<40){{const i=w.n++,a=i*2.4,d=110+(i*37)%150,x=w.stash.px+Math.cos(a)*d*1.3,y=w.stash.py+Math.sin(a)*d*.8;w.addFoe(K[i%5],x,y,{{hp:6}})}}}};const r={S},u=r.update.bind(r);r.update=(t)=>{{if(w.phase==='fight')SHZ.crowd();u(t)}};return 1}})({W})")
    for gun in range(4):
        for p in range(3): g.tap('b', p=p, w=1); gun == 2 or g.tap('lt' if gun % 2 else 'a', p=p, w=2)
        if gun == 2: ask(f'({W}.players.forEach((p)=>{{p.hp=p.max;p.down=0;p.ult=1}}),1)'); g.wait(2); [g.say(f'pad {p} rt 32767') for p in range(3)]; g.wait(6); [g.say(f'pad {p} rt 0') for p in range(3)]
        g.wait(150); g.shot(f'three-{gun}'); [g.tap('rb', p=p, w=2) for p in range(3)]; ask(f'({W}.players.forEach((p)=>{{p.hp=p.max;p.down=0;p.skillT=0}}),1)')
    e = ask(f'{S}.seen_'); t = ask(f'{W}.towers.map((t)=>[t.k,Math.round(t.done),t.shots])'); idle = [x[0] for x in t if not x[1] and not x[2] and x[0] not in ('diner', 'noodle', 'scarecrow', 'turntable')]; ok('all their towers are at work', not idle, str(idle)); ok('and their arts are heard of', {k.split('.')[0] for k in e} >= {'nova', 'hex', 'feast', 'groove', 'serve', 'tie', 'spew', 'ult'}, str(sorted(k for k in e if not k.startswith(('fire', 'tfire', 'die'))))[:900]); ok('twelve guns fired', len({k for k in e if k.startswith('fire.')} | {k for k in e if k.startswith(('slash', 'spew', 'beam'))}) >= 6, str(sorted(k for k in e if k[0] in 'fsb'))[:300])
    # the handshake, by two controllers
    ask(f"((w)=>{{w.foes=[];SHZ.crowd=()=>{{}};const [a,b]=w.players;for(const p of w.players){{p.down=0;p.hp=p.max}}w.shakeM=1;a.x=w.stash.px-60;b.x=a.x+30;a.y=b.y=w.stash.py+70;w.addFoe('shambler',60,60,{{hp:1e6}});return 1}})({W})"); g.wait(3); g.tap('dpdown', p=0, w=12); q = ask(f'{W}.shaking'); g.shot('warning'); ok('the handshake begins with a warning', bool(q) and q['t'] < -2.7, str(q)[:200]); counted = 0; done = set()
    for _ in range(600):
        q = ask(f'{W}.shaking')
        if not q: break
        if q['t'] > -2.6 and not counted: counted = 1; g.shot('counting')
        k = round(q['t'] / q['beat'])
        if 0 <= k < q['n'] and k not in done and abs(q['t'] - k * q['beat']) < .05: done.add(k); [g.say(f"pad {p} {dict(up='dpup', down='dpdown', left='dpleft', right='dpright')[q['seq'][k]]} 1") for p in (0, 1)]; g.wait(2); [g.say(f'pad {p} {b} 0') for p in (0, 1) for b in ('dpup', 'dpdown', 'dpleft', 'dpright')]; continue
        g.wait(1)
    e = ask(f'{S}.seen_'); ok('it counts, and every move is done in time', e.get('shakeCount') == 3 and e.get('beat', 0) >= 8 and e.get('shakeEnd') == 1, str({k: v for k, v in e.items() if 'hake' in k or k.startswith('beat')}))
    bad = complaints(g); ok('the three new classes: nothing to complain of', not bad, ' / '.join(bad[:4])); g.end()
def waves(h, ok, n, last):      # the first waves of a run as people play them: nothing but buttons. Five cards a round, towers on the blocks for what money there is, ready, and about the stockpile until the last of them has fallen
    g = h.g; ask = h.ask; h.ready(); who = ('soldier', 'engineer', 'ninja', 'sniper'); ask(f"(SHZ.people=SHZ.quick({{c:'{','.join(who[:n])}'}}).map((q,i)=>({{...q,dev:SHZ.input.pads[i]}})),SHZ.people.forEach((q)=>q.dev.taken=true),SHZ.run({{map:'suburb',diff:'easy',wave:1,seed:11}}),1)"); g.wait(20); g.tap('a', p=0, w=10); cards = []; [g.hold('lx', 6, p=p, v=30000) for p in range(n)]
    for wave in range(1, last + 1):
        ok(f'{n} at it: wave {wave} is being built for, with five new cards each', ask(f'[{W}.phase,{W}.wave]') == ['build', wave - 1] and ask(f'{W}.players.every((p)=>p.deck.hand.length===5)'), str(ask(f'[{W}.phase,{W}.wave,{W}.players.map((p)=>p.deck.hand.length)]')))
        for p in range(n):
            g.tap('x', p=p, w=4); left = ask(f'{S}.pilots[{p}].card({W}.players[{p}]).n')
            if wave == 1: a = ask(f'{S}.pilots[{p}].slot'); g.tap('x', 'x', p=p, w=3); ok('the button goes on to the third card', ask(f'{S}.pilots[{p}].slot') == (a + 2) % 5 and ask(f'{S}.pilots[{p}].card({W}.players[{p}]).n') != left, str(ask(f'{S}.pilots[{p}].slot')))
            for k in range(3 if n > 2 else 5):
                to = h.free(p)
                if to and h.walk(p, to): g.tap('a', p=p, w=4)
                else: g.tap('x', p=p, w=3)
            cards.append(ask(f'{W}.players[{p}].deck.hand.length')); g.tap('b', p=p, w=4); g.tap('y', p=p, w=4)
            for k in range(3):
                to = ask(f"((w,i)=>{{const t={S}.pilots[i],p=w.players[i],L=t.towers(p),c=L.map((q)=>w.towerCost(p,q)),s=c.indexOf(Math.min(...c));if(c[s]>p.cash)return null;for(const b of w.blocks)for(const [x,y] of b.cells)if(b.own===i&&!w.towerAt(x,y))return [s,x,y];return null}})({W},{p})")
                if not to: break
                for _ in range(6):
                    if ask(f'{S}.pilots[{p}].sel') == to[0]: break
                    g.tap('rb', p=p, w=2)
                h.walk(p, to[1:]); g.tap('a', p=p, w=4)
            g.tap('b', p=p, w=4)
        if wave == 1: ok('the third card is laid first, and the others stay', all(c < 5 for c in cards), str(cards))
        [g.tap('dpup', p=p, w=4) for p in range(n)]; up = h.until(f'{W}.phase==="fight"', 20); k = 0
        while up and k < 110 and ask(f'{W}.phase') == 'fight':
            for p in range(n): g.say(f'pad {p} lx {[24000, 0, -24000, 0][(k + p) % 4]}', f'pad {p} ly {[0, 24000, 0, -24000][(k + p) % 4]}')
            g.wait(50); k += 1
            if k % 4 == 0: [g.tap('a', p=p, w=1) for p in range(n)]
        [g.say(f'pad {p} lx 0', f'pad {p} ly 0') for p in range(n)]; g.wait(20); ok(f'{n} at it: wave {wave} is beaten', ask(f'[{W}.phase,{W}.wave]') == ['build', wave], str(ask(f'[{W}.phase,{W}.wave,{W}.foes.length,{W}.stash.hp,{W}.towers.length]')))
    g.wait(330); ok('what was won is kept', ask(f"{S}.pilots.every((t)=>t.P.stats.waves>={last})&&{S}.pilots.some((t)=>t.P.stats.kills>9)") is True, str(ask(f"{S}.pilots.map((t)=>t.P.stats)"))[:300]); bad = complaints(g); ok(f'{n} at it: nothing to complain of', not bad, ' / '.join(bad[:4])); g.end()
OLD = Path(__file__).resolve().parents[2] / 'tests/shz_old_save.json'
def old(h, ok):      # what the version before this one (e6c498c: with ammunition, and a card kept in hand) has left on the card: its two heroes and the run they were in the middle of (tests/shz_old_save.json, made by it)
    g = h.g; ask = h.ask; h.ready(); [g.tap('a', p=p, w=8) for p in (0, 1)]; who = ask(f"{S}.seats[0].im.items.map((q)=>q.id).filter((q)=>q.startsWith('p.'))"); ok('the heroes of the version before are there', len(who) == 2, str(who)); r = [h.pick(f'{S}.seats[{p}].im', p, who[p]) for p in (0, 1)]; g.wait(6); g.tap('a', p=0, w=20); ok('and go to town', h.until(f'{S}.pilots&&{S}.pilots.length===2&&{W}.isTown') is True and ask(f'{S}.pilots.every((t)=>t.P.deck.length===25&&t.P.stats.kills>0)') is True, str(r)); [g.hold('lx', 6, p=p, v=30000) for p in (0, 1)]
    g.tap('dpup', p=0, w=12); r = h.pick(f'{S}.overlay.im', 0, 'sv'); g.wait(60); k = json.loads(json.loads(OLD.read_text())['shz.run']); left = [k['wave'], len(k['towers']), len(k['blocks']), 2]; q = ask(f'[{W}.wave,{W}.towers.length,{W}.blocks.length,{W}.players.length,{W}.players.every((p)=>p.deck.all.length===25&&p.deck.hand.length>0)]'); ok('and take up the run they had left', r is True and q[:4] == left and q[4] is True, f'{r} {q} {left}'); ask(f"(SHZ.bots({S}),{W}.startWave(),1)"); g.wait(600); ok('it goes on', ask(f'{W}.wave') == left[0] + 1 and ask(f'{W}.kills') > 0, str(ask(f'[{W}.phase,{W}.wave]'))); bad = complaints(g); ok('the old save: nothing to complain of', not bad, ' / '.join(bad[:4])); g.end()
def play(g, ok):
    h = hands(g); ask, until, pick, walk = h.ask, h.until, h.pick, h.walk; seen = {}
    def couch():      # (beside the other, to save time)
        h = type(g)('shz', long=LONG, more={**ENV, 'SHZ_SEATS': '2'}); h.pads(4)      # as on a Pi 3
        def two(js): h.say(f"eval '*'+JSON.stringify(({js})??null)"); return json.loads(json.loads(h.hear('"*'))[1:])
        for _ in range(60):
            if two(f'SHZ.ready&&!!{S}&&{S}.demo!==undefined'): break
            h.wait(5)
        for p in (2, 0, 1, 3): h.tap('a', p=p, w=6)
        h.wait(10); h.shot('two'); q = two(f'{S}.seats.map((q)=>q.dev.id)'); ok('two seats on a Pi 3, for the two who came first', q == ['pad2', 'pad0'], str(q))
        two("(globalThis.__exact=1,SHZ.people=SHZ.quick({c:'soldier'}),SHZ.run({map:'rooftops',diff:'normal',wave:3}),1)"); h.wait(60); n, bad = two(CITY); ok("the city below the rooftops is the script's own, dot for dot", n > 100000 and bad == 0, f'{bad} of {n} dots'); seen['n'] = n; h.end()      # (its painter in shz.c, and the one it stands for)
    def same():      # what shz.c draws and dresses in the script's place, and the script itself
        h = hands(type(g)('shz', long=LONG, more={**ENV, 'GALLIUM_NOOP': '1'})); h.g.pads(1); h.ready(); r = h.ask(SAME); ok('lines, lights and figures are the script\'s own, dot for dot', type(r) is dict and len(r) >= 10 and all(n > 1000 and bad <= (3 if k == 'ring' else 0) for k, (n, bad) in r.items()), str(r)[:400]); h.g.end()      # (a ring: the script's sine and that of C are not of one mind about the last of sixteen digits, and a dot in 15 000 lies beside)
    def side(what, *a, **env):
        home = tempfile.mkdtemp(prefix='shelf-shz-')
        if what is old: d = Path(home, '.local/share/shz'); d.mkdir(parents=True); shutil.copy(OLD, d / 'save.json')
        h = type(g)('shz', long=LONG, home=home, more={**ENV, **env}); h.pads(4); what(hands(h), ok, *a)
    jobs = [(couch,), (same,), (side, classes), (lambda: side(old, GALLIUM_NOOP='1'),)] + [(lambda n=n, w=w: side(waves, n, w, GALLIUM_NOOP='1', SHZ_SEATS=str(n)),) for n, w in ((2, 3), (4, 2))]
    def safe(f, *a):
        try: f(*a)
        except BaseException as e: ok(f'{getattr(f, "__name__", "")}{[getattr(x, "__name__", x) for x in a]}: it plays', False, f'({type(e).__name__}: {e})')
    th = [threading.Thread(target=safe, args=j) for j in jobs]; [x.start() for x in th]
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
    laid = 0
    for p in range(4):
        to = h.free(p); laid += bool(to and walk(p, to)); g.tap('a', p=p, w=10)
    ok('and lay it', laid == 4 and ask(f'new Set({W}.blocks.map((b)=>b.own)).size') == 4, str(ask(f'{W}.blocks.map((b)=>b.own)')))
    for p in range(4): g.tap('b', p=p, w=6); g.tap('y', p=p, w=6); walk(p, ask(f'{W}.blocks.find((b)=>b.own==={p}).cells[0]')); g.tap('a', p=p, w=10)
    ok('a tower on each', ask(f'new Set({W}.towers.map((t)=>t.own)).size') == 4, str(ask(f'{W}.towers.map((t)=>t.k+t.own)'))); g.shot('towers'); [g.tap('b', 'dpup', p=p, w=8) for p in range(3)]; ok('three are ready: it waits', ask(f'{W}.phase') == 'build'); g.tap('b', 'dpup', p=3, w=8); ok('the fourth is: the wave comes', until(f'{W}.phase==="fight"', 10), str(ask(f'{W}.players.map((q)=>q.ready)')))
    g.wait(200); g.say('gone 1'); g.wait(10); t = ask(f'{W}.time'); g.wait(40); ok('a controller goes: everything waits', ask(f'{S}.overlay?.constructor.name') == 'Lost' and ask(f'{W}.time') == t, str(ask(f'{S}.overlay?.constructor.name'))); g.shot('lost'); g.say('pads 4', 'wait 12'); x = spot(1); g.hold('lx', 25, p=1, v=-32000); ok('it comes back to the same person', not ask(f'!!{S}.overlay') and spot(1)[0] < x[0] - 8, f'{x} {spot(1)}')
    g.tap('start', p=0, w=15); g.shot('menu'); r = pick(f'{S}.overlay.im', 0, 'out'); g.wait(10); ok('one leaves', r is True and ask(f'{S}.pilots.length') == 3, str(r)); g.tap('a', p=0, w=15); who = ask(f'{W}.players[0].spec.id'); r = [pick(f'{S}.seat.im', 0, 'p.' + str(who)), pick(f'{S}.seat.im', 0, 'go')]; g.wait(10); ok('and comes back in', all(x is True for x in r) and ask(f'{S}.pilots.length') == 4, str(r))
    ask(f'({W}.players.forEach((q)=>q.cash=60000),SHZ.bots({S}),1)'); g.wait(900); ask(f"({W}.players.forEach((q)=>{W}.act(q.i,{{c:'ready'}})),1)"); g.wait(500); g.shot('fight'); g.say('time'); g.wait(200); g.say('time'); g.hear(''); cost = g.hear('').split(', canvases')[0]; ok('a long fight for four', ask(f'{W}.players.every((q)=>q.on)'))
    ask(f"((w)=>{{w.stash.hp=0.001;w.phase='over';w.events.push(['over',w.wave]);return 1}})({W})"); ok('the end', until(f'{S}.overlay?.constructor.name==="Over"', 40)); g.wait(90); g.shot('over'); r = pick(f'{S}.overlay.im', 2, 'home'); ok('anybody leads home', r is True and until(f'{W}.isTown&&{S}.pilots.length===4'), str(r))
    for m in ('rooftops', 'suburb', 'mall'): ask(f"(SHZ.run({{map:'{m}',diff:'normal',wave:3}}),1)"); g.wait(260); ok(m, drawn(g.shot(m)) and ask(f'{W}.mapId') == m)
    [x.join() for x in th]; n = seen.get('n', 0)
    q = ask('SHZ.ears'); ok('many different recordings were heard', len(q['played']) > 20 and q['late'] == 0, str(len(q['played'])))
    bad = complaints(g); ok('nothing to complain of', not bad, ' / '.join(bad[:4])); return f'{n} dots of the city compared; ' + cost
