#!/usr/bin/env python3
"""tools/shelf_pics.py <folder of the test's pictures (SEEN of tests/shelf_games.py)> [game ...]: the three pictures of a game of the shelf (shelf/<game>/): cover.png (its tile, 16:9), wide.png (behind Home and the loading screen, no name on it) and
round.png (the face of its case and of its card). Cut from the game itself as it ran and from what lies in its own sources: each game's licence stands in its `about` and goes with its pack."""
import os, sys
from PIL import Image, ImageChops, ImageDraw, ImageEnhance
S = sys.argv[1]; SRC = 'build/shelf-src'
def shot(n): return Image.open(f'{S}/{G}-{n}.png').convert('RGB')
def src(f): return Image.open(f'{SRC}/{G}/{f}').convert('RGBA')
def cut(im, x, y, w, h=0, soft=False):                                                                       # a piece of a picture, 16:9 when no height is said; what lies beside the picture is the picture again, mirrored
    h = h or round(w * 9 / 16); out = Image.new('RGB', (w, h)); L = 240 if im.size == (1920, 1080) and not any(im.crop((0, 0, 238, 1080)).resize((9, 9)).tobytes()) else 0; a = im.crop((L, 0, im.width - L, im.height)).convert('RGB'); m = a.transpose(Image.FLIP_LEFT_RIGHT)
    for dx in (-a.width, 0, a.width): out.paste(m if dx else a, (L + dx - x, -y))
    return out
