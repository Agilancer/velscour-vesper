#!/usr/bin/env python3
"""tools/show_bake.py <vesperwrithe pack> <jwj pack> <out folder> <aces pack>: the cast of the screensaver (src/ui/show.c), out of the games themselves. Nothing of it is in this repository.
Straker and Jamie are caught while their own games are played, unseen, in the console's player (tests' way in): the hero alone, picture by picture, with his scarf and his blade as they fly.
Everybody else stands in Vesperwrithe's atlases already. The heroes of Aces are cut out like paper.
All go onto one picture, cast.png, and cast.txt says where: `who <name> <how large a dot is>`, `clip <name> <loops>`, then x y w h, where the feet are, and how many sixtieths, a line for each."""
import json, os, re, shutil, subprocess, sys, tempfile
from PIL import Image, ImageChops
VW, JW, OUT = sys.argv[1:4]; ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); W = tempfile.mkdtemp(); B = ROOT + '/build/'
def pic(line):                                             # w h ox oy <dots>
    a = line.split(' '); w, h, ox, oy = map(int, a[:4]); return Image.frombytes('RGBA', (w, h), bytes.fromhex(a[-1])), ox, oy
def play(prog, env, script):
    r = subprocess.run([B + prog], input='\n'.join(script + ['quit', '']), capture_output=True, text=True, env={**os.environ, 'XDG_DATA_HOME': W + '/home', **env}); got = {}; who = None
    if r.returncode: sys.exit(f'{prog}: {r.stderr[-800:]}')
    for l in r.stdout.split('\n'):
        if l.startswith('"= '): who = l[3:-1]; got[who] = []
        elif who and re.match(r'"\d+ \d+ -?\d+ -?\d+ ', l): got[who].append(pic(l[1:-1]))
    return got
