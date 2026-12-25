# bake.py <the game's folder> <out folder> <art.h>: the original's thousand drawings of a footballer taken apart into hair, skin, shirt, shorts, socks, boots and shadow, each grey, so that one sheet serves every team; the goals, the word pictures and a stand full of people
import sys, os, random
from PIL import Image, ImageFilter, ImageDraw
G, O, H = sys.argv[1:4]; G = os.path.join(G, 'data/graphics'); L = Image.LANCZOS; pics = []; runs = []; random.seed(7)
def im(f): return Image.open(os.path.join(G, f)).convert('RGBA')
def add(a, ox=0., oy=0.):      # ox, oy: where its corner lies as seen from the spot it stands on
    b = a.getchannel('A').point(lambda v: 255 if v > 3 else 0).getbbox() or (0, 0, 1, 1); pics.append((a.crop(b), ox + b[0], oy + b[1])); return len(pics) - 1
def run(name, n): runs.append((name, n))
SKIN, HAIR, BOOT, SHIRT, SHORTS, SOCKS = range(6); ORDER = [SOCKS, SHORTS, BOOT, SHIRT, SKIN, HAIR]; NEAR = [(x, y) for y in (-1, 0, 1) for x in (-1, 0, 1) if x or y]
def part(a):      # six grey layers and the shadow of a 64 x 64 drawing
    w, h = a.size; p = a.load(); kind = {}; val = {}; al = {}; sh = Image.new('L', (w, h)); sp = sh.load()
    for y in range(h):
        for x in range(w):
            r, g, b, q = p[x, y]
            if not q: continue
            s = min(q, 132); sp[x, y] = s
            if q <= 140: continue
            m = max(r, g, b); al[x, y] = min(255, int((q - 132) / 123 * 255 + .5))
            if b > r * 1.18 and b > g * 1.18: k, v = SHIRT, b / 214
            elif r > 90 and b < r * .45 and g > r * .6: k, v = BOOT, r / 225
            elif m < 78: k, v = HAIR, m / 60
            else: k, v = SKIN, r / 205
            kind[x, y] = k; val[x, y] = min(1, v)
    seen = set(); blobs = []      # the blue: what hangs together
    for c in kind:
        if kind[c] != SHIRT or c in seen: continue
        q = [c]; seen.add(c)
        for d in q:
            for n in NEAR:
                e = (d[0] + n[0], d[1] + n[1])
                if kind.get(e) == SHIRT and e not in seen: seen.add(e); q.append(e)
        blobs.append(q)
    top = min((c[1] for c in kind), default=0); hair = [c for c in kind if kind[c] == HAIR and c[1] < top + 14] or [(32, top)]      # (dark spots further down are shade)
    head = [c for c in hair]; hx = sum(c[0] for c in head) / len(head); hy = sum(c[1] for c in head) / len(head); boots = [c for c in kind if kind[c] == BOOT]
    if blobs:
        blobs.sort(key=len, reverse=True); big = blobs[0]; mx = sum(c[0] for c in big) / len(big); my = sum(c[1] for c in big) / len(big); dx, dy = mx - hx, my - hy; d = (dx * dx + dy * dy) ** .5 or 1; dx /= d; dy /= d
        far = lambda c: (c[0] - hx) * dx + (c[1] - hy) * dy; all_ = sorted(far(c) for q in blobs if len(q) > 9 or q is big for c in q); a0 = all_[len(all_) // 50]; a1 = max(a0 + 12, min(a0 + 25., max(map(far, big))))      # (where a leg covers a sock the blue runs on: no body is longer)
        for q in blobs:
            m = (sum(map(far, q)) / len(q) - a0) / (a1 - a0)
            for c in q: t = (far(c) - a0) / (a1 - a0); kind[c] = (SHIRT if t < .57 else SHORTS if t < 1.12 else SOCKS) if len(q) > 40 else SHIRT if m < .55 else SHORTS if m < .92 else SOCKS
    for c in list(kind):      # dark spots are shade, or an edge: they belong to what they lie in; hair is only on the head
        if kind[c] == HAIR and ((c[0] - hx) ** 2 + (c[1] - hy) ** 2 > 49):
            near = [kind[e] for e in ((c[0] + n[0] * i, c[1] + n[1] * i) for i in (1, 2, 3) for n in NEAR) if e in kind and kind[e] != HAIR]; k = max(set(near), key=near.count) if near else SKIN; kind[c] = k; m = max(p[c][:3]); val[c] = min(1, m / (214 if k in (SHIRT, SHORTS, SOCKS) else 205))
    out = []
    for i, k in enumerate(ORDER):
        s = Image.new('LA', (w, h)); o = s.load(); under = set(ORDER[i + 1:])
        for c in kind:
            if kind[c] == k: o[c] = (int(val[c] * 255), al[c])
            elif kind[c] in under:      # a layer goes on for one dot below those drawn after it, so that no grass shines through the seam
                n = [val[e] for e in ((c[0] + m[0], c[1] + m[1]) for m in NEAR) if kind.get(e) == k]
                if n: o[c] = (int(sum(n) / len(n) * 255), al[c])
        out.append(s)
    return out, sh
w = Image.new('LA', (8, 8), (255, 255)); add(w); run('WHITE_', 1)
DIRS = ['s', 'se', 'e', 'ne', 'n', 'nw', 'w', 'sw']; MOVES = [('running', 40, 2), ('walking', 40, 4), ('standing', 1, 1), ('tackling', 25, 2), ('header', 20, 2)]; man = []
for m, n, step in MOVES:
    start = len(man)
    for d in DIRS:
        for i in range(1, n + 1, step):
            s, sh = part(im(f'team1/{m}/{d}/{m}{i:04}.png')); shadow = Image.merge('LA', (Image.new('L', sh.size, 0), sh)).filter(ImageFilter.GaussianBlur(.5)).resize((32, 32), Image.BOX)
            man.append([add(a, -32, -54) for a in s] + [add(shadow, -16, -27)])
    run(m.upper(), (start, len(range(1, n + 1, step))))
def white(f): a = im(f); return a
for n, f in (('BALL', 'football.png'), ('BALLSHADOW', 'footballshadow.png')): a = im(f); add(a, -a.width / 2, -a.height / 2); run(n, 1)
for n, f in (('GOAL_TOP', 'goalposttop.tga'), ('GOAL_BOTTOM', 'goalpostbottom.tga')):      # their green is what is not there; the net a little finer than it was
    a = im(f); p = a.load()
    for y in range(a.height):
        for x in range(a.width):
            r, g, b, _ = p[x, y]; p[x, y] = (0, 0, 0, 0) if g > 200 and r < 60 and b < 60 else (r, g, b, 255 if r > 220 else 170)
    add(a, -256, -150 if n == 'GOAL_TOP' else -110); run(n, 1)
for n in ('goal', 'halftime', 'fulltime', 'foul', 'penalty', 'tuxfootball'): a = im(n + '.png'); add(a, -a.width / 2, -a.height / 2); run('W_' + n.upper(), 1)
W = 2048; order = sorted(range(len(pics)), key=lambda i: (-pics[i][0].height, -pics[i][0].width, i)); at = {}; x = y = 1; high = 0
for i in order:
    a = pics[i][0]
    if x + a.width + 2 > W: x = 1; y += high + 2; high = 0
    at[i] = (x, y); x += a.width + 2; high = max(high, a.height)
S = Image.new('RGBA', (W, y + high + 1)); print('one sheet of', S.size, 'with', len(pics), 'pictures'); assert S.height <= 2048
for i, (a, _, _) in enumerate(pics): S.paste(a.convert('RGBA'), at[i])
S.save(f'{O}/sheet.png', optimize=True)
im('pitchtile.png').convert('RGB').save(f'{O}/grass.png', optimize=True)
C = Image.new('RGB', (1024, 512), (30, 32, 40)); d = ImageDraw.Draw(C)      # the stand: rows of people, four dots to one so that they are round
for r in range(16):
    y = r * 32; d.rectangle((0, y + 24, 1024, y + 32), fill=(52, 54, 64)); d.rectangle((0, y, 1024, y + 2), fill=(20, 21, 27))
    for q in range(32):
        x = q * 32 + 16 * (r & 1) + random.randint(-3, 3); shirt = random.choice([(168, 42, 40), (38, 74, 150), (206, 178, 58), (210, 210, 214), (54, 120, 66), (110, 60, 130), (60, 62, 70), (196, 110, 40), (40, 120, 140)]); skin = random.choice([(232, 190, 160), (196, 146, 112), (142, 96, 68), (96, 64, 46)]); hair = random.choice([(40, 28, 20), (90, 60, 34), (180, 140, 70), (24, 22, 24), (120, 44, 26)]); u = random.randint(-2, 3)
        if random.random() < .06: continue
        for s in (0, 1024) if x > 1004 else (0,):
            d.ellipse((x - 11 - s, y + 12 + u, x + 11 - s, y + 38 + u), fill=shirt)
            if random.random() < .16: d.line((x - 9 - s, y + 18 + u, x - 13 - s, y + 2 + u), fill=skin, width=4); d.line((x + 9 - s, y + 18 + u, x + 13 - s, y + 2 + u), fill=skin, width=4)
            d.ellipse((x - 7 - s, y + 1 + u, x + 7 - s, y + 16 + u), fill=skin); d.pieslice((x - 7 - s, y + u, x + 7 - s, y + 14 + u), 180, 360, fill=hair)
C.resize((512, 256), L).save(f'{O}/crowd.png', optimize=True)
with open(H, 'w') as f:
    f.write('/* made by bake.py: where each picture lies on the sheet, and its corner as seen from the spot it stands on */\nstatic const Art ART[] = {' + ', '.join(f'{{{at[i][0]}, {at[i][1]}, {a.width}, {a.height}, {ox:g}, {oy:g}}}' for i, (a, ox, oy) in enumerate(pics)) + '};\n')
    f.write('static const short MAN[][7] = {' + ', '.join('{' + ', '.join(map(str, m)) + '}' for m in man) + '};      // socks, shorts, boots, shirt, skin, hair, shadow (half as large)\nstruct Clip { short at, n; }; static const Clip CLIP[] = {' + ', '.join(f'{{{v[0]}, {v[1]}}}' for _, v in runs if isinstance(v, tuple)) + '};\n')
    n = 0; e = []
    for name, v in runs:
        if isinstance(v, tuple): n += v[1] * 8 * 7
        else: e.append(f'{name} = {n}'); n += v
    f.write('enum { ' + ', '.join(e) + ' };\n')