def dim(im, k): return ImageEnhance.Brightness(im).enhance(k)
def over(im, a, x, y, k): a = a.convert('RGBA').resize((int(a.width * k), int(a.height * k)), Image.NEAREST); im.paste(a, (x - a.width // 2, y - a.height // 2), a); return im
def liero(words, k):                                                                                           # words in OpenLiero's own letters (a strip of 7 x 8 each)
    f = Image.open(f'{SRC}/openliero/src/TC/openliero/sprites/font.tga').convert('L'); at = 0; out = Image.new('L', (len(words) * 8, 9))
    for c in words:
        i = (ord(c) - 2) * 8; g = f.crop((0, i, 7, i + 8)); g = g.point(lambda v, top=g.getpixel((g.getbbox()[2] - 1, 7)): 255 if v and v != top else 0); w = g.getbbox()[2]; out.paste(g, (at, 0)); at += w + 1      # (a bar in another ink says where a letter ends)
    out = out.crop(out.getbbox()); return out.resize((out.width * k, out.height * k), Image.NEAREST)
def orphaxon():      # (its name out of its own sheet, over the ship where he is let down)
    import json; l = shot('landed'); a = cut(l, 60, 240, 1380).resize((1280, 720), Image.NEAREST); f = json.load(open(f'{SRC}/{G}/src/game/assets/things.json'))['frames']['logo.0']; n = src('src/game/assets/things.png').crop((f[0], f[1], f[0] + f[2], f[1] + f[3])); return over(a, n, 640, 124, 3), cut(l, 60, 300, 1380), cut(shot('title'), 890, 560, 440, 440)
def shz():      # (logo and suburb3: its title without the play behind it, and its 28th wave in the Maple Court, its towers grown, without the players' own panels, both asked of the game and not of the test)
    from PIL import ImageFilter; l = shot('logo').crop((580, 240, 1330, 530)); m = l.copy(); ImageDraw.floodfill(m, (0, 0), (0, 255, 0), thresh=14); m = Image.eval(ImageChops.difference(m, Image.new('RGB', m.size, (0, 255, 0))).convert('L'), lambda v: 255 if v else 0); f = shot('suburb3'); w = cut(f, 200, 0, 1520)
    def name(im, box, x, y, k, m=m): n = l.convert('RGBA'); n.putalpha(m.filter(ImageFilter.MaxFilter(7))); n = n.crop(box); n = n.resize((int(n.width * k), int(n.height * k)), Image.LANCZOS); im.paste(n, (x - n.width // 2, y - n.height // 2), n); return im
    z = m.copy(); z.paste(0, (0, 130, 502, 290)); r = Image.new('RGB', (512, 512)); d = ImageDraw.Draw(r); [d.ellipse((256 - i, 256 - i, 256 + i, 256 + i), fill=(24 + (380 - i) * 90 // 380, 12 + (380 - i) * 36 // 380, 44 + (380 - i) * 130 // 380)) for i in range(380, 0, -4)]
    return name(dim(cut(f, 440, 90, 1000).resize((1280, 720), Image.LANCZOS), .62), (0, 0, 750, 290), 640, 350, 1.55), w, name(r, (462, 18, 735, 275), 250, 256, 1.6, z)
def velscourdefense(): t = shot('bare'); return t, cut(shot('field'), 120, 50, 1060), cut(t, 884, 236, 236, 236)      # (its title without the frame and the words at its foot, and a battle of its first act without the panels round it, both asked of the game and not of the test)
def abbaye(): t = shot('title'); return cut(t, 640, 64, 1000), cut(shot('walk'), 240, 0, 1440), cut(t, 860, 60, 620, 620)
def azimuth(): t = shot('title'); return cut(t, 270, 40, 1380), cut(shot('fly'), 240, 60, 1440), cut(t, 640, 190, 640, 640)
def gish(): t = shot('title'); return cut(t, 300, 90, 1320), cut(shot('roll'), 500, 300, 1066), cut(t, 850, 370, 290, 290)
def neverball(): return cut(shot('title'), 0, 0, 1920), cut(shot('turn'), 0, 0, 1920), cut(shot('stand'), 760, 480, 400, 400)
def astromenace():      # (fight07: some twenty seconds longer in its first mission than the test stays)
    t, f = shot('title'), shot('fight07'); f = ImageEnhance.Contrast(ImageEnhance.Brightness(f).enhance(1.5)).enhance(1.1); a = cut(f, 40, 380, 1240).resize((1280, 720), Image.LANCZOS); n = src('src/gamedata/menu/astromenace.tga'); n = n.crop(n.getchannel('A').getbbox())
    n = n.resize((1180, round(n.height * 1180 / n.width)), Image.LANCZOS); a.paste(n, (50, 50), n); return a, cut(f, 260, 146, 1420), cut(t, 0, 240, 280, 280)
def etr(): f = shot('fast'); a = f.resize((1280, 720), Image.LANCZOS); n = src('src/data/textures/menu_title.png'); n = n.crop(n.getchannel('A').getbbox()); n = n.resize((640, round(n.height * 640 / n.width)), Image.LANCZOS); a.paste(n, (320, 24), n); return a, f, cut(shot('intro'), 840, 640, 420, 420)
def supertux():
    f = shot('run0'); a = cut(f, 560, 130, 1120).resize((1280, 720), Image.LANCZOS); n = src('src/data/images/engine/menu/logo.png'); n = n.crop(n.getchannel('A').getbbox()); n = n.resize((round(n.width * 330 / n.height), 330), Image.LANCZOS); a.paste(n, ((1280 - n.width) // 2, 24), n)
    i = src('src/data/images/engine/icons/supertux-256x256.png'); r = Image.new('RGB', (300, 300), (112, 166, 236)); r.paste(i, (22, 22), i); return a, f, r
def cromag(): t = src('src/Data/Images/TitleScreen.jpg').convert('RGB').resize((1920, 1440), Image.LANCZOS); return cut(t, 230, 0, 1480), cut(shot('off'), 330, 40, 1440), cut(t, 580, 20, 740, 740)
def bugdom(): t = shot('logo'); return cut(t, 60, 20, 1860), cut(shot('roll'), 300, 142, 1420), cut(t, 620, 520, 400, 400)
MAEL = ((200, 640, 360, 7), (500, 210, 190, 5), (505, 1060, 560, 6), (508, 330, 600, 4), (404, 960, 130, 4), (1205, 1110, 330, 4), (900, 150, 430, 4), (1700, 860, 640, 4), (800, 540, 120, 3), (2002, 700, 610, 3))
def maelstrom():      # (its name out of its own data over a sky set with its own rocks, prizes and ships, three times their size)
    def sky(dim_, *l):
        a = Image.new('RGB', (1280, 720)); d = ImageDraw.Draw(a); r = 7
        for i in range(260): r = (r * 1103515245 + 12345) & 0x7fffffff; x = r >> 8 & 2047; r = (r * 1103515245 + 12345) & 0x7fffffff; y = r >> 8 & 1023; v = 60 + (r >> 20 & 127); d.rectangle((x, y, x + 2, y + 2), (v, v, v + 40 if v < 160 else v))
        for n, x, y, k in l: b = src(f'src/Data/Sprites/icl8#{n}.png'); over(a, b, x, y, k)
        return dim(a, dim_)
    L = MAEL; n = src('src/Data/Images/Maelstrom_Titles#129.png'); n = n.crop(n.getchannel('A').getbbox()); n = n.resize((n.width * 4, n.height * 4), Image.LANCZOS); a = sky(.4, *L); b = Image.new('RGB', (1280, 720)); b.paste(n, ((1280 - n.width) // 2, 74), n); a = ImageChops.lighter(a, b); w = sky(1, *L); return a, w, w.crop((440, 160, 840, 560))
def triplane(): a = src('src/data_src/pcx/menus/fokkuva3.pcx').convert('RGB').resize((1280, 800), Image.NEAREST); w = a.crop((0, 40, 1280, 760)); return w, w, a.crop((60, 120, 700, 760))
def armagetron(): t = src('src/textures/title.jpg').convert('RGB'); a = t.crop((0, 0, 800, 450)); return a, cut(shot('walls'), 270, 100, 1180), t.crop((372, 118, 754, 500))
def blockattack(): m = shot('machine2'); return cut(m, 290, 372, 1200), cut(m, 0, 0, 1920), cut(m, 1015, 560, 425, 425)
def sopwith():
    w = cut(shot('title'), 640, 160, 600, 60).resize((1500, 150), Image.NEAREST); p = shot('fight'); a = Image.new('RGB', (1920, 1080)); a.paste(p.crop((0, 0, 1920, 1080)), (0, 0)); a.paste(w, (210, 90)); return a, p, cut(shot('title'), 280, 90, 130, 130).resize((512, 512), Image.NEAREST)
def tecnoballz():      # (guard and level: the last guardian and area 1's third level at 1920 x 1080, reached by a shortcut that isn't in the game. Neither is of the test)
    s = src('src/src/TecnoballZ/hires/all_sprites.png').convert('RGB'); p = lambda box, z: (lambda c: (lambda m: (c.putalpha(m), c.resize((round(c.width * z), round(c.height * z)), Image.NEAREST))[1])(c.convert('L').point(lambda v: 255 if v > 9 else 0)))(s.crop(box))
    g = cut(shot('guard'), 262, 100, 1412).resize((1280, 720), Image.LANCZOS); n = p((0, 1036, 512, 1172), 2); e = Image.new('RGBA', n.size); e.putalpha(n.getchannel('A')); over(g, e, 532, 470, 1); over(g, n, 524, 460, 1)
    b = cut(shot('guard'), 420, 420, 500, 500).resize((512, 512), Image.LANCZOS); o = p((452, 924, 508, 976), 9); over(b, o, 256, 256, 1); return g, cut(shot('level'), 240, 0, 1440), b
def luola():      # (a cave of its level "Bunker", its name from its first page, and four of its ships drawn as large as a television's tile asks)
    import math; from PIL import ImageDraw, ImageFilter; b = src('levels/bunker.png').convert('RGB'); n = shot('title').crop((330, 60, 1600, 545)); m = Image.eval(ImageChops.subtract(n.getchannel('R'), n.getchannel('B')), lambda v: 255 if v > 9 else 0)
    m = m.filter(ImageFilter.MedianFilter(5)).filter(ImageFilter.MaxFilter(9)).filter(ImageFilter.MinFilter(9)).filter(ImageFilter.GaussianBlur(1.2)); n = n.convert('RGBA'); n.putalpha(m); n = n.crop(m.getbbox())
    def ship(im, x, y, turn, z, ink):
        g = ImageDraw.Draw(im); q = lambda u, v: (x + z * (u * math.cos(turn) - v * math.sin(turn)), y + z * (u * math.sin(turn) + v * math.cos(turn)))
        for i in range(1, 9): e = q((i % 3 - 1) * .35, 1.1 + i * .62); r = max(1, z * (.17 - i * .014)); g.ellipse((e[0] - r, e[1] - r, e[0] + r, e[1] + r), fill=(255, 235 - i * 20, 120 - i * 12))
        g.polygon([q(0, -1.3), q(.95, 1), q(.5, 1), q(0, -.2), q(-.5, 1), q(-.95, 1)], fill=ink)
    a = cut(b, 100, 330, 1038).resize((1280, 720), Image.LANCZOS); w = a.copy(); I = ((255, 64, 40), (70, 120, 255), (60, 230, 70), (255, 230, 60))
    for (x, y, t), ink in zip(((390, 500, 1.0), (700, 400, -2.0), (590, 560, .4), (800, 590, -.6)), I): ship(a, x, y, t, 30, ink); ship(w, x, y, t, 22, ink)
    e = Image.new('RGBA', n.size); e.putalpha(n.getchannel('A')); over(a, e, 647, 163, .68); over(a, n, 640, 156, .68); r = cut(b, 440, 480, 420, 420).resize((512, 512), Image.LANCZOS); ship(r, 235, 215, .7, 88, I[0]); return a, w, r
def tomatoes():      # (its tomatoes, its player and its potato man off their sheets, on one of its skies, and its name in its own letters)
    import io; b = open(f'{SRC}/tomatoes/src/tomatoes.mpk', 'rb').read(); u = lambda p: int.from_bytes(b[p:p + 4], 'little'); t = u(8); p = t + 4; at = {}
    for _ in range(u(t)): l = b[p]; at[b[p + 1:p + 1 + l].split(b'\0')[0].decode()] = u(p + 1 + l); p += 5 + l
    ends = sorted(at.values()) + [t]; pic = lambda f: Image.open(io.BytesIO(b[at[f]:ends[ends.index(at[f]) + 1]]))
    def put(a, f, i, j, x, y, z, turn=0): m = pic(f + '.png').convert('RGBA').crop((i * 64, j * 64, i * 64 + 64, j * 64 + 64)); m = m.resize((z, z), Image.LANCZOS).rotate(turn, Image.BICUBIC); a.paste(m, (x - z // 2, y - z // 2), m)
    sky = lambda: ImageEnhance.Brightness(pic('bg07.jpg').convert('RGB').resize((1280, 1280), Image.LANCZOS)).enhance(1.15); a = sky().crop((0, 60, 1280, 780)); n = pic('logotex.png').convert('RGBA').getchannel('A'); n = n.crop(n.getbbox()); n = n.resize((1080, round(n.height * 1080 / n.width)), Image.LANCZOS).point(lambda v: max(0, min(255, (v - 60) * 2)))
    for f, i, j, x, y, z, turn in (('enemy2', 1, 1, 190, 540, 300, 0), ('enemy3', 2, 2, 1090, 540, 300, 0), ('enemy1', 0, 2, 860, 510, 380, 0), ('player1', 2, 1, 450, 500, 400, 0)): put(a, f, i, j, x, y, z, turn)
    for d in range(1, 9): a.paste((20, 40, 4), (100 + d, 90 + d), n)
    a.paste((255, 255, 255), (100, 90), n); r = sky().crop((300, 100, 1000, 800)); put(r, 'enemy1', 0, 1, 330, 380, 720); return a, cut(shot('alone'), 175, 28, 930), r
def chromiumbsu():      # (its name in its blue lightning over a fight; its ship, larger, out of its own picture)
    a = ImageEnhance.Brightness(cut(shot('fight'), 560, 520, 990)).enhance(1.35).resize((1280, 720), Image.LANCZOS); t = shot('title').crop((190, 0, 1730, 440)).resize((1280, 366), Image.LANCZOS).point(lambda v: max(0, (v - 48) * 255 // 207)); m = Image.new('L', (1, 720)); m.putdata([max(0, min(255, (y - 330) * 2)) for y in range(720)])
    c = Image.composite(a, dim(a, .4), m.resize((1280, 720))); c.paste(ImageChops.screen(c.crop((0, 40, 1280, 406)), t), (0, 40)); ship = src('src/data/png/hero.png').resize((430, 430), Image.LANCZOS); r = dim(cut(shot('fight'), 700, 100, 512, 512), .9); r.paste(ship, (41, 41), ship); return c, a, r
def meritous():      # (its name in its own blue over a room full of shadows; Merit himself, larger, in the ring that aims)
    def tint(a, k=1.): import math; return Image.merge('RGB', [a.point([min(255, round(f(i / 255 * math.pi / 2) * k)) for i in range(256)]) for f in (lambda v: 255 * (1 - math.cos(v)), lambda v: (255 * math.sin(v) + 255 * v * 2 / math.pi) / 2, lambda v: 255 * math.sin(v))])
    a = cut(shot('1'), 197, 44, 862).resize((1280, 720), Image.LANCZOS); t = src('src/dat/i/title.png').convert('L').resize((1280, 960), Image.LANCZOS).crop((0, 0, 1280, 720)).point(lambda v: max(0, (v - 60) * 255 // 195)); g = Image.new('L', (1, 720)); g.putdata([max(0, min(255, (430 - y) * 2)) for y in range(720)])
    c = Image.composite(tint(t), a, g.resize((1280, 720))); w = cut(shot('3'), 197, 44, 862)
    r = Image.new('L', (128, 128), 40); q = src('src/dat/i/tileset.png').convert('L').crop((33 * 32, 0, 34 * 32, 32)); [r.paste(q, (x, y)) for x in range(0, 128, 32) for y in range(0, 128, 32)]; z = src('src/dat/i/inrange.png').convert('L'); r.paste(z, (0, 0), z.point(lambda v: 255 * (0 < v < 250)))
    h = src('src/dat/i/player.png').convert('L').crop((0, 24, 16, 48)); r = r.resize((512, 512), Image.NEAREST); h = h.resize((192, 288), Image.NEAREST); r.paste(h, (160, 112), h.point(lambda v: 255 * (v > 0))); return c, w, tint(r)
def frozenbubble():      # (its two penguins in the ice under its name; three boards of four; the one in purple with bubbles)
    g = 'src/share/gfx/'; up = lambda a, k: a.convert('RGBa').resize((round(a.width * k), round(a.height * k)), Image.LANCZOS).convert('RGBA'); b = lambda n: src(g + f'balls/bubble-{n}.gif')
    c = src(g + 'menu/back_start.png').convert('RGB').crop((306, 277, 594, 439)).resize((1280, 720), Image.LANCZOS); n = up(src(g + 'menu/fblogo.png'), 3.1); c.paste(n, (70, 14), n)
    w = shot('1').crop((480, 152, 1920, 962)).resize((1280, 720), Image.LANCZOS); o = src(g + 'back_one_player.png').convert('RGB').crop((462, 116, 618, 272)).resize((640, 640), Image.LANCZOS)
    for k, x, y in ((5, -20, -40), (3, 100, -70), (7, 225, -80), (4, 350, -70), (6, 480, -45)): a = up(b(k), 5.4); o.paste(a, (x, y), a)
    return c, w, o
def violetland():      # (Violet as her title shows her, closer, beside her name; a night with the flamethrower; her head and her gun)
    a = src('src/images/splash_1.png').convert('RGB'); k = a.crop((130, 20, 830, 620)).resize((840, 720), Image.LANCZOS); c = Image.new('RGB', (1280, 720)); c.paste(k.crop((2, 0, 4, 720)).resize((640, 720)), (0, 0)); m = Image.new('L', (840, 720), 255); [m.paste(x * 255 // 60, (x, 0, x + 1, 720)) for x in range(60)]; c.paste(k, (440, 0), m)
    from PIL import ImageFont
    f = lambda z: ImageFont.truetype(f'{SRC}/{G}/src/fonts/xolonium/Xolonium-Bold.otf', z); d = ImageDraw.Draw(c); d.text((46, 262), 'VIOLET', font=f(122), fill=(74, 28, 104)); d.text((46, 384), 'LAND', font=f(122), fill=(74, 28, 104))
    dusk = lambda im: ImageChops.multiply(im, Image.merge('RGB', [Image.radial_gradient('L').resize(im.size).point(lambda v, z=z: int(255 - (255 - z) * min(1, v / 190) ** 1.6)) for z in (120, 84, 158)]))
    return dusk(c), cut(shot('1'), 240, 200, 1440), dusk(a.crop((262, 24, 602, 364)).resize((640, 640), Image.LANCZOS))
def tuxfootball():      # (its own footballers, larger than it draws them: a shot, a slide that comes too late, a keeper before his net, the grass and its name)
    D = 'src/data/graphics/'; up = lambda a, k: a.convert('RGBa').resize((int(a.width * k), int(a.height * k)), Image.LANCZOS).convert('RGBA'); man = lambda t, c, d, n: src(f'{D}{t}/{c}/{d}/{c}{n:04}.png')
    def grass(w, h, k, at=0): t = Image.open(f'build/shelf/{G}/art/grass.png').convert('RGB'); t = t.resize((int(t.width * k), int(t.height * k)), Image.LANCZOS); im = Image.new('RGB', (w, h)); [im.paste(t, (x, y)) for x in range(-at, w, t.width) for y in range(0, h, t.height)]; return im
    def net(k): t = Image.open(f'{SRC}/{G}/{D}goalpostbottom.tga').convert('RGB'); m = Image.eval(ImageChops.difference(t, Image.new('RGB', t.size, (0, 255, 0))).convert('L'), lambda v: 255 if v > 40 else 0); t.putalpha(m); return up(t, k)
    def lay(im, a, x, y): im.paste(a, (int(x - a.width / 2), int(y - a.height / 2)), a)
    c = grass(1280, 720, 1.9, 180); lay(c, net(1.75), 640, 96); d = ImageDraw.Draw(c); d.rectangle((0, 214, 1280, 224), fill=(214, 232, 208)); lay(c, up(man('team1_goalie', 'running', 's', 1), 4.4), 730, 268)
    lay(c, up(man('team1', 'tackling', 'e', 13), 6.2), 330, 420); lay(c, up(man('team2', 'running', 'ne', 5), 6.2), 650, 470); lay(c, up(src(D + 'football.png'), 6), 868, 420); lay(c, up(src(D + 'tuxfootball.png'), 1.62), 640, 638)
    o = grass(640, 640, 2, 60); lay(o, up(man('team2', 'running', 'se', 9), 9), 350, 300); lay(o, up(src(D + 'football.png'), 11), 470, 520)
    return c, shot('1').crop((0, 0, 1280, 720)), o
def lbreakouthd():      # (its own title, closer; a level of its own; the ball coming down on the paddle, larger than it draws them)
    t = lambda n: src(f'src/src/themes/Standard/{n}.png'); up = lambda a, k: a.convert('RGBa').resize((int(a.width * k), int(a.height * k)), Image.LANCZOS).convert('RGBA')
    a = src('src/src/themes/Standard/menuback.jpg').convert('RGB'); b = a.crop((0, 0, 1440, 810)).resize((1280, 720), Image.LANCZOS); w = shot('1').crop((0, 0, 1422, 800)).resize((1280, 720), Image.LANCZOS)
    o = dim(shot('1').crop((880, 340, 1340, 800)).resize((640, 640), Image.LANCZOS), .8); p = up(t('paddle').crop((0, 0, 120, 40)), 3.4); q = up(t('ball').crop((0, 0, 27, 27)), 6.4); o.paste(p, (320 - p.width // 2, 440), p); o.paste(q, (320 - q.width // 2, 262), q); return b, w, o
def toppler():      # (its towers by moonlight, its name and its hero, larger than it draws him; a tower close by; his face)
    import struct, zlib
    d = open(f'build/shelf/{G}/toppler.dat', 'rb').read(); p = 1; one = {}
    for i in range(d[0]): e = d.index(0, p); at, _, n = struct.unpack('<III', d[e + 1:e + 13]); one[d[p:e].decode()] = d[at:at + n]; p = e + 13
    def pic(f, w, h, i=0, alpha=2):      # the i-th picture of a file of them behind one palette
        b = zlib.decompress(one[f]); c = 3 * b[0] + 4; q = c + i * w * h * alpha; q = b[q:q + w * h * alpha]; m = Image.frombytes('P', (w, h), q[::alpha]); m.putpalette(b[1:c]); m = m.convert('RGBA')
        if alpha == 2: m.putalpha(Image.frombytes('L', (w, h), q[1::2]))
        return m
    a = pic('menu.dat', 1280, 480, alpha=1).convert('RGB').crop((250, 0, 1050, 450)).resize((1280, 720), Image.LANCZOS); a = ImageEnhance.Brightness(a).enhance(1.25); n = pic('titles.dat', 800, 90); n = n.crop(n.getchannel('A').getbbox()); n = n.convert('RGBa').resize((1180, n.height * 1180 // n.width), Image.LANCZOS).convert('RGBA'); a.paste(n, (50, 26), n); over(a, pic('dude.dat', 40, 40, 0), 1090, 560, 7)
    w = shot('1').crop((404, 170, 1304, 676)).resize((1280, 720), Image.LANCZOS); o = shot('1').crop((720, 130, 960, 370)).resize((640, 640), Image.LANCZOS); return a, w, over(dim(o, .8), pic('dude.dat', 40, 40, 11), 320, 330, 13)
def kobodeluxe():      # (its name, filled as its title fills it, over a fortress; its ship, larger, before another)
    g = lambda n: src(f'src/data/gfx/{n}.png'); up = lambda a, w, h: a.convert('RGBa').resize((w, h), Image.LANCZOS).convert('RGBA'); part = lambda n, y: up(shot(n).crop((138, y, 570, y + 243)), 1280, 720).convert('RGB')
    def put(im, a, x, y): im.paste(a, (x - a.width // 2, y - a.height // 2), a)
    def ship(im, way, x, y, k): q = g('player').crop((way % 4 * 40, way // 4 * 40, way % 4 * 40 + 40, way // 4 * 40 + 40)); put(im, up(q, 40 * k, 40 * k), x, y)
    a = dim(part('1', 60), .75); n = g('logo-outline'); m = g('logomask3'); m = (m.getchannel('A') if m.getchannel('A').getextrema()[0] < 255 else m.convert('L')).resize(n.size); f = Image.new('RGB', n.size); q = g('focusfx').convert('RGB').crop((16, 6, 240, 60)); f.paste(q.resize((n.width, n.height * 7 // 10), Image.LANCZOS), (0, n.height * 3 // 10)); f.paste(q.transpose(Image.FLIP_TOP_BOTTOM).resize((n.width, n.height * 5 // 10), Image.LANCZOS), (0, 0))
    r = f.convert('RGBA'); r.putalpha(m); r.alpha_composite(n); put(a, up(r, 1140, 1140 * n.height // n.width), 640, 300); d = g('deluxe'); put(a, up(d, 780, 780 * d.height // d.width), 640, 530)
    w = part('2', 20); ship(w, 2, 330, 470, 4); b = g('bolt'); [put(w, up(b.crop((16 * (i % 2), 16, 16 * (i % 2) + 16, 32)), 64, 64), 330 + j * 90, 470 - j * 90) for i, j in enumerate((-3, -2, 2, 3))]
    o = dim(part('3', 20), .6).crop((330, 60, 930, 660)); ship(o, 2, 300, 300, 13); return a, w, o
def dodgindiamond2():      # (its two pilots, its ships and machines and its walls, larger than it draws them)
    g = src('src/src/data/gfx.bmp').convert('RGB'); r, l, b = g.split(); k = ImageChops.invert(ImageChops.multiply(ImageChops.multiply(r.point(lambda v: 255 * (v > 250)), b.point(lambda v: 255 * (v > 250))), l.point(lambda v: 255 * (v < 5)))); g.putalpha(k)
    def put(a, x, y, w, h, X, Y, z): m = g.crop((x, y, x + w, y + h)).resize((w * z, h * z), Image.NEAREST); a.paste(m, (X, Y), m)
    def space(z):
        a = Image.new('RGB', (320, 180), (4, 6, 14)); a.paste(g.crop((1, 204, 321, 384)).convert('RGB'), (0, 0)); a = a.resize((1280, 720), Image.NEAREST)
        for x, X in ((324, 0), (358, 1280 - 25 * z)): [put(a, x, 204, 25, 100, X, Y, z) for Y in range(0, 720, 100 * z)]
        return a
    def shots(a, x, y, n, z): [put(a, *((735, 2, 5, 5) if n == 2 else (47 + 6 * n, 24, 5, 10)), x, y - i * 16 * z, z) for i in range(1, 7)]
    a = space(4); put(a, 246, 84, 47, 46, 300, 40, 4); put(a, 72, 135, 30, 30, 160, 250, 4); shots(a, 402, 480, 1, 4); put(a, 2, 2, 20, 20, 370, 495, 4); put(a, 24, 24, 20, 20, 150, 470, 4); put(a, 450, 42, 211, 198, 590, 20, 3)
    n = g.crop((101, 47, 211, 61)).resize((880, 112), Image.NEAREST); d = Image.new('RGB', n.size, (20, 6, 0)); [a.paste(d, (200 + x, 590 + y), n) for x in (-6, 0, 6) for y in (-6, 0, 8)]; a.paste(n, (200, 590), n)
    w = space(4); put(w, 664, 203, 109, 51, 420, 60, 4); put(w, 72, 135, 30, 30, 200, 210, 4); put(w, 107, 135, 30, 30, 940, 240, 4); [put(w, 735, 2, 5, 5, x, y, 4) for x, y in ((520, 330), (640, 380), (760, 330), (470, 420), (820, 430), (590, 470), (700, 500))]; shots(w, 442, 560, 1, 4); put(w, 2, 2, 20, 20, 410, 580, 4); put(w, 2, 24, 20, 20, 790, 540, 4)
    o = Image.new('RGB', (640, 640), (6, 10, 30)); o.paste(space(4).crop((320, 0, 960, 640)), (0, 0)); put(o, 24, 2, 20, 20, 60, 110, 26); return a, w, o
def ceferino():      # (the gaucho against the slime, off its story, with its name as it slides in; two gauchos under the balls, larger than it draws them; the cow)
    ima = lambda n: src(f'src/data/ima/{n}'); big = lambda m, k: m.resize((round(m.width * k), round(m.height * k)), Image.LANCZOS); a = big(ima('pres_vs.jpg').convert('RGB'), 2).crop((0, 70, 1280, 790)); d = Image.new('L', (1, 720)); d.putdata([max(0, min(215, (y - 440) * 5 // 4)) for y in range(720)]); a.paste((6, 6, 30), (0, 0), d.resize((1280, 720)))
    x = 52
    for n, y in (('tit_1.png', 560), ('tit_2.png', 552), ('tit_3.png', 552)): m = big(ima(n), 1.66); a.paste(m, (x, y), m); x += m.width + 14
    w = big(ima('fondos.jpg').convert('RGB'), 2).crop((0, 170, 1280, 890)); t = ima('niveles.png'); g = [big(t.crop((i * 32, 0, i * 32 + 32, 32)), 3) for i in range(3)]
    for i in range(14): w.paste(g[i % 3], (i * 96, 640), g[i % 3])
    k = ima('gaucho.png'); q = k.load(); two = k.copy(); z = two.load()
    for y in range(k.height):
        for x in range(k.width):
            r, c, b, o = q[x, y]
            if r > 80 and b * 6 < r and c * 100 < r * 60: z[x, y] = (r // 4, r * 5 // 9, r + (255 - r) // 5, o)
            elif b > r + 30 and b > c + 20: z[x, y] = (b + (255 - b) // 3, r // 2, r // 2, o)
    def put(m, i, x, y, flip=0): c = m.crop((i % 8 * 110, i // 8 * 110, i % 8 * 110 + 110, i // 8 * 110 + 110)).resize((385, 385), Image.NEAREST); c = c.transpose(Image.FLIP_LEFT_RIGHT) if flip else c; w.paste(c, (x, y), c)
    for n, i, x, y, h in ((4, 150, 690, 20, 2), (3, 75, 90, 60, 2), (3, 75, 1070, 300, 2), (2, 38, 330, 330, 2)): m = big(ima(f'pelota_{n}.png').crop((0, 0, i, i)), h); w.paste(m, (x, y), m)
    s = ima('tiros.png'); p = [big(s.crop((0, j * 34, 15, j * 34 + 34)), 3) for j in (0, 1)]; [w.paste(p[min(j, 1)], (565, 60 + j * 102), p[min(j, 1)]) for j in range(4)]
    put(k, 6, 420, 285); put(two, 2, 780, 285, 1); r = big(ima('pres_casa.jpg').convert('RGB').crop((60, 0, 540, 480)), 1.5); return a, w, r
def alienblaster():      # (its ships, its enemies and its desert, larger than it draws them, and the name off its first page)
    def pic(n, i=0, c=1):
        m = src(f'src/images/{n}.bmp').convert('RGB'); w = m.width // c; m = m.crop((i * w, 0, i * w + w, m.height)); r, g, b = m.split(); k = ImageChops.multiply(ImageChops.multiply(r.point(lambda v: 255 * (v > 200)), b.point(lambda v: 255 * (v > 200))), g.point(lambda v: 255 * (v < 60)))
        m = m.convert('RGBA'); m.putalpha(ImageChops.invert(k)); return m
    def put(a, n, x, y, k, i=0, c=1, turn=0): m = pic(n, i, c); q = Image.new('RGBA', m.size); q.paste(m, (0, 0), m); m = q.resize((round(m.width * k), round(m.height * k)), Image.LANCZOS).rotate(turn, Image.BICUBIC, expand=True); a.paste(m, (round(x - m.width / 2), round(y - m.height / 2)), m)
    def shade(a, n, x, y, k): m = pic(n); m = m.resize((round(m.width * k), round(m.height * k)), Image.LANCZOS); a.paste((10, 6, 4), (round(x - m.width / 2), round(y - m.height / 2)), m.getchannel('A').point(lambda v: v * 45 // 100))
    def scene(y, ships, foes, z):
        a = src('src/images/background.bmp').convert('RGB').crop((0, y, 640, y + 360)).resize((1280, 720), Image.LANCZOS)
        for n, x, v, i, c in foes:
            if n != 'explosionEnemy': shade(a, n + 'Shadow' if n in ('fighter', 'bomber') else n, x + 40, v + 60, z * (1.6 if n in ('fighter', 'bomber') else .9))
        for n, x, v in ships: shade(a, n[:-1] + 'Shadow', x + 60, v + 80, z * .9)
        for n, x, v in ships:
            for j in range(3): [put(a, 'hellfire' if n[0] == 'h' else 'laser', x + d * z, v - (70 + j * 62) * z, z * (1 if n[0] == 'h' else .8)) for d in ((-22, 22) if n[0] == 'h' else (0,))]
        for n, x, v, i, c in foes: put(a, n, x, v, z * (1.15 if n == 'explosionEnemy' else 1), i, c)
        for n, x, v in ships: put(a, n, x, v, z, 4, 9)
        return a
    foes = [('fighter', 250, 190, 0, 1), ('bomber', 1130, 330, 0, 1), ('fighter', 1010, 120, 0, 1), ('explosionEnemy', 700, 130, 4, 12)]
    w = scene(330, (('heavyFighter1', 440, 560), ('lightFighter2', 860, 520)), foes, 2.4)
    a = scene(330, (('heavyFighter1', 330, 610), ('lightFighter2', 960, 620)), [('bomber', 1150, 480, 0, 1), ('fighter', 660, 520, 0, 1)], 2.2); n = src('src/images/alienblasterintro.bmp').convert('RGB').crop((0, 0, 640, 200)).resize((1280, 400), Image.LANCZOS); from PIL import ImageFilter; k = n.convert('L').point(lambda v: min(255, v * 5)).filter(ImageFilter.GaussianBlur(6)); f = Image.linear_gradient('L').rotate(180).resize((1280, 410)).point(lambda v: min(255, v * 10)); a.paste(n, (0, 0), ImageChops.multiply(k, f))
    r = scene(330, (('heavyFighter1', 640, 430),), [('explosionEnemy', 640, 60, 3, 12)], 5).crop((280, 0, 1000, 720)); return a, w, r
def gnujump():      # (its own tower, floors and four jumpers, larger than it draws them, and its name from the head of its page)
    from PIL import ImageDraw; g = src('src/skins/default/gamebg2.png'); t = g.crop((40, 70, 520, 454)).convert('RGB'); f = [src(f'src/skins/default/floor{c}.png') for c in 'LCR']; h = [[(lambda m: (m.putalpha(m.getchannel('A').point(lambda v: v if v > 60 else 0)), m)[1])(src(f'src/skins/default/hero{a}.{i}.png')) for i in range(4)] for a in (1, 2)]; I = ((255, 40, 30), (70, 130, 255), (170, 170, 180), (255, 230, 50))
    def scene(y, floors, men, z):
        a = t.crop((0, y, 480, y + 270)).resize((1280, 720), Image.LANCZOS); d = ImageDraw.Draw(a)
        for x, v, n in floors:
            for j in range(n): over(a, f[0 if j == 0 else 2 if j == n - 1 else 1], x + j * 16 * 4, v, 4)
        for i, run, x, v, turn, way in men:
            for k in range(26, 0, -1): b = 1 - k / 26; e = (x + way[0] * k * 9 + way[2] * k * k * .3, v + way[1] * k * 9 + way[3] * k * k * .3); r = 3 + b * 5; d.ellipse((e[0] - r, e[1] - r, e[0] + r, e[1] + r), fill=tuple(round(c * (.15 + .75 * b)) for c in I[i]))
        for i, run, x, v, turn, way in men: m = h[run][i]; m = m.resize((32 * z, 32 * z), Image.NEAREST).rotate(turn, Image.BICUBIC, expand=True); a.paste(m, (round(x - m.width / 2), round(v - m.height / 2)), m)
        return a
    men = ((0, 0, 880, 330, -28, (-.7, .35, -.2, 1.1)), (1, 1, 250, 512, 0, (0, 0, 0, 0)), (2, 0, 640, 480, 150, (.9, -.2, .3, .9)), (3, 0, 1130, 555, 24, (.5, .2, .1, .7)))
    a = scene(60, ((90, 600, 7), (760, 670, 8)), men, 5); n = g.crop((0, 0, 330, 64)).convert('L'); n = n.crop(n.point(lambda v: 255 if v > 90 else 0).getbbox()); n = n.resize((1000, round(n.height * 1000 / n.width)), Image.LANCZOS); a.paste((235, 235, 240), (140, 40), n)
    w = scene(20, ((60, 420, 6), (520, 640, 9), (900, 250, 6)), ((0, 0, 640, 200, -28, (-.7, .35, -.2, 1.1)), (1, 1, 200, 332, 0, (0, 0, 0, 0)), (2, 0, 420, 520, 150, (.9, -.2, .3, .9)), (3, 0, 1040, 470, 24, (.5, .2, .1, .7))), 5)
    r = scene(60, ((60, 640, 18),), ((0, 0, 640, 330, -28, (-.7, .35, -.2, 1.1)),), 11).crop((330, 30, 980, 680)); return a, w, r
def openarena():      # (podium: the three best after a tournament's fight, cg_draw2D 0; logo: its main page at 3840 x 2160 with black pictures in levelshots/. Neither is of the test)
    import io, zipfile; p = shot('podium'); a = cut(p, 190, 112, 1330).resize((1280, 720), Image.LANCZOS); n = shot('logo').crop((900, 260, 2990, 700)).resize((1240, 261), Image.LANCZOS); m = Image.linear_gradient('L').resize((1280, 250)).point(lambda v: min(255, v * 2)); a.paste((4, 6, 14), (0, 470), m)
    b = Image.new('RGB', (1280, 720)); b.paste(n, (20, 470)); e = Image.open(io.BytesIO(zipfile.ZipFile(f'build/shelf/{G}/share/baseoa/pak0.pk3').read('textures/sfx/logo512.jpg'))).convert('RGB'); return ImageChops.screen(a, b), cut(p, 210, 50, 1310), e.crop((90, 90, 422, 422))
def supertuxkart():      # (road: a race on "Scotland" just begun, with --xmas=2 and the makers' own large pictures)
    r = shot('road'); k = src('src/data/supertuxkart_1024.png'); k = k.crop(k.getchannel('A').getbbox()); n = src('src/data/gui/icons/logo.png'); n = n.crop(n.getchannel('A').getbbox()); a = dim(cut(r, 560, 20, 940).resize((1280, 720), Image.LANCZOS), .8)
    o = Image.new('RGB', (560, 560), (58, 150, 214)); o.paste((86, 96, 108), (0, 350, 560, 560)); over(o, k, 280, 285, .5); over(a, k, 880, 420, .8); over(a, n, 330, 300, 1.2); return a, cut(r, 430, 255, 1130), o
def openmrac(): n = src('data/logo-silver-d.png'); n.putalpha(src('data/logo-silver-a.png').getchannel('R')); w = cut(shot('road'), 320, 170, 1280); c = w.copy(); over(c, n.crop(n.getchannel('A').getbbox()), 640, 110, 1.6); return c, w, cut(shot('road'), 700, 390, 520, 520)
def nanosaur(): m = shot('menu'); return cut(shot('title'), 200, 60, 1500), cut(m, 60, 0, 1830), cut(m, 560, 260, 540, 540)
def nanosaur2():
    n = src('src/docs/logo.png'); n = n.crop(n.getchannel('A').getbbox()); a = dim(shot('hole'), .8); over(a, n.resize((1700, round(n.height * 1700 / n.width)), Image.LANCZOS), 960, 420, 1); return a, cut(shot('hole'), 380, 200, 1440), cut(shot('title'), 420, 20, 500, 500)
def billy(): t = src('src/Data/Images/Logo.png').convert('RGB'); d = shot('duel'); return cut(t, 60, 60, 904), cut(d, 300, 110, 1290), cut(d, 730, 230, 460, 460)
def bugdom2(): t = shot('title'); return cut(t, 200, 70, 1420), cut(shot('garden'), 330, 130, 1420), cut(t, 950, 320, 360, 360)
def mightymike(): t = shot('title'); return cut(t, 300, 0, 1300), cut(shot('next'), 200, 60, 1500), cut(t, 660, 210, 580, 580)
def otto(): t = shot('again'); return cut(t, 235, 0, 1640), cut(shot('land'), 0, 0, 1920), cut(t, 766, 385, 540, 540)
def pandora():      # (two moments its maker chose, dev/screenshots; its name from the title)
    P = 'src/dev/screenshots/v0.%s.png'; t = shot('title').crop((360, 25, 1690, 210)); t = t.point(lambda v: max(0, v - 40) * 255 // 215); a = Image.open(f'{SRC}/{G}/' + P % '7-04').convert('RGB'); c = dim(cut(a, 0, 160, 860).resize((1280, 720), Image.LANCZOS), .8); n = Image.new('RGB', (1280, 720)); n.paste(t.resize((1240, 172), Image.LANCZOS), (20, 45)); c.paste(dim(c.crop((0, 0, 1280, 270)), .45), (0, 0)); return ImageChops.lighter(c, n), cut(Image.open(f'{SRC}/{G}/' + P % '6-06').convert('RGB'), 0, 118, 1000), cut(a, 130, 215, 470, 470)
def surge(): t = shot('title'); [t.paste(t.getpixel((620, 20)), q) for q in ((0, 20, 450, 82), (1490, 20, 1920, 126))]; return cut(t, 105, 10, 1710), cut(shot('fast'), 440, 330, 1330), cut(t, 720, 120, 480, 480)
def blobby(): b = shot('later'); return cut(shot('menu'), 390, 10, 1240), cut(b, 190, 130, 1530), cut(shot('beach'), 30, 110, 880, 880)
def edgar():
    P = 'src/dev/screenshots/edgar%02d.png'; t = shot('title'); a = dim(src(P % 44).convert('RGB').resize((1440, 1080), Image.NEAREST), .5).crop((0, 255, 1440, 1065)); logo = t.crop((240, 0, 1680, 810)); return ImageChops.lighter(a, logo), cut(src(P % 44).convert('RGB'), 0, 113, 640), cut(src(P % 41).convert('RGB'), 285, 205, 130, 130)
def freedoom1(): t = shot('title'); return cut(t, 187, 60, 1546), cut(shot('walk'), 240, 40, 1440), cut(t, 720, 380, 560, 560)
def freedoom2(): t = shot('title'); return cut(t, 187, 60, 1546), cut(shot('walk'), 240, 40, 1440), cut(t, 300, 180, 460, 460)
def gnukem():
    n = Image.open(f'{SRC}/gnukem/data/main.tga').convert('RGB').crop((55, 4, 265, 34)); n = n.resize((1155, 165), Image.LANCZOS); m = n.convert('L').point(lambda v: max(0, min(255, (v - 75) * 4))); a = dim(cut(shot('jump'), 170, 90, 1130).resize((1280, 720), Image.NEAREST), .55); a.paste((0, 0, 0), (66, 54), m); a.paste(n, (60, 46), m)
    return a, cut(shot('jump'), 170, 90, 1130), cut(shot('level'), 470, 330, 440, 440)
def jumpnbump(): i = src('src/dist/jumpnbump128.png'); r = Image.new('RGB', (128, 128), (90, 160, 226)); r.paste(i, (0, 0), i); return cut(shot('menu'), 190, 45, 1540), cut(shot('bump'), 130, 90, 1470), r
def openliero():
    b = shot('dug'); a = b.crop((96, 0, 950, 480)); c = dim(a.resize((1280, 720), Image.NEAREST), .62); n = liero('OPENLIERO', 24); x, y = (1280 - n.width) // 2, 200
    for d in range(1, 13): c.paste((40, 14, 4), (x + d, y + d), n)
    c.paste((255, 214, 90), (x, y), n); r = dim(b.crop((300, 100, 812, 612)), .8); return c, b.crop((96, 0, 950, 480)), over(r, src('src/pkg/icon_win.png'), 270, 270, 12)
def flare():
    b = src('game/mods/fantasycore/images/menus/backgrounds/fire_temple.png').convert('RGB'); l = src('src/distribution/flare_logo_icon.png'); r = dim(cut(b, (b.width - b.height) // 2, 0, b.height, b.height), .55); l = l.resize((r.width * 3 // 4, l.height * r.width * 3 // 4 // l.width), Image.LANCZOS); r.paste(l, ((r.width - l.width) // 2, (r.height - l.height) // 2), l)
    return cut(shot('title'), 480, 290, 960), cut(shot('strike'), 240, 200, 1400), r
def pekka(): m = src('src/res/gfx/menu.bmp'); return cut(m, 0, 0, 640), cut(shot('jump'), 200, 130, 1500), cut(m, 415, 85, 215, 215)
def own(n): return Image.open(f'build/shelf/{G}/images/{n}')
def cho(im, name, w, x, y, k=.62):      # one of Kenta Cho's: a moment of it, darkened, and its own name as it is drawn, large, its edges made firm again
    a = dim(im.resize((1280, 720), Image.LANCZOS), k); n = (name if isinstance(name, Image.Image) else own(name)).convert('L'); n = n.crop(n.getbbox()); n = n.resize((w, round(n.height * w / n.width)), Image.LANCZOS).point(lambda v: max(0, min(255, (v - 70) * 2)))
    a.paste((250, 250, 255), (x, y), n); return a
def gunroar(): f = shot('fight'); a = cut(f, 450, 130, 1026); return cho(a, 'title.bmp', 1040, 120, 60), a, cut(f, 1140, 340, 280, 280)
def titanion(): f = shot('fight'); a = cut(f, 230, 315, 1180); return cho(a, 'title.bmp', 1100, 90, 60), a, cut(f, 830, 0, 300, 300)
def torustrooper(): f = shot('later'); a = cut(f, 260, 190, 1240); return cho(a, 'title.bmp', 700, 290, 170), a, cut(f, 700, 40, 560, 560)
def tumiki(): f = shot('later'); return cut(shot('title'), 60, 20, 1560), cut(f, 160, 110, 1700), cut(f, 470, 700, 360, 360)
def a7xpg(): a = cut(shot('run'), 250, 78, 1420); c = cho(a, 'title.bmp', 300, 490, 160, .9); return c, a, c.crop((420, 90, 860, 530))
def parsec47(): a = cut(shot('later'), 604, 20, 712); return cho(a, 'title.bmp', 520, 380, 100), a, own('title.bmp').convert('RGB')
def rrootage(): f = shot('fight'); a = cut(f, 604, 70, 640); return cho(a, 'title.bmp', 1000, 140, 420, .8), a, cut(f, 728, 0, 400, 400)
def noiz2sa(): t = shot('title'); return cut(t, 592, 0, 740), dim(cut(shot('fight'), 604, 60, 712), .6), own('title_2.bmp').convert('RGB')
def mucade():
    f = shot('fight'); t = own('title.bmp').convert('L'); n = Image.new('L', (320, 64)); x = 0
    for i in range(5): l = t.crop((i * 64, 0, i * 64 + 64, 64)); b = l.getbbox(); l = l.crop((b[0], 0, b[2], 64)); n.paste(l, (x, 0)); x += l.width + 9
    return cho(cut(f, 330, 100, 1260), n, 900, 190, 230), cut(f, 256, 60, 1408), cut(shot('later'), 800, 220, 340, 340)
def uqm():
    import io, zipfile; u = Image.open(io.BytesIO(zipfile.ZipFile(f'{SRC}/{G}/content/uqm-0.8.0-content.uqm').read('base/comm/urquan/urquan-000.png'))).convert('RGB').resize((243 * 6, 107 * 6), Image.NEAREST)
    return cut(shot('title'), 262, 130, 1396), cut(u, 170, 3, 1130), cut(u, 408, 24, 610, 610)
def librequake():
    B = f'{SRC}/{G}/lq/full/id1/docs/branding/steam/'; w, h, t = (Image.open(B + n).convert('RGB') for n in ('capsule-wide.png', 'hero.png', 'capsule-tall.png'))
    return w.crop((72, 26, 743, 404)), h.crop((200, 0, 2404, 1240)), t.crop((44, 176, 556, 688))
def dink(): t = shot('title'); return cut(t, 330, 222, 1240), cut(shot('outside'), 288, 100, 1340), cut(t, 583, 306, 300, 300)
def starfighter(): t = src('src/gfx/startUp.jpg').convert('RGB'); c = dim(t.crop((0, 60, 800, 510)), .8); return over(c, src('src/gfx/sflogo.png'), 400, 225, 1.5), t.crop((0, 60, 800, 510)), over(dim(t.crop((60, 60, 460, 460)), .8), src('src/gfx/firefly-big.png').crop((0, 0, 64, 64)), 200, 200, 4)
VIVID = {'orphaxon', 'etr', 'supertux', 'openarena', 'supertuxkart', 'luola', 'gnujump', 'alienblaster', 'tomatoes', 'ceferino', 'kobodeluxe', 'toppler', 'lbreakouthd', 'frozenbubble', 'violetland', 'tuxfootball'}
def colours(im):      # 200 of them; where few pixels are vivid (red flags in the snow) those get 60 of their own, or they go brown
    h, sat, v = im.convert('HSV').split(); d = im.tobytes(); d = list(zip(d[::3], d[1::3], d[2::3])); w = [c for c, a, b in zip(d, sat.tobytes(), v.tobytes()) if a * b > 160 * 160 and (G in ('luola', 'gnujump', 'ceferino', 'kobodeluxe', 'toppler', 'lbreakouthd', 'frozenbubble', 'violetland', 'tuxfootball') or not (c[2] > c[0] and c[2] > c[1]))]
    if G not in VIVID or not w: return im.quantize(200, dither=Image.Dither.NONE)
    few = Image.new('RGB', (len(w), 1)); few.putdata(w); pal = im.quantize(140, dither=Image.Dither.NONE).getpalette()[:420] + few.quantize(60, dither=Image.Dither.NONE).getpalette()[:180]; q = Image.new('P', (1, 1)); q.putpalette(pal); return im.quantize(palette=q, dither=Image.Dither.NONE)
def save(im, name, size): im = im.convert('RGB'); im = im.resize(size, Image.LANCZOS if im.width > size[0] or im.width * 2 > size[0] and size[0] % im.width else Image.NEAREST); f = f'shelf/{G}/{name}.png'; colours(im).save(f, optimize=True); return os.path.getsize(f) >> 10
for G in sys.argv[2:] or sorted(d for d in os.listdir('shelf') if d in globals()): c, w, r = globals()[G](); print(G, save(c, 'cover', (640, 360)), save(w, 'wide', (1280, 720)), save(r, 'round', (512, 512)), 'KB')