CATCH = "const c=document.createElement('canvas'),W=230,H=180,OX=110,OY=140;c.width=W;c.height=H;const g=c.getContext('2d',{willReadFrequently:true}),HEX=Array.from({length:256},(_,i)=>(i+256).toString(16).slice(1));globalThis.__pix=(f)=>{g.setTransform(1,0,0,1,0,0);g.globalAlpha=1;g.clearRect(0,0,W,H);f(g,OX,OY);const d=g.getImageData(0,0,W,H).data;let x0=W,x1=-1,y0=H,y1=-1;for(let y=0;y<H;y++)for(let x=0;x<W;x++)if(d[(y*W+x)*4+3]){if(x<x0)x0=x;if(x>x1)x1=x;if(y<y0)y0=y;if(y>y1)y1=y;}if(x1<0)return'none';let s=[x1-x0+1,y1-y0+1,OX-x0,OY-y0].join(' ')+' ';for(let y=y0;y<=y1;y++)for(let x=x0;x<=x1;x++){const i=(y*W+x)*4;s+=HEX[d[i]]+HEX[d[i+1]]+HEX[d[i+2]]+HEX[d[i+3]];}return s;}"
def straker():
    t = W + '/vw'; os.makedirs(t); shutil.copytree(VW + '/src', t + '/src'); m = open(t + '/src/main.js').read(); shutil.copy(ROOT + '/games/vesperwrithe/slab.js', t + '/src/vendor/three.min.js')
    if not re.search(r'import \{[^}]*\bhurtPlayer\b', m): m = "import { hurtPlayer } from './player.js';\n" + m
    open(t + '/src/main.js', 'w').write(m + '\nglobalThis.__B = { G, drawPlayer, hurtPlayer };\n')
    subprocess.run([B + 'esbuild', t + '/src/main.js', '--bundle', '--format=iife', '--target=es2022', '--charset=utf8', '--log-level=error', '--log-override:duplicate-object-key=silent', f'--outfile={t}/game.js'], check=True)
    q = ['frames 30', 'eval {' + CATCH + """;const G=__B.G;globalThis.__me=()=>__pix((g,x,y)=>{const p=G.player,i=p.inv,f=p.flash;p.inv=0;p.flash=0;p.trail.length=0;__B.drawPlayer(g,Math.round(p.x)-x,Math.round(p.y)-y);p.inv=i;p.flash=f;});
globalThis.__alone=()=>{for(const k of ['enemies','shots','ents'])if(Array.isArray(G[k]))G[k].length=0;G.boss=null;const p=G.player,v=G.save;v.hp=v.hpMax=9999;if(!globalThis.__x)globalThis.__x=p.x+60;p.x=__x;p.vx=0;p.inv=0;p.flash=0;};__alone();"ok"}""".replace('\n', '')]
    def shots(name, n, every, before=(), after=()): q.extend([f'eval "= {name} {every}"', *before]); [q.extend(['eval __me()', f'frames {every}']) for _ in range(n)]; q.extend(after)
    def still(n=40): q.extend(['pad 0 14 0', 'pad 0 15 0', 'pad 0 13 0', f'frames {n}', 'eval (__alone(),1)', 'pad 0 15 1', 'frames 2', 'pad 0 15 0', f'frames {n}'])
    still(60); shots('idle', 12, 6); q += ['pad 0 15 1', 'frames 30']; shots('run', 32, 2); q.append('pad 0 15 0'); still()
    shots('jump', 24, 2, ['pad 0 0 1', 'frames 1'], ['pad 0 0 0']); still(); shots('slash', 15, 2, ['pad 0 2 1', 'frames 1', 'pad 0 2 0']); still(); shots('dash', 12, 2, ['pad 0 1 1', 'frames 1', 'pad 0 1 0']); still()
    shots('crouch', 6, 4, ['pad 0 13 1', 'frames 10'], ['pad 0 13 0']); still(); shots('hurt', 14, 2, ['eval (__B.hurtPlayer(1,__B.G.player.x+20),1)', 'frames 1']); still(80)
    for n, a, b, e in (('silverToss', 10, 70, 4), ('vesperOath', 10, 58, 3), ('bellguard', 0, 24, 2), ('murderStep', 0, 22, 2), ('deathLand', 0, 56, 4), ('gallowsHeel', 0, 29, 2), ('doubleJump', 0, 30, 3)):
        q.append(f'eval "= {n} {e}"'); [q.extend([f'eval (__B.G.player.pose={{anim:"{n}",t:{i}}},1)', 'frames 1', 'eval __me()', 'frames 1']) for i in range(a, b, e)]; q.append('eval (__B.G.player.pose=null,1)'); still(30)
    got = play('vesperwrithe-game', {'VW': VW, 'VW_OVER': t, 'VW_DRIVE': '1', 'VW_SEED': '3', 'VW_QUERY': 'play=new&room=hall'}, q); r = got.pop('run 2')
    def far(a, b): c = Image.new('RGBA', (230, 180)); d = c.copy(); c.paste(a[0], (110 - a[1], 140 - a[2])); d.paste(b[0], (110 - b[1], 140 - b[2])); return sum(ImageChops.difference(c, d).convert('RGB').convert('L').histogram()[1:])
    n = min(range(10, len(r)), key=lambda k: far(r[0], r[k])); got['run 2'] = r[:n]; return {k.split()[0]: (int(k.split()[1]), v) for k, v in got.items()}
