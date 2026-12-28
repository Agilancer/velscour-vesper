#!/usr/bin/env python3
"""tools/make_residents.py [<sheet.png>]: the five who may live on Home (src/ui/resident.c), drawn here dot by dot: our own, nothing of anybody's.
Each is a small puppet: one way of drawing it for a pose (where its hands and feet are, how it looks), and the clips below are poses in turn, the same for all five.
Out come share/resident/<who>.png and props.png, and cast.txt that says where everything is. With a name behind it, a sheet to look at as well."""
import math, os, sys
from PIL import Image
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'share', 'resident'); N = 44; CX, FEET = 22, 41
def rgb(h): return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4)) + (255,)
class Dots:      # a picture made of parts: each is a set of dots, lit from the upper left; a dark line goes round the whole
    def __init__(s, w=N, h=N): s.w, s.h, s.d = w, h, {}
    def part(s, dots, pal, flat=False):      # pal: light, middle, dark
        dots = {(int(x), int(y)) for x, y in dots}
        for x, y in dots: s.d[x, y] = pal[1] if flat else pal[0] if (x - 1, y - 1) not in dots or (x, y - 1) not in dots else pal[2] if (x + 1, y + 1) not in dots or (x, y + 2) not in dots else pal[1]
    def dot(s, x, y, c): s.d[int(x), int(y)] = c
    def line(s, dark):
        for x, y in list(s.d):
            for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)): s.d.setdefault((x + a, y + b), dark)
    def image(s):
        im = Image.new('RGBA', (s.w, s.h))
        for (x, y), c in s.d.items():
            if 0 <= x < s.w and 0 <= y < s.h: im.putpixel((x, y), rgb(c) if isinstance(c, str) else c)
        return im
def oval(cx, cy, rx, ry): return {(x, y) for x in range(int(cx - rx - 1), int(cx + rx + 2)) for y in range(int(cy - ry - 1), int(cy + ry + 2)) if ((x - cx) / (rx + .3)) ** 2 + ((y - cy) / (ry + .3)) ** 2 <= 1}
def rect(x, y, w, h): return {(i, j) for i in range(round(x), round(x + w)) for j in range(round(y), round(y + h))}
def seg(x0, y0, x1, y1, r=1):
    n = int(max(abs(x1 - x0), abs(y1 - y0)) * 2) + 1; o = set()
    for i in range(n + 1): x, y = x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n; o |= rect(round(x), round(y), r, r)
    return o
def poly(*p):
    o = set(); ys = [q[1] for q in p]
    for y in range(int(min(ys)), int(max(ys)) + 1):
        for x in range(int(min(q[0] for q in p)), int(max(q[0] for q in p)) + 1):
            c = False
            for i in range(len(p)):
                (a, b), (e, f) = p[i], p[i - 1]
                if (b > y) != (f > y) and x < (e - a) * (y - b) / (f - b) + a: c = not c
            if c: o.add((x, y))
    return o | {(round(a), round(b)) for a, b in p}

# ---- faces ----
def eye(D, x, y, how, look, pal):      # x, y: its middle; pal: the eye, its light, what is round it
    e, hi, skin = pal; lx, ly = look
    if how == 'none': return
    if how == 'b': [D.dot(x + i, y + 1, e) for i in (-1, 0, 1)]
    elif how == 'h': [D.dot(x + i, y + (0 if i == 0 else 1), e) for i in (-1, 0, 1)]
    elif how == 's': [D.dot(x + i, y + j, e) for i in (0, 1) for j in (0, 1)]; D.dot(x - 1, y - 1, e) if x > CX else D.dot(x + 2, y - 1, e)
    elif how == 'x': [D.dot(x + i, y + j, e) for i, j in ((-1, -1), (1, -1), (0, 0), (-1, 1), (1, 1))]
    elif how == 'a': [D.dot(x + i, y + j, e) for i in (0, 1) for j in (0, 1)]; [D.dot(x + i, y - 1 + (i if x < CX else 1 - i) - 1, e) for i in (0, 1)]
    elif how == 'w': [D.dot(x + i, y + j, hi) for i in (-1, 0, 1) for j in (-1, 0, 1, 2)]; [D.dot(x + max(-1, min(1, lx)), y + j + (ly > 0), e) for j in (0, 1)]
    else: [D.dot(x + i + lx, y + j + ly, e) for i in (0, 1) for j in (-1, 0, 1)]; D.dot(x + lx, y - 1 + ly, hi)
def mouth(D, x, y, how, c, inside='7a2036'):
    if how == 'smile': [D.dot(x + i, y + (0 if abs(i) == 2 else 1), c) for i in (-2, -1, 0, 1, 2)]
    elif how == 'flat': [D.dot(x + i, y, c) for i in (-1, 0, 1)]
    elif how == 'o': D.part(oval(x, y + 1, 1, 1), (c, inside, c), True)
    elif how == 'big': [D.dot(x + i, y + j, c if j == 0 or abs(i) == 2 else inside) for i in range(-2, 3) for j in range(3) if not (j == 2 and abs(i) == 2)]
    elif how == 'sad': [D.dot(x + i, y + (1 if abs(i) == 2 else 0), c) for i in (-2, -1, 0, 1, 2)]
    elif how == 'cat': [D.dot(x + i, y + (1 if abs(i) == 1 else 0), c) for i in (-2, -1, 0, 1, 2)]

# ---- the five ----
BASE = dict(y=0, sq=0, hx=0, hy=0, e='o', look=(0, 0), m='smile', al=(-4, 5), ar=(4, 5), fl=(0, 0), fr=(0, 0), sit=0, t=0.0, back=0)
def limbs(D, p, sh, hip, skin, foot, y, wide, front=True, back_=True):      # sh: how high the shoulders are; arms of two dots with a hand, legs with a foot
    pass
def arm(D, x, y, h, pal, hand): D.part(seg(x, y, x + h[0], y + h[1], 2), pal); D.part(rect(x + h[0] - 1, y + h[1] - 1, 3, 3), hand)
def legs(D, p, hy, wide, pal, foot):
    for s, f in ((-1, p['fl']), (1, p['fr'])):
        x = CX + s * wide - (s > 0)
        if p['sit']: D.part(rect(x - 1 + s * 1, FEET - 2, 3, 2), pal); D.part(rect(x - 1 + s * 3, FEET - 4, 3, 4), foot); continue
        D.part(seg(x, hy, x + f[0], FEET - 2 - f[1], 2), pal); D.part(rect(x + f[0] - 1, FEET - 2 - f[1], 4, 2), foot)
