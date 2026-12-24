#!/usr/bin/env python3
# tools/jwj_bake.py <the packed game (build/jwj)>: its world map, worked out here once instead of on every console: map.png (one picture a layer, one under the other: seven that
# say what lies where, the painted land, four of moving water, each a number a dot) and map.json (their colours, the rivers' courses). Needs build/jwj-game and Pillow.
import json, os, subprocess, sys, tempfile
from PIL import Image
out = sys.argv[1]; d = tempfile.mkdtemp()
for f in ('map.png', 'map.json'):
    if os.path.exists(f'{out}/{f}'): os.remove(f'{out}/{f}')
JS = """globalThis.__bake = { terrain(p, px, samples, w, h) { const pal = new Map(), o = new Uint8Array(w * h), s = new Uint32Array(px.buffer); for (let i = 0; i < o.length; i++) { let k = pal.get(s[i]); if (k === undefined) pal.set(s[i], k = pal.size); o[i] = k; }
  this.pal = [...pal.keys()]; this.samples = samples; this.w = w; this.h = h; this.all = new Uint8Array(w * h * 12); p.forEach((a, i) => this.all.set(a, i * w * h)); this.all.set(o, 7 * w * h); this.wet = new Map([[0, 0]]); },
  water(k, x0, y0, d) { const s = new Uint32Array(d.buffer); for (let y = 0; y < 128 && y0 + y < this.h; y++) for (let x = 0; x < 128 && x0 + x < this.w; x++) { const v = s[y * 128 + x]; let i = this.wet.get(v); if (i === undefined) this.wet.set(v, i = this.wet.size); this.all[((8 + k) * this.h + y0 + y) * this.w + x0 + x] = i; } } }, 1"""
r = subprocess.run(['build/jwj-game'], input='eval ' + JS.replace('\n', ' ') + "\neval J.game.go('map'), 1\nframes 90\neval __dump(__bake.all), JSON.stringify({ w: __bake.w, h: __bake.h, land: __bake.pal, water: [...__bake.wet.keys()], samples: __bake.samples })\nquit\n", capture_output=True, text=True, env={**os.environ, 'JWJ': out, 'JWJ_DRIVE': '1', 'JWJ_DUMP': d + '/raw', 'XDG_DATA_HOME': d})
info = json.loads(json.loads(r.stdout.split('\n')[4])); raw = open(d + '/raw', 'rb').read(); w, h = info['w'], info['h']
if len(raw) != w * h * 12 or not 8 < len(info['land']) <= 256 or not 3 < len(info['water']) <= 256: sys.exit(f"the map does not come out: {len(raw)} {len(info['land'])} {len(info['water'])}\n" + r.stderr[:800])
Image.frombytes('L', (w, h * 12), raw).save(out + '/map.png', optimize=True); json.dump(info, open(out + '/map.json', 'w'), separators=(',', ':')); print(f"the map: {w} x {h}, {len(info['land'])} colours of land, {len(info['water'])} of water, {os.path.getsize(out + '/map.png') // 1024} KB")
