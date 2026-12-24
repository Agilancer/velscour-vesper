#!/usr/bin/env python3
"""tools/aces_cover.py <its pictures (build/aces)> <out dir>: the console's cover (aces.png, 640x360) and case face (aces-round.png, 512x512) for
Aces of the Hollow, laid from the game's own title, cards and wall. Committed in share/library; run it again only when that art changes."""
import sys, os, math
from PIL import Image, ImageChops, ImageDraw, ImageFilter
src, out = sys.argv[1:3]
def pic(n): return Image.open(f'{src}/{n}.png').convert('RGBA')
def wall(w, h, cx, cy, r, lit=1.25, dark=.10):                   # the hall's own wall, lit from one place
    t = pic('wall4').convert('RGB'); s = Image.new('RGB', (w, h))
    for y in range(0, h, t.height):
        for x in range(0, w, t.width): s.paste(t, (x, y))
    m = Image.radial_gradient('L').resize((int(r * 2), int(r * 2))).point(lambda v: 255 - min(255, v * 255 // 180)); g = Image.new('L', (w, h), 0); g.paste(m, (int(cx - r), int(cy - r)))
    warm = Image.merge('RGB', [c.point(lambda v, k=k: min(255, int(v * k * lit))) for c, k in zip(s.split(), (1.25, .95, .7))]); return Image.composite(warm, s.point(lambda v: int(v * dark)), g)
def card(n, w, a):                                               # a card turned about its foot, its shade under it
    c = pic(n); c = c.resize((w, round(w * c.height / c.width)), Image.LANCZOS); p = Image.new('RGBA', (w * 4, w * 4)); p.paste(c, (p.width // 2 - w // 2, p.height // 2 - c.height)); return p.rotate(-a, Image.BICUBIC)
def lay(im, p, x, y, blur):
    s = Image.new('RGBA', im.size); s.paste((0, 0, 0, 200), (round(x - p.width / 2 + blur * .6), round(y - p.height / 2 + blur)), p.getchannel('A')); im.alpha_composite(s.filter(ImageFilter.GaussianBlur(blur))); q = Image.new('RGBA', im.size); q.paste(p, (round(x - p.width / 2), round(y - p.height / 2)), p); im.alpha_composite(q)
def fan(im, names, x, y, w, spread):
    n = len(names)
    for i, k in enumerate(names): lay(im, card(k, w, (i - (n - 1) / 2) * spread), x + (i - (n - 1) / 2) * w * .16, y, w / 16)
K = 2                                                            # drawn twice as large, then brought down
im = wall(640 * K, 360 * K, 320 * K, 190 * K, 330 * K, 1.0).convert('RGBA'); fan(im, ['graves_a', 'tides_a', 'joker_big', 'embers_a', 'blades_a'], 320 * K, 404 * K, 136 * K, 17)
t = pic('title'); t = t.crop(t.getbbox()); w = 520 * K; t = t.resize((w, round(w * t.height / t.width)), Image.LANCZOS); g = Image.new('RGBA', im.size); g.paste((0, 0, 0, 255), (60 * K, 10 * K), t.getchannel('A')); g = g.filter(ImageFilter.GaussianBlur(9 * K)); im.alpha_composite(g); im.alpha_composite(g); im.alpha_composite(t, (60 * K, 8 * K))
im.convert('RGB').resize((640, 360), Image.LANCZOS).quantize(160, dither=Image.Dither.NONE).save(f'{out}/aces.png', optimize=True)
im = wall(1024, 1024, 512, 520, 620, 1.15, .06).convert('RGBA'); fan(im, ['joker_big', 'embers_a', 'blades_a'], 500, 850, 400, 17)
im.convert('RGB').resize((512, 512), Image.LANCZOS).quantize(160, dither=Image.Dither.NONE).save(f'{out}/aces-round.png', optimize=True)
im = wall(1920, 1080, 960, 470, 1050, 1.0).convert('RGBA'); fan(im, ['graves_a', 'tides_a', 'joker_big', 'embers_a', 'blades_a'], 1080, 900, 430, 15)
im.convert('RGB').resize((1280, 720), Image.LANCZOS).quantize(200, dither=Image.Dither.NONE).save(f'{out}/aces-wide.png', optimize=True)   # the same with no name on it: behind the loading screen, and behind home if one likes
print({f: os.path.getsize(f'{out}/{f}') for f in ('aces.png', 'aces-round.png', 'aces-wide.png')})
