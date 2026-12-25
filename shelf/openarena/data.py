# OpenArena's data for the console: "data.py <folder of the unpacked packages> <where the pack goes> <the game's two libraries and the engine ...>". Its nine paks laid over one another as the engine sees them, and of
# that what the arenas in its lists use: no demos, no films, no fighters in next to nothing (what is asked of them, others do). Pictures at most 512 a side, and as JPEG where nothing in them can be seen through.
import array, glob, io, os, re, struct, sys, wave, zipfile
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
deb, out, code = sys.argv[1], sys.argv[2], sys.argv[3:]
ORDER = 'pak0 pak1-maps pak2-players pak4-textures pak5-TA pak6-misc pak6-patch085 pak6-patch088 z_oacmp-volume1-v3'.split()
paks = {os.path.basename(f)[:-4]: f for f in glob.glob(deb + '/usr/share/games/openarena/baseoa/*.pk3')}; F = {}
for p in ORDER:
    z = zipfile.ZipFile(paks[p]); F |= {i.filename.lower().lstrip('/'): (z, i) for i in z.infolist() if not i.is_dir()}
def read(n): z, i = F[n]; return zipfile.ZipFile(z.filename).read(i)
AWAY = 'angelyss arachna ayumi neko sorceress hnt'.split()
INSTEAD = dict(ayumi='kyonshi', jenna='liz', angelyss='major', dark='assassin', murielle='merman', nekoyss='andriy', tanisha='beret', rai='gargoyle', arachna='cyber-garg', neko='sergei', sorceress='metalbot')
HAVE = 'sarge grism andriy sergei major kyonshi liz merman penguin tony beret headcrash morgan gargoyle broadklin cyber-garg assassin ghost skelebot metalbot grunt s_marine'.split()
NAMES = dict(oa_ctf2='Platform Hell', oacmpctf1='Uphill Battle', oacmpctf2='Turtles Forever', am_lavactfxl='Lava Arena XL (CTF)', oacmpdm5='The Other Side', oacmpdm6='Aimless Fury', oacmpdm7='Plan 9 From Outer Space', oacmpdm10='Under Destruction')      # (as they are called in the arenas themselves)
text = lambda n: read(n).decode('latin-1')
# ---- the arenas: those that are in the lists and that the machine's fighters know their way about
arenas = []
for t in (text('scripts/arenas.txt'), text('scripts/oacmpv1.arena')):
    for b in re.findall(r'\{(.*?)\}', re.sub(r'//.*', '', t), re.S):
        d = dict((k.lower(), v) for k, v in re.findall(r'(\w+)\s+"([^"]*)"', b)); m = d['map'].lower()
        if f'maps/{m}.bsp' not in F or f'maps/{m}.aas' not in F or m in (a['map'] for a in arenas): continue
        bots = []
        for w in d.get('bots', '').lower().split():
            w = INSTEAD.get(w, w)
            if w in bots or w not in HAVE: w = next(h for h in HAVE[len(arenas) % len(HAVE):] + HAVE if h not in bots)
            bots.append(w)
        d['longname'] = NAMES.get(m, d['longname'])
        d['map'] = m; d['bots'] = ' '.join(bots); arenas.append(d)
new = {'scripts/arenas.txt': '\n'.join('{\n' + '\n'.join(f'{k}\t"{v}"' for k, v in d.items()) + '\n}' for d in arenas) + '\n'}
new['scripts/bots.txt'] = '\n'.join('{' + b + '}' for b in re.findall(r'\{(.*?)\}', text('scripts/bots.txt'), re.S) if not re.search(r'model\s+"?(%s)\b' % '|'.join(AWAY), b)) + '\n'
# ---- what is used: the names of surfaces in each arena, in the models and in the programs, and what those are made of
SH = {}
for f in sorted(n for n in F if re.fullmatch(r'scripts/[^/]*\.shader', n)):
    t = re.sub(r'/\*.*?\*/', '', re.sub(r'//[^\n]*', '', text(f)), flags=re.S)
    for name, body in re.findall(r'([^\s{}]+)\s*\{((?:[^{}]|\{[^{}]*\})*)\}', t): SH.setdefault(name.lower().replace('\\', '/'), []).append(body)
noext = lambda n: re.sub(r'\.(tga|jpe?g|png|pcx)$', '', n)
PIC = {}
for n in F:
    if re.search(r'\.(tga|jpe?g|png)$', n): PIC.setdefault(noext(n), []).append(n)
want, done, sound = set(), set(), set()
def use(n):
    n = noext(n.lower().replace('\\', '/').strip('"'))
    if n in done: return
    done.add(n); want.update(PIC.get(n, []))
    for b in SH.get(n, []) + SH.get(n + '.tga', []):
        for w in re.findall(r'[\w./$*-]+/[\w./-]+', b): use(w)
        for w in re.findall(r'skyparms\s+(\S+)', b, re.I): [use(f'{w}_{s}') for s in ('rt', 'lf', 'ft', 'bk', 'up', 'dn')]
