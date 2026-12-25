# data.py <toppler.dat> <new toppler.dat>: the game's data without its first two missions, whose sixteen towers and names are those of the game of 1987 it is modelled on (the seven that stay, 46 towers, are its authors' own),
# and with its own name on its title, in the letters of its own font, where the old game's stood
import struct, sys, zlib
from PIL import Image
d = open(sys.argv[1], 'rb').read(); p, all_ = 1, []
for i in range(d[0]):
    e = d.index(0, p); start, size, packed = struct.unpack('<III', d[e + 1:e + 13]); all_.append((d[p:e], size, d[start:start + packed])); p = e + 13
def pages(b): n = b[0] + 1; return b[1:1 + 3 * n], b[1 + 3 * n:]      # a palette, and what comes after it
def title(old, font, words, W=800, H=90, OW=602):
    _, f = pages(font); high, p, let = f[0], 1, {}
    while p + 3 <= len(f) and f[p] | f[p + 1] << 8: c, w = f[p] | f[p + 1] << 8, f[p + 2]; let[c] = Image.frombytes('L', (w, high), f[p + 4:p + 4 + 2 * w * high:2].ljust(w * high, b'\0')); p += 3 + 2 * w * high
    line = Image.new('L', (sum(let[ord(c)].width + 3 if c != ' ' else 14 for c in words), high)); x = 0
    for c in words:
        if c == ' ': x += 14
        else: line.paste(let[ord(c)], (x, 0)); x += let[ord(c)].width + 3
    line = line.crop(line.getbbox()); k = min((W - 8) / line.width, (H - 8) / line.height); big = line.resize((int(line.width * k * 2), int(line.height * k * 2)), Image.LANCZOS).point(lambda v: max(0, min(255, (v - 128) * 3 + 128))).resize((int(line.width * k), int(line.height * k)), Image.LANCZOS)
    mask = Image.new('L', (W, H)); top = (H - big.height) // 2; mask.paste(big, ((W - big.width) // 2, top)); pal, o = pages(old)
    rows = []      # the old title's own colours, from its top down to its foot
    for y in range(H):
        r = o[y * OW * 2:(y + 1) * OW * 2]; best = max(range(OW), key=lambda x: r[2 * x + 1])
        if r[2 * best + 1] > 250: rows.append(pal[3 * r[2 * best]:3 * r[2 * best] + 3])
    out = bytearray([H - 1]); m = mask.tobytes()
    for y in range(H): out += rows[max(0, min(len(rows) - 1, (y - top) * len(rows) // big.height))]
    for y in range(H):
        for x in range(W): out += bytes((y, m[y * W + x]))
    return bytes(out)
one = {n: zlib.decompress(b) for n, _, b in all_ if n in (b'titles.dat', b'font.dat')}; new = title(one[b'titles.dat'], one[b'font.dat'], 'Tower Toppler')
keep = [(n, len(new), zlib.compress(new, 9)) if n == b'titles.dat' else (n, s, b) for n, s, b in all_ if n not in (b'm1.ttm', b'm2.ttm')]; assert len(all_) - len(keep) == 2
at = 1 + sum(len(n) + 13 for n, _, _ in keep); head = bytes([len(keep)])
for n, size, b in keep: head += n + b'\0' + struct.pack('<III', at, size, len(b)); at += len(b)
open(sys.argv[2], 'wb').write(head + b''.join(b for _, _, b in keep))
