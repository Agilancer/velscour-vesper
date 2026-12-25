#!/usr/bin/env python3
# shelf/abbaye/title.py <the game's graphics folder>: its title names keys a console has not; it names a pad's buttons instead, in the picture's own letters
import sys
from PIL import Image
YELLOW, CYAN = (255, 255, 0, 255), (0, 255, 255, 255); TOPS = (163, 172, 181)
for name in ('intro.png', 'intromd.png'):
    p = Image.open(f'{sys.argv[1]}/{name}').convert('RGBA'); W = {}
    def lit(x, y): return p.getpixel((x, y))[:3] != (0, 0, 0) and p.getpixel((x, y))[3] > 0
    for y, words, x0, x1 in ((163, 'PRESS<SPACE>TOSTART', 0, 131), (163, 'LINUXVERSIONBYNEVAT', 131, 256), (172, '<I>INFO<F>FULLSCREEN', 0, 131), (181, '<C>CHANGEGRAPHICS', 0, 131)):
        a, at = [], None                                                                                  # every letter is a run of columns with something in them
        for x in range(x0, x1 + 1):
            on = x < x1 and any(lit(x, y + k) for k in range(5))
            if on and at is None: at = x
            if not on and at is not None: a.append((at, x)); at = None
        assert len(a) == len(words), (name, words, len(a))
        for c, (l, r) in zip(words, a): W.setdefault(c, [[lit(x, y + k) for x in range(l, r)] for k in range(5)])
    p.paste((0, 0, 0, 255), (0, 162, 131, 188))
    for y, line, ink in zip(TOPS, ('PRESS <A> TO START', '<X> INFO', '<Y> CHANGE GRAPHICS'), (YELLOW, CYAN, CYAN)):
        x = 6
        for c in line:
            if c == ' ': x += 3; continue
            for k, row in enumerate(W[c]): [p.putpixel((x + i, y + k), ink) for i, v in enumerate(row) if v]
            x += len(W[c][0]) + 1
    p.save(f'{sys.argv[1]}/{name}')
