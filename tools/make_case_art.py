#!/usr/bin/env python3
"""The screens' furniture, photographed from the console's own case: its lid seen from straight above, at dusk.
   python3 tools/make_case_art.py <folder with the case's STL files> [part ...]        writes share/art/case/
The case is Agilancer/vesperwrithe, hardware/vesper/stl: millimetres, each piece as it lies on the printer's bed. A piece is
drawn into a map of heights and slopes (no camera, no perspective: one millimetre is so many pixels) and lit from those maps."""
import glob, os, sys
import numpy as np
from PIL import Image
from scipy import ndimage as nd
HERE = os.path.dirname(os.path.abspath(__file__)); OUT = os.path.join(HERE, '..', 'share', 'art', 'case'); os.makedirs(OUT, exist_ok=True)
SRC = sys.argv[1]; WANT = sys.argv[2:]; SS = int(os.environ.get('SS', 2)); HALF = float(os.environ.get('HALF', 1))   # drawn at twice the size, then brought down (SS=1 HALF=.5 for a quick look)


def piece(name, turn=0, over=False, at=(0, 0, 0), grow=1):
    """A piece's triangles, stood where it goes: turned about its own middle, turned over, moved."""
    b = open(glob.glob(f'{SRC}/{name}_*.stl')[0], 'rb').read(); n = int.from_bytes(b[80:84], 'little')
    v = np.frombuffer(b[84:84 + 50 * n], dtype=np.dtype([('n', '<f4', 3), ('v', '<f4', (3, 3)), ('a', '<u2')]))['v'].astype(float)
    if over: v = (v * np.array([-1, 1, -1]))
    a = np.radians(turn); v = v @ np.array([[np.cos(a), -np.sin(a), 0], [np.sin(a), np.cos(a), 0], [0, 0, 1]]).T
    return v * grow + np.array(at, float)


class Maps:
    """Heights and slopes of what is seen from above, over a window of the lid: `mm` pixels a millimetre, its middle at (cx, cy)."""
    def __init__(s, w, h, mm, cx=0, cy=0):
        s.w, s.h, s.k, s.cx, s.cy = int(w * HALF) * SS, int(h * HALF) * SS, mm * HALF * SS, cx, cy; s.z = np.full((s.h, s.w), -1e3, np.float32); s.n = np.zeros((s.h, s.w, 3), np.float32); s.n[..., 2] = 1; s.m = np.zeros((s.h, s.w), np.uint8)

    def lay(s, v, mat):
        n = np.cross(v[:, 1] - v[:, 0], v[:, 2] - v[:, 0]); ln = np.linalg.norm(n, axis=1); ok = (ln > 1e-9) & (n[:, 2] / np.maximum(ln, 1e-9) > 1e-4); v, n = v[ok], n[ok] / ln[ok][:, None]
        X, Y, Z = (v[..., 0] - s.cx) * s.k + s.w / 2, s.h / 2 - (v[..., 1] - s.cy) * s.k, v[..., 2]
        for i in range(len(v)):
            x, y, zz = X[i], Y[i], Z[i]; x0, x1 = max(0, int(np.floor(x.min()))), min(s.w - 1, int(np.ceil(x.max()))); y0, y1 = max(0, int(np.floor(y.min()))), min(s.h - 1, int(np.ceil(y.max())))
            if x1 < x0 or y1 < y0: continue
            d = (y[1] - y[2]) * (x[0] - x[2]) + (x[2] - x[1]) * (y[0] - y[2])
            if abs(d) < 1e-9: continue
            gx, gy = np.arange(x0, x1 + 1) + .5, (np.arange(y0, y1 + 1) + .5)[:, None]
            a = ((y[1] - y[2]) * (gx - x[2]) + (x[2] - x[1]) * (gy - y[2])) / d; b = ((y[2] - y[0]) * (gx - x[2]) + (x[0] - x[2]) * (gy - y[2])) / d; c = 1 - a - b
            q = a * zz[0] + b * zz[1] + c * zz[2]; w = s.z[y0:y1 + 1, x0:x1 + 1]; m = (a >= -1e-6) & (b >= -1e-6) & (c >= -1e-6) & (q > w); w[m] = q[m]; s.n[y0:y1 + 1, x0:x1 + 1][m] = n[i]; s.m[y0:y1 + 1, x0:x1 + 1][m] = mat
        return s


