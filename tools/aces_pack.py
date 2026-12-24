#!/usr/bin/env python3
"""Aces of the Hollow's own pictures, sounds, music and lettering, made ready for the console's version of it (games/aces):
every card at the size it is shown at 1080p, all that is small on a few sheets, each creature cropped to itself.
   python3 tools/aces_pack.py <an aces checkout> <out folder>
Nothing it makes is kept in this repository; image/build.sh runs it on the commit named in games/aces/SOURCE."""
import json, os, re, shutil, subprocess, sys
from PIL import Image, ImageChops, ImageDraw
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.svgLib.path import parse_path
A, O = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2]); H = os.path.dirname(os.path.abspath(__file__)); S = A + '/assets/'
shutil.rmtree(O, ignore_errors=True); os.makedirs(O + '/foe'); os.makedirs(O + '/fonts'); os.makedirs(O + '/music'); names = []
def pic(f): return Image.open(S + f).convert('RGBA')
def size(i, w, h):                                                # smaller, without a dark or a light seam at a see-through edge
    r, g, b, a = i.split(); p = Image.merge('RGBA', [ImageChops.multiply(c, a) for c in (r, g, b)] + [a]).resize((w, h), Image.LANCZOS); o = p.load()
    if a.getextrema() == (255, 255): return p
    for y in range(h):
        for x in range(w):
            q = o[x, y]
            if 0 < q[3] < 255: o[x, y] = tuple(min(255, c * 255 // q[3]) for c in q[:3]) + (q[3],)
    return p
def big(i, k): return i.resize((i.width * k, i.height * k), Image.NEAREST)
def sheet(name, w, h, items, gap=4):                              # rows, the tallest first; the edge of each is drawn out into the gap, for the smaller sizes the card makes
    s = Image.new('RGBA', (w, h)); x = y = gap; row = 0
    for n, i in sorted(items, key=lambda t: (-t[1].height, -t[1].width, t[0])):
        if x + i.width + gap > w: x, y, row = gap, y + row + gap * 2, 0
        if y + i.height + gap > h: raise SystemExit(f'{name} is full at {n}')
        if i.getextrema()[3][0] > 200:
            for d in range(gap, 0, -1):
                for dx, dy in ((-d, 0), (d, 0), (0, -d), (0, d)): s.paste(i, (x + dx, y + dy))
        s.paste(i, (x, y)); names.append(f'{name} {n} {x} {y} {i.width} {i.height}'); x += i.width + gap * 2; row = max(row, i.height)
    s.save(f'{O}/{name}.png', optimize=False, compress_level=6); print(f'{name}: {len(items)} pieces, {y + row} of {h} rows')

SUIT, RANK = ('blades', 'embers', 'tides', 'graves'), {11: 'j', 12: 'q', 13: 'k', 14: 'a'}
keys = [(f'{s}_{r}', f'{SUIT[s]}_{RANK.get(r, r)}') for s in range(4) for r in range(2, 15)] + [('big', 'joker_big'), ('little', 'joker_little')]
sheet('board', 2048, 1024, [('b_' + k, size(pic(f'cards/board/{f}.webp'), 150, 167)) for k, f in keys])
sheet('hand', 2048, 2048, [('h_' + k, size(pic(f'cards/{f}.webp'), 200, 280)) for k, f in keys + [('back', 'back')]])
for n in ('blades_a', 'embers_a', 'tides_a', 'graves_a', 'joker_big', 'back'): pic(f'cards/{n}.webp').save(f'{O}/{n}.png')

# the small things: the frames and plates of its panels, goods, blades, skills, what stands in a camp or a shop
ui = [(n, pic(f'ui/hb/{n}.webp')) for n in ('frame', 'frame_grand', 'frame_plain', 'plate', 'plate_on', 'plate_red', 'slot', 'slot_on', 'boss', 'boss_on', 'ring', 'rule', 'stud', 'barframe', 'paper')]
ui += [('gold', size(pic('ui/kit/icons/gold.webp'), 96, 96)), ('potion', big(pic('ui/potion_red.png'), 2))]
ui += [('slot_' + n, size(pic(f'ui/kit/icons/slot_{k}.webp'), 112, 112)) for n, k in (('weapon', 'main'), ('armour', 'chest'), ('charm', 'neck'))]
data = subprocess.run(['node', '--input-type=module', '-e', "import { pathToFileURL as p } from 'node:url'; const D = await import(p(process.argv[1] + '/src/data.js')); console.log(JSON.stringify({ items: D.ITEMS, classes: Object.entries(D.CLASSES).map(([k, c]) => [k, c.icon]) }));", A], check=True, capture_output=True, text=True).stdout; data = json.loads(data)
for k, it in enumerate(data['items']):
    if it.get('held'): s, w, h, x, y = it['held']; i = pic(f'sprites/held/{s}.webp'); f = i.width / w; ui.append((f'it{k}', big(i.crop([round(v * f) for v in (x, y, x + 48, y + 48)]), 2)))
    elif it.get('good'): ui.append((f'it{k}', size(pic(f"ui/kit/goods/{it['good']}.webp"), 112, 112)))
for k, (c, (cx, cy)) in enumerate(data['classes']): ui.append((f'sk{k}', pic(f'ui/skills/{c}_skills.png').crop((cx * 64, cy * 64, cx * 64 + 64, cy * 64 + 64)).resize((112, 112), Image.LANCZOS)))
ch = pic('props/chests.webp'); ui += [(n, ch.crop((x, y, x + w, y + h))) for n, x, y, w, h in (('chest_rare_open', 0, 0, 128, 136), ('chest_open', 130, 0, 114, 126), ('chest_rare', 246, 0, 109, 112), ('chest', 357, 0, 109, 106))]
pd = pic('props/pedlar.webp'); ui += [(f'pedlar{k}', (lambda f: big(f.crop(f.getbbox()), 2))(pd.crop((k * 256, 0, k * 256 + 256, 192)))) for k in range(3)]
for s in range(4):                                                # a suit's mark, off a card's own corner: white, to be tinted
    c = pic(f'cards/board/{SUIT[s]}_7.webp').crop((122, 6, 176, 60)).convert('L'); lo, hi = c.getextrema(); a = c.point(lambda v: max(0, min(255, round((hi - 6 - v) * 255 / (hi - 6 - lo - 20))))); a = a.crop(a.getbbox()); m = Image.new('RGBA', a.size, (255, 255, 255, 0)); m.putalpha(a); w = Image.new('RGBA', (56, 56), (255, 255, 255, 0)); m = m.resize((round(a.width * 48 / a.height), 48), Image.LANCZOS); w.paste(m, ((56 - m.width) // 2, 4)); ui.append((f'suit{s}', w))
def drawn(sym):                                                     # one of the page's own line icons, white, to be tinted
    d = re.search(r' d="([^"]+)"', sym)[1]; odd = 'evenodd' in sym; pen = DecomposingRecordingPen({}); parse_path(d, pen); K = 32; out = Image.new('L', (24 * K, 24 * K)); path = []
    def ink():
        nonlocal out, path
        if len(path) > 2: m = Image.new('L', out.size); ImageDraw.Draw(m).polygon([(x * K, y * K) for x, y in path], fill=255); out = ImageChops.difference(out, m) if odd else ImageChops.lighter(out, m)
        path = []
    for op, a in pen.value:
        if op == 'moveTo': ink(); path = [a[0]]
        elif op == 'lineTo': path.append(a[0])
        elif op in ('curveTo', 'qCurveTo'):
            p0 = path[-1]; c = [p0, *a]; n = len(c) - 1
            for k in range(1, 17):
                t = k / 16; q = list(c)
                while len(q) > 1: q = [((1 - t) * u[0] + t * v[0], (1 - t) * u[1] + t * v[1]) for u, v in zip(q, q[1:])]
                path.append(q[0])
    ink(); i = Image.new('RGBA', (64, 64), (255, 255, 255, 0)); i.putalpha(out.resize((64, 64), Image.LANCZOS)); return i
for n, sym in re.findall(r'<symbol id="([\w-]+)"[^>]*>(.*?)</symbol>', open(A + '/index.html').read()): ui.append((n.replace('-', '_') if n[0] == 'i' else 'e' + n[1:], drawn(sym)))
sheet('ui', 2048, 1024, ui)

# one at a time: the logo, those who play, the walls, the creatures
pic('ui/title.webp').save(O + '/title.png')
for k, (c, _) in enumerate(data['classes']): pic(f'sprites/select/hd/{c}.webp').save(f'{O}/hero{k}.png')
for k, n in enumerate(('mossy', 'basalt', 'ashlar', 'iron', 'brick')): Image.open(f'{S}tex/castle_{n}.png').convert('RGB').save(f'{O}/wall{k}.png')
Image.open(S + 'ui/hb/field.webp').convert('RGB').save(O + '/field.png'); best = json.load(open(S + 'bestiary.json')); open_ = {}; C = {c: i for i, c in enumerate(best['cols'])}
for i, r in enumerate(best['rows']):
    f = best['files'][r[C['file']]]; s = open_.setdefault(f, pic(f) if f not in open_ else None); x, y, w, h = (r[C[k]] for k in 'xywh'); p = s.crop((x, y, x + w, y + h)); p.save(f'{O}/foe/{i}.png'); names.append(f"foe {i} {w} {h} {round(r[C['fx']])} {int(r[C['sheet']] == 'dragons')}")
open(O + '/names.txt', 'w').write('\n'.join(names) + '\n')
for f, t in (('Cinzel-Black.ttf',) * 2, ('Cinzel-Bold.ttf',) * 2): shutil.copy(f'{A}/tools/cardkit/kit/fonts/{f}', f'{O}/fonts/{t}')
for f in ('AlegreyaSans-Medium.ttf', 'AlegreyaSans-ExtraBold.ttf', 'OFL-Alegreya.txt'): shutil.copy(f'{H}/../games/aces/fonts/{f}', f'{O}/fonts/{f}')
shutil.copy(f'{A}/tools/cardkit/kit/fonts/OFL.txt', O + '/fonts/OFL-Cinzel.txt')
for f in sorted(os.listdir(S + 'music')): shutil.copy(f'{S}music/{f}', f'{O}/music/{f}')
subprocess.run(['node', f'{H}/aces_sounds.mjs', A, O], check=True)
print(f"{len(best['rows'])} creatures; {sum(os.path.getsize(os.path.join(d, f)) for d, _, fs in os.walk(O) for f in fs) / 1e6:.1f} MB in all")
