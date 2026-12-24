#!/usr/bin/env python3
"""Paints every picture the console's own screens use, into share/art/. Run it after changing it; the PNGs are committed.

    python3 tools/make_art.py [path to a Vesperwrithe checkout]     (the checkout is only needed for Vesperwrithe's cover)

The V, the ring and all else that comes from the console's own case is tools/make_case_art.py's; run that one first.
"""
import math, os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'share', 'art')
os.makedirs(OUT, exist_ok=True)
GOLD, BRONZE = (232, 188, 85), (150, 98, 34)

def lerp(a, b, t): return tuple(a[i] + (b[i] - a[i]) * t for i in range(len(a)))
def save(im, name, **k): im.save(os.path.join(OUT, name), optimize=True, **k)

def poly_mask(size, pts, ss=4):
    m = Image.new('L', (size[0] * ss, size[1] * ss)); ImageDraw.Draw(m).polygon([(x * ss, y * ss) for x, y in pts], fill=255)
    return np.asarray(m.resize(size, Image.LANCZOS), np.float32) / 255

def over(dst, mask, rgb):                      # straight colour (H,W,3 or a triple) laid over an RGBA float picture
    rgb = np.asarray(rgb, np.float32) / 255
    a = mask[..., None]; da = dst[..., 3:4]; na = a + da * (1 - a)
    dst[..., :3] = np.where(na > 0, (rgb * a + dst[..., :3] * da * (1 - a)) / np.maximum(na, 1e-6), 0); dst[..., 3:4] = na

def grad(h, w, stops):                         # a vertical run of colours
    y = np.linspace(0, 1, h); c = np.stack([np.interp(y, [s[0] for s in stops], [s[1][i] for s in stops]) for i in range(3)], -1)
    return np.repeat(c[:, None, :], w, 1)

def star(size, cx, cy, R, thin=0.085, turn=0.0, inner=0.42):   # a glint: four long rays, four short ones
    y, x = np.mgrid[0:size[1], 0:size[0]].astype(np.float32); x = x + .5 - cx; y = y + .5 - cy
    def ray(px, py, r): return np.clip(1 - np.abs(px) / r, 0, 1) ** 2.2 * np.exp(-(py / (r * thin * np.clip(1.02 - np.abs(px) / r, .02, 1))) ** 2)
    s = ray(x, y, R) + ray(y, x, R); c = math.sqrt(.5)
    s += .55 * (ray((x + y) * c, (x - y) * c, R * inner) + ray((x - y) * c, (x + y) * c, R * inner))
    return np.clip(s + np.exp(-(x * x + y * y) / (R * .05) ** 2), 0, 1)

def noise_tile(n=128, seed=3):                 # seamless cloud, for the fog behind the home screen
    r = np.random.default_rng(seed); f = np.fft.fft2(r.normal(size=(n, n))); k = np.hypot(*np.meshgrid(np.fft.fftfreq(n) * n, np.fft.fftfreq(n) * n))
    v = np.real(np.fft.ifft2(f / np.maximum(k, 1.5) ** 1.75 * (k > 0))); v = (v - v.mean()) / v.std(); fine = r.random((n, n))
    return Image.fromarray(np.dstack([np.clip(v * 48 + 128, 0, 255), fine * 255]).astype(np.uint8), 'LA')

def blank():                                   # a game with no cover of its own: the deck, and a ring with nothing in it yet (640 x 360)
    W, H = 640, 360; y, x = np.mgrid[0:H, 0:W].astype(np.float32); base = grad(H, W, [(0, (52, 28, 92)), (1, (20, 10, 42))]) / 255; r = np.hypot(x - 320, y - 150)
    for R, w, k, c in ((104, 5, .55, BRONZE), (104, 1.4, .9, GOLD)): base += (np.clip(w - np.abs(r - R), 0, 1) * k)[..., None] * (np.array(c) / 255 - base)
    base += (np.exp(-((r - 104) / 26) ** 2) * .10)[..., None] * np.array((190, 60, 60)) / 255; f = np.random.default_rng(1).random((H, W, 1)); Image.fromarray((np.clip(base, 0, 1) * 254 + f).astype(np.uint8), 'RGB').save(os.path.join(OUT, 'blank.png'), optimize=True)