SHELL, VIOLET, GOLD, RED = 1, 2, 3, 4
BODY = {SHELL: (.40, .385, .43), VIOLET: (.115, .058, .270), RED: (.36, .022, .030)}
unit = lambda v: np.array(v, float) / np.linalg.norm(v)
SUN, SKYL = unit((-.70, .62, .26)), unit((.72, .30, .50))          # the last of the light, low from the upper left; the evening over the other shoulder


def shade(M, red=None, sun=1.0, soft=1.2, dark=1.0):
    """Light the maps: linear colour (h, w, 3) and cover (h, w). red: (x, y, radius, strength) of the glow that comes up out of the eclipse, in mm."""
    on = M.z > -900; z = np.where(on, M.z, M.z[on].min() if on.any() else 0) * M.k; g = lambda a, r: nd.gaussian_filter(a, r * SS)
    n = M.n.copy()                                                   # corners taken off by a hair, so that every edge catches some light
    for i in range(3): n[..., i] = np.where(on, g(np.where(on, n[..., i], 0), .55) / np.maximum(g(on.astype(np.float32), .55), 1e-3), n[..., i])
    n /= np.linalg.norm(n, axis=2, keepdims=True) + 1e-9
    lit = np.ones_like(z); step = 1.5 * SS; d = np.array([-SUN[1], SUN[0]]) / np.hypot(*SUN[:2]); rise = SUN[2] / np.hypot(*SUN[:2])   # shadows: walk toward the sun over the heights
    for i in range(1, 40):
        r = step * i * (1 + i * .02); up = nd.shift(z, (-d[0] * r, -d[1] * r), order=1, mode='nearest') - z - r * rise; lit = np.minimum(lit, 1 - np.clip(up / (soft * SS * (1 + i * .12)), 0, 1))
    lit = g(lit, .8); ao = np.ones_like(z)
    for r in (3, 9, 26): ao *= 1 - .42 * np.clip((g(z, r) - z) / (r * SS * 1.1), 0, 1)
    ndl, sky, v = np.clip(n @ SUN, 0, 1) * lit * sun, np.clip(n @ SKYL, 0, 1), n[..., 2]; H1, H2 = unit(SUN + (0, 0, 1)), unit(SKYL + (0, 0, 1)); s1, s2 = np.clip(n @ H1, 0, 1), np.clip(n @ H2, 0, 1); out = np.zeros(z.shape + (3,), np.float32)
    warm, cool, low = np.array((1.10, .80, .60)), np.array((.105, .10, .21)), np.array((.012, .010, .022))
    for mat, c in BODY.items():
        m = M.m == mat; c = np.array(c); gl = {SHELL: .10, VIOLET: .12, RED: .30}[mat]
        out[m] = (c * (ndl[..., None] * warm + sky[..., None] * cool * ao[..., None] + low * 3 * ao[..., None]) + gl * (s1 ** 34 * lit * sun)[..., None] * warm + gl * .55 * (s2 ** 22 * ao)[..., None] * cool)[m]
    m = M.m == GOLD                                                  # metal: all it has is what it mirrors: a bright west, a violet east, the dark ground between
    if m.any():
        r = 2 * v[..., None] * n - np.array((0, 0, 1)); up = r[..., 2]; w = np.clip(r @ SUN, 0, 1); e = np.clip(r @ SKYL, 0, 1); hz = np.exp(-(up - .22) ** 2 * 9)
        env = (.035 + .10 * np.clip(up, 0, 1) + .20 * hz)[..., None] * np.array((1, .86, .72)) + (1.25 * w ** 3 + 4.2 * w ** 22)[..., None] * (0.25 + .75 * lit * sun)[..., None] * np.array((1.15, 1, .82)) + (.22 * e ** 3 + .8 * e ** 16)[..., None] * np.array((.80, .74, 1.1))
        out[m] = (env * np.array((1.02, .640, .185)) * ao[..., None] ** 1.3)[m]
    if red:
        yy, xx = np.mgrid[0:M.h, 0:M.w]; dx, dy = xx - ((red[0] - M.cx) * M.k + M.w / 2), yy - (M.h / 2 - (red[1] - M.cy) * M.k); q = np.hypot(dx, dy) / (red[2] * M.k)
        toward = np.clip(-(n[..., 0] * dx - n[..., 1] * dy) / (np.hypot(dx, dy) + 1), 0, 1); out += (red[3] * np.exp(-np.maximum(q - 1, 0) * 2.6) * (.25 + 1.5 * toward) * ao)[..., None] * np.array((.62, .06, .05)) * (np.where((M.m == GOLD)[..., None], 1.4, .55)) * on[..., None]
    return out * dark, on.astype(np.float32)