keep = set()
for a in arenas:
    m = a['map']; b = read(f'maps/{m}.bsp'); keep |= {f'maps/{m}.bsp', f'maps/{m}.aas'}; lump = lambda i: struct.unpack_from('<ii', b, 8 + 8 * i); o, l = lump(1); [use(b[x:x + 64].split(b'\0')[0].decode('latin-1')) for x in range(o, o + l, 72)]
    o, l = lump(12); [use(b[x:x + 64].split(b'\0')[0].decode('latin-1')) for x in range(o, o + l, 72)]; o, l = lump(0); ents = b[o:o + l].decode('latin-1').lower()
    for w in re.findall(r'"([^"\s]*/[^"\s]*)"', ents): use(w); sound.add(w); sound.add(w + '.wav')
    for w in re.findall(r'"(?:music|noise)"\s+"([^"]*)"', ents): sound.update(w.split())
    levelshot = PIC.get('levelshots/' + m, []); want.update(levelshot); a['shot'] = bool(levelshot)
for n in F:
    if n.endswith('.md3') and not any(f'players/{x}/' in n for x in AWAY): [use(x.decode('latin-1')) for x in re.findall(rb'[\w./ -]+/[\w./ -]+', read(n))]
for c in code: [use(x.decode('latin-1')) for x in re.findall(rb'[A-Za-z0-9_./-]+/[A-Za-z0-9_./-]+', open(c, 'rb').read())]
[use(n) for n in SH if not n.startswith('textures/') and not any(f'players/{x}/' in n for x in AWAY)]
drop = lambda n: any(f'/{x}/' in n for x in AWAY) or re.search(r'\.(map|ase|obj|psp|pspimage|c\.bak)$', n)
for n in F:
    top = n.split('/')[0]
    if drop(n) or top in ('demos', 'video', 'sources', 'vm', 'glsl') or '/' not in n: continue
    if top in ('textures', 'env', 'levelshots'): ok = n in want
    elif top == 'maps': ok = n in keep
    elif top == 'music': ok = n in sound or any(re.sub(r'\.\w+$', '', x) == re.sub(r'\.\w+$', '', n) for x in sound) or 'music/' + n.split('/')[1] in ' '.join(new.values())
    elif top == 'scripts': ok = n.endswith('.shader') or n in ('scripts/arenas.txt', 'scripts/bots.txt')
    else: ok = top in ('models', 'sound', 'gfx', 'menu', 'icons', 'sprites', 'botfiles')
    if ok: keep.add(n)
keep |= {n for n in new}; keep -= {'scripts/oacmpv1.arena'}
def sound22(b):                           # a sound of 44 100 a second or more at half of that, which is what the engine plays at
    try: w = wave.open(io.BytesIO(b)); c, bits, r, n = w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes(); d = w.readframes(n)
    except Exception: return b
    if bits != 2 or r < 44100 or n < 64: return b
    a = array.array('h', d[:len(d) // (2 * c) * 2 * c]); k = len(a) // c // 2; one = [a[i::c] for i in range(c)]; o = array.array('h', bytes(k * c * 2))
    for i, ch in enumerate(one):
        f = Image.frombytes('F', (len(ch), 1), array.array('f', ch).tobytes()).resize((k, 1), Image.LANCZOS); g = array.array('f'); g.frombytes(f.tobytes()); o[i::c] = array.array('h', [-32768 if x < -32768 else 32767 if x > 32767 else int(x) for x in g])
    q = io.BytesIO(); w = wave.open(q, 'wb'); w.setnchannels(c); w.setsampwidth(2); w.setframerate(r // 2); w.writeframes(o.tobytes()); w.close(); return q.getvalue()
def one(n):                               # a file as it goes into the pack: its name there and what is in it
    if n in new: return n, new[n].encode('latin-1')
    b = read(n)
    if n.endswith('.wav'): return n, sound22(b)
    if not re.search(r'\.(tga|jpe?g|png)$', n): return n, b
    try: im = Image.open(io.BytesIO(b)); im.load()
    except Exception as e: print('as it is:', n, e); return n, b
    w, h = im.size; k = min(1, 512 / max(w, h)); see = im.mode in ('RGBA', 'LA') and im.getchannel('A').getextrema()[0] < 255
    if n.endswith(('.jpg', '.jpeg')) and k == 1: return n, b
    im = im.convert('RGBA' if see else 'RGB')
    if k < 1: im = im.resize((max(1, round(w * k)), max(1, round(h * k))), Image.LANCZOS)
    o = io.BytesIO()
    if see: im.save(o, 'TGA', compression='tga_rle'); return n, o.getvalue()
    if max(im.size) <= 64: im.save(o, 'TGA', compression='tga_rle'); return n, o.getvalue()
    im.save(o, 'JPEG', quality=88, subsampling=0 if max(im.size) < 256 else 2); return noext(n) + '.jpg', o.getvalue()
with ThreadPoolExecutor(os.cpu_count()) as ex: done_ = list(ex.map(one, sorted(keep)))
names = {}
for n, b in done_: names[n] = b
os.makedirs(os.path.dirname(out), exist_ok=True)
with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for n in sorted(names): z.writestr(zipfile.ZipInfo(n, (2026, 1, 1, 0, 0, 0)), names[n], zipfile.ZIP_STORED if n.endswith(('.jpg', '.ogg')) else zipfile.ZIP_DEFLATED)
tops = {}
for i in zipfile.ZipFile(out).infolist(): tops[i.filename.split('/')[0]] = tops.get(i.filename.split('/')[0], 0) + i.compress_size
print(len(arenas), 'arenas,', len(names), 'files,', os.path.getsize(out) >> 20, 'MB:', {k: round(v / 1e6, 1) for k, v in tops.items()}); print('no picture of:', [a['map'] for a in arenas if not a['shot']])
