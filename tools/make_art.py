#!/usr/bin/env python3
"""Paints every picture the console's own screens use, into share/art/. Run it after changing it; the PNGs are committed.

    python3 tools/make_art.py [path to a Vesperwrithe checkout]     (the checkout is only needed for Vesperwrithe's cover)

The mark is Velscour's V twice over, interlaced: the left stroke of each is the broad one and takes the light (gold),
the right one is thin and lies in shadow (blood). Over the crossing stands the evening star, Vesper.
"""
import math, os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'share', 'art')
os.makedirs(OUT, exist_ok=True)
GOLD, GOLD_HI, GOLD_LO = (222, 178, 104), (255, 236, 190), (140, 88, 44)
BLOOD, BLOOD_LO, IVORY = (178, 30, 42), (84, 12, 24), (244, 236, 222)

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

def mark(S):
    """The interlaced VV, S px square, on nothing."""
    im = np.zeros((S, S, 4), np.float32); u = S / 100.0
    top, bot, wide, thin, gap = 27 * u, 88 * u, 13.5 * u, 4.6 * u, 1.9 * u
    def vee(x0):   # its three corners: head of the broad stroke, foot, head of the thin one
        ax = x0 + 27 * u
        broad = [(x0, top), (x0 + wide, top), (ax + wide * .52, bot - 9 * u), (ax + 3.2 * u, bot)]
        fine = [(ax + 3.2 * u, bot), (ax + wide * .52 - 2.2 * u, bot - 14.5 * u), (x0 + 49 * u - thin, top), (x0 + 49 * u, top)]
        serif = [(x0 - 4.2 * u, top), (x0 + wide + 4.2 * u, top), (x0 + wide + 1.2 * u, top + 2.3 * u), (x0 + 1.4 * u, top + 2.3 * u)]
        serif2 = [(x0 + 49 * u - thin - 4.4 * u, top), (x0 + 49 * u + 4.4 * u, top), (x0 + 49 * u - .2 * u, top + 2.0 * u), (x0 + 49 * u - thin - .8 * u, top + 2.0 * u)]
        return broad, fine, serif, serif2
    lit = grad(S, S, [(.27, GOLD_HI), (.42, GOLD), (.70, (196, 132, 66)), (.90, GOLD_LO)])
    dark = grad(S, S, [(.27, (214, 52, 56)), (.55, BLOOD), (.90, BLOOD_LO)])
    A, B = vee(8 * u), vee(35 * u)
    def swell(p, g):   # the same stroke, fattened sideways, to cut a gap where it passes over another
        cx = sum(x for x, _ in p) / len(p); return [(x + (g if x > cx else -g), y) for x, y in p]
    def lay(p, col): over(im, poly_mask((S, S), p), col)
    def cut(p): im[..., 3] *= 1 - poly_mask((S, S), p)
    lay(A[1], dark); lay(A[3], dark); lay(B[1], dark); lay(B[3], dark)
    cut([(B[0][0][0] - gap, top + 3 * u), (B[0][1][0] + gap, top + 3 * u), (B[0][2][0] + gap, bot), (B[0][3][0] - gap, bot)])
    lay(B[1], dark); lay(B[0], lit); lay(B[2], lit); lay(A[0], lit); lay(A[2], lit)
    # the light along the outer edge of each broad stroke
    for V in (A, B):
        a, b = V[0][0], V[0][3]; lay([a, (a[0] + 1.1 * u, a[1]), (b[0] + .2 * u, b[1] - 3 * u), b], (255, 246, 220))
    s = star((S, S), 59.6 * u, 14 * u, 13 * u); over(im, s, (255, 248, 230))
    return Image.fromarray((np.clip(im, 0, 1) * 255 + .5).astype(np.uint8), 'RGBA')

