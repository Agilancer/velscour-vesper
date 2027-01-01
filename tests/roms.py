#!/usr/bin/env python3
"""Home-made games for the consoles of old, so that nobody else's are needed to test them: roms.py <out dir>
Each fills the screen with red, or with yellow once it finds its own save from an earlier time; green while the A button of our pad is held; and hums (all but the SNES's, the PlayStation's and the Saturn's).
Written out in each machine's own numbers, a line at a time; `L(name)` marks a place, `to(name)` is how far it is from here."""
import pathlib, struct, sys, zlib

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

def crc16(b, c=0xffff):
    for x in b:
        c ^= x
        for i in range(8): c = c >> 1 ^ (0xa001 if c & 1 else 0)
    return c

class Arm:                                                                           # the words of an ARM: `at(name)` marks a place, `b(name)` and `bl(name)` go there
    def __init__(s): s.w, s.marks, s.owed = [], {}, []
    def __call__(s, *v): s.w += v; return s
    def at(s, n): s.marks[n] = len(s.w)
    def b(s, n, op=0xea000000): s.owed.append((len(s.w), n)); s.w.append(op)
    def bl(s, n): s.b(n, 0xeb000000)
    def done(s):
        for p, n in s.owed: s.w[p] |= (s.marks[n] - p - 2) & 0xffffff
        return struct.pack('<%dI' % len(s.w), *s.w)
def turned(v):                                                                       # a number as an ARM takes one: eight bits, turned round by twice what stands before them
    for r in range(16):
        x = (v << 2 * r | v >> 32 - 2 * r) & 0xffffffff if r else v
        if x < 256: return r << 8 | x
    raise ValueError(hex(v))
def ds():
    EQ, NE, AL = 0, 1, 14; mov = lambda d, v, c=AL: c << 28 | 0x3a00000 | d << 12 | turned(v); add = lambda d, n, v: 0xe2800000 | n << 16 | d << 12 | turned(v); orr = lambda d, n, v: 0xe3800000 | n << 16 | d << 12 | turned(v); tst = lambda n, v: 0xe3100000 | n << 16 | turned(v); cmp = lambda n, v: 0xe3500000 | n << 16 | turned(v)
    strh = lambda t, n, o=0, c=AL: c << 28 | 0x1c000b0 | n << 16 | t << 12 | o >> 4 << 8 | o & 15; ldrh = lambda t, n, o=0: strh(t, n, o) | 1 << 20; str_ = lambda t, n, o=0: 0xe5800000 | n << 16 | t << 12 | o
    c = Arm(); c(mov(0, 0x04000000), mov(1, 0x10000), str_(1, 0), add(2, 0, 0x1000), str_(1, 2), add(7, 0, 0x1a0), mov(8, 0xa000))     # the upper screen and the lower: nothing but the ground; r7 = 040001A0, where the card's own memory is spoken to, a byte at a time
    def card(*said):
        for hold, v in said: c(orr(1, 8, 0x40) if hold else 0xe1a01008, mov(2, v)); c.bl('say')                                    # (r1 = A040 while more is to come, A000 with the last)
    card((1, 3), (1, 0), (1, 0), (0, 0)); c(cmp(2, 0x5a), mov(4, 0x1f), mov(4, 0x3fc, EQ)); card((0, 6), (1, 2), (1, 0), (1, 0), (0, 0x5a))  # its save: the card's first byte, read (3) and then written (6, 2); r4 = red 001F or yellow 03FC
    c(mov(5, 0x3e0), mov(10, 0x05000000), add(11, 10, 0x400), add(6, 0, 0x100)); c.at('loop'); c(ldrh(3, 6, 0x30), tst(3, 2), strh(5, 10, 0, EQ), strh(5, 11, 0, EQ), strh(4, 10, 0, NE), strh(4, 11, 0, NE)); c.b('loop')    # the keys (04000130, bit 1: B, which lies where our A does); green 03E0 or r4 to both grounds
    c.at('say'); c(strh(1, 7), strh(2, 7, 2)); c.at('w'); c(ldrh(3, 7), tst(3, 0x80)); c.b('w', 0x1a000000); c(ldrh(2, 7, 2), 0xe12fff1e); nine = c.done()
    c = Arm(); c(mov(0, 0x04000000), add(1, 0, 0x300), mov(2, 1), strh(2, 1, 4), add(1, 0, 0x500), mov(2, 0x8000), orr(2, 2, 0x7f), strh(2, 1), add(1, 0, 0x480), mov(2, 0xed00), orr(2, 2, 0x68), strh(2, 1, 8), mov(2, 0xe3000000), orr(2, 2, 0x400000), orr(2, 2, 0x7f), str_(2, 1)); c.at('here'); c.b('here'); seven = c.done()   # the other processor's: the hum, a square wave of 440 on the ninth voice
    r = bytearray(0x10000); r[:12] = b'VV TEST GAME'; r[12:18] = b'VVTGVV'; r[0x14] = 0; struct.pack_into('<8I', r, 0x20, 0x8000, 0x02000000, 0x02000000, len(nine), 0x9000, 0x02380000, 0x02380000, len(seven)); struct.pack_into('<2I', r, 0x80, 0x9000 + len(seven), 0x4000)
    r[0x8000:0x8000 + len(nine)] = nine; r[0x9000:0x9000 + len(seven)] = seven; struct.pack_into('<H', r, 0x15e, crc16(r[:0x15e])); return bytes(r)      # (its program lies beyond 4000, as a bought game's does: the core gives only such a card a memory)

