#!/usr/bin/env python3
"""tools/make_pads.py <SDL_gamecontrollerdb.h>: share/pads.txt, which button is which on the controllers that have no driver of their own in the kernel, out of the list SDL 2 carries (src/joystick/ of its source; tools/sdl.sh fetches it).
Only what Linux says of them is taken. Where SDL has a pad twice, once by its letters and once by where they are, the second is taken (a game is played by place) and the pad is marked `n`: its A and B stand the other way round."""
import re, sys
from pathlib import Path
OUT = Path(__file__).resolve().parent.parent / 'share/pads.txt'; WHAT = {'a': 'a', 'b': 'b', 'x': 'x', 'y': 'y', 'leftshoulder': 'lb', 'rightshoulder': 'rb', 'back': 'back', 'start': 'start', 'guide': 'guide', 'leftstick': 'l3', 'rightstick': 'r3', 'dpup': 'up', 'dpdown': 'down', 'dpleft': 'left', 'dpright': 'right', 'lefttrigger': 'lt', 'righttrigger': 'rt', 'leftx': 'lx', 'lefty': 'ly', 'rightx': 'rx', 'righty': 'ry'}
s = open(sys.argv[1], encoding='utf-8').read(); s = s[s.index('#if defined(SDL_JOYSTICK_LINUX)'):]; s = s[:s.index('#endif')]; have = {}
for g, name, rest in re.findall(r'"([0-9a-f]{32}),([^,"]*),([^"]*)"', s):
    h = lambda i: g[i + 2:i + 4] + g[i:i + 2]; bus, ven, pro, ver = h(0), h(8), h(16), h(24); f = dict(p.split(':', 1) for p in rest.split(',') if ':' in p)
    if bus not in ('0003', '0005') or g[12:16] != '0000' or g[20:24] != '0000' or 'crc' in f: continue      # (known by its name alone, or one of several that share a number)
    byname = 'hint' in rest and 'hint:!' not in rest; k = (bus, ven, pro, ver)
    if byname and k in have: continue
    kind = 's' if ven == '054c' or re.search(r'PS[345]|Play ?[Ss]tation|DualShock|DUALSHOCK', name) else 'n' if 'hint:' in rest or re.search('Switch|SNES|Nintendo', name) else 'x'
    ok = lambda v: re.fullmatch(r'b\d+|[+-]?a\d+~?|h\d\.[1248]', v); have[k] = (name.strip(), kind, ' '.join(f'{WHAT[a]}={v}' for a, v in f.items() if a in WHAT and ok(v) and not (a[-1] not in 'xy' and v in (f.get('leftx'), f.get('lefty')))))      # (one has a slip of the pen: a stick that is a button as well)
note = s0 = open(sys.argv[1], encoding='utf-8').read(); note = note[note.index('Copyright'):note.index('*/')].strip()
top = f"""Which button is which on {len(have)} controllers whose make has no driver of its own in the kernel. src/pads.c reads it; tools/make_pads.py made it (do not write in here: what a player teaches the console goes over it anyway).
A line: bus vendor product version, whose names its buttons bear (x Xbox, s PlayStation, n Nintendo), what is what: b the n-th button it has, a the n-th axis (+a or -a half of one, ~ turned over), h a cross. Then its name.
Changed from SDL's own list (SDL_gamecontrollerdb.h: only its Linux half, another shape, by place and not by letter), which is

{note}"""
OUT.write_text('\n'.join('# ' + l.strip() if l.strip() else '#' for l in top.split('\n')) + '\n' + ''.join(f'{" ".join(k)} {v[1]} {v[2]} # {v[0]}\n' for k, v in sorted(have.items())), encoding='utf-8', newline='\n'); print(len(have), 'controllers')