def jamie():
    q = ['frames 30', 'eval {' + CATCH + ';"ok"}']; P = {'idle': (8, ['idle'] * 5 + ['blink'] + ['idle2'] * 4), 'run': (4, [f'run{i}' for i in range(1, 7)]), 'jump': (6, ['jump', 'jump', 'peak']), 'fall': (6, ['fall', 'fall']), 'skid': (6, ['skid']), 'crouch': (6, ['crouch']), 'lookup': (8, ['lookup'] * 3), 'hurt': (8, ['hurt'] * 2), 'sad': (10, ['sad'] * 3), 'win': (8, ['win'] * 3),
        'dash': (4, ['dash']), 'throw': (8, ['throw']), 'hold': (8, ['hold'] * 3), 'dance': (9, ['dance1', 'dance2', 'dance3', 'dance4']), 'front': (8, ['front']), 'thumbsup': (8, ['thumbsup']), 'cast': (8, ['cast']), 'surf': (8, ['surf'] * 2), 'climb': (7, ['climb1', 'climb2']), 'pound': (6, ['pound']), 'stone': (8, ['stone'])}; t = 0
    for n, (e, f) in P.items():
        q.append(f'eval "= {n} {e}"')
        for p in f: q.append(f'eval __pix((g,x,y)=>J.drawJamie(g,"{p}",x,y,{{scarf:{str(p != "stone").lower()},t:{t}{",variant:" + chr(34) + "jstone" + chr(34) if p == "stone" else ""}}}))'); t += e
    A = {'penguin': (6, [f'e_penguin{i}' for i in range(1, 5)]), 'penguin.slide': (6, ['e_penguin_slide']), 'crab': (6, [f'e_crab{i}' for i in range(1, 5)]), 'ducky': (7, [f'ed_ducky{i}' for i in range(1, 5)]), 'spring': (6, ['spring0']), 'spring.up': (4, ['spring1', 'spring2', 'spring2', 'spring1']), 'coin': (5, [f'coin{i}' for i in range(8)]), 'gem': (6, [f'gem{i}' for i in range(6)]), 'pheart': (8, ['pu_heart'])}
    for n, (e, f) in A.items(): q.append(f'eval "= {n} {e}"'); q.extend(f'eval (J.art.defs["{p}"]||J.art.defs.get&&J.art.defs.get("{p}"))?__pix((g,x,y)=>J.art.draw(g,"{p}",x,y)):"none"' for p in f)
    got = play('jwj-game', {'JWJ': JW, 'JWJ_DRIVE': '1', 'JWJ_SEED': '3', 'JWJ_QUERY': 'level=1'}, q); return {k.split()[0]: (int(k.split()[1]), v) for k, v in got.items()}
# who, his atlas, his kind (or None: a person of the town), and what he can do. a>b: the clip a is called b here.
FOLK = """jester foe_rd_jester jester idle walk fan flip bauble hurt
butler foe_rd_butler butler idle walk throw serve hurt
maid foe_rd_maid maid idle walk sweep swat curtsy hurt
ballerina foe_rd_ballerina ballerina idle walk spin leap kick hurt
jackbox foe_rd_jackbox jackbox idle pop out snap
rat foe_rd_rat rat idle walk attack hurt
chair foe_rd_chair chair idle walk buck scrape gallop skid hurt death
shroom foe_rd_shroom shroom idle walk attack root hurt jump
gremlin foe_rd_gremlin gremlin idle walk attack bowl hurt
crow foe_rd_crow crow idle walk fly land hurt
bones foe_rd_bonesabre bonesabre idle walk slash lunge hurt death
wolf foe_rd_wolf wolf idle walk run howl shy jump
risen foe_rd_risen risen idle walk reel rush hurt sprawl
necromancer foe_rd_necromancer necromancer idle walk cast summon hurt
puppet foe_rd_marionette marionette idle walk kick jump land hurt
skull foe_rd_chatterskull chatterskull idle walk leap whirl
toad foe_rd_lashtoad lashtoad idle air land croak attack jump
velscour velscour_man velscour idle walk talk grand point stamp huff laugh sigh snap hop
warden boss_cloister cloister idleBare>idle walkBare>walk cleaveUp cleaveHold cleave cleaveStuck stamp stagger
ormolu folk_rival ormolu idle walk boast laugh ready swing fall sad still
stevie folk_town stevie idle walk laugh hug say""".split('\n')
PROPS = {'goose': ['goose'], 'goose.honk': ['goose_h'], 'crate': ['crate'], 'tomb': ['tomb'], 'mallet': ['mallet'], 'supper': ['supper'], 'hat': ['hat'], 'sword': ['sword']}
def atlas():
    A = json.load(open(VW + '/assets/art.json'))['atlases']; im = {}; out = {}
    def cut(a, f):
        v = A[a]; s = v['src']; q = v['frames'][f]
        if s not in im: im[s] = Image.open(VW + '/assets/' + s).convert('RGBA')
        return im[s].crop((q['x'], q['y'], q['x'] + q['w'], q['y'] + q['h'])), q['ox'], q['oy']
    for l in FOLK:
        who, a, kind, *cl = l.split(); K = (A[a].get('kinds') or A[a].get('who'))[kind]; out[who] = {}
        for c in cl: src, _, as_ = c.partition('>'); k = K[src]; f = k['frames']; d = k.get('dur') or 6; n = 2 if (who, src) == ('warden', 'walkBare') else 1; f = f[::n]; d = [x * n for x in d[::n]] if isinstance(d, list) else d * n; out[who][as_ or src] = ([d] * len(f) if isinstance(d, (int, float)) else d, [cut(a, x) for x in f], bool(k.get('loop')))
    P = A['sceneprops']
    for n, fs in PROPS.items(): who, _, c = n.partition('.'); names = [x for f in fs for x in P['frames'] if x == f or re.fullmatch(re.escape(f) + r'_\d+', x)]; out.setdefault(who, {})[c or 'idle'] = ([8] * len(names), [cut('sceneprops', x) for x in names], True)
    return out
