#!/usr/bin/env python3
# tools/jwj_cover.py <the browser game> <out folder>: Jump World Jamie's cover, wide picture and case face, painted by the game itself. Needs build/jwj-game and build/jwj.
import subprocess, sys, os, tempfile
from PIL import Image
src, out = sys.argv[1:3]; d = tempfile.mkdtemp()
def scene(show, frame, logo):
    f = f'{d}/{show}.ppm'; draw = f"(()=>{{const c=J.sctx,e=J.ui.title;c.setTransform(1,0,0,1,0,0);J.titleShow.draw(c,'back',e.env);{'__logo(c,192,24,240);' if logo else ''}J.titleShow.draw(c,'front',e.env);return 1}})()"
    subprocess.run(['build/jwj-game'], input=f'eval globalThis.__logo=J.ui.logo,J.ui.logo=()=>{{}},1\nframes {frame}\neval {draw}\nshot {f}\nquit\n', text=True, stdout=subprocess.DEVNULL, check=True, env={**os.environ, 'JWJ': 'build/jwj', 'JWJ_DRIVE': '1', 'JWJ_SEED': '7', 'JWJ_QUERY': f'scene=title&show={show}&hold=1', 'XDG_DATA_HOME': d}); return Image.open(f).convert('RGB')
def save(im, k, name, n): im.resize((im.width * k, im.height * k), Image.NEAREST).quantize(n, dither=Image.Dither.NONE).save(f'{out}/{name}', optimize=True)
save(scene(24, 482, True).crop((32, 18, 352, 198)), 2, 'jwj.png', 200)
save(scene(33, 262, False).crop((40, 22, 360, 202)), 4, 'jwj-wide.png', 200)
Image.open(f'{src}/icons/icon-512.png').convert('RGB').quantize(128, dither=Image.Dither.NONE).save(f'{out}/jwj-round.png', optimize=True)
print({f: os.path.getsize(f'{out}/{f}') for f in ('jwj.png', 'jwj-wide.png', 'jwj-round.png')})
