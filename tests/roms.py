#!/usr/bin/env python3
"""Home-made games for the consoles of old, so that nobody else's are needed to test them: roms.py <out dir>
Each fills the screen with red, or with yellow once it finds its own save from an earlier time; green while the A button of our pad is held; and hums (all but the SNES's and the discs').
Written out in each machine's own numbers, a line at a time; `L(name)` marks a place, `to(name)` is how far it is from here."""
import pathlib, struct, sys

class Code:
    def __init__(s, at): s.b, s.at, s.marks, s.owed = bytearray(), at, {}, []
    def __call__(s, *v):
        for x in v: s.b += bytes.fromhex(x) if isinstance(x, str) else bytes(x) if isinstance(x, (bytes, bytearray, list)) else bytes([x & 255])
        return s
    def L(s, n): s.marks[n] = len(s.b)
    def to(s, n, back=0): s.owed.append((len(s.b), n, 'rel', back)); s.b += b'\0'; return s          # a byte: how far from the byte after it
    def abs16(s, n): s.owed.append((len(s.b), n, 'abs', 0)); s.b += b'\0\0'; return s
    def done(s):
        for p, n, how, back in s.owed:
            if how == 'rel':
                d = s.marks[n] - (p + 1) + back; assert -128 <= d < 128, n; s.b[p] = d & 255
            else: s.b[p:p + 2] = struct.pack('<H', s.at + s.marks[n])
        return bytes(s.b)

def gb():
    c = Code(0x150)
    c('f3 3e0a ea0000 fa00a0 fe5a 011f00 20').to('new')('01ff03'); c.L('new'); c('c5 3e5a ea00a0')                                   # its save: A000; BC, kept on the stack: the colour (red 001F, yellow 03FF)
    c('3e80 e026 3eff e025 3e77 e024 3e80 e011 3ef0 e012 3e00 e013 3e87 e014'); c.L('loop'); c('f044 fe90 20').to('loop')              # the hum; the foot of the picture
    c('3e10 e000 f000 f000 f000 c1 c5 cb47 20').to('up')('01e003'); c.L('up'); c('3e80 e068 79 e069 78 e069'); c.L('w'); c('f044 fe90 28').to('w')('18').to('loop')
    r = bytearray(0x8000); r[0x100:0x104] = bytes.fromhex('00c35001'); r[0x104:0x108] = bytes.fromhex('ceed6666'); r[0x134:0x13c] = b'VV TEST '; r[0x143] = 0x80; r[0x147] = 3; r[0x149] = 2; k = c.done(); r[0x150:0x150 + len(k)] = k
    x = 0
    for i in range(0x134, 0x14d): x = (x - r[i] - 1) & 255
    r[0x14d] = x; return bytes(r)

def gba():
    w = [0xe3a00301, 0xe3a01000, 0xe1c010b0,                                          # r0 = 04000000; DISPCNT = 0: nothing but the ground
         0xe3a0240e, 0xe5d23000, 0xe353005a, 0xe3a0401f, 0x03a04fff, 0xe3a0305a, 0xe5c23000,     # its save: 0E000000; r4 = red 001F or yellow 03FC
         0xe3a01080, 0xe1c018b4, 0xe59f1040, 0xe1c018b0, 0xe3a01002, 0xe1c018b2, 0xe59f1034, 0xe1c016b2, 0xe59f1030, 0xe1c016b4,   # the hum
         0xe3a05405, 0xe3a06e3e, 0xe2807c01,                                          # r5 = 05000000, r6 = green 03E0, r7 = 04000100
         0xe1d713b0, 0xe3110001, 0x01c560b0, 0x11c540b0, 0xeafffffa,                  # the keys; the colour; again
         0, 0x1177, 0xf080, 0x8700]
    r = bytearray(0x8000); struct.pack_into('<I', r, 0, 0xea00002e); r[0xa0:0xac] = b'VV TEST GAME'; r[0xb2] = 0x96; r[0x7f00:0x7f0c] = b'SRAM_V113\0\0\0'
    for i in (12, 16, 18): w[i] = 0xe59f1000 | (28 + 1 + (i > 12) + (i > 16) - i) * 4 - 8        # (where the three numbers at the end lie from there)
    struct.pack_into('<%dI' % len(w), r, 0xc0, *w); r[0xbd] = (-sum(r[0xa0:0xbd]) - 0x19) & 255; return bytes(r)

