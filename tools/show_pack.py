"""tools/show_pack.py: a cast of the screensaver laid onto one picture, and the list of where (src/ui/show.c reads both). tools/show_bake.py and tools/show_guests.py say who is in it.
cast: {who: {clip: ([sixtieths, ...], [(picture, ox, oy), ...], loops)}}; dot(who, clips): how many units of the screen a dot of theirs is."""
import os, sys
from PIL import Image
def lay(cast, dot, out, name):
    seen = {}; todo = []
    for who, cl in cast.items():
        for c, (d, f, lp) in cl.items():
            for i, (p, ox, oy) in enumerate(f):
                key = (p.size, p.tobytes()); bb = p.getbbox() or (0, 0, 1, 1)
                if key not in seen: seen[key] = [p.crop(bb), bb, None]; todo.append(key)
                f[i] = (key, ox - bb[0], oy - bb[1])
    todo.sort(key=lambda k: -seen[k][0].height); WID = 2048; sky = [(0, 0, WID)]                             # the outline of what lies there already: (x, y, how wide)
    for k in todo:
        w, h = seen[k][0].width + 1, seen[k][0].height + 1; best = None
        for i, (x, _, _) in enumerate(sky):
            if x + w > WID: break
            y = max(b for a, b, c in sky if a < x + w and a + c > x)
            if best is None or y < best[0]: best = (y, x)
        y, x = best; seen[k][2] = (x, y); new = []
        for a, b, c in sky:
            if a < x: new.append((a, b, min(c, x - a)))
            if a + c > x + w: new.append((max(a, x + w), b, a + c - max(a, x + w)))
        sky = sorted(new + [(x, y + h, w)])
    H = max(b for _, b, _ in sky); o = Image.new('RGBA', (WID, H)); [o.paste(v[0], v[2]) for v in seen.values()]; os.makedirs(out, exist_ok=True)
    if os.environ.get('WEIGH'):
        for who, cl in cast.items(): print(who, sum(seen[k][0].width * seen[k][0].height for _, f, _ in cl.values() for k, _, _ in f) // 1000, ' '.join(f'{c}:{sum(seen[k][0].width * seen[k][0].height for k, _, _ in f) // 1000}' for c, (_, f, _) in cl.items()))
    if H > 2048: sys.exit(f'{name}: {H} rows: more than an old Pi can take in one picture')
    o.save(f'{out}/{name}.png', optimize=True); L = [f'{WID} {H}']
    for who, cl in cast.items():
        L.append(f'who {who} {dot(who, cl)}')
        for c, (d, f, lp) in cl.items(): L.append(f'clip {c} {int(lp)}'); L += [f'{seen[k][2][0]} {seen[k][2][1]} {seen[k][0].width} {seen[k][0].height} {ox} {oy} {d[i % len(d)]}' for i, (k, ox, oy) in enumerate(f)]
    open(f'{out}/{name}.txt', 'w').write('\n'.join(L) + '\n'); print(f'the screensaver: {len(cast)} of a cast, {sum(len(c) for c in cast.values())} things they do, {len(todo)} pictures on {WID} x {H}, {os.path.getsize(f"{out}/{name}.png") // 1024} KB')