def aces():                                                # painted, not dotted: cut out like paper, at half their size
    out = {}; A = sys.argv[4]
    for i, n in enumerate(('templar', 'reaver', 'shade', 'warlock', 'monk', 'ranger')): p = Image.open(f'{A}/hero{i}.png').convert('RGBA'); p = p.resize((p.width * 304 // p.height, 304), Image.LANCZOS); out[n] = {'idle': ([8], [(p, p.width // 2, 302)], True)}
    p = Image.open(A + '/joker_big.png').convert('RGBA').resize((214, 300), Image.LANCZOS); out['joker'] = {'idle': ([8], [(p, 107, 298)], True)}; T = {}
    for l in open(A + '/names.txt'): f = l.split(); T[f[1]] = f
    im = Image.open(A + '/board.png').convert('RGBA'); f = []
    for k in ('b_0_14', 'b_1_12', 'b_2_13', 'b_3_11', 'b_0_10', 'b_1_14', 'b_2_12', 'b_3_13'): x, y, w, h = map(int, T[k][2:6]); f.append((im.crop((x, y, x + w, y + h)).resize((w // 2, h // 2), Image.LANCZOS), w // 4, h // 4))
    out['card'] = {'idle': ([8] * len(f), f, True)}; return out
def specks():                                              # what flies about: small white shapes, coloured on stage
    A = {'star': '...#...|...#...|..###..|#######|..###..|...#...|...#...', 'heart': '.##.##.|#######|#######|.#####.|..###..|...#...', 'note': '...##.|...###|...#.#|...#..|.###..|####..|.##...', 'note2': '..#####|..#...#|..#...#|..#...#|.##..##|###.###|.#...#.', 'leaf': '...##..|..####.|.######|######.|.####..|..##...|.#.....', 'petal': '.###.|#####|#####|.###.|..#..',
        'feather': '......##|....####|...####.|..####..|.####...|.###....|##......|#.......', 'flake': '.#.|###|.#.', 'bone': '##....##|########|.######.|########|##....##', 'dot': '###|###|###'}; out = {}
    for n, g in A.items(): r = g.split('|'); p = Image.new('RGBA', (len(r[0]), len(r))); [p.putpixel((x, y), (255, 255, 255, 255)) for y, l in enumerate(r) for x, c in enumerate(l) if c == '#']; out[n] = ([8], [(p, p.width // 2, p.height // 2)], True)
    def disc(n, f): p = Image.new('RGBA', (n, n)); [p.putpixel((x, y), (255, 255, 255, int(255 * max(0, min(1, f((((x + .5 - n / 2) ** 2 + (y + .5 - n / 2) ** 2) ** .5) / (n / 2))))))) for y in range(n) for x in range(n)]; return ([8], [(p, n // 2, n // 2)], True)
    out['glow'] = disc(64, lambda r: (1 - r) ** 2 if r < 1 else 0); g = ['..###...', '.#####..', '#######.', '########', '########', '.#######', '..####..']; p = Image.new('RGBA', (8, 7)); [p.putpixel((x, y), (255, 255, 255, 200 if (x + y) % 2 or 1 < x < 6 and 1 < y < 5 else 130)) for y, l in enumerate(g) for x, c in enumerate(l) if c == '#']; out['smoke'] = ([8], [(p, 4, 3)], True); out['ring'] = disc(48, lambda r: 1 - abs(r - .86) * 9); return out
def main():
    cast = {}; s = straker(); LOOP = {'idle', 'run', 'walk', 'crouch', 'dance', 'lookup', 'win', 'sad', 'hold', 'climb', 'surf', 'coin', 'gem'}
    cast['straker'] = {k: ([e] * len(v), v, k in LOOP) for k, (e, v) in s.items()}
    for k, (e, v) in jamie().items(): who, _, c = k.partition('.') if k.split('.')[0] in ('penguin', 'crab', 'ducky', 'spring', 'coin', 'gem', 'pheart') else ('jamie', '', k); cast.setdefault(who, {})[c or 'idle'] = ([e] * len(v), v, k in LOOP or who in ('penguin', 'crab', 'ducky'))
    cast.update(atlas()); cast.update(aces()); cast['px'] = specks(); seen = {}; todo = []
    for who, cl in cast.items():
        for c, (d, f, lp) in cl.items():
            for i, (p, ox, oy) in enumerate(f):
                key = (p.size, p.tobytes()); bb = p.getbbox() or (0, 0, 1, 1)
                if key not in seen: seen[key] = [p.crop(bb), bb, None]; todo.append(key)
                f[i] = (key, ox - bb[0], oy - bb[1])
    todo.sort(key=lambda k: -seen[k][0].height); WID = 2048; sky = [(0, 0, WID)]                             # the outline of what lies there already: (x, y, how wide)
    for k in todo:
        w, h = seen[k][0].width + 1, seen[k][0].height + 1; best = None
        for i, (x, _, _) in enumerate(sky):
            if x + w > WID: break
            y = max(b for a, b, c in sky if a < x + w and a + c > x)
            if best is None or y < best[0]: best = (y, x)
        y, x = best; seen[k][2] = (x, y); new = []
        for a, b, c in sky:
            if a < x: new.append((a, b, min(c, x - a)))
            if a + c > x + w: new.append((max(a, x + w), b, a + c - max(a, x + w)))
        sky = sorted(new + [(x, y + h, w)])
    H = max(b for _, b, _ in sky); o = Image.new('RGBA', (WID, H)); [o.paste(v[0], v[2]) for v in seen.values()]; os.makedirs(OUT, exist_ok=True)
    if os.environ.get('WEIGH'):
        for who, cl in cast.items(): print(who, sum(seen[k][0].width * seen[k][0].height for _, f, _ in cl.values() for k, _, _ in f) // 1000, ' '.join(f'{c}:{sum(seen[k][0].width * seen[k][0].height for k, _, _ in f) // 1000}' for c, (_, f, _) in cl.items()))
    if H > 2048: sys.exit(f'{H} rows: more than an old Pi can take in one picture')
    o.save(OUT + '/cast.png', optimize=True); L = [f'{WID} {H}']
    for who, cl in cast.items():
        L.append(f'who {who} {6 if who in ("jamie", "penguin", "crab", "ducky", "spring", "coin", "gem", "pheart") else 1 if "idle" in cl and who in ("templar", "reaver", "shade", "warlock", "monk", "ranger", "joker", "card") else 4}')
        for c, (d, f, lp) in cl.items(): L.append(f'clip {c} {int(lp)}'); L += [f'{seen[k][2][0]} {seen[k][2][1]} {seen[k][0].width} {seen[k][0].height} {ox} {oy} {d[i % len(d)]}' for i, (k, ox, oy) in enumerate(f)]
    open(OUT + '/cast.txt', 'w').write('\n'.join(L) + '\n'); shutil.rmtree(W); print(f'the screensaver: {len(cast)} of a cast, {sum(len(c) for c in cast.values())} things they do, {len(todo)} pictures on {WID} x {H}, {os.path.getsize(OUT + "/cast.png") // 1024} KB')
main()