def nes():
    c = Code(0xc000); c('78 d8 a2ff 9a a900 8d0020 8d0120')
    for i in 'ab': c.L(i); c('2c0220 10').to(i)
    c('a016 ad0060 c95a d0').to('new')('a028'); c.L('new'); c('8400 a95a 8d0060 a901 8d1540 a9bf 8d0040 a908 8d0140 a9fd 8d0240 a900 8d0340')
    c.L('loop'); c('2c0220 10').to('loop')('a901 8d1640 a900 8d1640 a400 ad1640 2901 f0').to('up')('a02a'); c.L('up'); c('a93f 8d0620 a900 8d0620 8c0720 a93f 8d0620 a900 8d0620 4c').abs16('loop')
    p = bytearray(0x4000); k = c.done(); p[:len(k)] = k; p[0x3ffa:] = struct.pack('<3H', 0xc000, 0xc000, 0xc000); return b'NES\x1a' + bytes([1, 1, 2, 0] + [0] * 8) + bytes(p) + bytes(0x2000)

def snes():
    c = Code(0x8000); c('78 18 fb e230 a980 8d0021 9c2c21 9c2d21 9c3121 9c3021 9c3321 a21f a000 af000070 c95a d0').to('new')('a2ff a003'); c.L('new'); c('8600 8401 a95a 8f000070 a90f 8d0021 a901 8d0042')
    c.L('loop'); c('ad1242 10').to('loop'); c.L('w'); c('ad1242 2901 d0').to('w')('a600 a401 ad1942 10').to('up')('a2e0 a003'); c.L('up'); c('9c2121 8e2221 8c2221'); c.L('v'); c('ad1242 30').to('v')('80').to('loop')
    r = bytearray(0x20000); k = c.done(); r[:len(k)] = k; r[0x7fc0:0x7fd5] = b'VV TEST GAME'.ljust(21); r[0x7fd5:0x7fdc] = bytes([0x20, 2, 7, 1, 1, 0x33, 0]); r[0x7fdc:0x7fe0] = b'\xff\xff\0\0'
    for a in range(0x7fe4, 0x8000, 2): r[a:a + 2] = b'\0\x80'
    s = sum(r) & 0xffff; struct.pack_into('<HH', r, 0x7fdc, s ^ 0xffff, s); return bytes(r)

def sms():
    c = Code(0); c('f3 ed56 31f0df')
    for v in ('04 80', '40 81', 'ff 82', '00 87'): a, b = v.split(); c('3e' + a, 'd3bf', '3e' + b, 'd3bf')
    c('3e08 32fcff 3a0080 fe5a 0603 20').to('new')('060f'); c.L('new'); c('3e5a 320080 3e8e d37f 3e0f d37f 3e90 d37f')
    c.L('loop'); c('48 dbdc cb67 20').to('up')('0e0c'); c.L('up')
    for i in ('00', '10'): c('3e' + i, 'd3bf 3ec0 d3bf 79 d3be')
    c('1600'); c.L('w'); c('15 20').to('w')('18').to('loop'); r = bytearray(0x10000); k = c.done(); r[:len(k)] = k; r[0x7ff0:0x8000] = b'TMR SEGA' + bytes(7) + b'\x4c'; return bytes(r)

