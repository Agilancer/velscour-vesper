# bake.py <the game's share/gfx> <out folder> <art.h>: the original's three thousand small pictures as a few sheets a graphics chip likes, at twice their size; pictures as wide as a TV; penguins and boards for a third and a fourth player, dyed from the second's and the first's
import sys, os
from PIL import Image, ImageFilter, ImageEnhance, ImageDraw
G, O, H = sys.argv[1:4]; L = Image.LANCZOS; art = []; lines = []; W, HI = 854, 480; SIDE = (W - 640) // 2
def im(f): return Image.open(os.path.join(G, f)).convert('RGBA')
def big(a, k=2):      # twice as large; what cannot be seen lends no colour to what can
    if k == 1: return a
    p = Image.new('RGBa', a.size); p = a.convert('RGBa').resize((a.width * k, a.height * k), L); return p.convert('RGBA')
def dye(a, lo, hi, to, sat=1.0, val=1.0):      # hues from lo to hi (0-255) become the hue `to`
    h, s, v = a.convert('RGB').convert('HSV').split(); hp, sp, vp = h.load(), s.load(), v.load()
    for y in range(a.height):
        for x in range(a.width):
            if lo <= hp[x, y] <= hi and sp[x, y] > 8: hp[x, y] = to; sp[x, y] = min(255, int(sp[x, y] * sat)); vp[x, y] = min(255, int(vp[x, y] * val))
    r = Image.merge('HSV', (h, s, v)).convert('RGB').convert('RGBA'); r.putalpha(a.getchannel('A')); return r
def whole(f):      # a picture for the whole screen, without the thin blue frame around it
    a = im(f); a.paste(a.crop((4, 0, 5, 480)).resize((4, 480)), (0, 0)); a.paste(a.crop((635, 0, 636, 480)).resize((4, 480)), (636, 0)); a.paste(a.crop((0, 4, 640, 5)).resize((640, 4)), (0, 0)); a.paste(a.crop((0, 475, 640, 476)).resize((640, 4)), (0, 476)); return a
PURPLE = (195, 248)
def sheet(name, pics, width=2048, k=2):      # (name, picture): shelf by shelf, the tallest first; two dots of nothing between
    p = [(n, big(a, k)) for n, a in pics]; order = sorted(range(len(p)), key=lambda i: (-p[i][1].height, i)); at = {}; x = y = 2; high = 0
    for i in order:
        a = p[i][1]
        if x + a.width + 2 > width: x = 2; y += high + 4; high = 0
        at[i] = (x, y); x += a.width + 4; high = max(high, a.height)
    S = Image.new('RGBA', (width, y + high + 2)); assert S.height <= 2048, (name, S.size)
    for i, (n, a) in enumerate(p): S.paste(a, at[i]); art.append((n, name, *at[i], a.width, a.height, k))
    S.save(f'{O}/{name}.png', optimize=False); print(name, S.size)
def wide(a, name, post=None, dark=.42):      # a picture of 640 made as wide as a TV: its own colours, out of focus, on both sides behind a post of wood
    a = a.convert('RGB'); b = a.resize((W, 640), L).crop((0, 80, W, 560)).filter(ImageFilter.GaussianBlur(16)); b = ImageEnhance.Brightness(b).enhance(dark); S = big(b.convert('RGBA')).convert('RGB'); S.paste(big(a.convert('RGBA')).convert('RGB'), (SIDE * 2, 0))
    d = ImageDraw.Draw(S, 'RGBA')
    for i in range(24): d.line([(SIDE * 2 - 19 - i, 0), (SIDE * 2 - 19 - i, 960)], fill=(0, 0, 0, 110 - i * 4)); d.line([((SIDE + 640) * 2 + 18 + i, 0), ((SIDE + 640) * 2 + 18 + i, 960)], fill=(0, 0, 0, 110 - i * 4))
    p = big(post).convert('RGB'); S.paste(p, (SIDE * 2 - p.width + 2, 0)); S.paste(p, ((SIDE + 640) * 2 - 2, 0)); S.save(f'{O}/{name}.jpg', quality=92, subsampling=0)
