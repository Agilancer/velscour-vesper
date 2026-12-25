#!/usr/bin/env python3
# castle.py <Castle Platformer's folder>: makes what its Makefiles ask pcx2snes, python-tmx, ImageMagick and ucon64 for (none of which are to be had any more), so that ca65 and ld65 are enough to build it.
import glob, os, pathlib, random, struct, sys, xml.etree.ElementTree as X
from PIL import Image
os.chdir(sys.argv[1]); sys.dont_write_bytecode = True; sys.path.insert(0, 'utils')
def tiles(im): p = im.load(); return [[p[x + i, y + j] for j in range(8) for i in range(8)] for y in range(0, im.height, 8) for x in range(0, im.width, 8)]
def bits(t): return b''.join(bytes(sum((t[y * 8 + x] >> b & 1) << (7 - x) for x in range(8)) for b in pair) for k in ((0, 1), (2, 3)) for y in range(8) for pair in (k,))
def colours(im, n): p = (im.getpalette() + [0] * 768)[:n * 3]; return b''.join(struct.pack('<H', p[i] >> 3 | p[i + 1] >> 3 << 5 | p[i + 2] >> 3 << 10) for i in range(0, n * 3, 3))
def put(f, ext, b): pathlib.Path(f).with_suffix(ext).write_bytes(b)
for f in glob.glob('resources/entities/*.pcx'): im = Image.open(f); put(f, '.4bpp', b''.join(bits([c & 15 for c in t]) for t in tiles(im))); put(f, '.clr', colours(im, 16))
def eight(T):                                                                  # eight rows of fifteen colours and what is seen through, so that each tile finds all of its own in one of them
    own = {frozenset(t) - {0} for t in T}; own = [o for o in own if not any(o < q for q in own)]; chance = random.Random(1)
    for _ in range(4000):
        rows = []; own.sort(key=lambda o: (-len(o) + chance.random() * 6, sorted(o)))
        for o in own:
            fit = [r for r in rows if len(r | o) < 16]; r = min(fit, key=lambda r: (len(o - r), len(r)), default=None)
            if r is None: rows.append(set(o))
            else: r |= o
        if len(rows) <= 8: return [[0] + sorted(r) for r in rows]
    raise SystemExit('its colours do not go into eight rows')
for f in glob.glob('resources/metatilesets/*.pcx') + glob.glob('resources/images4bpp/*.pcx'):      # a map as well: each tile once, and which row of colours is its own
    im = Image.open(f); pal = im.getpalette() + [0] * 768; one = {}; same = [0] + [one.setdefault(tuple(v >> 3 for v in pal[c * 3:c * 3 + 3]), c) for c in range(1, 256)]      # (some colours are there twice)
    T = [[same[c] for c in t] for t in tiles(im)]; R = eight(T); seen, m = {}, []
    for t in T: n = next(i for i, r in enumerate(R) if set(t) <= set(r)); m.append(seen.setdefault(tuple(R[n].index(c) for c in t), len(seen)) | n << 10)
    im.putpalette([v for r in R + [[0]] * (8 - len(R)) for c in r + [0] * (16 - len(r)) for v in pal[c * 3:c * 3 + 3]] + [0] * 384); assert len(seen) <= 1024
    put(f, '.4bpp', b''.join(bits(t) for t in seen)); put(f, '.clr', colours(im, 256)); put(f, '.map', struct.pack(f'<{len(m)}H', *m)); print(f, len(seen), 'tiles', len(R), 'rows of colours')
import map2metatile1x16
for f in glob.glob('resources/metatilesets/*.map'): map2metatile1x16.main(f, f[:-4] + '.metatile1x16')
class Of:                                                                     # the little of python-tmx that is asked for
    def __init__(s, e, **k):
        for a, v in e.attrib.items(): setattr(s, a, v if a in ('name', 'type', 'renderorder', 'value') else float(v) if '.' in v else int(v) if v.lstrip('-').isdigit() else v)
        s.properties = [Of(p) for p in e.findall('properties/property')]; s.__dict__.update(k)
class Layer(Of): pass
class ObjectGroup(Of): pass
class TileMap:
    @staticmethod
    def load(f):
        import base64, zlib, gzip; r = X.parse(f).getroot(); L = []
        for e in r:
            if e.tag == 'layer':
                d = e.find('data'); q = d.get('encoding'); g = [int(v) for v in d.text.split(',')] if q == 'csv' else [int(t.get('gid')) for t in d] if not q else None
                if g is None: b = base64.b64decode(d.text.strip()); b = {'zlib': zlib.decompress, 'gzip': gzip.decompress, None: bytes}[d.get('compression')](b); g = struct.unpack(f'<{len(b) // 4}I', b)
                L.append(Layer(e, tiles=[type('T', (), dict(gid=v & 0x1fffffff, hflip=bool(v >> 31 & 1), vflip=bool(v >> 30 & 1), dflip=bool(v >> 29 & 1))) for v in g]))
            elif e.tag == 'objectgroup': L.append(ObjectGroup(e, objects=[Of(o, **{k: o.get(k, '' if k in ('name', 'type') else 0) if k in ('name', 'type') else float(o.get(k, 0)) for k in ('name', 'type', 'x', 'y', 'width', 'height')}) for o in e.findall('object')]))
        return Of(r, tilesets=[Of(t) for t in r.findall('tileset')], layers=L)
me = type(sys)('tmx'); me.TileMap, me.Layer, me.ObjectGroup = TileMap, Layer, ObjectGroup; sys.modules['tmx'] = me; import tmx2metamap1x16
for f in glob.glob('resources/metatilemaps/*.tmx'): tmx2metamap1x16.main(f, f[:-4] + '.metamap1x16', f[:-4] + '.inc')
if len(sys.argv) > 2:                                                        # after the build: the sum every SNES game says of itself
    b = bytearray(open(sys.argv[2], 'rb').read()); b[0x7fdc:0x7fe0] = b'\xff\xff\0\0'; s = sum(b) & 0xffff; b[0x7fdc:0x7fe0] = struct.pack('<HH', s ^ 0xffff, s); open(sys.argv[2], 'wb').write(b)