def noise_tile(n=128, seed=3):                 # seamless cloud, for the fog behind the home screen
    r = np.random.default_rng(seed); f = np.fft.fft2(r.normal(size=(n, n))); k = np.hypot(*np.meshgrid(np.fft.fftfreq(n) * n, np.fft.fftfreq(n) * n))
    v = np.real(np.fft.ifft2(f / np.maximum(k, 1.5) ** 1.75 * (k > 0))); v = (v - v.mean()) / v.std(); fine = r.random((n, n))
    return Image.fromarray(np.dstack([np.clip(v * 48 + 128, 0, 255), fine * 255]).astype(np.uint8), 'LA')

# ---- cards: 640 x 360, dusk with one thing in it ----
CW, CH = 640, 360
def dusk(cx=.5, glow=(150, 34, 38), low=(34, 12, 24), high=(9, 7, 14), hy=.92, amp=.85):
    y, x = np.mgrid[0:CH, 0:CW].astype(np.float32); x /= CW; y /= CH
    base = grad(CH, CW, [(0, high), (.62, lerp(high, low, .7)), (1, low)]) / 255
    g = np.exp(-(((x - cx) / .48) ** 2 + ((y - hy) / .30) ** 2)); im = base + g[..., None] * np.array(glow) / 255 * amp
    return im
def add(im, m, rgb, k=1.0): im += m[..., None] * np.array(rgb, np.float32) / 255 * k
def ring_field(cx, cy, rx, ry, rot=0):
    y, x = np.mgrid[0:CH, 0:CW].astype(np.float32); x = x + .5 - cx; y = y + .5 - cy; c, s = math.cos(rot), math.sin(rot); X = x * c + y * s; Y = -x * s + y * c
    q = np.hypot(X / rx, Y / ry); g = np.hypot(X / rx ** 2, Y / ry ** 2) / np.maximum(q, 1e-5); return (q - 1) / np.maximum(g, 1e-5), X, Y   # about how many px from the line
def line(d, w=1.0): return np.clip(w * .5 + .5 - np.abs(d), 0, 1)
def finish(im, name):
    r = np.random.default_rng(1).random((CH, CW, 1)); Image.fromarray((np.clip(im, 0, 1) * 255 + r).clip(0, 255).astype(np.uint8), 'RGB').save(os.path.join(OUT, name), optimize=True)

def card_web():                                # a world in lines, the evening star on its limb
    im = dusk(.5, (120, 40, 34), hy=1.0); cx, cy, R = 320, 372, 250
    d, X, Y = ring_field(cx, cy, R, R); inside = np.clip(-d, 0, 1); im *= (1 - inside * .55)[..., None]
    add(im, np.exp(-np.maximum(d, 0) / 26) * (d > 0), (214, 120, 62), .55); add(im, inside * np.clip(1 + d / 90, 0, 1) ** 3, (190, 70, 44), .5)
    for k in (.18, .40, .60, .78, .92): e, _, _ = ring_field(cx, cy, R * k, R); add(im, line(e, 1.1) * inside, GOLD, .40)
    for k in (-.86, -.68, -.46, -.22): h = R * math.sqrt(1 - k * k); e, _, _ = ring_field(cx, cy + R * k * .97, h, h * .20); add(im, line(e, 1.1) * inside * (np.mgrid[0:CH, 0:CW][0] < cy + R * k + h * .2 + 40), GOLD, .34)
    add(im, line(d, 2.0), GOLD_HI, .9); s = star((CW, CH), 452, 160, 74); add(im, s, (255, 242, 214), 1.1); y, x = np.mgrid[0:CH, 0:CW]; add(im, np.exp(-((x - 452) ** 2 + (y - 160) ** 2) / 1500.), (255, 190, 120), .4)
    finish(im, 'app_web.png')