two = whole('backgrnd.png'); one = whole('back_one_player.png'); post = one.crop((181, 20, 190, 370)).resize((9, 480), L); wide(one, 'one', post); wide(two, 'two', post); wide(whole('menu/back_start.png'), 'menu', post); wide(whole('back_paused.png'), 'halt', post, .6); wide(whole('back_hiscores.png'), 'scores', post, .6)
# a board for each of three or four, 284 wide: posts at 5 and 270, the board from 14 on, the igloo of the game for one
PEN = [('g', 'p2', None), ('p', 'p1', None), ('y', 'p1', 33), ('b', 'p1', 150)]
for n, who, hue in PEN:
    a = two.crop((30, 0, 286, 480)) if n == 'g' else two.crop((354, 0, 610, 480)); a = dye(a, *PURPLE, hue, 1.15) if hue else a; c = Image.new('RGBA', (284, 480), (58, 62, 84, 255)); c.paste(a.crop((0, 0, 256, 384)), (14, 0)); c.paste(one.crop((190, 383, 446, 480)), (14, 383)); c.paste(post, (5, 0)); c.paste(post, (270, 0)); big(c).convert('RGB').save(f'{O}/board_{n}.jpg', quality=92, subsampling=0)
frames = [(f'anime-shooter_{{}}_{i:04}', i) for i in range(1, 72)] + [(f'win_{{}}_{i:04}', i) for i in range(1, 69)] + [(f'loose_{{}}_{i:04}', i) for i in range(1, 159)] + [(f'wait_{{}}_{i:04}', i) for i in range(1, 98)]
for n, who, hue in PEN:      # a penguin: 394 poses of 80 x 60, 24 in a row, 84 x 64 apart
    S = Image.new('RGBA', (2016, 17 * 64))
    for i, (f, _) in enumerate(frames): S.paste(im('pinguins/' + f.format(who) + '.png'), (i % 24 * 84 + 2, i // 24 * 64 + 2))
    (dye(S, *PURPLE, hue, 1.2, 1.15 if n == 'y' else 1) if hue else S).save(f'{O}/ping_{n}.png')
ball = [(f'ball{i}', im(f'balls/bubble-{i}.gif')) for i in range(1, 9)] + [(f'sign{i}', im(f'balls/bubble-colourblind-{i}.gif')) for i in range(1, 9)] + [(f'glow{i}', im(f'balls/stick_effect_{i}.png')) for i in range(7)]
hurry = [('hurry_g', im('hurry_p2.png')), ('hurry_p', im('hurry_p1.png')), ('hurry_y', im('hurry_rp1.png').resize((244, 102), L)), ('hurry_b', im('hurry_rp4.png').resize((244, 102), L))]
sheet('things', ball + [('frozen', im('balls/bubble_lose.png')), ('light', im('balls/bubble_prelight.png')), ('ring', im('on_top_next.png')), ('banana', im('banane.png')), ('tomato', im('tomate.png')), ('dot_on', im('dot_red.png')), ('dot_off', im('dot_green.png')), ('press', im('compressor_main.png')), ('rods', im('compressor_ext.png')), ('gun', im('shooter.png')), ('letters', im('font.png'))]
  + hurry + [('sad_g', im('net_lose_rp3.png')), ('sad_p', im('net_lose_p1.png')), ('sad_y', im('net_lose_rp1.png')), ('sad_b', im('net_lose_rp4.png')), ('clock', im('void_mp_training.png'))])
sheet('panels', [('won', im('win_panel_1player.png')), ('won2_g', im('win_panel_p2.png')), ('won2_p', im('win_panel_p1.png')), ('won_g', im('win_panel_rp3.png')), ('won_p', im('win_panel_p1_net.png')), ('won_y', im('win_panel_rp1.png')), ('won_b', im('win_panel_rp4.png')), ('lost', im('lose_panel.png')), ('panel', im('menu/void_panel.png'))])
w = im('menu/1p_panel.png').crop((16, 192, 324, 256)).convert('RGB'); S = Image.new('RGB', (W, HI), (40, 36, 52)); w2 = Image.new('RGB', (616, 64)); w2.paste(w, (0, 0)); w2.paste(w.transpose(Image.FLIP_LEFT_RIGHT), (308, 0))      # behind four boards: a beam above and one below
for x in range(0, W, 616): S.paste(w2.resize((616, 70), L), (x, 0)); S.paste(w2.transpose(Image.FLIP_TOP_BOTTOM).resize((616, 50), L), (x, 430))
S = big(ImageEnhance.Brightness(S).enhance(.62).convert('RGBA')).convert('RGB'); d = ImageDraw.Draw(S, 'RGBA')
for i in range(16): d.line([(0, 140 - i), (W * 2, 140 - i)], fill=(0, 0, 0, 150 - i * 9)); d.line([(0, 860 + i), (W * 2, 860 + i)], fill=(0, 0, 0, 150 - i * 9))
S.save(f'{O}/four.jpg', quality=92, subsampling=0)
def bare(f):      # a button without its words: every row is one colour from end to end
    a = im(f); c = a.crop((a.width - 12, 0, a.width - 11, a.height)); a.paste(c.resize((a.width - 12, a.height)).crop((0, 0, a.width - 12, a.height)), (6, 0)); return a
icon = {'one': ('1pgame', 30), 'more': ('p1p2', 30), 'keys': ('keys', 80), 'high': ('highscore', 89), 'opt': ('gfx-l1', 30), 'net': ('netgame', 89)}
sheet('menu', [('off', bare('menu/txt_1pgame_off.png')), ('over', bare('menu/txt_1pgame_over.png')), ('plank', im('menu/1p_panel.png')), ('bar_off', im('menu/txt_menu_1p_off.png')), ('bar_over', im('menu/txt_menu_1p_over.png')), ('logo', im('menu/fblogo.png')), ('stamp', im('menu/stamp.png')), ('frame', im('hiscore_frame.png'))] + [('credit' + str(i), im(f'menu/banner_{n}.png')) for i, n in enumerate(['artwork', 'soundtrack', 'cpucontrol', 'leveleditor'])]
  + [(f'eye{i}', im(f'menu/backgrnd-closedeye-{n}.png')) for i, n in enumerate(['left-green', 'right-green', 'left-purple', 'right-purple'])] + [(f'i_{k}{i}', im(f'menu/anims/{f}_{i + 1:04}.png')) for k, (f, n) in icon.items() for i in range(n)])
sheet('halts', [(f'pause{i}', im(f'pause_{i + 1:04}.png')) for i in range(35)], k=1)
f = im('font.png'); r = [x for x in range(f.width + 1) if (x == f.width or (f.getpixel((x, 0))[0] > 200 and f.getpixel((x, 0))[1] < 60 and f.getpixel((x, 0))[3] > 0)) != (x > 0 and f.getpixel((x - 1, 0))[0] > 200 and f.getpixel((x - 1, 0))[1] < 60 and f.getpixel((x - 1, 0))[3] > 0)]
S = sorted(set(a[1] for a in art), key=[a[1] for a in art].index)
with open(H, 'w') as o:
    o.write('/* art.h: written by bake.py: which picture is where on which sheet, and how much larger than it is drawn */\nenum { ' + ', '.join('S_' + s for s in S) + ' };\nenum { ' + ', '.join('P_' + a[0] for a in art) + ' };\nstruct Art { short sheet, x, y, w, h, k; };\nstatic const Art ART[] = {' + ', '.join('{S_%s, %d, %d, %d, %d, %d}' % a[1:] for a in art) + '};\n')
    o.write('static const short LETTER[][2] = {' + ', '.join('{%d, %d}' % (r[i], r[i + 1]) for i in range(1, len(r) - 1, 2)) + '};\n')
