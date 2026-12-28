#!/usr/bin/env python3
"""tools/show_guests.py <where the sheets are kept> <out folder>: the guests of the screensaver (src/ui/show.c), out of Secret Handshake Z and Velscour. Nothing of them is in this repository.
Only the sheets that are needed are fetched, from the commits shelf/shz/build.sh and shelf/velscour/build.sh name. cast4 and cast5 are Secret Handshake Z's, cast6 to cast10 Velscour's, as tools/show_pack.py lays them.
Secret Handshake Z's sheets hold no colours, only which ramp of its palette and how light; they are coloured here as its src/art/atlas.js does it, and its people put together out of layers as its src/art/hero.js does."""
import json, os, re, sys, time, urllib.request
from concurrent.futures import ThreadPoolExecutor
import show_pack
from PIL import Image, ImageEnhance
AT, OUT = sys.argv[1:3]; ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def commit(game): return re.search(r'\b[0-9a-f]{40}\b', open(f'{ROOT}/shelf/{game}/build.sh').read())[0]
def file(game, path):                                      # (kept under its commit: another commit fetches anew)
    c = commit(game); to = f'{AT}/{game}-{c[:12]}/{path}'
    for go in range(5):
        if os.path.exists(to): return to
        try: d = urllib.request.urlopen(f'https://raw.githubusercontent.com/Agilancer/{game}/{c}/{path}', timeout=60).read()
        except OSError as e:
            if go == 4 or getattr(e, 'code', 0) == 404: sys.exit(f'{game}/{path}: {e}')
            time.sleep(2 << go); continue
        os.makedirs(os.path.dirname(to), exist_ok=True); open(to + '.new', 'wb').write(d); os.replace(to + '.new', to)
    return to
def ahead(game, paths): list(ThreadPoolExecutor(8).map(lambda p: file(game, p), paths))

# ---- Secret Handshake Z ----
def ramps():                                               # its palette: seven steps between a few colours, through OKLab
    def lin(v): return v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4
    def gam(v): return round(255 * max(0, min(1, v * 12.92 if v <= .0031308 else 1.055 * v ** (1 / 2.4) - .055)))
    def lab(h):
        r, g, b = (lin(int(h[i:i + 2], 16) / 255) for i in (0, 2, 4)); l = (.4122214708 * r + .5363325363 * g + .0514459929 * b) ** (1 / 3); m = (.2119034982 * r + .6806995451 * g + .1073969566 * b) ** (1 / 3); s = (.0883024619 * r + .2817188376 * g + .6299787005 * b) ** (1 / 3)
        return .2104542553 * l + .793617785 * m - .0040720468 * s, 1.9779984951 * l - 2.428592205 * m + .4505937099 * s, .0259040371 * l + .7827717662 * m - .808675766 * s
    def rgb(L, a, b): l = (L + .3963377774 * a + .2158037573 * b) ** 3; m = (L - .1055613458 * a - .0638541728 * b) ** 3; s = (L - .0894841775 * a - 1.291485548 * b) ** 3; return gam(4.0767416621 * l - 3.3077115913 * m + .2309699292 * s), gam(-1.2684380046 * l + 2.6097574011 * m - .3413193965 * s), gam(-.0041960863 * l - .7034186147 * m + 1.707614701 * s), 255
    out = {}
    for n, h in re.findall(r"(\w+): R\(([^)]*)\)", open(file('shz', 'src/core/palette.js')).read()):
        L = [lab(x) for x in re.findall(r"'(\w+)'", h)]; e = len(L) - 1; out[n] = []
        for i in range(7): t = i / 6 * e; k = min(e - 1, int(t)); out[n].append(rgb(*(L[k][j] + (L[k + 1][j] - L[k][j]) * (t - k) for j in range(3))))
    return out
