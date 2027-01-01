#!/usr/bin/env python3
"""Reads a finished card the way a Raspberry Pi 3 does when it is switched on, out of the very file people download.
   card_test.py <vesper-x.img.xz> [<the folder its start-up files were laid from>]"""
import hashlib, lzma, os, struct, sys
faults = 0
def ok(good, what):
    global faults; faults += not good; print(('ok   ' if good else 'FAULT'), what)
card = lzma.open(sys.argv[1]); at = 0
def take(n):
    global at; b = card.read(n); at += len(b); return b
head = take(512); ok(head[510:] == b'\x55\xaa', 'a partition table')
boot, kind, first, size = head[446], head[450], *struct.unpack('<II', head[454:462]); ok(kind == 0x0c and first == 8192, f'the first part is FAT32 (type {kind:02x}, from sector {first})'); ok(head[466] == 0x83, 'the second is Linux')
take(first * 512 - 512); part = take(size * 512); ok(len(part) == size * 512, 'all of the first part is there')
sec, per, kept, fats = struct.unpack('<HBHB', part[11:17]); each, root = struct.unpack('<I', part[36:40])[0], struct.unpack('<I', part[44:48])[0]; ok(sec == 512 and part[510:512] == b'\x55\xaa' and part[82:87] == b'FAT32', f'it is FAT32, {per} sectors to a piece')
data = (kept + fats * each) * 512; fat = part[kept * 512:(kept + each) * 512]
def chain(c):
    out = []
    while 2 <= c < 0x0ffffff8 and len(out) < 1 << 20: out.append(part[data + (c - 2) * per * 512:data + (c - 1) * per * 512]); c = struct.unpack('<I', fat[c * 4:c * 4 + 4])[0] & 0x0fffffff
    return b''.join(out)
files, long, d = {}, '', chain(root)
for i in range(0, len(d), 32):
    e = d[i:i + 32]
    if e[0] == 0: break
    if e[0] == 0xe5: long = ''; continue
    if e[11] == 15: long = (e[1:11] + e[14:26] + e[28:32]).decode('utf-16le').split('\0')[0] + long; continue
    short = e[:8].decode('latin1').strip() + ('.' + e[8:11].decode('latin1').strip() if e[8:11].strip() else '')
    if not e[11] & 0x18: files[(long or short).lower()] = chain(struct.unpack('<H', e[20:22])[0] << 16 | struct.unpack('<H', e[26:28])[0])[:struct.unpack('<I', e[28:32])[0]]
    long = ''
five = '-pi5.img' in sys.argv[1]; FIVE = 'config.txt cmdline.txt kernel8.img splash.cpio bcm2712-rpi-5-b.dtb bcm2712d0-rpi-5-b.dtb bcm2712-rpi-500.dtb bcm2712-rpi-cm5-cm5io.dtb'      # (the card for the Pi 5 alone has what a Pi 5 starts from and nothing of the others'; the card for all has both)
for f in (FIVE if five else 'bootcode.bin start.elf fixup.dat start4.elf fixup4.dat bcm2710-rpi-3-b.dtb bcm2710-rpi-3-b-plus.dtb bcm2711-rpi-4-b.dtb ' + FIVE).split():
    b = files.get(f); src = sys.argv[2] + '/' + f if len(sys.argv) > 2 else None
    ok(bool(b) and (not src or open(src, 'rb').read() == b), f'{f}: {len(b or b"")} bytes' + (', as they were laid' if src else ''))
ok(b'[pi5]\nkernel=kernel8.img\n' in files.get('config.txt', b'') and 'kernel_2712.img' not in files, 'a Pi 5 takes the kernel whose memory has pages of 4 KB')
if five: ok(not any(f in files for f in ('start4.elf', 'bcm2711-rpi-4-b.dtb')), 'nothing of an older Pi is on it')
ident = '%08x' % struct.unpack('<I', head[440:444])[0]; ok(f'root=PARTUUID={ident}-02' in files.get('cmdline.txt', b'').decode(), f'the kernel is sent to this card ({ident}-02)')
start2, size2 = struct.unpack('<II', head[470:478]); ok(start2 * 512 >= at, 'the parts do not overlap'); take(start2 * 512 - at); s = take(2048); ok(s[1080:1082] == b'\x53\xef', 'the system is on the second part')
while take(1 << 22): pass
ok(at == (start2 + size2) * 512, f'and nothing is cut off ({at >> 20} MB)')
print(faults, 'faults'); sys.exit(faults > 0)