def wswan():
    c = Code(0); c('fa 31c0 8ed8 8ec0 b080 e660 bf4000 b8ffff b90400 f3ab 40 b104 f3ab b001 e68f b82607 e780 b0ff e688 b001 e690 b00f e691')    # colours (60); the hum: a square wave laid at 0040, the first voice at 440
    c('b80010 8ec0 bb000f 26803e00005a 75').to('new')('bbf00f'); c.L('new'); c('26c60600005a 31c0 e700 b001 e614')                                 # its save: 1000:0000; BX the colour (red 0F00, yellow 0FF0); no layers, the ground is colour 0, the glass on
    c.L('loop'); c('b040 e6b5 e4b5 89d9 a804 74').to('up')('b9f000'); c.L('up'); c('890e00fe eb').to('loop')                                       # the buttons (B5, bit 2: A); the colour into FE00
    r = bytearray(0x10000); k = c.done(); r[:len(k)] = k; r[0xfff0:0xfff5] = bytes.fromhex('ea000000f0'); r[0xfff6:0xfffe] = bytes([0, 1, 0, 0, 0, 1, 4, 0]); struct.pack_into('<H', r, 0xfffe, sum(r) & 0xffff); return bytes(r)      # the foot: where it begins, in colour, 8 K of memory kept

def ngp(colour=False):                                                               # the older one has eight greys and no colour: black for red, grey for yellow, white for green
    c = Code(0x200040); c('0607 08b855 08b9aa 08a18a 08a10d 08a190 08a090')                                                        # the sound on and its own processor off: the first voice at 440, loud on both sides
    c('310f00' if colour else '2387', 'c200ff20 3f5a 6e').to('new')('31ff00' if colour else '2383'); c.L('new'); c('f255552000aa f2aa2a200055 f255552000a0 f200ff20005a')     # its save: 20FF00, in the card itself, which wants three words first; BC the colour (red 000F, yellow 00FF), or C the grey
    c.L('loop'); c('f1826f cc 6e').to('green')('f1e083 51' if colour else 'f11881 43', '68').to('loop'); c.L('green'); c('f1e083 02f000' if colour else 'f11881 0080', '68').to('loop')    # the buttons (6F82, bit 4: A); the ground's colour (83E0), or its grey (8118)
    r = bytearray(b'\xff' * 0x10000); r[:0x40] = bytes(0x40); r[:28] = b'VV TEST GAME, MADE AT HOME'.ljust(28); struct.pack_into('<IHBB', r, 0x1c, 0x200040, 0x5656, 1, 0x10 if colour else 0); r[0x24:0x30] = b'VV TEST GAME'; k = c.done(); r[0x40:0x40 + len(k)] = k; return bytes(r)

class Mips:                                                                          # the words of a MIPS: `at(name)` marks a place, `br` leaps there, and the word after a leap does nothing
    def __init__(s): s.w, s.marks, s.owed = [], {}, []
    def I(s, op, rs, rt, v): s.w.append(op << 26 | rs << 21 | rt << 16 | v & 0xffff); return s
    def li(s, r, v): return s.I(13, 0, r, v) if v < 0x10000 else s.I(15, 0, r, v >> 16).I(13, r, r, v) if v & 0xffff else s.I(15, 0, r, v >> 16)
    def put(s, how, base, off, v, by=8): s.li(by, v) if v else 0; return s.I(how, base, by if v else 0, off)      # a number into memory (43 a word, 41 half, 40 a byte)
    def at(s, n): s.marks[n] = len(s.w)
    def br(s, op, rs, rt, n): s.owed.append((len(s.w), n)); s.I(op, rs, rt, 0); s.w.append(0)      # 4 if equal, 5 if not; 1 with 0, 1 or 17: if less than nought, if not, and a call
    def done(s, e):
        for p, n in s.owed: s.w[p] |= (s.marks[n] - p - 1) & 0xffff
        return struct.pack(e + '%dI' % len(s.w), *s.w)