def wick(p):      # a stub of candle on a brass saucer, his hair a flame
    D = Dots(); y = p['y'] + (4 if p['sit'] else 0); W = ('fff6dc', 'ecd9ae', 'c2a06e'); B = ('ffd77a', 'c98a2c', '7c4a16'); q = p['sq']; hx = p['hx']; top = 17 + y + q; t = p['t']
    legs(D, p, 36 + min(y, 2), 4, ('8a5a3a', '6a4028', '4a2a1a'), ('a86a3a', '7a4626', '4e2a16')); arm(D, CX - 7, 27 + y, p['al'], W, W) if p['back'] else None
    D.part(rect(CX - 7 - q // 2, top + 4, 14 + q, 33 + y - top), W); D.part(oval(CX - .5 + hx * .6, top + 4, 7 + q / 2, 4), W); D.part(rect(CX - 9, 35 + y, 18, 2), B); D.part(rect(CX - 7, 37 + y, 14, 1), B)
    for x, h in ((-7, 6), (-4, 3), (4, 8), (6, 5)): D.part(rect(CX + x + hx * .5, top + 2, 2, h), W)
    f = [(0, 0, 0), (1, -1, 1), (-1, 0, -1), (0, 1, 1)][int(t * 4) % 4]; hot = p.get('hot', 0); fx = CX + hx
    D.part(rect(fx, top - 2, 1, 3), ('3a2a2a',) * 3)
    if hot > -1: D.part(poly((fx - 4 - hot, top - 4), (fx - 2, top), (fx + 2, top), (fx + 4 + hot, top - 4), (fx + 2 + f[2], top - 8 - hot), (fx + f[0], top - 13 + f[1] - hot * 2), (fx - 2 + f[2], top - 8)), ('ffb03a', 'ff8a1e', 'e0501a')); D.part(oval(fx, top - 3, 2, 3), ('ffe27a', 'ffd24a', 'ffb03a')); D.part(oval(fx, top - 2, 1, 1), ('ffffff', 'fff6c8', 'ffe890'))
    else: [D.part(oval(fx + math.sin(t * 6 + i) * 1.6, top - 4 - i * 3, 1, 1), ('b8b0c0', '9088a0', '6a6480')) for i in range(3)]
    if not p['back']: fy = top + 8 + p['hy']; eye(D, CX - 4 + hx, fy, p['e'], p['look'], ('3a2030', 'ffffff', W)); eye(D, CX + 3 + hx, fy, p['e'], p['look'], ('3a2030', 'ffffff', W)); mouth(D, CX + hx, fy + 4, p['m'], '6a3a30'); [D.dot(CX + s + hx, fy + 3, 'f0a080') for s in (-6, 5)]
    if not p['back']: arm(D, CX - 8, 27 + y, p['al'], W, W)
    arm(D, CX + 7, 27 + y, p['ar'], W, W); D.line('2a1622'); return D
def grimble(p):      # a gargoyle's pup, all stone and bad temper
    D = Dots(); y = p['y'] + (4 if p['sit'] else 0); S = ('b4b2d0', '8482a6', '565478'); B = ('d4cfe0', 'aca6c4', '807a9c'); H = ('f0e2c0', 'c8b088', '8a7450'); q = p['sq']; hx, hy = p['hx'], p['hy'] + y + q; t = p['t']; w = math.sin(t * 6.283)
    for s in (-1, 1): r = 4 * w * p.get('wing', .4); D.part(poly((CX + s * 4, 27 + y), (CX + s * 14, 18 + y - r), (CX + s * 15, 25 + y - r * .5), (CX + s * 12, 27 + y), (CX + s * 11, 31 + y), (CX + s * 7, 30 + y)), ('9a6ab0', '6e4688', '44285c'))
    D.part(seg(CX + 4, 35 + y, CX + 11, 33 + y + w * 2, 2), S); D.part(poly((CX + 11, 30 + y + w * 2), (CX + 15, 32 + y + w * 2), (CX + 11, 36 + y + w * 2)), S); legs(D, p, 36 + min(y, 2), 4, S, S); D.part(oval(CX - .5, 31 + y, 6 + q / 2, 6), S)
    if not p['back']: D.part(oval(CX - .5, 32 + y, 3, 4), B)
    arm(D, CX - 6, 27 + y, p['al'], S, S); X = CX + hx
    for s in (-1, 1): D.part(poly((X + s * 6 - .5, 12 + hy), (X + s * 9 - .5, 5 + hy), (X + s * 3 - .5, 11 + hy)), H); D.part(poly((X + s * 7 - .5, 16 + hy), (X + s * 14 - .5, 13 + hy), (X + s * 9 - .5, 20 + hy)), S)
    D.part(oval(X - .5, 18 + hy, 9, 7), S)
    if not p['back']:
        D.part(oval(X - .5, 22 + hy, 5, 3), B); [D.dot(X + i, 20 + hy, '3a3050') for i in (-1, 0)]
        for s in (-5, 4): eye(D, X + s, 17 + hy, p['e'], p['look'], ('ffb02a', 'fff0a0', S) if p['e'] in ('o', 'a', 's') else ('2c2440', 'ffd060', S))
        if p['e'] == 'o': [D.dot(X + s + i, 15 + hy + (i if s < 0 else 1 - i) - (1 if p['look'][1] < 0 else 0), '3a3456') for s in (-5, 4) for i in (0, 1)]
        mouth(D, X - 1, 22 + hy, p['m'], '3a3050'); [D.dot(X + s, 24 + hy - (p['m'] in ('big', 'o')), 'ffffff') for s in (-3, 1)]
    arm(D, CX + 5, 27 + y, p['ar'], S, S); D.line('1c1630'); return D
def nyx(p):      # a cat in boots, to whom all of it belongs
    D = Dots(); y = p['y'] + (4 if p['sit'] else 0); F = ('6a5a90', '3c3058', '241c3a'); R = ('e0506a', 'a82a48', '6a1630'); BT = ('c88a4a', '8e5a2a', '5a3416'); q = p['sq']; hx, hy = p['hx'], p['hy'] + y + q; w = math.sin(p['t'] * 6.283); X = CX + hx; o = set()
    for i in range(13): a = i / 12; o |= rect(CX + 4 + 9 * math.sin(a * 2.0) + w * a * 3, 35 + y - a * 16, 2, 2)
    D.part(o, F); legs(D, p, 36 + min(y, 2), 3, F, BT); D.part(oval(CX - .5, 31 + y, 5 + q / 2, 6), F)
    if not p['back']: D.part(oval(CX - .5, 32 + y, 2, 3), ('a898c8', '8474a8', '5c4c80'))
    arm(D, CX - 6, 28 + y, p['al'], F, F)
    for s in (-1, 1): D.part(poly((X + s * 9 - .5, 14 + hy), (X + s * 8 - .5, 4 + hy), (X + s * 2 - .5, 11 + hy)), F); D.part(poly((X + s * 7 - .5, 11 + hy), (X + s * 7 - .5, 7 + hy), (X + s * 4 - .5, 11 + hy)), ('e898a8', 'c06a84', '8e4660')) if not p['back'] else None
    D.part(oval(X - .5, 17 + hy, 9, 7), F); D.part(rect(CX - 6, 25 + y + q, 11, 2), R); D.part(poly((CX - 5, 27 + y), (CX - 8, 32 + y + w), (CX - 4, 31 + y)), R)
    if not p['back']:
        for s in (-5, 4):
            if p['e'] == 'o': D.part(rect(X + s - 1, 15 + hy, 3, 4), ('fff08a', 'ffd23a', 'e09a1a')); [D.dot(X + s + p['look'][0], 16 + hy + j + max(0, p['look'][1]), '1a1024') for j in (0, 1)]
            else: eye(D, X + s, 17 + hy, p['e'], p['look'], ('ffd23a', 'fff4b0', F) if p['e'] != 'w' else ('1a1024', 'ffd23a', F))
        D.dot(X - 1, 20 + hy, 'f0a0b0'); D.dot(X, 20 + hy, 'f0a0b0'); mouth(D, X - 1, 21 + hy, 'cat' if p['m'] == 'smile' else p['m'], 'c8b8e8'); [D.dot(X + s * i - .5, 20 + hy + (i == 11), 'a898c8') for s in (-1, 1) for i in (8, 10)]
    arm(D, CX + 5, 28 + y, p['ar'], F, F); D.line('0e0818'); return D
def tumble(p):      # a very small knight in very large armour; nobody has seen who is in it
    D = Dots(); y = p['y'] + (4 if p['sit'] else 0); S = ('eef4ff', 'a8b4cc', '66708e'); G = ('ffe08a', 'd09a34', '86581a'); C = ('5a80e0', '3450a8', '1e2c6a'); R = ('ff7a5a', 'd8362c', '8a1a22'); q = p['sq']; hx, hy = p['hx'], p['hy'] + y + q; w = math.sin(p['t'] * 6.283); X = CX + hx
    D.part(poly((CX - 5, 25 + y), (CX + 4, 25 + y), (CX + 9 + w, 38 + min(y, 2)), (CX - 9 + w, 38 + min(y, 2))), C); legs(D, p, 36 + min(y, 2), 3, S, S)
    if p['back']: D.part(poly((CX - 5, 25 + y), (CX + 4, 25 + y), (CX + 8 + w, 36 + min(y, 2)), (CX - 8 + w, 36 + min(y, 2))), C)
    else: D.part(oval(CX - .5, 30 + y, 6 + q / 2, 6), S); D.part(rect(CX - 6, 33 + y, 11, 2), G); D.part(rect(CX - 1, 27 + y, 1, 5), G, True); D.part(rect(CX - 3, 28 + y, 5, 1), G, True)
    arm(D, CX - 7, 27 + y, p['al'], S, G); D.part(oval(CX - 6, 27 + y, 2, 2), S)
    D.part(poly((X - 1, 9 + hy), (X + 3, 3 + hy), (X + 10, 4 + hy + w), (X + 13, 10 + hy + w * 2), (X + 8, 8 + hy + w), (X + 3, 10 + hy)), R); D.part(oval(X - .5, 16 + hy, 9, 8), S); D.part(rect(X - 9, 23 + hy, 17, 2), G)
    if not p['back']:
        D.part(rect(X - 7, 14 + hy, 13, 6), ('0c0a18', '161226', '161226'), True); D.part(rect(X - 1, 8 + hy, 1, 6), G, True)
        for s in (-4, 3): eye(D, X + s, 17 + hy, p['e'], p['look'], ('6af0ff', 'e8ffff', '161226') if p['e'] != 'w' else ('161226', '9af6ff', '161226'))
        [D.dot(X + i, 21 + hy + (i % 2), '3c4460') for i in range(-4, 4)] if p['m'] in ('smile', 'flat') else [D.dot(X + i, 21 + hy + j, '161226') for i in (-1, 0) for j in (0, 1)]
    D.part(oval(CX + 5, 27 + y, 2, 2), S); arm(D, CX + 6, 27 + y, p['ar'], S, G); D.line('14122a'); return D
def pym(p):      # a ghost of good family; does not walk, will not say boo
    D = Dots(); y = p['y'] - 3 + (5 if p['sit'] else 0) - (p['fl'][1] + p['fr'][1]) * .3; W = ('ffffff', 'dfe6fa', 'a4b0dc'); q = p['sq']; hx, hy = p['hx'], p['hy']; o = set(); t = p['t'] * 6.283; top = 9 + y + q; bot = 37 + y
    for j in range(int(top), int(bot) + 4):
        a = (j - top) / (bot - top); hw = 9 * math.sqrt(max(0, 1 - (1 - a * 2.6) ** 2)) if a < .385 else 9 + (a - .385) * 3.5; sh = hx * max(0, 1 - a) + math.sin(t + a * 3) * a * 1.4
        for x in range(int(CX - hw + sh), int(CX + hw + sh)):
            if j <= bot + 1.6 * math.sin(x * .95 + t): o.add((x, j))
    arm(D, CX - 8, 25 + y, p['al'], W, W) if p['back'] else None; D.part(o, W); X = CX + hx; fy = 18 + y + q + hy
    if not p['back']:
        for s in (-4, 3): eye(D, X + s, fy, p['e'], p['look'], ('2a2450', 'ffffff', W) if p['e'] != 'w' else ('ffffff', '2a2450', W))
        [D.dot(X + s + i, fy + 3, 'f0b0d0') for s in (-7, 5) for i in (0, 1)]; mouth(D, X, fy + 4, p['m'], '4a4478'); b = ('c070e0', '8a3ab8', '561e80'); D.part(poly((CX - 5, 25 + y), (CX, 27 + y), (CX - 5, 30 + y)), b); D.part(poly((CX + 4, 25 + y), (CX, 27 + y), (CX + 4, 30 + y)), b); arm(D, CX - 9, 26 + y, p['al'], W, W)
    arm(D, CX + 8, 26 + y, p['ar'], W, W); D.line('3a3468'); return D
WHO = dict(wick=wick, grimble=grimble, nyx=nyx, tumble=tumble, pym=pym)

# ---- what a body can do: name: (pictures a second, goes round, [poses]) ----
def P(**k): return k
def walk(n, step, lift, sw, **k): return [dict(k, fl=(round(step * math.cos(a)), round(max(0, lift * math.sin(a)))), fr=(round(-step * math.cos(a)), round(max(0, -lift * math.sin(a)))), al=(-3 - round(sw * math.cos(a)), 5), ar=(3 + round(sw * math.cos(a)), 5), y=-(abs(math.sin(a)) > .7) + k.get('y', 0)) for a in (i / n * 6.283 for i in range(n))]
UP = dict(al=(-4, -8), ar=(4, -8)); FWD = dict(al=(3, 2), ar=(7, 1)); CLIPS = {
 'stand': (4, 1, [P(), P(sq=0, y=0, hy=0), P(hy=1), P(hy=1)]), 'blink': (12, 0, [P(e='b'), P(e='b'), P()]), 'look': (1.2, 1, [P(look=(-1, 0), hx=-1), P(), P(look=(1, 0), hx=1), P()]), 'up': (2, 1, [P(look=(0, -1), hy=-1, m='o')]), 'walk': (10, 1, walk(6, 3, 3, 2)), 'run': (15, 1, walk(6, 5, 4, 4, hx=2, m='big')), 'sneak': (5, 1, walk(4, 3, 4, 1, y=2, hx=2, e='s', m='flat')), 'tiptoe': (8, 1, walk(4, 2, 2, 0, y=-1, e='b')),
 'crouch': (6, 0, [P(y=3, sq=1)]), 'leap': (6, 0, [P(**UP, fl=(-2, 2), fr=(2, 3), m='big')]), 'fall': (10, 1, [P(al=(-7, -5), ar=(7, -6), fl=(-3, 1), fr=(3, 2), e='w', m='o'), P(al=(-7, -7), ar=(7, -4), fl=(-2, 2), fr=(3, 1), e='w', m='o')]), 'land': (10, 0, [P(y=4, sq=2, al=(-7, 2), ar=(7, 2), e='b'), P(y=2, sq=1)]),
 'sit': (2, 1, [P(sit=1), P(sit=1, hy=1)]), 'sitlook': (1, 1, [P(sit=1, look=(-1, 0), hx=-1), P(sit=1), P(sit=1, look=(1, 0), hx=1)]), 'nod': (1.5, 1, [P(sit=1, e='b', hy=2, m='flat'), P(sit=1, e='b', hy=3, m='o')]), 'lie': (1, 1, [P(e='b', m='flat'), P(e='b', m='o', sq=1)]), 'gaze': (1, 1, [P(look=(0, -1), al=(-5, -6), ar=(5, -6)), P(look=(0, -1), al=(-5, -6), ar=(5, -6), e='h')]),
 'wave': (7, 1, [P(ar=(6, -8), m='big'), P(ar=(9, -7), m='big', hx=1)]), 'cheer': (7, 1, [P(**UP, e='h', m='big', y=-1), P(al=(-6, -4), ar=(6, -4), e='h', m='big', y=1)]), 'clap': (8, 1, [P(al=(4, 0), ar=(-4, 0), e='h'), P(al=(-2, 1), ar=(2, 1), e='h')]), 'bow': (4, 0, [P(), P(hx=2, hy=3, al=(-4, 4), ar=(-3, 3), e='b'), P(hx=3, hy=6, al=(-7, 1), ar=(-3, 3), e='b'), P(hx=3, hy=6, al=(-7, 1), ar=(-3, 3), e='b'), P(hx=1, hy=2)]),
 'dance': (6, 1, [P(hx=-2, al=(-8, -5), ar=(4, 3), fl=(0, 3), e='h'), P(y=1), P(hx=2, al=(-4, 3), ar=(8, -5), fr=(0, 3), e='h'), P(y=1)]), 'jig': (9, 1, [P(al=(-2, 3), ar=(2, 3), fl=(3, 4), y=-1, e='h'), P(al=(-2, 3), ar=(2, 3), y=1), P(al=(-2, 3), ar=(2, 3), fr=(-3, 4), y=-1, e='h'), P(al=(-2, 3), ar=(2, 3), y=1)]), 'disco': (5, 1, [P(al=(-2, 3), ar=(8, -9), hx=1, look=(1, -1)), P(al=(-2, 3), ar=(-6, 5), hx=-1, y=1)]), 'robot': (3, 1, [P(al=(-7, 0), ar=(7, 5), e='w', m='flat'), P(al=(-7, 5), ar=(7, 0), e='w', m='flat', hx=1), P(al=(-7, -5), ar=(7, 0), e='w', m='flat', hx=-1)]), 'twirl': (10, 1, [P(**UP, e='h'), P(**UP, back=1)]), 'moonwalk': (6, 1, walk(4, 3, 1, 1, hx=-1, e='h')),
 'push': (6, 1, [P(**FWD, hx=3, fl=(-4, 0), fr=(-1, 1), e='b', m='flat'), P(**FWD, hx=3, fl=(-1, 1), fr=(-4, 0), e='b', m='flat')]), 'pull': (5, 1, [P(**FWD, hx=-3, fl=(2, 0), fr=(4, 0), e='b', m='flat'), P(**FWD, hx=-4, fl=(2, 0), fr=(4, 0), e='a', m='big')]), 'climb': (7, 1, [P(al=(-2, -9), ar=(2, -3), fl=(0, 3), back=1), P(al=(-2, -3), ar=(2, -9), fr=(0, 3), back=1)]), 'hang': (3, 1, [P(**UP, fl=(-1, 1), fr=(-1, 1)), P(**UP, fl=(1, 1), fr=(1, 1), hx=1)]),
 'point': (2, 1, [P(ar=(9, -2), look=(1, 0)), P(ar=(9, -3), look=(1, 0), m='o')]), 'shrug': (3, 0, [P(), P(al=(-7, 0), ar=(7, 0), m='flat', hy=1), P(al=(-7, -1), ar=(7, -1), m='flat', hy=1, e='b'), P()]), 'laugh': (9, 1, [P(e='h', m='big', al=(2, 4), ar=(-2, 4)), P(e='h', m='big', al=(2, 4), ar=(-2, 4), y=1, hy=-1)]), 'cry': (5, 1, [P(e='b', m='sad', al=(3, -5), ar=(-3, -5)), P(e='b', m='sad', al=(3, -4), ar=(-3, -4), hy=1)]), 'scared': (16, 1, [P(e='w', m='sad', al=(1, -2), ar=(-1, -2), hx=0), P(e='w', m='sad', al=(1, -2), ar=(-1, -2), hx=1)]), 'angry': (6, 1, [P(e='a', m='sad', al=(-5, 2), ar=(5, 2), fl=(0, 3)), P(e='a', m='big', al=(-5, 3), ar=(5, 3), y=1)]), 'sad': (2, 1, [P(e='s', m='sad', hy=2, al=(-2, 6), ar=(2, 6)), P(e='s', m='sad', hy=3, al=(-2, 6), ar=(2, 6))]),
 'think': (1.5, 1, [P(ar=(-3, -3), look=(0, -1), m='flat'), P(ar=(-3, -3), look=(1, -1), m='flat', hx=1)]), 'idea': (3, 0, [P(ar=(3, -9), e='w', m='big', y=-2)]), 'yawn': (3, 0, [P(e='b'), P(e='b', m='o', hy=-1), P(e='b', m='big', ar=(-2, -4), hy=-2), P(e='b', m='big', ar=(-2, -4), hy=-2), P(e='b', m='o'), P()]), 'stretch': (3, 0, [P(), P(**UP, y=-1, e='b'), P(al=(-6, -9), ar=(6, -9), y=-2, e='b', m='o'), P(al=(-6, -9), ar=(6, -9), y=-2, e='b', m='o'), P(y=1)]), 'scratch': (10, 1, [P(ar=(1, -8), e='h', hx=1), P(ar=(2, -7), e='h', hx=1)]), 'facepalm': (2, 0, [P(ar=(-4, -6), e='b', m='flat'), P(ar=(-4, -6), e='b', m='flat', hy=1), P(ar=(-4, -6), e='b', m='flat', hy=1)]), 'salute': (3, 0, [P(ar=(2, -8), m='flat', y=-1), P(ar=(2, -8), m='flat', y=-1), P(ar=(2, -8), m='flat', y=-1)]),
 'eat': (5, 1, [P(ar=(-2, -2), m='o', e='h'), P(ar=(-1, 1), m='flat', e='h')]), 'drink': (2, 1, [P(ar=(0, -3), e='b', hy=-1, m='o'), P(ar=(1, 0), e='h')]), 'read': (1, 1, [P(al=(4, 2), ar=(2, 2), look=(0, 1), m='flat'), P(al=(4, 2), ar=(2, 2), look=(1, 1), m='flat'), P(al=(4, 2), ar=(2, 2), look=(0, 1), e='b', m='flat')]), 'hold': (3, 1, [P(ar=(6, 0)), P(ar=(6, 1), hy=1)]), 'lift': (4, 1, [P(**UP, e='b', m='flat'), P(al=(-4, -7), ar=(4, -7), e='b', m='flat', y=1)]), 'heave': (3, 1, [P(al=(-4, 4), ar=(4, 4), y=3, e='b', m='flat'), P(al=(-4, 0), ar=(4, 0), y=2, e='a', m='big'), P(**UP, e='w', m='big'), P(**UP, e='w', m='big')]),
 'swing': (9, 1, [P(ar=(-2, -8), hx=-1), P(ar=(5, -5)), P(ar=(8, 1), hx=2, m='big'), P(ar=(5, 5), hx=1)]), 'sweep': (6, 1, [P(al=(3, 2), ar=(-1, 2), hx=-1), P(al=(5, 2), ar=(2, 2)), P(al=(7, 2), ar=(5, 2), hx=1), P(al=(5, 2), ar=(2, 2))]), 'throw': (8, 0, [P(ar=(-6, -4), hx=-2), P(ar=(-7, -6), hx=-2), P(ar=(4, -7)), P(ar=(9, -1), hx=2, m='big'), P(ar=(7, 3), hx=2)]), 'kick': (8, 0, [P(fr=(-4, 1), hx=-1), P(fr=(5, 5), hx=-2, al=(-6, -1), ar=(6, -1), m='big'), P(fr=(5, 4), hx=-2, al=(-6, -1), ar=(6, -1), m='big'), P()]), 'dig': (5, 1, [P(al=(3, 3), ar=(6, 5), hx=2, y=2), P(al=(1, -2), ar=(5, 0), hx=-1)]), 'knock': (8, 1, [P(ar=(7, -3)), P(ar=(5, -3))]), 'hammer': (7, 1, [P(ar=(2, -8)), P(ar=(7, 2), y=1, hx=1, e='b')]), 'write': (6, 1, [P(al=(3, 1), ar=(4, 0), look=(0, 1), m='flat'), P(al=(3, 1), ar=(5, 1), look=(1, 1), m='flat')]), 'stir': (6, 1, [P(al=(3, 1), ar=(5, 2), hx=1), P(al=(5, 1), ar=(7, 2), hx=2), P(al=(4, 2), ar=(6, 3), hx=1)]), 'paint': (4, 1, [P(ar=(8, -4), look=(1, 0), m='flat'), P(ar=(8, 0), look=(1, 0), m='flat'), P(ar=(6, -2), look=(1, 0), e='h')]),
 'sneeze': (6, 0, [P(e='b', m='o', hy=-1), P(e='b', m='o', hy=-2, ar=(-2, -3)), P(e='b', m='o', hy=-2, ar=(-2, -3)), P(e='b', m='big', hy=5, hx=3, y=1), P(e='b', m='big', hy=5, hx=3, y=1), P(e='w', m='flat')]), 'dizzy': (6, 1, [P(e='x', m='o', hx=-2), P(e='x', m='o', hy=1), P(e='x', m='o', hx=2), P(e='x', m='o', hy=1)]), 'back': (2, 1, [P(back=1), P(back=1, hy=1)]), 'backwave': (6, 1, [P(back=1, ar=(5, -8)), P(back=1, ar=(8, -7))]), 'kneel': (2, 0, [P(y=3, fl=(-3, 0), ar=(4, 4))]), 'offer': (2, 1, [P(y=3, fl=(-3, 0), ar=(7, -3), look=(1, -1), e='o')]), 'om': (1.5, 1, [P(sit=1, e='b', al=(-7, 4), ar=(7, 4)), P(sit=1, e='b', al=(-7, 4), ar=(7, 4), hy=1)]), 'press': (4, 1, [P(al=(-6, 1), ar=(6, 1), y=4, e='b', m='flat'), P(al=(-6, 5), ar=(6, 5), y=0, e='b', m='o')]), 'jacks': (6, 1, [P(**UP, fl=(-3, 0), fr=(3, 0), y=-1), P(y=1)]), 'fence': (7, 1, [P(ar=(6, -1), al=(-7, -5), fr=(2, 0)), P(ar=(9, 0), al=(-7, -3), fr=(5, 0), fl=(-2, 0), hx=3, m='big')]), 'guard': (3, 1, [P(al=(4, 0), ar=(6, -6), y=1, e='a', m='flat')]),
 'strum': (7, 1, [P(al=(-6, -1), ar=(1, 4), e='b'), P(al=(-6, -1), ar=(2, 2), e='b', hx=1)]), 'bowing': (4, 1, [P(al=(-5, -3), ar=(6, -1), e='b', hx=-2), P(al=(-5, -3), ar=(1, 0), e='b', hx=-2, hy=1)]), 'blow': (3, 1, [P(al=(4, -1), ar=(4, -1), e='b', m='o'), P(al=(4, -2), ar=(4, -2), e='b', m='o', hy=-1)]), 'drum': (9, 1, [P(al=(0, 0), ar=(4, 5), e='h'), P(al=(2, 5), ar=(3, 0), e='h', hy=1)]), 'conduct': (4, 1, [P(al=(-7, -5), ar=(7, -2), e='b'), P(al=(-4, 1), ar=(4, -7), e='b', hx=1), P(al=(-7, -2), ar=(7, -5), e='b')]), 'sing': (3, 1, [P(al=(1, 1), ar=(6, -3), e='b', m='big'), P(al=(1, 1), ar=(7, -5), e='b', m='o', hy=-1)]), 'play': (8, 1, [P(al=(4, 3), ar=(1, 3), look=(0, 1), m='flat'), P(al=(4, 2), ar=(1, 3), look=(0, 1), m='flat', hx=1)]), 'fish': (1, 1, [P(sit=1, al=(5, 0), ar=(6, 0), look=(1, 0)), P(sit=1, al=(5, 1), ar=(6, 1), look=(1, 1))]), 'flap': (12, 1, [P(al=(-8, -5), ar=(8, -5), wing=1.4, y=-1), P(al=(-8, 3), ar=(8, 3), wing=1.4, y=1)]), 'swim': (4, 1, [P(al=(-8, -4), ar=(8, 1), hx=1), P(al=(-8, 1), ar=(8, -4), hx=-1)]),
 'wash': (6, 1, [P(ar=(-1, -7), al=(-2, 4), e='b'), P(ar=(-3, -5), al=(-2, 4), e='b')]), 'peer': (1, 1, [P(ar=(2, -7), look=(1, 0), hx=1, m='flat'), P(ar=(2, -7), look=(1, 0), hx=2, m='o')]), 'scope': (1, 1, [P(al=(6, -5), ar=(4, -5), e='b', hy=-1, m='flat')]), 'pose': (2, 1, [P(al=(-3, 2), ar=(6, -8), m='big', y=-1)]), 'flex': (3, 1, [P(al=(-6, -4), ar=(6, -4), e='h', y=-1), P(al=(-6, -5), ar=(6, -5), e='h', m='big')]), 'puff': (3, 0, [P(m='flat', hy=-1, sq=2, e='b'), P(m='o', hx=3, e='b'), P(m='o', hx=3, e='b')]), 'balance': (5, 1, [P(al=(-8, -1), ar=(8, 0), fl=(3, 3), hx=-1, m='flat'), P(al=(-8, 0), ar=(8, -1), fl=(3, 3), hx=1, m='o')]), 'whistle': (3, 1, [P(m='o', al=(-1, 5), ar=(1, 5), look=(0, -1)), P(m='o', al=(-1, 5), ar=(1, 5), look=(1, -1), hx=1)]), 'stomp': (6, 1, [P(e='a', m='flat', fr=(1, 5), al=(-6, -2), ar=(6, -2)), P(e='a', m='big', y=1, al=(-6, 3), ar=(6, 3))]), 'lean': (1, 1, [P(hx=3, ar=(7, 0), look=(-1, 0)), P(hx=3, ar=(7, 0), e='b')]), 'pocket': (2, 1, [P(al=(-1, 5), ar=(1, 5), e='h', look=(0, 1))])}

# ---- things: drawn with a few strokes each. Colours by a letter; o oval, r box, l stroke, p many-cornered, d dot; its middle in x, its foot at y 0, upwards ----
PAL = {'W': ('ffffff',) * 3, 'w': ('ffffff', 'e4e6f4', 'a8aecb'), 'k': ('5a5470', '2e2a40', '1a1626'), 'g': ('ffe890', 'e0a83a', '94601c'), 'b': ('c89058', '8e5c30', '5a341a'), 'r': ('ff8070', 'd8363a', '8a1a2c'), 'v': ('c890f0', '8a48c8', '542480'), 'u': ('90c8ff', '3e80dc', '224a94'), 'n': ('a0e070', '58a83a', '2e6a28'), 's': ('e8eefa', 'a0acc4', '606a88'), 'y': ('fff8a0', 'ffd83a', 'd89a1a'), 'o': ('ffc070', 'f08a28', 'a85014'), 'i': ('ffd0e0', 'f088b0', 'b04a78'), 'c': ('fff4d8', 'e8d0a0', 'b0905c'), 't': ('a0f4f0', '38c0c8', '1a7484')}
PROPS = dict(l.split(' ', 1) for l in '''
lantern l-1,13,1,13,1k r-3,10,6,2,k r-3,4,6,6,y r-3,2,6,2,k l0,6,0,8,1w
broom l0,6,0,22,2b p-4,0,5,0,3,7,-2,7,g l-3,3,4,3,1r
steed l-9,3,13,3,2b p-9,5,-9,1,-17,-1,-17,7,g l-10,1,-10,5,1r
mop l0,6,0,22,2b p-5,0,6,0,3,6,-2,6,w
book p-7,1,0,0,0,7,-7,8,w p0,0,7,1,7,8,0,7,w l0,0,0,7,1r l-7,0,7,0,1r
umbrella l0,0,0,16,1b p-10,14,10,14,7,20,0,22,-7,20,v l-3,15,-1,20,1w l3,15,1,20,1w
balloon l0,0,0,12,1w o0,17,4,5,r d-2,19,w
kite l-5,0,0,8,1w p0,6,6,14,0,20,-6,14,u l0,7,0,19,1y l-5,14,5,14,1y
lute o-3,4,5,4,b l1,6,9,12,2b o-3,4,1,1,k r9,12,2,3,k
violin o-3,4,3,3,o o1,6,2,2,o l3,8,9,12,1k
bow l0,0,12,6,1c
flute l0,0,12,2,2s d4,1,k d7,1,k d10,2,k
trumpet l0,3,8,3,2g p8,0,12,-1,12,8,8,6,g r3,4,1,3,g
drum r-6,1,12,8,r r-7,8,14,2,w r-7,0,14,2,g
cup r-3,0,6,5,w l4,1,4,3,1w r-3,4,6,1,b
teapot o0,4,5,4,u l5,4,8,7,2u r-1,8,2,2,g l-7,3,-6,6,1u
chair r-5,0,2,8,b r3,0,2,8,b r-5,7,10,2,b r-5,8,2,11,b
table r-10,10,20,2,b r-8,0,2,10,b r6,0,2,10,b
stool r-5,6,10,2,b r-4,0,2,6,b r2,0,2,6,b
bed r-16,3,32,5,r r-17,0,2,10,b r15,0,2,14,b r-16,7,30,2,w r8,8,6,3,w
pillow o0,3,6,3,w
candle r-1,0,3,8,c o0,10,1,2,o d0,9,y
telescope l-2,6,9,12,3g l9,12,12,14,4g l0,0,2,8,1b l5,0,2,8,1b
rod l0,0,16,14,1b l16,14,16,-8,1w
fishy o0,3,5,3,u p4,3,8,6,8,0,u d-3,4,w
boot r-3,3,4,7,b r-3,0,8,4,b
bucket p-4,0,4,0,5,7,-5,7,s l-5,7,0,11,1k l5,7,0,11,1k
mirror o0,14,5,8,g o0,14,3,6,t r-1,0,2,6,g
tophat r-7,0,14,2,k r-4,2,8,8,k r-4,2,8,2,r
party p-4,0,4,0,0,10,v d0,10,y d-1,3,y d1,5,w
crown p-6,0,6,0,6,7,3,3,0,8,-3,3,-6,7,g d0,2,r d-4,2,u d4,2,u
wizard r-9,0,18,2,u p-5,2,5,2,3,14,u d0,6,y d-2,4,y d1,10,y
nightcap p-7,0,6,0,3,6,10,3,3,9,-3,7,i o10,2,2,2,w
pirate p-9,0,9,0,6,6,0,8,-6,6,k d-1,3,w d1,3,w d0,2,w
chef r-6,0,12,4,w o-4,6,3,3,w o4,6,3,3,w o0,7,4,4,w
santa r-7,0,14,3,w p-5,3,5,3,6,9,10,6,r o10,5,2,2,w
helmet o0,3,7,5,y r-9,0,18,2,y
halo o0,1,7,1,y
bucketh p-6,8,6,8,7,0,-7,0,s
sword l0,3,0,18,2s r-3,3,8,2,g r0,0,2,3,b
shield p-5,12,5,12,5,5,0,0,-5,5,u l0,1,0,11,1y l-4,8,4,8,1y
wand l0,0,6,6,1k d7,7,y d7,8,y d8,7,y d6,8,w
ball o0,4,4,4,r l-3,4,3,4,1w
beach o0,5,5,5,w p0,0,0,10,4,8,5,5,r p0,0,0,10,-4,8,-5,5,u
snowball o0,2,2,2,w
yoyo l0,2,0,12,1w o0,2,2,2,r
dice r-3,0,6,6,w d-1,1,k d1,4,k d-1,4,k d1,1,k
card r-3,0,6,8,w d-1,5,r d0,5,r d0,4,r d-1,3,r
barbell l-9,1,9,1,1s r-11,-3,3,9,k r9,-3,3,9,k
board r-9,2,18,2,o o-6,1,1,1,k o6,1,1,1,k
unicycle o0,4,4,4,k o0,4,2,2,c l0,4,0,12,1s r-3,12,6,2,r
snowman o0,5,6,5,w o0,13,4,4,w d-2,14,k d2,14,k l1,13,5,12,1o r-4,17,8,1,k r-2,18,5,4,k
pumpkin o-3,4,3,4,o o3,4,3,4,o o0,4,3,4,o r0,8,2,2,n d-3,5,k d2,5,k l-2,2,2,2,1k
gift r-6,0,12,9,r r-1,0,2,9,y r-7,8,14,2,r l-3,12,0,10,1y l3,12,0,10,1y
cake r-7,0,14,6,c r-7,4,14,3,i l0,7,0,10,1w d0,11,o
cookie o0,3,3,3,b d-1,4,k d1,2,k
apple o0,3,3,3,r l0,6,1,8,1b d2,7,n
cheese p-6,0,6,0,6,6,y d-1,1,o d3,3,o
pie p-7,0,7,0,8,4,-8,4,b o0,4,7,2,o
sandwich r-5,0,10,2,b r-5,2,10,1,n r-5,3,10,1,r o0,5,4,2,b
icecream p-2,6,3,6,0,0,b o0,8,3,3,i
can p-4,0,4,0,4,7,-4,7,n l4,3,9,8,2n l-6,2,-6,6,1n
flower l0,0,0,8,1n o0,10,2,2,y d-3,10,i d3,10,i d0,13,i d0,8,i d2,4,n
sunflower l0,0,0,18,2n o0,20,5,5,y o0,20,2,2,b o3,8,2,1,n
pot p-4,0,4,0,5,6,-5,6,o
sprout l0,0,0,5,1n o-2,6,2,1,n o2,6,2,1,n
tree r-1,0,3,8,b p-9,6,9,6,0,16,n p-7,12,7,12,0,22,n p-4,18,4,18,0,26,n d0,27,y d-4,8,r d3,14,u d-2,19,y d5,8,y
mouse o0,2,4,2,s d-3,3,k o-2,5,1,1,i l4,1,8,3,1i
frog o0,3,4,3,n o-3,6,1,1,n o3,6,1,1,n d-3,6,k d3,6,k
bat o0,4,2,2,k p-2,5,-8,8,-6,3,k p2,5,8,8,6,3,k d-1,5,y d1,5,y
butterfly o-3,4,2,3,o o3,4,2,3,o l0,1,0,6,1k
spider o0,4,3,3,k d-1,4,r d1,4,r l-3,4,-6,0,1k l3,4,6,0,1k l-3,5,-6,7,1k l3,5,6,7,1k l0,7,0,30,1w
snail o2,4,4,4,o o2,4,1,1,b r-5,0,8,2,c l-5,2,-6,5,1c
raven o0,4,4,3,k o-3,7,2,2,k p-5,7,-8,6,-5,6,g d-3,8,w p3,4,8,2,4,2,k l0,0,0,1,1g
duck o1,3,4,3,y o-2,7,2,2,y p-4,7,-7,6,-4,6,o d-2,8,k
bone l-5,2,5,2,2w o-5,1,1,1,w o-5,4,1,1,w o6,1,1,1,w o6,4,1,1,w
skull o0,6,4,4,w r-2,0,5,3,w d-2,6,k d2,6,k d-2,5,k d2,5,k d0,3,k
key o-4,3,3,3,g o-4,3,1,1,k l-1,3,6,3,1g r4,0,1,3,g r6,0,1,3,g
chest r-8,0,16,6,b o0,6,7,4,b r-8,5,16,1,g r-1,3,3,4,g
coin o0,3,3,3,g l0,2,0,4,1y
gem p-4,5,4,5,0,0,t p-4,5,4,5,2,8,-2,8,t
map r-7,0,14,10,c l-5,2,0,6,1r l0,6,4,4,1r d5,7,r d-5,7,n
scroll r-5,1,10,9,c r-6,0,12,2,b r-6,9,12,2,b l-3,6,3,6,1k l-3,4,2,4,1k
letter r-6,0,12,8,w l-5,7,0,3,1k l5,7,0,3,1k d0,3,r
quill l0,0,4,10,1w p1,4,6,12,3,12,w
easel l-6,0,0,24,1b l6,0,0,24,1b r-8,7,16,13,w o-3,14,2,2,y p-7,8,7,8,3,13,n
hammer l0,0,0,9,1b r-3,8,8,3,s
saw p0,2,12,2,12,5,0,8,s r-4,3,4,5,b
plank r-12,0,24,3,b
lens o0,10,4,4,g o0,10,3,3,t l0,0,0,5,2b
camera r-5,0,10,7,k o0,3,2,2,t r-3,7,3,2,k d3,5,r
pad r-6,2,12,4,s r-7,0,4,4,s r3,0,4,4,s d-4,3,k d4,3,r d3,4,u
tv r-8,2,16,13,b r-6,4,11,9,t l-1,15,-5,20,1s l1,15,5,20,1s r-6,0,2,2,k r4,0,2,2,k
clock o0,5,5,5,g o0,5,3,3,w l0,5,0,7,1k l0,5,2,5,1k o-4,10,1,1,g o4,10,1,1,g
hourglass r-4,0,9,1,g r-4,12,9,1,g p-3,1,3,1,0,6,y p-3,11,3,11,0,6,t
bell p-5,1,5,1,3,8,-3,8,g r-1,8,2,2,g d0,0,k
feather l0,0,3,9,1w p1,3,5,11,0,8,w
star p0,12,2,7,7,7,3,4,5,-1,0,2,-5,-1,-3,4,-7,7,-2,7,y
cloud o-5,3,4,3,w o0,5,5,5,w o5,3,4,3,w
crescent o0,6,6,6,y
sock r-2,3,4,8,r r-2,0,7,4,r r-2,10,4,1,w
yarn o0,4,4,4,i l-3,5,3,2,1w l-2,2,3,6,1w
needles l-5,0,5,10,1s l5,0,-5,10,1s r-4,0,8,5,i
plane p-6,3,7,5,-3,8,w p-2,3,7,5,0,0,w
hoop o0,1,9,2,r
rocket r-2,3,4,9,r p-2,12,2,12,0,17,w l0,0,0,3,1b
flag l0,0,0,20,1b p0,12,10,16,0,20,r
trophy p-5,6,5,6,6,13,-6,13,g r-1,2,2,4,g r-4,0,8,2,b
tent p-15,0,15,0,0,18,o p-4,0,4,0,0,11,k
fire l-5,1,5,3,2b l5,1,-5,3,2b p-4,3,4,3,3,8,0,14,-3,8,o o0,5,2,2,y
stick l0,0,11,5,1b o11,5,2,1,w
tub r-13,2,26,9,w r-14,10,28,2,s r-10,0,3,2,g r7,0,3,2,g
foam o-8,2,4,3,w o0,3,5,4,w o8,2,4,3,w
brush l0,0,8,2,1b o9,3,1,1,r
comb r0,0,8,2,b r0,2,1,2,b r2,2,1,2,b r4,2,1,2,b r6,2,1,2,b
megaphone p0,2,8,-1,8,8,0,5,r r-3,2,3,3,w
potion o0,4,4,4,v r-1,8,3,3,s r-1,11,3,2,b d-1,5,i
cauldron o0,6,8,6,k r-9,11,18,2,k o0,12,6,1,n
orb o0,8,5,5,v r-4,0,8,3,g d-2,10,w d1,7,t
box r-8,0,16,12,b l0,0,0,11,1c r-8,8,16,1,c
brick r-6,0,12,5,r
wall r-9,0,8,5,r r1,0,8,5,r r-5,6,10,5,r r-9,12,8,5,r r1,12,8,5,r
door r-7,0,14,24,b r-5,2,10,20,o d3,11,y d3,12,y
banner r-14,0,28,8,r l-14,8,-14,14,1b l14,8,14,14,1b
sign l0,0,0,12,2b r-9,9,18,8,c l-6,14,5,14,1k l-6,12,3,12,1k
web l0,0,0,14,1w l-7,7,7,7,1w l-5,2,5,12,1w l5,2,-5,12,1w o0,7,2,2,w
fan r-1,0,2,6,k o0,10,5,5,s o0,10,1,1,k
crystal p-3,0,3,0,4,8,0,14,-3,8,v
microphone l0,0,0,14,1k r-3,0,7,1,k o0,15,2,2,s
record o0,6,6,6,k o0,6,2,2,r d0,6,w
radio r-7,0,14,8,b o-3,4,2,2,k r2,2,3,4,y l4,8,8,15,1s
egg o0,4,3,4,c d1,5,n d-1,3,n
chick o0,3,3,3,y p3,4,5,3,3,3,o d1,4,k
worm l-4,0,-1,2,2i l-1,2,3,0,2i d3,2,k
ghosty o0,6,4,5,w r-4,0,9,5,w d-2,6,k d2,6,k
tombstone r-6,0,12,10,s o0,10,5,4,s l-3,9,3,9,1k l0,5,0,11,1k
net l0,0,0,10,1b o0,14,4,4,w o0,14,2,2,s
parachute l-6,0,-9,9,1w l6,0,9,9,1w p-11,9,11,9,7,16,0,18,-7,16,r
ladder r-4,0,1,28,b r4,0,1,28,b r-4,4,8,1,b r-4,10,8,1,b r-4,16,8,1,b r-4,22,8,1,b
anvil r-8,8,17,4,k r-3,3,6,5,k r-6,0,12,3,k
cart r-9,4,18,7,b o-5,2,2,2,k o5,2,2,2,k
glasses o-4,2,3,2,k o4,2,3,2,k l-1,3,1,3,1k
moustache o-3,1,3,1,b o3,1,3,1,b d-6,3,b d6,3,b
scarfy r-7,0,14,3,r r-7,-4,3,5,r
cape p-5,14,5,14,9,0,-9,0,r
blanket r-9,0,18,9,u l-7,2,-7,8,1w l0,2,0,8,1w l6,2,6,8,1w
_heart o-2,4,2,2,W o2,4,2,2,W p-4,3,4,3,0,-1,W
_note o-1,1,1,1,W l1,1,1,8,1W l2,8,4,6,1W
_star p0,7,1,4,4,3,1,2,0,-1,-1,2,-4,3,-1,4,W
_leaf p-4,0,-2,4,4,5,2,1,W l-4,0,2,4,1w
_petal o0,1,2,1,W
_snow l-2,2,2,2,1W l0,0,0,4,1W
_zzz l-2,6,2,6,1W l2,6,-2,0,1W l-2,0,2,0,1W
_bubble o0,3,3,3,W d-1,4,W
_soul o0,3,2,3,W p-2,2,2,2,0,-2,W'''.strip().split('\n'))
import re
def prop(s):
    D = Dots(80, 80); X, Y = 40, 60
    for tok in s.split():
        k, rest = tok[0], tok[1:].split(','); c = PAL[re.sub(r'\d', '', rest[-1])]; v = [float(q) for q in rest[:-1]]
        if k == 'o': D.part(oval(X + v[0], Y - v[1], v[2], v[3]), c)
        elif k == 'r': D.part(rect(X + v[0], Y - v[1] - v[3] + 1, v[2], v[3]), c)
        elif k == 'l': D.part(seg(X + v[0], Y - v[1], X + v[2], Y - v[3], int(re.sub(r'\D', '', rest[-1]) or 1)), c)
        elif k == 'p': D.part(poly(*[(X + v[i], Y - v[i + 1]) for i in range(0, len(v), 2)]), c)
        else: D.dot(X + v[0], Y - v[1], c[1])
    D.line('1a1222'); im = D.image()
    if s == PROPS['crescent']: im.paste((0, 0, 0, 0), (0, 0), Dots.image(cut_()))
    if s in (PROPS['hoop'], PROPS['halo'], PROPS['_bubble']): im.paste((0, 0, 0, 0), (0, 0), Dots.image(cut_(s)))
    return im, X, Y
def cut_(s=''):
    if s == PROPS['_bubble']: D = Dots(80, 80); D.part(oval(40, 57, 2, 2) - {(39, 56)}, ('ffffff',) * 3); return D
    D = Dots(80, 80); D.part(oval(43, 52, 5, 5) if not s else oval(40, 59, 6 if s == PROPS['hoop'] else 5, 0 if s == PROPS['halo'] else 1), ('ffffff',) * 3); return D

HAND = dict(wick=(8, 28), grimble=(6, 28), nyx=(6, 29), tumble=(7, 28), pym=(9, 24)); CROWN = dict(wick=15, grimble=10, nyx=9, tumble=8, pym=6)
def holds(who, p):      # where a thing in its right hand is, and one on its head: dots from the middle of its feet, upwards
    y = p['y'] + (4 if p['sit'] else 0) + (1 if p['sit'] and who == 'pym' else 0); a, b = HAND[who]; return a + p['ar'][0], FEET - b - y - p['ar'][1], p['hx'], FEET - CROWN[who] - y - p['sq'] - p['hy']
def pack(items, wide):      # [(key, image, ox, oy)] on one sheet, the tallest first; the same picture twice is there once
    spot = {}; todo = {}; x = y = row = 0
    for k, im, ox, oy in items: todo.setdefault(im.tobytes() + bytes(im.size), im)
    at = {}
    for b, im in sorted(todo.items(), key=lambda q: -q[1].height):
        if x + im.width + 1 > wide: x = 0; y += row + 1; row = 0
        at[b] = (x, y, im); x += im.width + 1; row = max(row, im.height)
    h = -(-(y + row) // 4) * 4; sheet = Image.new('RGBA', (wide, h))
    for x, y, im in at.values(): sheet.paste(im, (x, y))
    for k, im, ox, oy in items: x, y, _ = at[im.tobytes() + bytes(im.size)]; spot[k] = (x, y, im.width, im.height, ox, oy)
    return sheet, spot
def trim(im, cx, fy): b = im.getbbox(); return im.crop(b), cx - b[0], fy - b[1]
def small(im, f): im.quantize(255, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE).save(f, optimize=True)
def main():
    os.makedirs(OUT, exist_ok=True); L = ['/ Made by tools/make_residents.py: who <name> / clip <name> <pictures a second> <goes round> / x y wide high, where in it the middle and the feet are, where its hand is and the top of its head / prop <name> and the same', '']; sheets = {}
    for who, f in WHO.items():
        items = []; grip = {}
        for c, (fps, loop, ps) in CLIPS.items():
            n = len(ps); rep = max(1, 4 // n) if loop and who in ('wick', 'pym') and n < 4 else 1
            for i in range(n * rep):
                p = dict(BASE); p.update(ps[i % n]); p['t'] = (i % 4) / 4 if n * rep >= 4 else i / (n * rep) / (1 if n * rep > 1 else 1); im = f(p).image(); grip[c, i] = holds(who, p)
                if c == 'lie': im = im.rotate(90); items.append(((c, i), *trim(im, CX, 0))); k = items.pop(); items.append((k[0], k[1], k[1].width // 2, k[1].height)); continue
                items.append(((c, i), *trim(im, CX, FEET)))
        if who == 'wick':
            for i in range(4): p = dict(BASE, t=i / 4, hot=-2, e='w', m='sad'); grip['out', i] = holds(who, p); items.append((('out', i), *trim(wick(p).image(), CX, FEET)))
        im, at = pack(items, 512); small(im, f'{OUT}/{who}.png'); sheets[who] = (im, at); L.append(f'who {who}'); last = None
        for (c, i), r in at.items():
            if c != last: fps, loop, _ = CLIPS.get(c, (6, 1, 0)); L.append(f'clip {c} {fps} {loop}'); last = c
            L.append(' '.join(map(str, r + grip[c, i])))
        print(who, im.size, len(at), os.path.getsize(f'{OUT}/{who}.png') >> 10, 'KB')
    items = []
    for n, s in PROPS.items(): im, x, y = prop(s); items.append((n, *trim(im, x, y + 1)))
    im, at = pack(items, 256); small(im, f'{OUT}/props.png'); L += [f'prop {n} ' + ' '.join(map(str, r)) for n, r in at.items()]; open(f'{OUT}/cast.txt', 'w', newline='\n').write('\n'.join(L) + '\n'); print(len(PROPS), 'things', im.size, len(CLIPS), 'clips')
    if len(sys.argv) > 1:
        show = 'stand walk wave dance sit nod lie bow cry angry laugh yawn read climb fall twirl strum fence om'.split(); o = Image.new('RGBA', (len(show) * 46, 5 * 46 + 260), (40, 28, 60, 255))
        for r, (who, (s, a)) in enumerate(sheets.items()):
            for c, k in enumerate(show): x, y, w, h, ox, oy = a[k, 1 if (k, 1) in a else 0]; q = s.crop((x, y, x + w, y + h)); o.paste(q, (c * 46 + 23 - ox, r * 46 + 44 - oy), q)
        x = y = 0
        for n, (a, b, w, h, ox, oy) in at.items():
            if x + w > o.width: x = 0; y += 34
            q = im.crop((a, b, a + w, b + h)); o.paste(q, (x, 5 * 46 + 34 + y - h), q); x += w + 4
        o.resize((o.width * 2, o.height * 2), Image.NEAREST).save(sys.argv[1])
main()