def looks():                                               # who wears what: the game's own words, read as they stand
    s = open(file('shz', 'src/data/npcs.js')).read(); h = open(file('shz', 'src/art/hero.js')).read(); out = {}
    w = lambda k, R, T=None, G=None: {'k': k, 'R': R, 'T': T, 'G': G}
    def L(skin, hair, hairC, eye, mood, o): return {'skin': skin, 'hair': hair, 'hairC': hairC, 'eye': eye, 'mood': mood, 'legs': w('jeans', 'denim', 'leather'), 'feet': w('boot', 'leather', 'char'), **o}
    def read(t):
        if re.search(r'__|[^\w\s\'",:{}()-]', t): sys.exit('what is this? ' + t[:90])
        return eval(re.sub(r'(\w+):', r'"\1":', t).replace('null', 'None'), {'__builtins__': {}}, {'L': L, 'w': w, 'W_': w})
    for n, t in re.findall(r"^  (\w+): \{ n: .*?look: (L\(.*?\}\)), says:", s, re.M): out[n] = read(t)
    for n, t in re.findall(r"^  (\w+): (\{ skin: .*\}),$", h, re.M): out[n] = read(t)
    return out, dict(re.findall(r"(\w+):[^:,`]+:(full|under|none)\b", re.search(r'HELMS = L\(.(.*?).\);', h)[1]))
PACK, RAMP = {}, None
def pack(n):
    if n not in PACK: j = json.load(open(file('shz', f'assets/{n}.json'))); p = Image.open(file('shz', f'assets/{n}.png')).convert('RGBA'); PACK[n] = (j['kinds'], j['ramps'], p)
    return PACK[n]
def frames(p, kind, v=0, view=0):
    K = pack(p)[0][kind]; F = K['frames']; o = (v * len(K['views']) + view) * K['n']; return K, lambda i: F[(o + i) * 6:(o + i) * 6 + 6]
