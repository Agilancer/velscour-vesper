"""sheet.py <a background's .bg> <its picture>: that picture is 4096 on a side, twice what a Pi 3 can hold, and nearly all of it is air. Its pieces, each cut down to what is in it, go into one of 2048 at the most; a layer that repeats
is told how far apart (`every`, which the game is taught in build.sh), and where it begins moves by what was cut off."""
import re, sys
from PIL import Image
Image.MAX_IMAGE_PIXELS = None; bg, png = sys.argv[1:3]; S = open(bg).read(); im = Image.open(png).convert('RGBA'); NUM = r'(\d+)\s+(\d+)'
L = re.compile(r'initial_position\s+(-?\d+)\s+(-?\d+)((?:(?!\nbackground).)*?)source_rect\s+' + NUM + r'\s+' + NUM + r'\s+frame_size\s+' + NUM + r'((?:(?!\nbackground).)*?)\n}', re.S); P = {}
for m in L.finditer(S):
    x, y, w, h, fw, fh = map(int, m.groups()[3:9]); P.setdefault((x, y, w, h, fw, fh), set()).update(int(n) for d in re.findall(r'data\s+([\d ]+)', m[10]) for n in d.split())
assert len(re.findall('source_rect', S)) == len(L.findall(S)), 'a layer was not understood'
out = Image.new('RGBA', (2048, 2048)); at = {}; todo = []
for k, used in P.items():      # what is in its frames, all of them laid over one another
    x, y, w, h, fw, fh = k; c = w // fw; f = {i: im.crop((x + i % c * fw, y + i // c * fh, x + i % c * fw + fw, y + i // c * fh + fh)) for i in used}; b = [g.getbbox() for g in f.values() if g.getbbox()]
    b = (min(q[0] for q in b), min(q[1] for q in b), max(q[2] for q in b), max(q[3] for q in b)); n = max(used) + 1; todo.append((k, f, b, n))
free = [(0, 0, 2048, 2048)]
for k, f, b, n in sorted(todo, key=lambda t: -(t[2][3] - t[2][1]) * (t[2][2] - t[2][0]) * t[3]):      # the largest first, each into the smallest place it fits
    w, h = b[2] - b[0], b[3] - b[1]; best = None
    for i, (X, Y, W, H) in enumerate(free):
        for c in range(1, n + 1):
            r = -(-n // c)
            if c * w <= W and r * h <= H and c * r - n < c and (best is None or (W * H, abs(c * w - r * h)) < best[0]): best = ((W * H, abs(c * w - r * h)), i, c, r)
    assert best, f'no room for {k}'; _, i, c, r = best; X, Y, W, H = free.pop(i); at[k] = (X, Y, c * w, r * h, w, h, b[0], b[1])
    for j, g in f.items(): out.paste(g.crop(b), (X + j % c * w, Y + j // c * h))
    if W - c * w > H - r * h: free += [(X + c * w, Y, W - c * w, H), (X, Y + r * h, c * w, H - r * h)]
    else: free += [(X + c * w, Y, W - c * w, r * h), (X, Y + r * h, W, H - r * h)]
    free = [q for q in free if q[2] > 0 and q[3] > 0]
def layer(m):
    k = tuple(map(int, m.groups()[3:9])); X, Y, w, h, fw, fh, dx, dy = at[k]; every = '' if (fw, fh) == k[4:] else f'\n    every               {k[4]} {k[5]}'
    return f'initial_position    {int(m[1]) + dx} {int(m[2]) + dy}{every}{m[3]}source_rect     {X} {Y} {w} {h}\n        frame_size      {fw} {fh}{m[10]}\n}}'
S = L.sub(layer, S); box = out.getbbox(); hold = lambda v: next(p for p in (256, 512, 1024, 2048) if p >= v); out = out.crop((0, 0, hold(box[2]), hold(box[3]))); out.save(png, optimize=True); open(bg, 'w').write(S); print(png, im.size, 'is now', out.size, len(P), 'pieces')