def cover_vesperwrithe(root):                  # his own title art, doubled pixel for pixel, never smoothed
    t = lambda n: Image.open(f'{root}/assets/title/{n}.png').convert('RGBA'); W, H = 320, 180; im = Image.new('RGBA', (W, H), (4, 3, 12, 255))
    def lay(p, k, xy=(0, 0)): p.putalpha(p.getchannel('A').point(lambda a: int(a * k))); im.alpha_composite(p, xy)     # (at the strength the title screen has it, not the picture's own)
    glow = t('glow'); lay(glow.crop(((glow.width - W) // 2, (glow.height - H) // 2 + 6, (glow.width + W) // 2, (glow.height + H) // 2 + 6)), .42)
    for n, y, x, k in (('fog_far', 40, 60, .55), ('fog_mid', 74, 130, .6)): f = t(n); lay(f.crop((x, 0, x + W, min(f.height, H - y))), k, (0, y))
    logo = t('logo_s_lit'); im.alpha_composite(logo, ((W - logo.width) // 2, 36)); f = t('fog_near'); lay(f.crop((40, 0, 40 + W, min(f.height, H - 112))), .7, (0, 112))
    os.makedirs(os.path.join(OUT, '..', 'library'), exist_ok=True); im.convert('RGB').resize((640, 360), Image.NEAREST).save(os.path.join(OUT, '..', 'library', 'vesperwrithe.png'), optimize=True)

# ---- icons: one alpha strip of 64 px cells; the order is the enum in src/ui/ui.h ----
def icons():
    n, SS = 64, 8; cells = []; P = lambda v: v * SS
    def cell(fn): im = Image.new('L', (n * SS, n * SS)); d = ImageDraw.Draw(im); fn(d); cells.append(im.resize((n, n), Image.LANCZOS))
    W = 4.4
    def ln(d, pts, w=W, f=255):
        d.line([(P(x), P(y)) for x, y in pts], fill=f, width=int(P(w)), joint='curve')
        for x, y in (pts[0], pts[-1]): d.ellipse([P(x - w / 2), P(y - w / 2), P(x + w / 2), P(y + w / 2)], fill=f)
    def arc(d, cx, cy, r, a, b, w=W, f=255): d.arc([P(cx - r), P(cy - r), P(cx + r), P(cy + r)], a, b, fill=f, width=int(P(w)))
    def dot(d, cx, cy, r, f=255): d.ellipse([P(cx - r), P(cy - r), P(cx + r), P(cy + r)], fill=f)
    def rr(d, x, y, w, h, r, f=None, o=255, t=W): d.rounded_rectangle([P(x), P(y), P(x + w), P(y + h)], P(r), fill=f, outline=o if t else None, width=int(P(t)))
    def wifi(k):
        def f(d):
            dot(d, 32, 48, 4)
            for i, r in enumerate((14, 25, 36)): arc(d, 32, 50, r, 225, 315, W, 255 if i < k else 70)
        return f
    for k in range(4): cell(wifi(k))
    def cable(d): rr(d, 14, 26, 36, 24, 4); ln(d, [(32, 26), (32, 14)]); [ln(d, [(x, 42), (x, 48)], 3) for x in (24, 32, 40)]
    def pad(d):
        d.polygon([(P(x), P(y)) for x, y in ((14, 24), (20, 19), (44, 19), (50, 24), (57, 44), (53, 50), (47, 48), (40, 39), (24, 39), (17, 48), (11, 50), (7, 44))], fill=255)
        ln(d, [(17, 29), (25, 29)], 3, 0); ln(d, [(21, 25), (21, 33)], 3, 0); dot(d, 41, 26, 2.3, 0); dot(d, 45.5, 30.5, 2.3, 0)
    def blue(d): ln(d, [(20, 21), (43, 43), (32, 54), (32, 10), (43, 21), (20, 43)], 3.8)
    def lock(d): rr(d, 16, 28, 32, 24, 4, 255); d.arc([P(22), P(12), P(42), P(40)], 180, 360, fill=255, width=int(P(W)))
    def speaker(d): d.polygon([(P(x), P(y)) for x, y in ((10, 25), (19, 25), (31, 14), (31, 50), (19, 39), (10, 39))], fill=255); arc(d, 31, 32, 12, -45, 45); arc(d, 31, 32, 22, -45, 45)
    def screen(d): rr(d, 8, 13, 48, 32, 4); ln(d, [(24, 53), (40, 53)])
    def chip(d): rr(d, 18, 18, 28, 28, 3); [ln(d, p, 3) for k in (25, 32, 39) for p in ([(k, 10), (k, 16)], [(k, 48), (k, 54)], [(10, k), (16, k)], [(48, k), (54, k)])]; dot(d, 32, 32, 5)
    def power(d): arc(d, 32, 34, 20, -55, 235); ln(d, [(32, 10), (32, 30)])
    def plus(d): ln(d, [(32, 14), (32, 50)]); ln(d, [(14, 32), (50, 32)])
    def globe(d): arc(d, 32, 32, 22, 0, 360, 3.6); d.ellipse([P(22), P(10), P(42), P(54)], outline=255, width=int(P(3.2))); ln(d, [(10, 32), (54, 32)], 3.2)
    def down(d): ln(d, [(32, 10), (32, 38)]); ln(d, [(20, 27), (32, 39), (44, 27)]); ln(d, [(14, 52), (50, 52)])
    def check(d): ln(d, [(14, 33), (27, 46), (50, 19)], 5)
    def warn(d): ln(d, [(32, 11), (55, 51), (9, 51), (32, 11)], 4); ln(d, [(32, 26), (32, 37)], 4); dot(d, 32, 44, 2.4)
    def chev(d): ln(d, [(25, 14), (43, 32), (25, 50)], 5)
    def bksp(d): ln(d, [(22, 14), (56, 14), (56, 50), (22, 50), (6, 32), (22, 14)], 4); ln(d, [(29, 24), (45, 40)], 4); ln(d, [(45, 24), (29, 40)], 4)
    def shift(d): ln(d, [(32, 10), (54, 33), (42, 33), (42, 52), (22, 52), (22, 33), (10, 33), (32, 10)], 4)
    def trash(d): ln(d, [(12, 18), (52, 18)]); ln(d, [(25, 18), (25, 11), (39, 11), (39, 18)], 4); ln(d, [(17, 20), (20, 53), (44, 53), (47, 20)], 4)
    def refresh(d): arc(d, 32, 32, 19, -30, 260); d.polygon([(P(x), P(y)) for x, y in ((42, 9), (56, 20), (39, 27))], fill=255)
    def play(d): d.polygon([(P(x), P(y)) for x, y in ((20, 12), (52, 32), (20, 52))], fill=255)
    def out(d): ln(d, [(30, 12), (12, 12), (12, 52), (30, 52)]); ln(d, [(26, 32), (54, 32)]); ln(d, [(43, 20), (55, 32), (43, 44)])
    def find(d): arc(d, 27, 27, 16, 0, 360); ln(d, [(39, 39), (53, 53)], 5.4)
    def meter(d): arc(d, 32, 40, 24, 180, 360); ln(d, [(32, 40), (43, 25)]); dot(d, 32, 40, 4)
    def leaf(d): d.pieslice([P(10), P(10), P(54), P(54)], 0, 360, outline=255, width=int(P(W))); ln(d, [(32, 18), (32, 33), (42, 39)], 4)
    for f in (cable, pad, blue, lock, speaker, screen, chip, power, plus, globe, down, check, warn, chev, bksp, shift, trash, refresh, play, out, find, meter, leaf): cell(f)
    strip = Image.new('L', (512, 256))
    for i, c in enumerate(cells): strip.paste(c, (i % 8 * 64, i // 8 * 64))
    strip.save(os.path.join(OUT, 'icons.png'), optimize=True); print(len(cells), 'icons')

def splash():                                  # the kernel's own first picture: at most 224 colours, 24-bit, uncompressed. The V stands where the start-up takes it over (src/ui/pages.c, boot_draw)
    im = Image.new('RGB', (1280, 720), (0, 0, 0)); m = Image.open(os.path.join(OUT, 'case', 'v.png')).resize((480, 480), Image.LANCZOS); im.paste(m, (400, 61), m)
    im.quantize(200, dither=Image.Dither.NONE).convert('RGB').save(os.path.join(OUT, 'splash.png'), optimize=True)

if __name__ == '__main__':
    noise_tile().save(os.path.join(OUT, 'noise.png')); icons(); splash(); blank()
    if len(sys.argv) > 1: cover_vesperwrithe(sys.argv[1])