def card_settings():                           # an astrolabe
    im = dusk(.5, (110, 44, 30), hy=.5, amp=.6); cx, cy = 320, 180; y, x = np.mgrid[0:CH, 0:CW].astype(np.float32); a = np.arctan2(y - cy, x - cx)
    for R, w, k in ((132, 2.2, .95), (118, 1, .45), (84, 1.4, .7), (22, 1.6, .9)): d, _, _ = ring_field(cx, cy, R, R); add(im, line(d, w), GOLD, k)
    r = np.hypot(x - cx, y - cy); n = 72; t = np.abs((a * n / (2 * math.pi)) % 1 - .5) * 2; major = np.abs((a * 12 / (2 * math.pi)) % 1 - .5) * 2
    add(im, ((r > 118) & (r < 126)) * np.clip((t - 1) * r * 2 * math.pi / n / 2 + 1.0, 0, 1), GOLD, .6); add(im, ((r > 118) & (r < 132)) * np.clip((major - 1) * r * 2 * math.pi / 24 + 1.3, 0, 1), GOLD_HI, .8)
    for rx, ry, rot, k in ((84, 42, .5, .75), (118, 64, -.42, .5)): d, _, _ = ring_field(cx, cy, rx, ry, rot); add(im, line(d, 1.5), (226, 120, 70), k)
    c, s = math.cos(-.95), math.sin(-.95); X = (x - cx) * c + (y - cy) * s; Y = -(x - cx) * s + (y - cy) * c; add(im, np.clip(1.6 * (1 - np.abs(X) / 150) * 3 - np.abs(Y) + .5, 0, 1) * (np.abs(X) < 150) * (r > 22), GOLD_HI, .95)
    add(im, star((CW, CH), cx, cy, 40), (255, 242, 214), 1); add(im, np.exp(-(r / 60) ** 2), (220, 120, 60), .35); finish(im, 'app_settings.png')
def card_power():                              # the sun gone behind the dark
    im = dusk(.5, (70, 16, 24), hy=.5, amp=.5); cx, cy, R = 320, 180, 92; d, X, Y = ring_field(cx, cy, R, R); a = np.arctan2(Y, X)
    lobes = .72 + .14 * np.cos(3 * a + .6) + .14 * np.cos(5 * a - 1.1); out = np.maximum(d, 0)
    add(im, np.exp(-out / (20 * lobes)) * (d > 0), (255, 176, 104), .85); add(im, np.exp(-out / (74 * lobes)) * (d > 0), (176, 44, 40), .8)
    im *= (1 - np.clip(.5 - d, 0, 1) * .96)[..., None]; add(im, line(d, 2.2), (255, 232, 196), .95); add(im, star((CW, CH), cx + R * math.cos(-.72), cy + R * math.sin(-.72), 66), (255, 244, 222), 1.1); finish(im, 'app_power.png')
def card_blank():                              # a game with no cover of its own: dusk, a horizon, the star
    im = dusk(.5, (128, 34, 36), hy=1.02); y, x = np.mgrid[0:CH, 0:CW].astype(np.float32)
    for k, a in ((-1, .20), (1, .20)): add(im, np.exp(-(np.abs((x - 320) * k * .66 - (330 - y)) / 9)) * np.clip((330 - y) / 330, 0, 1) * ((x - 320) * k > 0), (206, 104, 60), a)
    add(im, star((CW, CH), 320, 96, 54), (255, 242, 214), .9); finish(im, 'blank.png')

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

def splash():                                  # the kernel's own first picture: at most 224 colours, 24-bit, uncompressed
    im = Image.new('RGB', (1280, 720), (5, 4, 9)); m = mark(1024).resize((300, 300), Image.LANCZOS); im.paste(m, (490, 196), m)
    im.quantize(200, dither=Image.Dither.NONE).convert('RGB').save(os.path.join(OUT, 'splash.png'), optimize=True)

if __name__ == '__main__':
    m = mark(1024); m.resize((512, 512), Image.LANCZOS).save(os.path.join(OUT, 'mark.png'), optimize=True); noise_tile().save(os.path.join(OUT, 'noise.png')); icons(); splash()
    for f in (card_web, card_settings, card_power, card_blank): f()
    if len(sys.argv) > 1: cover_vesperwrithe(sys.argv[1])
