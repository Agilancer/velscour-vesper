#!/usr/bin/env python3
"""tests/sounds_test.py: every sound of the console can be another one. Needs the desk (tools/desk.sh start). The screens are filmed while buttons are pressed and their sound is listened to:
a .wav of somebody's own (8, 16, 24 bits and float, one channel or two, any rate), one out of a game, none, one that is no longer there; and the page in Settings where they are chosen is walked with buttons."""
import math, os, shutil, struct, subprocess, sys, tempfile, wave
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); D = os.environ.get('DESK', '/tmp/vesper-desk'); S = D + '/root/usr/share/vesper'; bad = 0
def ok(c, what): global bad; print('ok   ' if c else 'FAULT', what); bad += not c
def tone(p, hz, rate, bits, ch, flt=False):
    n = int(rate * .4); v = [.5 * math.sin(2 * math.pi * hz * i / rate) for i in range(n)]
    f = {8: lambda x: bytes([int(128 + x * 127)]), 16: lambda x: struct.pack('<h', int(x * 32767)), 24: lambda x: struct.pack('<i', int(x * 8388607))[:3], 32: lambda x: struct.pack('<f', x)}[bits]
    d = b''.join(f(x) * ch for x in v); h = struct.pack('<HHIIHH', 3 if flt else 1, ch, rate, rate * ch * bits // 8, ch * bits // 8, bits); open(p, 'wb').write(b'RIFF' + struct.pack('<I', 36 + len(d)) + b'WAVEfmt ' + struct.pack('<I', 16) + h + b'data' + struct.pack('<I', len(d)) + d)
def film(conf, keys, secs, own=(), page='home'):
    t = tempfile.mkdtemp(); os.makedirs(t + '/data/sounds'); open(t + '/data/settings.conf', 'w').write(conf); [tone(t + '/data/sounds/' + a[0], *a[1:]) for a in own]
    w = sorted(x for x in os.listdir(D + '/run/xdg') if x.startswith('wayland-') and not x.endswith('.lock'))[-1]
    e = {**os.environ, 'XDG_RUNTIME_DIR': D + '/run/xdg', 'WAYLAND_DISPLAY': w, 'VV_DEV': '1', 'VV_RUN': t, 'VV_DATA': t + '/data', 'VV_SHARE': S, 'VV_LIB': D + '/root/usr/lib/vesper', 'LIBGL_ALWAYS_SOFTWARE': '1', 'VV_FILM': t + '/f', 'VV_FOR': str(secs), 'VV_KEYS': keys, 'VV_RATE': '20'}
    r = subprocess.run([R + '/build/vesper-ui', page], env=e, capture_output=True, text=True, timeout=90); a = struct.unpack(f'<{os.path.getsize(t + "/f.raw") // 2}h', open(t + '/f.raw', 'rb').read())[::2]; c = open(t + '/data/settings.conf').read(); shutil.rmtree(t); return a, c, r.stderr
def pitch(a, at, l=.2): s = a[int(at * 48000):int((at + l) * 48000)]; up = sum(1 for x, y in zip(s, s[1:]) if x < 0 <= y); return (up / l if max(map(abs, s), default=0) > 500 else 0)
OWN = [('eight.wav', 440, 22050, 8, 1), ('sixteen.wav', 600, 44100, 16, 1), ('twentyfour.wav', 800, 96000, 24, 2), ('Float.WAV', 1000, 48000, 32, 2, True)]
for f, hz, *_ in OWN: a, c, e = film(f'sound_move=mine/{f}\n', '1.5:right', 2.4, OWN); p = pitch(a, 1.6); ok(abs(p - hz) < 25, f'{f}: {hz} Hz is heard as {p:.0f}')
a, c, e = film('sound_move=none\n', '1.5:right', 2.4); ok(pitch(a, 1.52) == 0 and max(map(abs, a)) < 50, 'none: silence')
a, c, e = film('sound_move=mine/gone.wav\n', '1.5:right', 2.4); b, *_ = film('', '1.5:right', 2.4); ok(max(map(abs, b)) > 500 and a == b, 'one that is gone: the console\'s own is heard')
have = [l.split('|')[0] for l in open(S + '/sounds/more/list.txt')] if os.path.exists(S + '/sounds/more/list.txt') else []
if have:
    a, c, e = film(f'sound_move={have[0]}\n', '1.5:right', 2.4); ok(max(map(abs, a)) > 500 and a != b, f'out of a game ({have[0]}): heard'); short = [n for n in have if not os.path.exists(f'{S}/sounds/more/{n}.wav')]; ok(not short, f'{len(have)} to choose from are all there {short}')
else: print('(no sounds of the games are baked here: tools/sound_bake.py)')
a, c, e = film('', '1:down 1.2:right 1.4:right 1.6:a 2:down 2.3:down 2.6:down 2.9:a 3.2:down 3.5:down 3.8:down 4.1:a 4.8:a 5.2:down 5.6:down 6.2:a', 7, OWN[:1])
ok('sound_move=mine/eight.wav' in c, 'chosen with the buttons: ' + ' '.join(l for l in c.split('\n') if l.startswith('sound_'))); ok(abs(pitch(a, 5.7) - 440) < 25 and abs(pitch(a, 6.3) - 440) < 25, 'and heard as one comes to it, and as it is taken')
print(bad, 'faults'); sys.exit(bad > 0)
