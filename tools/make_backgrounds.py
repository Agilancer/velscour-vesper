#!/usr/bin/env python3
"""The living backgrounds' pictures, out of Vesperwrithe's own skies: python3 tools/make_backgrounds.py <vesperwrithe checkout>
Writes share/backgrounds/. How they stand and move is src/ui/scene.c; here they are only gathered: pixel for pixel, cut to
what a view of 360 rows shows, and stored with a palette (which loses nothing: they never have more than 256 colours)."""
import os, re, sys
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__)); OUT = os.path.join(HERE, '..', 'share', 'backgrounds'); os.makedirs(OUT, exist_ok=True); SKY = os.path.join(sys.argv[1], 'assets', 'sky')
want = {}                                                # which pictures, and how many rows of each are ever seen: read from the scenes themselves
for f, k, y in re.findall(r'\{"(\w+)", \'(\w)\', (-?[\d.]+)', open(os.path.join(HERE, '..', 'src', 'ui', 'scene.c')).read()): want[f] = max(want.get(f, 0), 400 if k in 'nma' else float(y) + 14)
total = 0
for f, rows in sorted(want.items()):
    im = Image.open(os.path.join(SKY, f + '.png')).convert('RGBA'); im = im.crop((0, 0, im.width, min(im.height, int(rows)))); px = im.load(); pal = {}
    for y in range(im.height):
        for x in range(im.width):
            c = px[x, y]; c = c if c[3] else (0, 0, 0, 0); pal.setdefault(c, len(pal))
    if len(pal) > 256: im.save(f'{OUT}/{f}.png', optimize=True)
    else:
        o = Image.new('P', im.size); o.putdata([pal[c if c[3] else (0, 0, 0, 0)] for c in im.getdata()]); o.putpalette([v for c in pal for v in c[:3]]); o.info['transparency'] = bytes(c[3] for c in pal); o.save(f'{OUT}/{f}.png', optimize=True, transparency=bytes(c[3] for c in pal))
    b = Image.open(f'{OUT}/{f}.png').convert('RGBA'); same = all(p == q or not (p[3] or q[3]) for p, q in zip(b.getdata(), im.getdata())); assert same, f; total += os.path.getsize(f'{OUT}/{f}.png')
for f in os.listdir(OUT):
    if f.endswith('.png') and f[:-4] not in want: os.remove(os.path.join(OUT, f)); print('gone', f)
print(len(want), 'pictures,', total // 1024, 'KB')
