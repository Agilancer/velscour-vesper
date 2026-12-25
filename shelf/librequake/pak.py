# The console's own pack beside LibreQuake's two (the last is read first): its settings, and the title's menu without the lines for playing over a network and for a manual that is still empty.  pak.py <pak0.pak> <pak2.pak> <files...>
import struct, sys, os
b = open(sys.argv[1], 'rb').read(); o, n = struct.unpack_from('<ii', b, 4); have = {}
for i in range(n // 64): name, at, size = struct.unpack_from('<56sii', b, o + i * 64); have[name.split(b'\0')[0].decode()] = b[at:at + size]
m = have['gfx/mainmenu.lmp']; w, h = struct.unpack_from('<ii', m); rows = [m[8 + w * y:8 + w * y + w] for y in range(h)]; rows = rows[:20] + rows[40:60] + rows[80:]
files = {'gfx/mainmenu.lmp': struct.pack('<ii', w, len(rows)) + b''.join(rows)}
for f in sys.argv[3:]: files[os.path.basename(f)] = open(f, 'rb').read()
out, table = b'', b''
for name, d in sorted(files.items()): table += struct.pack('<56sii', name.encode(), 12 + len(out), len(d)); out += d
open(sys.argv[2], 'wb').write(struct.pack('<4sii', b'PACK', 12 + len(out), len(table)) + out + table)