def n64():
    T0, T1, T2, VI, SI, AI, RAM, OWN, COL, WAS, RA, W, H, B, LW, LBU, ADDIU, ANDI = 8, 9, 10, 16, 17, 18, 19, 20, 21, 22, 31, 43, 41, 40, 35, 36, 9, 12; c = Mips(); c.li(VI, 0xa4400000).li(SI, 0xa4800000).li(AI, 0xa4500000).li(RAM, 0xa0000000)
    for o, v in enumerate((0x3202, 0x100000, 320, 2, 0, 0x03e52239, 0x20d, 0xc15, 0x0c150c15, 0x006c02ec, 0x002501ff, 0x000e0204, 0x200, 0x400)): c.put(W, VI, o * 4, v)      # the picture: 320 wide, 16 bits a dot, read out of memory at 100000, sixty times a second
    def said(*words):                                                                # sixty-four bytes for the chip the pads and the cartridge's small memory hang on, laid at 400 and handed over
        for i in range(16): c.put(W, RAM, 0x400 + i * 4, words[i] if i < len(words) else i == 15)
        c.br(1, 0, 17, 'pif')
    said(0, 0x02080400, 0xffffffff, 0xffffffff, 0xfe000000); c.I(LBU, RAM, T0, 0x408).li(T1, 0x5a).li(OWN, 0xf801); c.br(5, T0, T1, 'new'); c.li(OWN, 0xffc1); c.at('new'); said(0, 0x0a010500, 0x5a000000, 0, 0xfffe0000)      # its save: the first eight bytes of that memory, read (4) and written (5); OWN = red F801 or yellow FFC1
    c.li(T0, 0xa0001000).li(T1, 32).li(T2, 0x20002000); c.at('half'); c.li(9 + 2, 36); c.at('dot'); c.I(W, T0, T2, 0).I(ADDIU, T0, T0, 4).I(ADDIU, 11, 11, -1); c.br(5, 11, 0, 'dot'); c.w.append(T2 << 16 | T2 << 11 | 0x23); c.I(ADDIU, T1, T1, -1); c.br(5, T1, 0, 'half')      # the hum: 36 dots of sound up and 36 down, sixteen times over, at 1000
    c.put(W, AI, 8, 1).put(W, AI, 0x10, 1520).put(W, AI, 0x14, 15); c.at('loop'); c.I(LW, AI, T0, 0xc); c.br(1, T0, 0, 'full'); c.put(W, AI, 0, 0x1000).put(W, AI, 4, 0x1200); c.at('full')      # 32000 of them a second; whenever there is room for more, the same again
    said(0xff010401, 0xffffffff, 0xfe000000); c.I(LBU, RAM, T0, 0x404).I(ANDI, T0, T0, 0x80).I(ADDIU, OWN, COL, 0); c.br(4, T0, 0, 'up'); c.li(COL, 0x07c1); c.at('up'); c.br(4, COL, WAS, 'loop')       # the first pad (1): bit 7 of its first byte is A; green 07C1
    c.I(ADDIU, COL, WAS, 0).li(T0, 0xa0100000).li(T1, 76800); c.at('fill'); c.I(H, T0, COL, 0).I(ADDIU, T0, T0, 2).I(ADDIU, T1, T1, -1); c.br(5, T1, 0, 'fill'); c.br(4, 0, 0, 'loop')     # a new colour: every dot of the picture
    c.at('pif'); c.put(W, SI, 0, 0x400).li(T1, 0x1fc007c0).I(W, SI, T1, 0x10)
    for way in (4, 0):                                                               # to the chip, and when it has done, back from it
        c.at(way); c.I(LW, SI, T2, 0x18).I(ANDI, T2, T2, 3); c.br(5, T2, 0, way)
        if way: c.put(W, SI, 0, 0x400).I(W, SI, T1, 4)
    c.I(W, SI, 0, 0x18); c.w += [RA << 21 | 8, 0]; k = c.done('>')
    r = bytearray(0x10000); struct.pack_into('>4I', r, 0, 0x80371240, 15, 0xa4000040, 0x1444); r[0x20:0x34] = b'VV TEST GAME'.ljust(20); r[0x3c:0x3f] = b'VVE'; r[0x40:0x40 + len(k)] = k; struct.pack_into('>2I', r, 0x10, zlib.crc32(r[0x40:0x1000]), zlib.crc32(r[0x1000:])); return bytes(r)      # (it stands where the maker's own start-up code would: the first 1000 bytes go into the machine as they are and are run)

