#!/usr/bin/env python3
# tools/cdogs_cover.py [out folder]: C-Dogs SDL's cover, wide picture and case face, photographed in the game itself (build/cdogs) while tests/cdogs_play.py's players fight, with the game's own logo.
# Pictures and logo: Cong Xu, Ronny Wester and others; CC0 and CC BY (share/cdogs/licences and the notes beside the pictures).
import os, random, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
out = sys.argv[1] if len(sys.argv) > 1 else 'share/library'; sys.argv = sys.argv[:1]; sys.path.insert(0, 'tests'); import cdogs_play
d = tempfile.mkdtemp(); logo = Image.open('build/cdogs/share/graphics/logo.png').convert('RGBA')
def moment(campaign, chance, step):
    g = cdogs_play.Game(); g.begin([0, 0, campaign], 4); r = random.Random(chance); g.say('look 1')
    for _ in range(step + 1): g.fight(r, 4, 1)
    f = f'{d}/{campaign}-{chance}-{step}.bmp'; g.say(f'shot {f}'); g.state(); g.end(); im = Image.open(f).convert('RGB'); return im.resize((im.width // 2, im.height // 2), Image.NEAREST)      # (the game's own dots, 512 x 384)
def big(im, k): return im.resize((im.width * k, im.height * k), Image.NEAREST)
def save(im, name, n): im.convert('RGB').quantize(n, dither=Image.Dither.NONE).save(f'{out}/{name}', optimize=True); print(name, im.size, os.path.getsize(f'{out}/{name}'))
with ThreadPoolExecutor(3) as ex: forest, ship, base = ex.map(lambda a: moment(*a), [(14, 2, 5), (12, 1, 15), (3, 1, 23)])
def signed(im, k, at): im = im.convert('RGBA'); l = big(logo, k); im.alpha_composite(l, at); return im
save(signed(big(forest.crop((96, 116, 416, 296)), 2), 3, (200, 12)), 'cdogs.png', 200)
save(big(ship.crop((96, 112, 352, 256)), 5), 'cdogs-wide.png', 200)
save(signed(big(forest.crop((160, 128, 288, 256)), 4), 4, (96, 20)), 'cdogs-round.png', 200)