def film(c): c = np.clip(c, 0, None); c = (c * (2.51 * c + .03)) / (c * (2.43 * c + .59) + .14); return np.clip(c, 0, 1) ** (1 / 2.2)   # light to picture: a film's shoulder, so nothing burns out
def down(a): return nd.uniform_filter(a, (SS, SS) + (0,) * (a.ndim - 2))[SS // 2::SS, SS // 2::SS] if SS > 1 else a
def save(name, c, a=None, **k):
    grain = np.random.default_rng(7).normal(0, .55, c.shape[:2])[::SS, ::SS, None]
    if a is None: im = Image.fromarray(np.clip(film(down(c)) * 255 + grain, 0, 255).round().astype('uint8'))
    else: al = down(a); im = Image.fromarray(np.dstack([np.clip(film(down(c * a[..., None]) / np.maximum(al, 1e-3)[..., None]) * 255, 0, 255), al * 255]).round().astype('uint8'), 'RGBA')
    if 'fit' in k: im = im.crop(im.getbbox() if a is None else im.getchannel('A').getbbox())
    f = f'{OUT}/{name}'; im.save(f, quality=92, optimize=True, **({'subsampling': 0} if name.endswith('jpg') else {})); print(f'{name:14} {im.size[0]} x {im.size[1]}   {os.path.getsize(f) // 1024} KB', flush=True)


LID = 4.8                                                            # the lid's face
MM = 1920 / 186
do = lambda n: not WANT or n in WANT
def lid(M, crescents=True):
    v = piece('lid'); 
    if not crescents: v = v.copy(); v[..., 2] = np.minimum(v[..., 2], LID)
    return M.lay(v, SHELL)
NAME = -32.2
AT = {'deck': dict(over=True, at=(0, -8.5, LID + 4.8)), 'top-name': dict(at=(0, NAME, LID)), 'ring': dict(at=(0, 6.5, LID)), 'eclipse-grille': dict(at=(0, 6.5, LID - 13)), 'top-v': dict(turn=-90, at=(0, 7.5, LID + 4.6))}
MAT = {'deck': VIOLET, 'top-name': GOLD, 'ring': GOLD, 'eclipse-grille': RED, 'top-v': GOLD}
def add(M, *names):
    for n in names: M.lay(piece(n, **AT[n]), MAT[n])
    return M
EYE = (0, 6.5, 23.4, 1.0)                                            # the eclipse, and how strongly it glows

G = 1.17                                                             # the eclipse is set a little larger on the screen than on the lid
HOME = dict(w=1920, h=1080, mm=MM, cx=0, cy=-2.0)                    # the camera over the lid on the home screen: the eclipse's middle falls on (960, 452)
def big(n): v = piece(n, **{**AT[n], 'at': (0, 0, 0)}) * G; return v + np.array(AT[n]['at'])
def shadow(M, on, spread=9, drop=(7, 9), k=.62):                     # what a loose piece throws on whatever passes under it
    a = nd.gaussian_filter(nd.shift(on, (drop[1] * SS * HALF, drop[0] * SS * HALF), order=1), spread * SS * HALF) * k; return np.maximum(on, a)

if do('whole'):                                                      # the case itself, seen from above (for the documents)
    M = add(lid(Maps(1920, 1080, MM * .985)), *AT); c, a = shade(M, EYE); save('whole.jpg', c)
if do('lid'):                                                        # the backdrop: shell and deck, with nothing on them
    M = lid(Maps(**HOME), False); M.lay(piece('deck', **AT['deck']), VIOLET); yy, xx = np.mgrid[0:M.h, 0:M.w]; X, Y = (xx - M.w / 2) / M.k + M.cx, (M.h / 2 - yy) / M.k + M.cy
    low = M.m == VIOLET; M.z[low] = LID + 1.7 + (M.z[low] - LID - 4.8) * .5; m = ((np.abs(X) < 36) & (Y < -19) & (Y > -47.6)) | (np.hypot(X, Y - 6.5) < 29.5); M.z[m] = LID + 1.7; M.n[m] = (0, 0, 1); M.m[m] = VIOLET      # no letters cut in it, no hole; and thinner than it is, or its shadow runs off the screen
    m = (M.m != VIOLET) & ((np.abs(X) > 84.5) | (Y > 31.5) | (Y < -44)) & ~((M.z < LID - 1.5) & (np.abs(X) < 86) & (np.abs(Y + 3) < 36)); M.z[m] = LID; M.n[m] = (0, 0, 1); M.m[m] = SHELL                               # the shell runs on past the picture's edge
    x0 = int((-42 - M.cx) * M.k + M.w / 2); foot = (np.abs(X[0]) < 42)[None] & (Y[:, :1] < -40)
    for f in (M.z, M.n, M.m): b = np.broadcast_to(f[:, x0:x0 + 1], f.shape); f[foot] = b[foot]                                                       # one straight edge at its foot
    deck = M.m == VIOLET; tab = deck & (Y < -48.2); M.z[tab] = LID; M.n[tab] = (0, 0, 1); M.m[tab] = SHELL
    slot = M.z < LID - 1.5; c, a = shade(M, None, dark=.52); e = nd.gaussian_filter(slot.astype(np.float32), 9 * SS * HALF); c *= (1 - .0 * e)[..., None]
    c[slot] = 0; glowed = nd.gaussian_filter(slot.astype(np.float32), 5 * SS * HALF); c += (slot * (.004 + .085 * np.clip((glowed - .45) * 1.9, 0, 1) ** 2 * np.clip(1.3 - np.abs(np.abs(X) - 60) / 26, 0, 1)))[..., None] * np.array((1, .09, .06)) + (np.where(slot, 0, .035 * e))[..., None] * np.array((1, .12, .08))   # embers behind the vents
    r = np.hypot((X) / 96, (Y + 2) / 60); c *= (1.06 - .62 * np.clip(r - .35, 0, 1) ** 1.5)[..., None]; save('lid.jpg', c)
for side, name in ((-1, 'crescent_l'), (1, 'crescent_r')):
    if do(name):
        M = lid(Maps(**HOME)); keep = M.z > LID + .04; M.z[~keep] = LID; M.n[~keep] = (0, 0, 1); M.m[:] = SHELL; X = (np.arange(M.w) - M.w / 2) / M.k; keep &= (X * side > 0)[None] & (np.abs(X) < 84)[None]
        c, _ = shade(M, (0, 6.5, 27, .55), dark=.92); on = nd.binary_opening(keep, iterations=2).astype(np.float32); a = shadow(M, on, 12, (10, 12), .75); c *= on[..., None]; c = np.where(on[..., None] > 0, c, 0)
        xs = np.where(on.max(0) > 0)[0]; ys = np.where(on.max(1) > 0)[0]; q = SS * HALF; pad = 40; x0, x1, y0, y1 = int(max(0, xs[0] / q - pad)), int(xs[-1] / q + pad), int(max(0, ys[0] / q - pad)), int(min(M.h / q, ys[-1] / q + pad)); S = lambda v: v[int(y0 * q):int(y1 * q), int(x0 * q):int(x1 * q)]
        save(name + '.png', S(c), S(a)); print('   at', x0, y0)
R = 720                                                              # the loose round pieces: a square of so many pixels about the eclipse's middle
if do('ring'): M = Maps(R, R, MM, 0, 6.5).lay(big('ring'), GOLD); c, a = shade(M, EYE, dark=1.05); a2 = shadow(M, a, 8, (6, 8), .7); save('ring.png', c * a[..., None], a2)
if do('grille'): M = Maps(R, R, MM, 0, 6.5).lay(big('eclipse-grille'), RED); c, a = shade(M, None, sun=.8, dark=1.1); yy, xx = np.mgrid[0:M.h, 0:M.w]; q = np.hypot(xx - M.w / 2, yy - M.h / 2) / M.k / G; deep = np.clip((M.z.max() - M.z) / 14, 0, 1) * (M.z > -900); c += (np.where(M.z > -900, .16 * deep, .22) * (q < 24.5))[..., None] * np.array((1, .07, .04)); save('grille.png', c, (q < 25.2).astype(np.float32))
if do('v'): M = Maps(R, R, MM, 0, 6.5).lay(big('top-v'), GOLD); c, a = shade(M, (0, 6.5, 14, .35), dark=1.08); save('v.png', c * a[..., None], shadow(M, a, 7, (6, 8), .7))
if do('mark'):                                                       # the same V, small: for the corner of every screen
    M = Maps(256, 256, 4.55, 0, 6.8); M.lay(piece('top-v', **AT['top-v']), GOLD); c, a = shade(M, None, dark=1.15); save('mark.png', c * a[..., None], a)
if do('name'):
    M = Maps(760, 360, MM * 1.02, 0, -30.5); M.lay(piece('deck', **AT['deck']), VIOLET).lay(piece('top-name', **AT['top-name']), GOLD); c, _ = shade(M, None, dark=1.1); a = (M.m == GOLD).astype(np.float32); save('name.png', c * a[..., None], a)

# ---- the emblems of the console's own rooms: cut from the same gold, for the middle of the eclipse ----
def emblem(name, draw, n=360, bev=8.5):
    from PIL import ImageDraw
    k = 4; im = Image.new('L', (n * k, n * k)); d = ImageDraw.Draw(im); draw(d, lambda v: v * k * n / 100); q = int(n * SS * HALF); a = np.array(im.resize((q, q), Image.LANCZOS)).astype(np.float32) / 255
    e = nd.distance_transform_edt(a > .5) / (SS * HALF); h = np.minimum(e, bev) * .85; h = nd.gaussian_filter(h, .8 * SS * HALF); M = Maps(n, n, 1); gy, gx = np.gradient(h * SS * HALF); nn = np.dstack([-gx, gy, np.ones_like(h)]); M.n = (nn / np.linalg.norm(nn, axis=2, keepdims=True)).astype(np.float32); M.z = np.where(a > .02, 20 + h, 0).astype(np.float32); M.m[:] = GOLD
    c, _ = shade(M, None, dark=1.12); save(name, c * a[..., None], shadow(M, a, 6, (5, 7), .75))
def star(d, u, cx, cy, r, f=255, thin=.27): d.polygon([(u(cx + (r if i % 2 == 0 else r * thin * 1.42) * (1 if i % 4 != 0 or i % 2 else 1) * np.sin(i * np.pi / 4)), u(cy - (r * (1.0 if i % 4 else 1.25) if i % 2 == 0 else r * thin * 1.42) * np.cos(i * np.pi / 4))) for i in range(8)], fill=f)
def web(d, u):                                                       # a world in lines, and the evening star on it
    w = 5.2; R = 37; c = 50
    for rx in (R, R * .46): d.ellipse([u(c - rx), u(c - R), u(c + rx), u(c + R)], outline=255, width=int(u(w)))
    d.line([u(c - R), u(c), u(c + R), u(c)], fill=255, width=int(u(w)))
    for s in (-1, 1): x = R * np.cos(np.arcsin(.55)) - 1.6; d.line([u(c - x), u(c + s * R * .55), u(c + x), u(c + s * R * .55)], fill=255, width=int(u(w * .9)))
    star(d, u, 50, 50, 25, 0, .34); star(d, u, 50, 50, 20, 255, .32)
def gear(d, u):                                                      # a wheel with thorns for teeth, and the star in its hub
    c = 50
    for i in range(10):
        a = i * np.pi / 5; p = lambda r, o: (u(c + r * np.sin(a + o)), u(c - r * np.cos(a + o))); d.polygon([p(26, -.25), p(45, .10), p(26, .25)], fill=255)
    d.ellipse([u(c - 32), u(c - 32), u(c + 32), u(c + 32)], fill=255); d.ellipse([u(c - 21), u(c - 21), u(c + 21), u(c + 21)], fill=0); star(d, u, 50, 50, 17.5, 255, .34)
def power(d, u):                                                     # a crescent closed about a spike
    c = 53; d.ellipse([u(c - 35 - 3), u(c - 35), u(c + 35 - 3), u(c + 35)], fill=255); d.ellipse([u(c - 26 - 3), u(c - 30.5), u(c + 26 - 3), u(c + 21.5)], fill=0); d.polygon([(u(50 + x), u(y)) for x, y in ((-15, 12), (15, 12), (10, 42), (-10, 42))], fill=0); d.polygon([(u(50 + x), u(y)) for x, y in ((0, 6), (6, 20), (0, 60), (-6, 20))], fill=255)
for n, f in (('e_web', web), ('e_gear', gear), ('e_power', power)):
    if do(n): emblem(n + '.png', f)