class Sh:                                                                            # the words of an SH-4: a number too large for one lies after the program (`num`); `br` leaps to a place (89 if so, 8B if not: a byte's reach; A0 always, twelve bits, and the word after it is done first)
    def __init__(s): s.w, s.marks, s.nums = [], {}, []
    def __call__(s, *v): s.w += v; return s
    def num(s, r, v): s.nums += [v] * (v not in s.nums); s.w.append(('num', r, s.nums.index(v))); return s
    def put(s, where, v): return s.num(1, where).num(2, v)(0x2122)                   # a long word into memory, by way of r1 and r2
    def at(s, n): s.marks[n] = len(s.w)
    def br(s, op, n): s.w.append(('br', op, n)); return s
    def done(s):
        s.w += [9] * (len(s.w) & 1); n = len(s.w); out = []
        for i, x in enumerate(s.w): out.append(x if isinstance(x, int) else 0xd000 | x[1] << 8 | (n * 2 + x[2] * 4 - ((i * 2 + 4) & ~3)) // 4 if x[0] == 'num' else x[1] << 8 | s.marks[x[2]] - i - 2 & (0xfff if x[1] >= 0xa0 else 0xff))
        return struct.pack('<%dH' % n, *out) + struct.pack('<%dI' % len(s.nums), *s.nums)
def dc():
    c = Sh()
    for where, v in ((0xd0, 0x100), (0xd8, 0x020c0359), (0xdc, 0x00280208), (0xcc, 0x00150208), (0xec, 0xa8), (0xf0, 0x00280028), (0xe8, 0x00160000), (0x5c, 1 << 20 | 479 << 10 | 319), (0x50, 0), (0x44, 0x00800005)): c.put(0xa05f8000 + where, v)     # the picture: 640 by 480, every line of it sixty times a second, 16 bits a dot (565), read out of the chip's memory from its start
    c.num(1, 0xa0801000).num(2, 0x3000)(0xe332); c.at('up'); c(0x2121, 0x7102, 0x4310).br(0x8b, 'up')(0x622b, 0xe332); c.at('down'); c(0x2121, 0x7102, 0x4310).br(0x8b, 'down')      # the hum: fifty dots of sound up and fifty down in the sound chip's memory at 1000
    for where, v in ((0x2800, 15), (4, 0x1000), (8, 0), (12, 100), (16, 31), (20, 31), (24, 0), (28, 0), (32, 0), (36, 0xf00), (40, 0x20), (0, 0xc200)): c.put(0xa0700000 + where, v)     # as loud as it goes; the first voice: from 1000, a hundred dots round and round, at once, in the middle, unsoftened; begin
    for i, v in enumerate((0x80000001, 0x0c020100, 0x01002009, 0x01000000)): c.put(0xac020000 + i * 4, v)                     # a question for the first pad (9: how are you held?), its answer to 0C020100
    for where, v in ((0x80, 0xc3500000), (0x10, 0), (0x14, 1)): c.put(0xa05f6c00 + where, v)
    c.num(8, 0xf800)(0xe9ff); c.at('loop'); c.put(0xa05f6c04, 0x0c020000).put(0xa05f6c18, 1); c.at('w'); c(0x6012, 0xc801).br(0x8b, 'w')                                      # r8 = red F800; r9 what is shown (nothing yet); ask, and wait until it has been asked
    c.num(1, 0xac020108)(0x6010, 0xc804, 0x6383).br(0x8b, 'own').num(3, 0x07e0); c.at('own'); c(0x3930).br(0x89, 'loop')                                                           # bit 2 of the answer's ninth byte is A, nought when held: green 07E0
    c(0x6933).num(1, 0xa5000000).num(2, 640 * 480); c.at('fill'); c(0x2131, 0x7102, 0x4210).br(0x8b, 'fill').br(0xa0, 'loop')(9); k = c.done()                             # a new colour: every dot of the picture
    return b'\x7fELF\1\1\1' + bytes(9) + struct.pack('<2H5I6H', 2, 42, 1, 0x8c010000, 52, 84, 0, 52, 32, 1, 40, 1, 0) + struct.pack('<8I', 1, 0x100, 0x8c010000, 0x8c010000, len(k), len(k), 7, 4) + bytes(0x100 - 84) + k      # (a program by itself, which the core's own stand-in for the start-up file puts at 8C010000 and runs; one part to load, and one empty line of the other table, without which it is not believed)

def psp():
    V0, A0, A1, A2, A3, T0, T1, T2, T3, OWN, NOW, VOICE, FILE, COL, W, LW, ADDIU, B = 2, 4, 5, 6, 7, 8, 9, 10, 11, 16, 17, 18, 19, 20, 43, 35, 9, 0x08804000; NAME, BYTE, PAD, SOUND = B + 0x400, B + 0x410, B + 0x420, B + 0x1000
    ASKS = (('IoFileMgrForUser', 0x109f50bc, 0x6a638d83, 0x42ec03ac, 0x810c4bc3), ('sceDisplay', 0x0e20f177, 0x289d82fe), ('sceCtrl', 0x3a622550), ('sceAudio', 0x5ec81c55, 0x136caf51)); n = sum(len(a) - 1 for a in ASKS); c = Mips(); c.w += [0x03e00008, 0] * n      # what it asks of the machine's own programs, by their numbers: open, read, write and close a file; the picture's shape and its place; the pad; a voice and what it is to play. For each a way in, which whoever loads it fills
    def ask(k, *a):
        for r, v in zip((A0, A1, A2, A3), a): c.I(ADDIU, v[0], r, 0) if isinstance(v, tuple) else c.li(r, v)
        c.w += [3 << 26 | (B + k * 8) >> 2, 0]
    ask(0, NAME, 1, 0); c.li(OWN, 0xff0000ff); c.br(1, V0, 0, 'new'); c.I(ADDIU, V0, FILE, 0); ask(1, (FILE,), BYTE, 1); ask(3, (FILE,)); c.li(T0, BYTE).I(36, T0, T0, 0).li(T1, 0x5a); c.br(5, T0, T1, 'new'); c.li(OWN, 0xff00ffff)      # its save: a file of one byte on the card; OWN = red or yellow (FF, blue, green, red)
    c.at('new'); ask(0, NAME, 0x602, 0x1ff); c.I(ADDIU, V0, FILE, 0).li(T0, 0x5a).li(T1, BYTE).I(40, T1, T0, 0); ask(2, (FILE,), BYTE, 1); ask(3, (FILE,)); ask(4, 0, 480, 272); ask(5, 0x04000000, 512, 3, 1)      # the picture: 480 by 272, 32 bits a dot, 512 to the row, out of the chip's memory from its start
    c.li(T0, SOUND).li(T1, 32).li(T2, 0x20002000); c.at('half'); c.li(T3, 32); c.at('dot'); c.I(W, T0, T2, 0).I(ADDIU, T0, T0, 4).I(ADDIU, T3, T3, -1); c.br(5, T3, 0, 'dot'); c.w.append(T2 << 16 | T2 << 11 | 0x23); c.I(ADDIU, T1, T1, -1); c.br(5, T1, 0, 'half'); ask(7, 0, 1024, 0); c.I(ADDIU, V0, VOICE, 0)      # the hum: 32 dots of sound up and 32 down, sixteen times, and a voice that takes 1024 at a time
    c.at('loop'); ask(6, PAD, 1); c.li(T0, PAD).I(LW, T0, T0, 4).I(12, T0, T0, 0x4000).I(ADDIU, OWN, COL, 0); c.br(4, T0, 0, 'up'); c.li(COL, 0xff00ff00); c.at('up'); c.br(4, COL, NOW, 'same')      # the pad: bit 14 of its second word is the cross, which lies where our A does; green
    c.I(ADDIU, COL, NOW, 0).li(T0, 0x04000000).li(T1, 512 * 272); c.at('fill'); c.I(W, T0, COL, 0).I(ADDIU, T0, T0, 4).I(ADDIU, T1, T1, -1); c.br(5, T1, 0, 'fill'); c.at('same'); ask(8, (VOICE,), 0x8000, SOUND); c.br(4, 0, 0, 'loop')      # a new colour: every dot; then the hum again, which is also the wait
    k = bytearray(c.done('<').ljust(0x400, b'\0') + b'ms0:/VVTEST.SAV'.ljust(0x40, b'\0')); names, rows, at = {}, b'', 0
    for a in ASKS: names[a[0]] = B + len(k); k += a[0].encode() + b'\0'
    k += bytes(-len(k) % 4)
    for a in ASKS: rows += struct.pack('<IHHBBHII', names[a[0]], 0x11, 0x4001, 5, 0, len(a) - 1, B + len(k), B + at * 8); k += struct.pack('<%dI' % (len(a) - 1), *a[1:]); at += len(a) - 1
    stubs = B + len(k); k += rows; info = len(k); k += struct.pack('<HBB28s5I', 0, 1, 1, b'VVTestGame', 0, B + info, B + info, stubs, stubs + len(rows))      # the lists of them, and the line that says where the lists are
    elf = b'\x7fELF\1\1\1' + bytes(9) + struct.pack('<2H5I6H', 2, 8, 1, B + n * 8, 52, 0, 0x10a23001, 52, 32, 1, 40, 0, 0) + struct.pack('<8I', 1, 0x60, B, 0x60 + info, len(k), 0x2000, 7, 16) + bytes(12) + k
    keys, vals = b'CATEGORY\0TITLE\0', b'MG\0\0' + b'VV Test Game'.ljust(16, b'\0'); sfo = struct.pack('<4s4I', b'\0PSF', 0x101, 20 + 32, 20 + 32 + 16, 2) + struct.pack('<HHIII', 0, 0x204, 3, 4, 0) + struct.pack('<HHIII', 9, 0x204, 13, 16, 4) + keys.ljust(16, b'\0') + vals      # what it is called
    return struct.pack('<4sI8I', b'\0PBP', 0x10000, 40, *[40 + len(sfo)] * 5, 40 + len(sfo), 40 + len(sfo) + len(elf)) + sfo + elf      # the two in one file, as games made at home for it come

class Ppc:                                                                           # the words of a PowerPC: `br` leaps to a place (4182 if equal, 4082 if not, 4200 while the counter lasts, 4800 always)
    def __init__(s): s.w, s.marks, s.owed = [], {}, []
    def __call__(s, *v): s.w += v; return s
    def I(s, op, a, b, v=0): return s(op << 26 | a << 21 | b << 16 | v & 0xffff)
    def li(s, r, v): return s.I(14, r, 0, v) if v < 0x8000 else s.I(15, r, 0, v >> 16).I(24, r, r, v) if v & 0xffff else s.I(15, r, 0, v >> 16)
    def put(s, how, base, off, v): return s.li(3, v).I(how, 3, base, off)            # a number into memory by way of r3 (36 a word, 44 half)
    def at(s, n): s.marks[n] = len(s.w)
    def br(s, op, n): s.owed.append((len(s.w), n)); return s(op << 16)
    def done(s):
        for p, n in s.owed: s.w[p] |= (s.marks[n] - p) * 4 & (0x3fffffc if s.w[p] >> 26 == 18 else 0xfffc)
        return struct.pack('>%dI' % len(s.w), *s.w)
def gc():
    W, H, LWZ, ADDI, VI, DSP, SI, OWN, NOW, COL = 36, 44, 32, 14, 31, 30, 29, 28, 27, 26; c = Ppc(); c.li(VI, 0xcc002000).li(DSP, 0xcc005000).li(SI, 0xcc006400)
    c.li(4, 0x80000000).I(LWZ, 3, 4, 0xcc)(0x2c030001).br(0x4082, 'sixty')                                                 # which land's television the machine says it has (800000CC): 1 is the one of fifty pictures a second
    for land in ((0x11f5, 0x101, 0x4b6a01b0, 0x02f85640, 0x00010023, 0x00000024, 0x4d6d4d6d, 0x4d4c4d4c), (0x0f06, 1, 0x476901ad, 0x02ea5140, 0x00030018, 0x00020019, 0x410c410c, 0x40ed40ed)):      # the picture: 640 wide in two halves of 287 lines, or of 240; how long a line is and where on it the picture lies
        for i, v in enumerate(land): c.put(W if i > 1 else H, VI, i * 2 if i < 2 else i * 4 - 4, v)
        c.br(0x4800, 'both') if land[1] > 1 else c.at('both'); c.at('sixty') if land[1] > 1 else 0
    c.put(W, VI, 28, 0x100000).put(W, VI, 36, 0x100500).put(H, VI, 0x48, 0x2850)                                            # read out of memory at 100000, and one line further for the other half
    c.li(3, 0xc0200000).li(4, 32).li(5, 0x20002000); c.at('half'); c.li(6, 32)(0x7cc903a6); c.at('dot'); c.I(W, 5, 3).I(ADDI, 3, 3, 4).br(0x4200, 'dot')(0x7ca500d0).I(ADDI, 4, 4, -1)(0x2c040000).br(0x4082, 'half')      # the hum: 32 dots of sound up and 32 down, sixteen times, at 200000
    c.put(H, DSP, 0x30, 0x20).put(H, DSP, 0x32, 0).put(H, DSP, 0x36, 0x8080).put(W, SI, 0, 0x00400300).put(W, SI, 0x30, 0x00f70280).put(W, SI, 0x38, 0x80000000)      # played from there round and round, 128 pieces of 32 bytes; the first pad asked how it is held, at every picture
    c.li(OWN, 0x515a51f0).li(NOW, 0); c.at('loop'); c.I(LWZ, 3, SI, 4).I(29, 3, 3, 0x0100)(0x7c000378 | OWN << 21 | COL << 16 | OWN << 11).br(0x4182, 'up').li(COL, 0x91369122); c.at('up'); c(0x7c000000 | COL << 16 | NOW << 11).br(0x4182, 'loop')      # OWN = red (two dots in four bytes: light, blue-ness, light, red-ness); bit 25 of the pad's answer is B, which is where our A arrives; green
    c(0x7c000378 | COL << 21 | NOW << 16 | COL << 11).li(3, 0xc0100000).li(4, 640 * 574 // 2)(0x7c8903a6); c.at('fill'); c.I(W, COL, 3).I(ADDI, 3, 3, 4).br(0x4200, 'fill').br(0x4800, 'loop'); k = c.done(); k += bytes(-len(k) % 32)      # a new colour: every dot of the picture
    h = bytearray(0x100); struct.pack_into('>I', h, 0, 0x100); struct.pack_into('>I', h, 0x48, 0x80003100); struct.pack_into('>I', h, 0x90, len(k)); struct.pack_into('>I', h, 0xe0, 0x80003100); return bytes(h) + k      # (a program by itself: one part, put at 80003100 and begun there)

def ps2():                                                                           # the game is a program that goes round in a circle: on this machine the start-up file below does the work, since nothing of its maker's is there to begin a game
    return b'\x7fELF\1\1\1' + bytes(9) + struct.pack('<2H5I6H', 2, 8, 1, 0x100000, 52, 84, 0x20924001, 52, 32, 1, 40, 1, 0) + struct.pack('<8I', 1, 0x100, 0x100000, 0x100000, 8, 8, 5, 16) + bytes(0x100 - 84) + struct.pack('<2I', 0x1000ffff, 0)
def ps2_start():                                                                     # the PlayStation 2's start-up file, made at home: both of its processors begin at its first word, and the fifteenth register of the one beside the main one says which of them is asking
    T0, T1, T2, A, B_, C_, W, H, B, LW = 8, 9, 10, 16, 17, 18, 43, 41, 40, 35; c = Mips(); c.w += [0x40087800, 0x00084202]; c.br(5, T0, 0, 'main')
    c.li(A, 0xbf808200).li(B_, 0xbf900000).li(C_, 0xbd000000).put(H, B_, 0x59a, 0xc000).put(H, B_, 0x5a8, 0).put(H, B_, 0x5aa, 0x5000)                     # the lesser one: the pads (A), the sound (B: the second of its two halves, which is the one that is heard), and a word the main one can read (C)
    for v in (0x0702, 0x7777, 0x7777, 0x7777, 0x9977, 0x9999, 0x9999, 0x9999): c.put(H, B_, 0x5ac, v)                                              # the hum: fourteen dots of sound up and fourteen down, packed four bits each as the chip wants them, marked to go round for ever, into its memory at 5000
    for off, v in ((0x400, 0x3fff), (0x402, 0x3fff), (0x404, 0x400), (0x406, 15), (0x408, 0x1fc0), (0x5c0, 0), (0x5c2, 0x5000), (0x588, 1), (0x590, 1), (0x598, 0xc00), (0x788, 0x3fff), (0x78a, 0x3fff), (0x5a0, 1)): c.put(H, B_, off, v)      # the first voice: loud on both sides, a quarter of full speed (430 to the second), at once and unchanging, from 5000; into both ears, all of it loud; begin
    c.at('pad'); c.put(W, A, 0, 0x500)                                                                                                             # the first pad, five bytes each way
    for v in (1, 0x42, 0, 0, 0): c.put(B, A, 0x60, v)                                                                                              # (42: how are you held?)
    for i in range(5): c.I(36, A, T0, 0x64)
    c.I(12, T0, T0, 0x40).I(14, T0, T0, 0x40).I(W, C_, T0, 0x10).li(T1, 3000); c.at('rest'); c.I(9, T1, T1, -1); c.br(5, T1, 0, 'rest'); c.br(4, 0, 0, 'pad')      # bit 6 of the fifth answer is the cross, nought when held: turned round and left for the main one; a short rest
    c.at('main'); c.li(A, 0xb2000000).li(B_, 0xa0100000).li(C_, 0xb000a000)                                                                        # the main one: the picture chip's own registers (A), a place in memory (B), the way to the chip for what is to be drawn (C)
    for off, hi, lo in ((0, 0, 0xff25), (0x20, 0, 1), (0x70, 0, 10 << 9), (0x80, 2559 | 447 << 12, 636 | 50 << 12 | 3 << 23)):                     # the picture: 640 by 448 in two halves, read from the start of the chip's memory
        c.li(T0, hi or lo); c.w += [T0 << 16 | T0 << 11 | 0x3c] * bool(hi); c.li(T1, lo) if hi else 0; c.w += [T0 << 21 | T1 << 16 | T0 << 11 | 0x25] * bool(hi); c.I(63, A, T0, off)
    said = ((1, 0, 0x1a), (10 << 16, 0, 0x4c), (0, 1, 0x4e), (0, 0, 0x18), (639 << 16, 447 << 16, 0x40), (3 << 16, 0, 0x47), (6, 0, 0), (0, 0x3f800000, 1), (0, 0, 5), (640 << 4 | 448 << 20, 0, 5))      # what is said to it: draw on the start of memory, 640 wide, depth let be, nothing cut off; a rectangle of one colour from corner to corner
    for i, v in enumerate((0x8000 | len(said), 0x10000000, 14, 0) + tuple(x for lo, hi, reg in said for x in (lo, hi, reg, 0))): c.put(W, B_, i * 4, v)
    c.li(T0, 0xb000e000).put(W, T0, 0, 1, T1); c.at('loop'); c.li(T0, 8).I(63, A, T0, 0x1000); c.at('wait'); c.I(LW, A, T0, 0x1000).I(12, T0, T0, 8); c.br(4, T0, 0, 'wait'); c.li(T0, 0xb000f200).I(LW, T0, T0, 0x10).li(T1, 0x800000ff); c.br(4, T0, 0, 'own'); c.li(T1, 0x8000ff00); c.at('own'); c.I(W, B_, T1, 16 + 7 * 16)       # once for every picture the screen is sent (bit 3 of the chip's own word at 1000, taken down and waited for): the word the lesser one left: red, or green while the cross is held, into the eighth thing said
    c.put(W, C_, 0x10, 0x100000).put(W, C_, 0x20, 1 + len(said)).put(W, C_, 0, 0x101); c.at('sent'); c.I(LW, C_, T0, 0).I(12, T0, T0, 0x100); c.br(5, T0, 0, 'sent'); c.br(4, 0, 0, 'loop')      # sent, and when it has gone, again
    k = c.done('<'); assert len(k) <= 0x2000; r = bytearray(4 << 20); r[:len(k)] = k; r[0x2000:0x2030] = b''.join(struct.pack('<10sHI', n, 0, l) for n, l in ((b'RESET', 0x2000), (b'ROMDIR', 0x40), (b'ROMVER', 16))); r[0x2040:0x204e] = b'0160AC20261231'; return bytes(r)      # the list of what is in it, which is how it is known for one: the program, the list itself, and a line that says which machine and when

ALL = {'gb': ('gbc', gb), 'gba': ('gba', gba), 'nes': ('nes', nes), 'snes': ('sfc', snes), 'sms': ('sms', sms), 'genesis': ('md', genesis), 'psx': ('iso', psx), 'saturn': ('iso', saturn), 'ds': ('nds', ds), 'wswan': ('wsc', wswan), 'ngp': ('ngp', ngp), 'ngpc': ('ngc', lambda: ngp(True)), 'n64': ('z64', n64), 'dc': ('elf', dc), 'psp': ('pbp', psp), 'gc': ('dol', gc), 'ps2': ('elf', ps2)}
START = {'ps2': ('scph99999.bin', ps2_start)}                                      # a start-up file of our own making, for the one machine whose core will not begin without one: into <data>/roms/bios
def write(out):
    for k, (e, f) in ALL.items(): d = pathlib.Path(out, k); d.mkdir(parents=True, exist_ok=True); (d / f'Test Game (World).{e}').write_bytes(f())
    for n, f in START.values(): d = pathlib.Path(out, 'bios'); d.mkdir(parents=True, exist_ok=True); (d / n).write_bytes(f())
if __name__ == '__main__': write(sys.argv[1])
