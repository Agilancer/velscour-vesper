# bake.py <the game's folder> <out folder> <art.h>: the original's four hundred small pictures, cut to what is seen of them, on one sheet a graphics chip draws in one go; the hair of the second, third and fourth heroine dyed; the title made as wide as a TV
import sys, os
from PIL import Image, ImageFilter, ImageDraw, ImageFont
G, O, H = sys.argv[1:4]; L = Image.LANCZOS; pics = []; runs = []
def im(f): a = Image.open(os.path.join(G, f)).convert('RGBA'); return a.convert('RGBa').resize((128, 128), L).convert('RGBA') if a.size == (528, 528) else a      # (one of them is four times as large as its sisters)
def dye(a, to):      # red and violet hair takes the hue `to`; skin, which is as red but yellower, stays
    h, s, v = a.convert('RGB').convert('HSV').split(); hp, sp, vp = h.load(), s.load(), v.load()
    for y in range(a.height):
        for x in range(a.width):
            if (hp[x, y] >= 205 or hp[x, y] <= 4) and sp[x, y] > 90: hp[x, y] = to; vp[x, y] = min(255, int(vp[x, y] * 1.25))
    r = Image.merge('HSV', (h, s, v)).convert('RGB').convert('RGBA'); r.putalpha(a.getchannel('A')); return r
def add(a, whole=False):      # what is seen of it, and how far its corner lies from its middle
    b = (0, 0, *a.size) if whole else a.getchannel('A').point(lambda v: 255 if v > 3 else 0).getbbox() or (0, 0, 2, 2)
    pics.append((a.crop(b), b[0] - a.width / 2, b[1] - a.height / 2)); return len(pics) - 1
def run(name, files, hue=None): n = len(pics); [add(dye(im(f), hue) if hue is not None else im(f)) for f in files]; runs.append((name, n, len(files)))
def many(folder): return [f'{folder}/{i}.png' for i in range(len(os.listdir(os.path.join(G, folder))))]
w = Image.new('RGBA', (8, 8), (255, 255, 255, 255)); add(w); runs.append(('WHITE_', 0, 1))
for m in ('runner', 'spider', 'zombie'): run(m.upper() + '_WALK', many(f'monsters/{m}/walk')); run(m.upper() + '_DEATH', many(f'monsters/{m}/death'))
GUNS = ['AK-47', 'Flamethrower', 'Laser', 'M-32', 'Remington-870', 'SawedOff-Shotgun', 'UZI', 'PM']; HUE = [None, 18, 88, 148]
run('LEGS', many('images/anima/player/walk'))
for i, h in enumerate(HUE): run(f'ARMS{i}', [f'weapon/{g}/player.png' for g in GUNS], h); run(f'FALL{i}', many(f'images/anima/player/death/{i & 1}'), h)
run('GUN_PIC', [f'weapon/{g}/image.png' for g in GUNS]); run('SHELL', many('images/anima/shells/9mm')); run('GRENADE', many('images/anima/grenade'))
run('BLOOD', [f'images/blood_{i}.png' for i in range(3)])
for n in ('bon_nuke', 'crystal', 'expl_0', 'expl_1', 'freeze', 'grenade', 'health', 'levelup', 'medikit', 'penbullets', 'pill', 'shield', 'teleport'): run('I_' + n.upper(), [f'images/{n}.png'])
run('BUBBLE', ['images/anima/player/shield/0.png']); run('FLAME', ['weapon/Flamethrower/bullet.png'])
W = 2048; order = sorted(range(len(pics)), key=lambda i: (-pics[i][0].height, i)); at = {}; x = y = 1; high = 0
for i in order:
    a = pics[i][0]
    if x + a.width + 2 > W: x = 1; y += high + 2; high = 0
    at[i] = (x, y); x += a.width + 2; high = max(high, a.height)
S = Image.new('RGBA', (W, y + high + 1)); print('one sheet of', S.size, 'with', len(pics), 'pictures'); assert S.height <= 2048
for i, (a, _, _) in enumerate(pics): S.paste(a, at[i])
S.save(f'{O}/sheet.png', optimize=True)
g = Image.new('RGBA', (1024, 256 + 128 * 2)); n = 0; splat = []
for i in range(4):
    a = im(f'images/terrain/base_{i}.png'); a.putalpha(255); g.paste(a, (i * 256, 0)); k = len(os.listdir(os.path.join(G, f'images/terrain/{i}'))); splat.append((n, k))
    for j in range(k): g.paste(im(f'images/terrain/{i}/{j}.png'), (n % 8 * 128, 256 + n // 8 * 128)); n += 1
g.save(f'{O}/ground.png', optimize=True)
B = ImageFont.truetype(os.path.join(G, 'fonts/xolonium/Xolonium-Bold.otf'), 128)
for i in range(2):      # Violet stands on the right; the light behind her goes on to the left
    a = im(f'images/splash_{i}.png').convert('RGB').resize((960, 960), L); b = Image.new('RGB', (1708, 960)); X = 1708 - 960 + 90; e = a.crop((4, 0, 44, 960)).resize((2, 960), Image.BOX).filter(ImageFilter.GaussianBlur(1)); b.paste(e.resize((X + 160, 960)), (0, 0)); m = Image.new('L', (960, 960), 255); d = ImageDraw.Draw(m)
    for q in range(120): d.line([(q, 0), (q, 960)], fill=q * 255 // 120)
    b.paste(a, (X, 0), m); d = ImageDraw.Draw(b); d.text((92, 66), 'VIOLETLAND', font=B, fill=(74, 28, 104)); b.save(f'{O}/title{i}.jpg', quality=88)
with open(H, 'w') as f:
    f.write('/* made by bake.py: where each picture lies on the sheet, and its corner as seen from its middle */\nstruct Art { short x, y, w, h; float ox, oy; };\nstatic const Art ART[] = {' + ', '.join(f'{{{at[i][0]}, {at[i][1]}, {a.width}, {a.height}, {ox:g}, {oy:g}}}' for i, (a, ox, oy) in enumerate(pics)) + '};\n')
    f.write('enum { ' + ', '.join(f'{n} = {s}, {n}_N = {k}' for n, s, k in runs) + ', SHEET_W = %d, SHEET_H = %d };\n' % S.size + 'static const int SPLAT[4][2] = {' + ', '.join(f'{{{a}, {b}}}' for a, b in splat) + '};\n')