def genesis():
    c = Code(0x200); c('46fc2700 41f900c00004 43f900c00000 23fc5345474100a14000 30bc8004 30bc8144 30bc8700 30bc8c81 30bc8f02 13fc004000a10009 13fc000100a130f1 123900200001 343c000e 0c01005a 66').to('new')('343c00ee')
    c.L('new'); c('13fc005a00200001 13fc008e00c00011 13fc000f00c00011 13fc009000c00011'); c.L('loop'); c('13fc004000a10003 4e71 4e71 103900a10003 3602 08000004 66').to('up')('363c00e0'); c.L('up'); c('20bcc0000000 3283 60').to('loop')
    r = bytearray(0x8000); struct.pack_into('>64I', r, 0, 0xffff00, *[0x200] * 63); r[0x100:0x110] = b'SEGA GENESIS    '; r[0x110:0x120] = b'(C)VV 2026.DEC  '; r[0x120:0x150] = r[0x150:0x180] = b'VV TEST GAME'.ljust(48); r[0x180:0x18e] = b'GM 00000000-00'; r[0x190:0x1a0] = b'J'.ljust(16)
    struct.pack_into('>4I', r, 0x1a0, 0, 0x7fff, 0xff0000, 0xffffff); r[0x1b0:0x1b4] = b'RA\xf8\x20'; struct.pack_into('>2I', r, 0x1b4, 0x200001, 0x203fff); r[0x1bc:0x200] = b' ' * 0x44; r[0x1f0:0x1f3] = b'JUE'; k = c.done(); r[0x200:0x200 + len(k)] = k; struct.pack_into('>H', r, 0x18e, sum(struct.unpack('>%dH' % ((len(r) - 0x200) // 2), r[0x200:])) & 0xffff); return bytes(r)

def iso(files, head=b'', system=b'PLAYSTATION'):                                     # a disc with one folder
    both = lambda v, n: v.to_bytes(n, 'little') + v.to_bytes(n, 'big')
    def entry(name, at, size, folder=False): b = bytes([0]) + both(at, 4) + both(size, 4) + bytes([126, 12, 24, 0, 0, 0, 0, 2 if folder else 0, 0, 0]) + both(1, 2) + bytes([len(name)]) + name + (b'' if len(name) & 1 else b'\0'); return bytes([len(b) + 1]) + b
    at, body, rows = 24, b'', b''
    for n, d in files: rows += entry(n, at, len(d)); d += bytes(-len(d) % 2048); body += d; at += len(d) // 2048
    root = entry(b'\0', 22, 2048, True) + entry(b'\1', 22, 2048, True) + rows; at += 200; path = lambda e: bytes([1, 0]) + (22).to_bytes(4, e) + (1).to_bytes(2, e) + b'\0\0'
    v = bytearray(2048); v[:8] = b'\1CD001\1\0'; v[8:40] = system.ljust(32); v[40:72] = b'VV'.ljust(32); v[80:88] = both(at, 4); v[120:124] = both(1, 2); v[124:128] = both(1, 2); v[128:132] = both(2048, 2); v[132:140] = both(10, 4); v[140:144] = (18).to_bytes(4, 'little'); v[148:152] = (20).to_bytes(4, 'big'); v[156:190] = entry(b'\0', 22, 2048, True); v[190:813] = b' ' * 623; v[881] = 1
    s = lambda b: b.ljust(2048, b'\0'); return (head.ljust(16 * 2048, b'\0') + bytes(v) + s(b'\xffCD001\1') + s(path('little')) + s(b'') + s(path('big')) + s(b'') + s(root) + s(b'') + body).ljust(at * 2048, b'\0')

def psx():
    Z, T, A, V, G, J, K, B = 0, 8, 9, 10, 11, 12, 13, 14; c, marks, owed = [], {}, []                 # registers; words
    I = lambda op, s, t, v: c.append(op << 26 | s << 21 | t << 16 | v & 0xffff); lui = lambda t, v: I(15, 0, t, v); ori = lambda t, s, v: I(13, s, t, v); sw = lambda t, o, s: I(43, s, t, o); sh = lambda t, o, s: I(41, s, t, o); sb = lambda t, o, s: I(40, s, t, o); lhu = lambda t, o, s: I(37, s, t, o); lbu = lambda t, o, s: I(36, s, t, o); andi = lambda t, s, v: I(12, s, t, v)
    def li(r, v): lui(r, v >> 16); ori(r, r, v)
    def br(op, s, t, n): owed.append((len(c), n)); I(op, s, t, 0); c.append(0)
    def mark(n): marks[n] = len(c)
    lui(G, 0x1f80); li(V, 0x020000ff)
    for v in (0, 0x08000001, 0x06c60260, 0x07040010, 0x05000000, 0x03000000): li(T, v); sw(T, 0x1814, G)
    ori(T, Z, 0x0d); sh(T, 0x1048, G); ori(T, Z, 0x88); sh(T, 0x104e, G)
    mark('loop'); sh(Z, 0x104a, G); ori(T, Z, 3); sh(T, 0x104a, G)
    for i, v in enumerate((1, 0x42, 0, 0, 0)):
        for k in range(30): c.append(0)
        ori(T, Z, v); sb(T, 0x1040, G); mark('w%d' % i); lhu(A, 0x1044, G); c.append(0); andi(A, A, 2); br(4, A, Z, 'w%d' % i); lbu(B, 0x1040, G); c.append(0)
    andi(B, B, 0x40); ori(J, V, 0); br(5, B, Z, 'up'); li(J, 0x0200ff00); mark('up'); sw(J, 0x1810, G); sw(Z, 0x1810, G); li(T, 0x00f00140); sw(T, 0x1810, G); li(K, 60000); mark('d'); I(9, K, K, -1); br(5, K, Z, 'd'); br(4, Z, Z, 'loop')
    for p, n in owed: c[p] |= (marks[n] - p - 1) & 0xffff
    code = struct.pack('<%dI' % len(c), *c); code += bytes(-len(code) % 2048); h = bytearray(2048); h[:8] = b'PS-X EXE'; struct.pack_into('<4I', h, 0x10, 0x80010000, 0, 0x80010000, len(code)); struct.pack_into('<I', h, 0x30, 0x801fff00)
    return iso([(b'MAIN.EXE;1', bytes(h) + code), (b'SYSTEM.CNF;1', b'BOOT = cdrom:\\MAIN.EXE;1\r\nTCB = 4\r\nEVENT = 10\r\nSTACK = 801FFF00\r\n')])

def saturn():
    # r1 = 25F80000 (VDP2), r2 = 25E00000 (its memory): the ground is one colour (0BBBBBGGGGGRRRRR) from memory's first word; the pad read by hand from 20100075 (TH, TR = 1, 0 asks for Start, A, C, B)
    lits = [0x25f80000, 0x25e00000, 0x20100075]
    c = [('lit', 1, 0), ('lit', 2, 1), ('lit', 3, 2), 0xe000, 0x6413, 0x7420, 0x2401, 0x7446, 0x7446, 0x2401, 0x8141,      # r4 = r1 + 20: BGON = 0, nothing but the ground; r4 = AC: BKTAU = BKTAL = 0, its colour is memory's first word
         0xe080, 0x4018, 0x2101, 0x6633, 0x7608, 0xe001, 0x2600, 0x76fc, 0xe060, 0x2600,                    # TVMD = 8000, the picture is on; IOSEL (2010007D) = 1; DDR (20100079) = 60
         0xe040, 0x2300, 9, 9, 9, 0x6030, 0xe51f, 0xc804, 0x8b02, 0xe53e, 0x4508, 0x4508, 0x2251, 0xaff1, 9]  # again and again: TH, TR = 1, 0; r5 = red 001F, or green 03E0 when bit 2 (A) is 0
    c += [9] * (len(c) & 1)
    out = [x if isinstance(x, int) else 0xd000 | x[1] << 8 | (len(c) * 2 + x[2] * 4 - ((i * 2 + 4) & ~3)) // 4 for i, x in enumerate(c)]; code = struct.pack('>%dH' % len(out), *out) + struct.pack('>3I', *lits); code = code.ljust(2048, b'\0')      # (it must lie where the disc's own first words are gone to: 06002E00)
    ip = bytearray(0x8000); ip[:0x100] = (b'SEGA SEGASATURN SEGA ENTERPRISEST-0000V  V1.000' + b'20261224CD-1/1  ' + b'JTU             ' + b'J               ' + b'VV TEST GAME'.ljust(112))[:0xe0].ljust(0x100, b'\0'); struct.pack_into('>I', ip, 0xe0, 0x1800); struct.pack_into('>4I', ip, 0xe8, 0x06002000, 0x06001000, 0x06010000, len(code)); ip[0xe00:0xe00 + 0x400] = code[:0x400]; return iso([(b'0.BIN;1', code)], bytes(ip), b'SEGA SEGASATURN')

ALL = {'gb': ('gbc', gb), 'gba': ('gba', gba), 'nes': ('nes', nes), 'snes': ('sfc', snes), 'sms': ('sms', sms), 'genesis': ('md', genesis), 'psx': ('iso', psx), 'saturn': ('iso', saturn)}
def write(out):
    for k, (e, f) in ALL.items(): d = pathlib.Path(out, k); d.mkdir(parents=True, exist_ok=True); (d / f'Test Game (World).{e}').write_bytes(f())
if __name__ == '__main__': write(sys.argv[1])
