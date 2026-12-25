#!/usr/bin/env python3
# tools/mrboom_cover.py [out folder]: Mr. Boom's cover, wide picture and case face, photographed in the game itself (build/cores/mrboom.so) while the test's players play. Pictures: Remdy Software, MIT (share/licences/cores/mrboom.txt).
import os, random, sys, tempfile
from PIL import Image
out = sys.argv[1] if len(sys.argv) > 1 else 'share/library'; sys.argv = sys.argv[:1]; sys.path.insert(0, 'tests'); import mrboom_play
def big(im, k): return im.resize((im.width * k, im.height * k), Image.NEAREST)
def save(im, name): im.convert('RGB').quantize(200, dither=Image.Dither.NONE).save(f'{out}/{name}', optimize=True); print(name, im.size, os.path.getsize(f'{out}/{name}'))
with tempfile.TemporaryDirectory() as d:
    g = mrboom_play.Play(d, False); see = lambda: (g.picture(), Image.open(d + '/now.ppm').convert('RGB'))[1]; g.do('frames 120'); title = see(); g.do('frames 700'); r = random.Random(int(os.environ.get('CHANCE', '7')))
    for p in range(4): g.do(f'pad {p} 0 1', 'frames 5', f'pad {p} 0 0', 'frames 40')
    g.do('pad 0 7 1', 'frames 5', 'pad 0 7 0', 'frames 240'); film = []
    for i in range(700):
        for p in range(4): w = r.choice((12, 13, 14, 15)); g.do(*[f'pad {p} {k} {int(k == w)}' for k in (12, 13, 14, 15)], f'pad {p} 0 {int(r.random() < .25)}')
        if i % 40 == 39: g.do('pad 0 7 1', 'frames 4', 'pad 0 7 0')
        g.do('frames 20'); film.append(see())
    g.end()
if os.environ.get('FILM'):
    s = Image.new('RGB', (5 * 320, 7 * 200)); [s.paste(film[i * 20], (i % 5 * 320, i // 5 * 200)) for i in range(35)]; s.save(os.environ['FILM'])
snow = film[int(os.environ.get('AT', '340'))]
save(big(title.crop((0, 0, 320, 180)), 2), 'mrboom.png'); save(big(snow.crop((32, 28, 288, 172)), 5), 'mrboom-wide.png'); save(big(title.crop((34, 58, 162, 186)), 4), 'mrboom-round.png')
