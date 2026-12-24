#!/usr/bin/env python3
# tools/jwj_pack.py <the browser game> <out folder>: Jump World Jamie as /usr/share/jwj has it: its scripts, in the order its page loads them. A letter outside ASCII is written
# as \uXXXX, so that the script engine keeps each file in half the memory; and a few inner loops are handed over (FASTER, below): each gives the same dots as the one it stands for
# (tests/jwj_parity.mjs lays them beside the browser's), only sooner. The game itself is not touched. Then tools/jwj_bake.py paints its world map beforehand.
import os, re, sys
FASTER = [
 # a shape's inside: the edges that cross a row are looked up once a row, not once a dot
 ('art_bosses4', "inside: (x, y) => { let c = false; for (let i = 0, j = pts.length - 1; i < pts.length; j = i++) { const [xi, yi] = pts[i], [xj, yj] = pts[j]; if ((yi > y) !== (yj > y) && x < ((xj - xi) * (y - yi)) / (yj - yi) + xi) c = !c; } return c; },",
  "inside: (() => { let ly = NaN, n = 0; const X = []; return (x, y) => { if (y !== ly) { ly = y; n = 0; for (let i = 0, j = pts.length - 1; i < pts.length; j = i++) { const a = pts[i], b = pts[j], yi = a[1], yj = b[1]; if ((yi > y) !== (yj > y)) X[n++] = ((b[0] - a[0]) * (y - yi)) / (yj - yi) + a[0]; } } let c = false; for (let k = 0; k < n; k++) if (x < X[k]) c = !c; return c; }; })(),"),
 ('art_bosses4', "for (let i = 0; i < m.length; i += 2) for (const [dx, dy] of N4) { const nx = m[i] + dx, ny = m[i + 1] + dy; if (at(S, nx, ny) !== '.') S.g[ny][nx] = sep; }",
  "for (let i = 0; i < m.length; i += 2) for (let k = 0; k < 4; k++) { const nx = m[i] + (k === 0) - (k === 1), ny = m[i + 1] + (k === 2) - (k === 3); if (nx >= 0 && ny >= 0 && nx < S.w && ny < S.h) { const r = S.g[ny]; if (r[nx] !== '.') r[nx] = sep; } }"),
 ('art_bosses4', "const g = Array.from({ length: h }, (_, y) => Array.from({ length: w }, (_, x) => at(S, x - 1, y - 1)));",
  "const g = []; for (let y = 0; y < h; y++) { const r = new Array(w).fill('.'), s = S.g[y - 1]; if (s) for (let x = 0; x < S.w; x++) r[x + 1] = s[x]; g.push(r); }"),
 ('art_bosses4', "if (g[y][x] === '.') for (const [dx, dy] of N4) { const c = (g[y + dy] || [])[x + dx]; if (c && c !== '.') { outl.push(x, y); break; } }",
  "if (g[y][x] === '.' && ((x + 1 < w && g[y][x + 1] !== '.') || (x > 0 && g[y][x - 1] !== '.') || (y + 1 < h && g[y + 1][x] !== '.') || (y > 0 && g[y - 1][x] !== '.'))) outl.push(x, y);"),
 # a limb: what is farther off than the nearest so far, by its height or its width alone, need not be measured
 ('art_bosses2', "let best = 9, bx = 0, by = 0;\n        for (const q of S) { const dx = x + 0.5 - q[0], dy = y + 0.5 - q[1], d = Math.hypot(dx, dy) / q[2]; if (d < best) { best = d; bx = dx / q[2]; by = dy / q[2]; } }",
  "let best = 1.000001, bx = 0, by = 0;\n        for (let k = 0; k < S.length; k++) { const q = S[k], r = q[2] * best, dy = y + 0.5 - q[1]; if (dy > r || dy < -r) continue; const dx = x + 0.5 - q[0]; if (dx > r || dx < -r) continue; const d = Math.hypot(dx, dy) / q[2]; if (d < best) { best = d; bx = dx / q[2]; by = dy / q[2]; } }"),
 ('art_bosses2', "for (const [dx, dy] of [[1, 0], [0, 1], [-1, 0], [0, -1]]) {\n          const xx = x + dx, yy = y + dy; if (xx",
  "for (let k = 0; k < 4; k++) {\n          const xx = x + (k === 0) - (k === 2), yy = y + (k === 1) - (k === 3); if (xx"),
 # an evening sky has a few dozen colours, not one a dot
 ('backgrounds', "    const n = stops.length - 1;\n    for (let y = 0; y < h; y++) {\n      const t = (y / (h - 1)) * n;", "    const n = stops.length - 1, had = [];\n    for (let y = 0; y < h; y++) {\n      const t = (y / (h - 1)) * n;"),
 ('backgrounds', "const q = Math.floor(f * 4 + th) / 4;\n        const col = J.mixHex(stops[i], stops[i + 1], Math.min(1, q));\n        B.d[y * w + x] = C(col);",
  "const q4 = Math.floor(f * 4 + th), k = i * 8 + q4;\n        B.d[y * w + x] = had[k] || (had[k] = C(J.mixHex(stops[i], stops[i + 1], Math.min(1, q4 / 4))));"),
 # the dark of a cave: the same light and the same four shades, in C (main.c)
 ('world', "        const r2 = lr * lr;\n        for (let yy = y0; yy <= y1; yy++) {", "        __fast.light(buf, gw, x0, x1, y0, y1, lx, ly, lr, a); return;\n        const r2 = lr * lr;\n        for (let yy = y0; yy <= y1; yy++) {"),
 ('world', "      for (let yy = 0; yy < gh; yy++) {\n        const brow = ((yy + by0) & 3) * 4, row = yy * gw;", "      __fast.dark(buf, pix, gw, gh, bx0 & 3, by0 & 3, A[0], A[1], A[2], A[3]);\n      for (let yy = 0; yy < 0; yy++) {\n        const brow = ((yy + by0) & 3) * 4, row = yy * gw;"),
 # the world map: worked out once, when the card is made (tools/jwj_bake.py has __bake, a console has __baked)
 ('map', "  function buildTerrain() {\n    const N = MW * MH;\n", "  function buildTerrain() {\n    const N = MW * MH;\n    if (globalThis.__baked) { [T, BI, MOOD, KIND, RIVD, DS, DL] = __baked.planes(N); RIVERS.forEach((r, i) => { r.samples = __baked.samples[i]; }); world = J.makeCanvas(MW, MH); __baked.world(world); g = world.ctx; ox = oy = 0; return; }\n"),
 ('map', "    g.putImageData(img, 0, 0);\n  }\n", "    g.putImageData(img, 0, 0);\n    if (globalThis.__bake) __bake.terrain([T, BI, MOOD, KIND, RIVD, DS, DL], px, RIVERS.map((r) => r.samples), MW, MH);\n  }\n"),
 ('map', "    const moods = MOODS.map((m) => m.c.map(J.hex)), rivs = RIVPAL.map((p) => p.map(J.hex));\n    for (let k = 0; k < 4; k++) {\n      d.fill(0);", "    if (globalThis.__baked) { for (let k = 0; k < 4; k++) { __baked.water(k, x0, y0, d); c.cv[k].ctx.putImageData(scratch, 0, 0); } return; }\n    const moods = MOODS.map((m) => m.c.map(J.hex)), rivs = RIVPAL.map((p) => p.map(J.hex));\n    for (let k = 0; k < 4; k++) {\n      d.fill(0);"),
 ('map', "      c.cv[k].ctx.putImageData(scratch, 0, 0);\n    }\n  }\n", "      if (globalThis.__bake) __bake.water(k, x0, y0, d); else c.cv[k].ctx.putImageData(scratch, 0, 0);\n    }\n  }\n"),
 ('map', "    buildRoutes(); computeFalls();\n", "    buildRoutes(); computeFalls();\n    if (globalThis.__bake) for (let y = 0; y * CH < MH; y++) for (let x = 0; x < CHW; x++) renderChunk(null, x, y);\n"),
]
src, out = sys.argv[1:3]; os.makedirs(out + '/src', exist_ok=True); page = open(src + '/index.html', encoding='utf-8').read(); page = re.sub(r'<!--.*?-->', '', page, flags=re.S); order = re.findall(r'<script src="(src/[A-Za-z0-9_]+\.js)"></script>', page)
if len(order) < 40 or order[0] != 'src/core.js' or order[-1] != 'src/main.js': sys.exit('that page does not load what it did: %s' % order[:3])
total = 0; done = 0
for f in order:
    t = open(f'{src}/{f}', encoding='utf-8').read()
    for name, a, b in FASTER:
        if f != f'src/{name}.js': continue
        if t.count(a) != 1: sys.exit(f'{f} is not the file this was written for: {t.count(a)} x {a[:80]}')
        t = t.replace(a, b); done += 1
    t = ''.join(c if ord(c) < 128 else ''.join('\\u%04x' % int.from_bytes(c.encode('utf-16-be')[i:i + 2], 'big') for i in range(0, len(c.encode('utf-16-be')), 2)) for c in t); open(f'{out}/{f}', 'w', encoding='ascii').write(t); total += len(t)
if done != len(FASTER): sys.exit('a file is missing')
open(out + '/order', 'w').write('\n'.join(order) + '\n'); print(len(order), 'files,', total // 1024, 'KB,', done, 'loops handed over')