def shz(p, kind, fill=None, v=0, clips=None):              # {clip: how many pictures of it to keep, or which}
    K, at = frames(p, kind, v); names, pic = pack(p)[1:]; c_ = {**K['look'], **(fill or {})}; lut = [RAMP.get(c_.get(r, 'concrete') if r[0] == '$' else r, RAMP['concrete']) for r in names]; out = {}
    for c, q in (clips or {c: None for c in K['clips']}).items():
        src, a, n = (c, *K['clips'][c]) if c in K['clips'] else (0, 0, 0)
        if isinstance(q, tuple): src, q = q; a, n = K['clips'][src]
        w = q if isinstance(q, list) else range(n) if not q else [i * n // q for i in range(q)]; f = []
        for i in w:
            x, y, ww, hh, ox, oy = at(a + i); g = pic.crop((x, y, x + ww, y + hh)); g.putdata([lut[r][min(6, s & 7)] if al else (0, 0, 0, 0) for r, s, b, al in g.getdata()]); f.append((g, -ox, -oy))
        d = 6 * n // len(w) if n else 6; out[c] = ([{'walk': d, 'atk': d, 'cast': d}.get(c, 9)], f, c in ('walk', 'idle', 'run', 'fly'))
    return out
AROUND = ((1, 0, 3), (-1, 0, 2), (0, 1, 2), (0, -1, 3)); N, O = 220, 110
def dress(k, hats):                                        # one of its people, out of layers (hero.js: layersOf, composeFrame)
    layers = []; helm = k.get('helm'); left = hats.get(helm['k']) if helm else None
    def fill(g, a='gun', b='steel', **o): return {'$a': g['R'] or a, '$b': g.get('T') or b, '$glow': g.get('G') or 'cyan', '$skin': k['skin'], '$hair': k['hairC'], '$eye': k['eye'], **o}
    def add(kind, v, f, bias): layers.append((kind, v, f, bias, len(layers) + 1))
    add('h_body', k['mood'], {'$skin': k['skin'], '$eye': k['eye'], '$hair': k['hairC']}, 0)
    for s, a, b, z in (('cape', 'crimson', 'sun', 0), ('back', 'leather', 'tan', 0), ('legs', 'denim', 'leather', 1), ('feet', 'leather', 'char', 2), ('chest', 'teal', 'cream', 2), ('arms', 'leather', 'steel', 3)):
        if k.get(s): add(f'h_{s}_' + k[s]['k'], 0, fill(k[s], a, b), z)
    if k['hair'] != 'none' and left != 'none': add('h_hair_' + k['hair'], int(left == 'under'), {'$hair': k['hairC'], '$b': k.get('tie') or (k.get('chest') or {}).get('T') or 'crimson', '$skin': k['skin']}, 1)
    if k.get('face'): add('h_face_' + k['face']['k'], 0, {**fill(k['face']), '$a': k['face']['R'] or k['hairC']}, 3)
    if helm: add('h_helm_' + helm['k'], 0, fill(helm, 'crimson', 'cream'), 3)
    kinds, names, pic = pack('heroes'); px = pic.load(); LY = []
    for kind, v, f, bias, me in layers:
        if kind in kinds: K, at = frames('heroes', kind, v % kinds[kind]['variants']); c_ = {**K['look'], **f}; LY.append((at, [c_.get(r, 'concrete') if r[0] == '$' else r for r in names], bias, me))
    def frame(i):
        L = [(at(i), lut, bias, me) for at, lut, bias, me in LY]; L = [l for l in L if l[0][2] > 1 or l[0][3] > 1]; x0 = min(l[0][4] for l in L) - 1; y0 = min(l[0][5] for l in L) - 1; w = max(l[0][4] + l[0][2] for l in L) + 1 - x0; h = max(l[0][5] + l[0][3] for l in L) + 1 - y0; G = {}
        for (sx, sy, sw, sh, ox, oy), lut, bias, me in L:
            for b in range(sh):
                for a in range(sw):
                    r, s, z, al = px[sx + a, sy + b]
                    if al and (q := (a + ox - x0, b + oy - y0)) and (q not in G or z + bias >= G[q][3]): G[q] = (me, lut[r], s & 7, z + bias)
        def over(g, q, d): return q and q[0] != g[0] and q[0] != 1 and q[3] - g[3] > d
        out = Image.new('RGBA', (w, h)); o = out.load()
        for (x, y), g in G.items():
            m = max([c for a, b, c in AROUND if over(g, G.get((x + a, y + b)), 2)], default=0)
            if not m and (over(g, G.get((x, y - 2)), 3) or over(g, G.get((x - 1, y - 2)), 3)): m = 1
            o[x, y] = RAMP.get(g[1], RAMP['concrete'])[min(6, max(0, g[2] - m))]
        for y in range(h):
            for x in range(w):
                if (x, y) in G: continue
                dn, rt, lf, up = G.get((x, y + 1)), G.get((x + 1, y)), G.get((x - 1, y)), G.get((x, y - 1))
                if dn or rt or lf or up: o[x, y] = RAMP.get((dn or rt)[1], RAMP['concrete'])[0] if (dn or rt) and not up and not lf else RAMP['ink'][0]
        return out, -x0, -y0
    C = kinds['h_body']['clips']; made = {}
    def of(c, w=None): return [made.setdefault(C[c][0] + i, None) or made.__setitem__(C[c][0] + i, frame(C[c][0] + i)) or made[C[c][0] + i] for i in (w or range(C[c][1]))]
    idle = of('idle'); return {'idle': ([11] * 12 + [8] + [11] * 3, idle * 3 + of('blink') + idle[1:], True), 'run': ([5], of('run'), True), 'walk': ([8], of('run'), True), 'cheer': ([9], of('cheer') * 3, False), 'shake': ([9], of('hi') * 3, False), 'fist': ([9], of('fwd') * 3, False), 'low': ([9], of('low') * 3, False), 'sit': ([60], of('sit'), True), 'death': ([60], of('down'), False)}
def handshake():
    ahead('shz', ['src/core/palette.js', 'src/data/npcs.js', 'src/art/hero.js', *(f'assets/{n}.{e}' for n in ('heroes', 'dead', 'velscour', 'bosses', 'pets', 'town', 'towers') for e in ('png', 'json'))])
    global RAMP; RAMP = ramps(); wear, hats = looks(); cast = {}
    for n in 'soldier engineer ninja sniper garrick lily zafir wren fortunato malakor mira edric tobin bess gorm finn rowena nan'.split(): cast[n] = dress(wear[n], hats)
    dead = {'idle': ('walk', [0, 1, 0, 7]), 'walk': None, 'atk': None}
    for n, kind, v, f in (('neighbour', 'shambler', 0, {}), ('kevin', 'shambler', 2, {'$skin': 'rotBlue'}), ('doreen', 'shambler', 4, {'$skin': 'rotOlive'}), ('jogger', 'runner', 0, {}), ('tourist', 'bloater', 0, {}), ('docker', 'brute', 0, {}), ('halfman', 'crawler', 0, {}), ('spitter', 'spitter', 0, {}), ('screamer', 'screamer', 0, {}), ('hollow', 'hollow', 0, {}), ('hound', 'hound', 0, {}), ('grip', 'grip', 0, {})): cast[n] = shz('dead', kind, f, v, dead)
    firm = {'idle': ('walk', [0]), 'walk': None, 'atk': None}
    for n in 'riot trooper drone exorcist heavy psyop stitcher'.split(): cast[n] = shz('velscour', n, None, 0, dead if n in ('drone', 'psyop') else firm)
    for n in 'landlord hoa manager biggrip colonel choir vtitan velscour'.split(): cast['mister' if n == 'velscour' else 'karen' if n == 'hoa' else n] = shz('bosses', n, None, 0, {'idle': ('walk', [0]), 'walk': 4, 'atk': 4, 'cast': 4})
    for n in 'mutt cat bot slime ghost shakey hedgehog bat goblin tortoise'.split(): cast[{'mutt': 'biscuit', 'cat': 'kitty', 'slime': 'blob', 'ghost': 'boo', 'bat': 'batty', 'bot': 'robot'}.get(n, n)] = shz('pets', 'pet_' + n)
    cast['campfire'] = shz('town', 'campfire'); cast['foodtruck'] = shz('town', 'foodtruck', None, 0, {'idle': [0]}); cast['scooter'] = shz('town', 'scooter'); cast['lamp'] = shz('town', 'lampneon', None, 0, {'idle': [0]}); cast['tankbot'] = shz('towers', 'tankbot', None, 0, {'idle': ('walk', [0]), 'walk': None, 'atk': None})
    for c in cast.values():
        if 'atk' in c: c['atk'] = (c['atk'][0], c['atk'][1], False)
    show_pack.parts(cast, lambda who, c: 4 if 'cast' in c else 3.5 if who == 'foodtruck' else 5, OUT, {'neighbour': 'cast5', 'biscuit': 'cast4'}, 'cast4')

# ---- Velscour ----
S = 'assets/sprites/'
def webp(p):                                               # (painted for a dungeon seen from above, with its own lamps: on a stage before a night sky it wants more light)
    p = Image.open(file('velscour', S + p)).convert('RGBA'); a = p.getchannel('A'); p = ImageEnhance.Brightness(p.convert('RGB')).enhance(1.28); p.putalpha(a); return p
def less(p, k): return p.resize((max(1, round(p.width * k)), max(1, round(p.height * k))), Image.LANCZOS) if k != 1 else p
def clean(p):                                               # (a slime's sheet has crumbs of its neighbours at the edges: thin strips with nothing between them and the slime)
    b = p.getbbox(); a = p.getchannel('A'); rows = [y for y in range(b[1], b[3]) if a.crop((0, y, p.width, y + 1)).getextrema()[1] > 24] if b else []
    while rows:
        i = next((i for i in range(1, len(rows)) if rows[i] > rows[i - 1] + 1), 0)
        if not i or i > 7: break
        p.paste((0, 0, 0, 0), (0, 0, p.width, rows[i])); rows = rows[i:]
    return p
def velscour():
    cast = {}; ahead('velscour', [S + p for p in '''npc/homunculus.json npc/homunculus.webp pets/catalog.json enemies/enemies.json slimes/slimes.json enemies/castle_creatures_1.webp enemies/castle_creatures_2.webp enemies/castle_bosses.webp'''.split()])
    HEROES = (('sorcerer', 'arcane_sorcerer'), ('barbarian', 'barbarian'), ('bard', 'bard'), ('boomerang', 'boomerang_knight'), ('carrion', 'carrion_witch'), ('deathknight', 'death_knight'), ('dragonknight', 'dragon_knight'), ('dragoon', 'dragoon'), ('gunner', 'gunner'), ('lancer', 'lancer'), ('friarfist', 'monk'), ('nightblade', 'ninja'), ('paladin', 'paladin'), ('huntress', 'ranger'), ('rogue', 'rogue'), ('slimelord', 'slime_lord'), ('totem', 'totem_master'), ('wizard', 'wizard')); ahead('velscour', [f'{S}classes/{f}.webp' for _, f in HEROES])
    for n, f in HEROES:
        p = webp(f'classes/{f}.webp'); p = less(p.crop(p.getbbox()), .6); cast[n] = {'idle': ([60], [(p, p.width // 2, p.height - 2)], True)}
    pose = 'idle angry scared point death - love cheer attack happy'.split()
    FOLK = (('greener', '00_greener_spooky_goofy_a'), ('bastian', '08_knight_rusted_bulwark'), ('king', '18_king'), ('queen', '19_queen'), ('ottilie', '31_traveling_merchant_fabric'), ('bramble', '33_witch'), ('zebulon', '34_wizard_purple'), ('cael', '41_friar'), ('tabby', 'cat_02_tabby'), ('terrier', 'dog_01_small_terrier'), ('rabbit', 'rabbit_01'), ('buck', 'deer_buck_01')); ahead('velscour', [f'{S}people/{f}.webp' for _, f in FOLK])
    for n, f in FOLK:
        p = webp(f'people/{f}.webp'); cast[n] = {c: ([40 if c != 'idle' else 60], [(less(p.crop((i * 256, 0, i * 256 + 256, 200)), .85), 109, 165)], c == 'idle') for i, c in enumerate(pose) if c != '-'}; cast[n]['hurt'] = ([40], list(cast[n]['scared'][1]), False)
    j = json.load(open(file('velscour', S + 'npc/homunculus.json'))); p = webp('npc/homunculus.webp'); w, h = j['cell']; cast['homunculus'] = {('idle' if c == 'confident' else c): ([50], [(less(p.crop((j['poses'][c] * w, 0, j['poses'][c] * w + w, h)), .62), round(w * .31), round(j['stand'] * .62))], c == 'confident') for c in 'confident surprised thoughtful sleepy suspicious overjoyed annoyed alarmed defiant winking mournful humble'.split()}
    J = json.load(open(file('velscour', S + 'pets/catalog.json'))); sheets = {}
    for n in 'skeleton gravedigger wraith ghoul mech voidspawn bear direwolf whelp raven icegolem cauldron drum scarecrow'.split():
        q = J[n]; p = sheets.setdefault(q['sheet'], None) or sheets.__setitem__(q['sheet'], webp(f"pets/{q['sheet']}.webp")) or sheets[q['sheet']]; w, h, s = q['cellW'], q['cellH'], q['states']; c = {}
        for a, k, d, lp in (('idle', 'idle', 14, 1), ('walk', 'walk', 9, 1), ('walk', 'fly', 7, 1), ('attack', 'attack', 16, 0), ('cheer', 'cheer', 45, 0), ('cheer', 'happy', 45, 0), ('scared', 'scared', 45, 0), ('hurt', 'scared', 45, 0), ('rise', 'summoned', 12, 0), ('active', 'active', 45, 0), ('death', 'dead', 60, 0)):
            if k in s and (k != 'summoned' or q['kind'] == 'humanoid' or n in ('icegolem', 'mech')): c[a] = ([d], [(p.crop((i * w, q['row'] * h, i * w + w, q['row'] * h + h)), w // 2, q['floor']) for i in s[k]], bool(lp))
        cast[{'raven': 'corvid', 'whelp': 'whelp'}.get(n, n)] = c
    E = json.load(open(file('velscour', S + 'enemies/enemies.json')))
    for sheet, who in (('castle/creatures_1', {0: 'portcullis', 1: 'harpy', 3: 'leech', 5: 'chainhound', 6: 'gargoyle', 8: 'revenant', 9: 'graterat', 11: 'keyring', 12: 'tallow', 13: 'cagemimic', 14: 'ogre', 15: 'jailor', 18: 'lockjaw', 19: 'gaoler', 20: 'censer', 21: 'choirmoth', 23: 'belltongue', 24: 'votive'}), ('castle/creatures_2', {5: 'anvilback', 9: 'tongs', 10: 'bellows', 11: 'hermit', 12: 'roach', 13: 'sootsmith', 16: 'pantry', 18: 'silverware', 21: 'banquet', 22: 'crownhound', 23: 'dueller', 24: 'mirror'}), ('castle/bosses', {0: 'castellan', 1: 'matron', 2: 'lastbell', 3: 'seraph', 4: 'regent', 6: 'below'})):
        p = webp('enemies/' + E[sheet]['file'])
        for i, n in who.items(): q = E[sheet]['cells'][i]; g = less(p.crop((q['x'], q['y'], q['x'] + q['w'], q['y'] + q['h'])), .76); cast[n] = {'idle': ([60], [(g, round(q['fx'] * .76), g.height - 1)], True)}
    J = json.load(open(file('velscour', S + 'slimes/slimes.json')))
    SLIMES = (('cupcake', 'cupcake'), ('pirate', 'pirate'), ('fool', 'jester'), ('goldie', 'gold'), ('ninjaslime', 'ninja'), ('popidol', 'pop_idol'), ('pharaoh', 'sand_pharaoh'), ('sprout', 'forest'), ('ember', 'ember'), ('duellist', 'rose_duelist'), ('oracle', 'lunar_oracle'), ('venom', 'venom')); ahead('velscour', [f'{S}slimes/{f}.webp' for _, f in SLIMES])
    for n, f in SLIMES:
        q = J[f]; p = webp(f'slimes/{f}.webp'); w, h = q['cw'], q['ch']; c = {}
        for r, (a, k) in enumerate(zip(q['rows'], q['n'])):
            if a in ('idle', 'walk', 'jump', 'attack', 'squish', 'hurt', 'die'): g = [clean(p.crop((i * w, r * h, i * w + w, r * h + h))) for i in range(k if a != 'attack' or q['src'] != 'card' else 3)]; g = [x.transpose(Image.FLIP_LEFT_RIGHT) for x in g] if q['face'] == 'L' else g; c['death' if a == 'die' else a] = ([10 if a in ('idle', 'walk') else 7], [(x, w - q['ax'] if q['face'] == 'L' else q['ax'], q['ay']) for x in g], a in ('idle', 'walk'))
        cast[n] = c
    show_pack.parts(cast, lambda who, c: 1.95 if 'love' in c or 'thoughtful' in c or len(c) == 1 else 3 if 'jump' in c else 2, OUT, {'greener': 'cast7', 'skeleton': 'cast8', 'portcullis': 'cast9', 'cupcake': 'cast10'}, 'cast6')
if __name__ == '__main__': handshake(); velscour()
