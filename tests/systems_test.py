#!/usr/bin/env python3
"""The consoles of old, on a desk of their own (tools/desk.sh), by their buttons alone: from a tile on home to a game that is on the screen, held, kept, gone back to and left; a stick's games listed, copied over and
deleted again; games dropped in from a browser, and what is not one turned away; a game of three discs; and every system started once.   Needs the cores (build/cores, tools/cores.sh) and what the desk needs. A minute or so."""
import http.client, os, pathlib, subprocess, sys, tempfile, time
here = pathlib.Path(__file__).resolve().parent; sys.path.insert(0, str(here)); import roms
from PIL import Image
D = pathlib.Path(tempfile.mkdtemp()); os.environ.update(DESK=str(D), VV_NOINTRO='1'); os.environ.pop('VV_SHOW', None); T = str(here.parent / 'tools/desk.sh'); bad = 0; DATA = D / 'data'; SAVES = DATA / 'home/.local/share/retro'
def desk(*a, out=False): return subprocess.run([T, *a], stdout=subprocess.PIPE if out else subprocess.DEVNULL, stderr=subprocess.DEVNULL, text=True, timeout=60).stdout
def ok(what, good, more=''):
    global bad; bad += not good; print('ok   ' if good else 'FAULT', what, '' if good else f'  ({more or state()})', flush=True)
def state(): return (desk('do', 'state', out=True) or '').strip()
def press(*k):
    for x in k: desk('do', 'press', x); time.sleep(.33)
def until(f, s=12):
    t = time.time()
    while time.time() - t < s:
        if f(): return True
        time.sleep(.15)
    return False
def log(): return (D / 'log').read_text(errors='replace')
def colour():
    p = D / 's.png'; desk('shot', str(p)); im = Image.open(p).convert('RGB'); w, h = im.size; r, g, b = im.crop((w // 2 - 40, h // 2 - 40, w // 2 + 40, h // 2 + 40)).resize((1, 1)).getpixel((0, 0)); s = im.getpixel((8, h // 2)); return 'red' if r > 140 and g < 90 else 'yellow' if r > 140 and g > 110 else 'green' if g > 120 and r < 120 else str((r, g, b)), s
def put(p, d): p = D / p; p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(d)
def send(path, body=b'', verb='PUT', host='192.168.1.9', **h):
    c = http.client.HTTPConnection('127.0.0.1', port(), timeout=10); c.request(verb, path, body, {'Host': host, **({} if h.get('bare') else {'X-Vesper': '1'})}); r = c.getresponse(); return r.status, r.read()
def port(): return int(dict(l.split('=', 1) for l in (D / 'run/web/drop.status').read_text().split('\n') if '=' in l)['port'])
B = {k: f() for k, (e, f) in roms.ALL.items()}; S = DATA / 'roms/snes'
for n in ('Amber Keep (USA)', 'Moonwell (USA)', 'Moonwell (Europe)', 'Iron Vow, The (USA) [!]'): put(f'data/roms/snes/{n}.sfc', B['snes'])
put('run/usb/sda1/deep/er/Zephyr Lance (USA).sfc', B['snes']); put('run/usb/sda1/README.md', b'# mine\n' * 900); put('run/usb/sda1/Super Nintendo/Moonwell (USA).sfc', B['snes']); put('data/card/roms/genesis/Card Game.bin', B['genesis'])
for i, n in enumerate(('One Track (USA).bin', 'Two Tracks (USA) (Track 1).bin', 'Two Tracks (USA) (Track 2).bin', 'odd.bin')): put('data/roms/psx/' + n, B['psx'])
put('data/roms/psx/Two Tracks (USA).cue', b'FILE "Two Tracks (USA) (Track 1).bin" BINARY\n  TRACK 01 MODE1/2048\n    INDEX 01 00:00:00\nFILE "Two Tracks (USA) (Track 2).bin" BINARY\n  TRACK 02 AUDIO\n    INDEX 01 00:00:00\n'); put('data/roms/psx/Named Otherwise (USA).cue', b'FILE "ODD.BIN" BINARY\n  TRACK 01 MODE1/2048\n    INDEX 01 00:00:00\n'); put('run/usb/sda1/psx/SCPH5502.BIN', b'b' * 524288)
for i in (1, 2, 3): put(f'data/roms/psx/Long Tale (USA) (Disc {i}).iso', B['psx'])
try:
    desk('start', '1280x720'); ok('home is up', until(lambda: state().startswith('state home'), 20)); time.sleep(2)
    new = any((D / f'root/usr/share/vesper/library/{x}.game').exists() for x in ('cdogs', 'mrboom'));      # (they lie in one tile, the folder of the ports)
    press(*['right'] * (6 + new), 'a'); time.sleep(1.2); press('a'); ok('the fourth console of old is the Super Nintendo; its first game is started with A', until(lambda: 'playing snes ui=0' in state())); time.sleep(.7)
    c, s = colour(); ok('it is on the screen', c == 'red', c); ok("its own light is beside it", 20 < s[0] < 140 and s[1] < 30, s); ok('it was the first by name', 'Amber Keep (USA).sfc' in (DATA / 'library/snes.game').read_text())
    press('guide'); ok('the guide button holds it', until(lambda: 'held snes ui=' in state() and 'ui=0' not in state())); time.sleep(.8); press('down', 'down', 'a'); ok('"Keep this moment" does, and it goes on', until(lambda: 'playing snes ui=0' in state()) and until(lambda: (SAVES / 'snes/Amber Keep (USA).moment').exists()))
    press('guide'); until(lambda: 'held snes ui=' in state()); time.sleep(.8); press('down', 'down', 'down', 'a'); ok('"Back to that moment" goes back', until(lambda: 'Back at the moment you kept' in log())); ok('and what the game saved by itself is on the card', (SAVES / 'snes/Amber Keep (USA).srm').exists())
    until(lambda: 'playing snes ui=0' in state()); press('guide'); until(lambda: 'held snes ui=' in state()); time.sleep(.8); press('down', 'down', 'down', 'down', 'down', 'a'); ok('"Leave the game" does', until(lambda: 'state home' in state())); time.sleep(1.5)
    press('up', 'a'); ok('back on its page; the last by name is the stick\'s', until(lambda: 'playing snes ui=0' in state()) and '/usb/sda1/deep/er/Zephyr' in (DATA / 'library/snes.game').read_text(), (DATA / 'library/snes.game').read_text()); time.sleep(.5); desk('do', 'quit'); until(lambda: 'state home' in state()); time.sleep(2)
    press('y'); time.sleep(.5); press('a'); time.sleep(1); ok('Y asks first, and stands on no', not (S / 'Zephyr Lance (USA).sfc').exists()); press('y'); time.sleep(.5); press('right', 'a'); ok('Y copies it to the console', until(lambda: (S / 'Zephyr Lance (USA).sfc').exists() and (S / 'Zephyr Lance (USA).sfc').read_bytes() == B['snes'])); time.sleep(1.5)
    had = (S / 'Zephyr Lance (USA).sfc').exists(); press('y'); time.sleep(.5); press('right', 'a'); ok('and then deletes it, there and not on the stick', had and until(lambda: not (S / 'Zephyr Lance (USA).sfc').exists()) and (D / 'run/usb/sda1/deep/er/Zephyr Lance (USA).sfc').exists()); time.sleep(1)
    press('x'); ok('X opens the page for a browser', until(lambda: (D / 'run/web/drop.status').exists())); r, b = send('/', verb='GET'); ok('a browser gets it', r == 200 and b'Add games' in b, r); r, b = send('/what', verb='GET'); ok('and is told what there is', r == 200 and b'"open":"snes"' in b, b[:90])
    r, _ = send('/add/snes/Dropped%20In%20(USA).sfc', B['snes']); ok('a game dropped in lands whole', r == 201 and (S / 'Dropped In (USA).sfc').read_bytes() == B['snes'], r); r, _ = send('/add/psx/scph5501.bin', b'x' * 512); ok("a maker's own start-up file goes to its place", r == 201 and (DATA / 'roms/bios/scph5501.bin').exists(), r)
    for what, want, a in (('another site cannot send one', 403, dict(path='/add/snes/a.sfc', body=b'x', bare=1)), ('nor can one that passes itself off as us', 403, dict(path='/add/snes/a.sfc', body=b'x', host='evil.example')), ('a way out of the folder is none', 400, dict(path='/add/snes/..%2F..%2Fa.sfc', body=b'x')), ('nor is a hidden name', 400, dict(path='/add/snes/.a.sfc', body=b'x')), ('what is no game is turned away', 415, dict(path='/add/snes/a.sh', body=b'x')), ('and so is a system there is not', 400, dict(path='/add/xbox/a.sfc', body=b'x'))): r, _ = send(**a); ok(what, r == want, r)
    ok('nothing of these was left', sorted(p.name for p in S.iterdir() if p.is_file()) == sorted(['Amber Keep (USA).sfc', 'Dropped In (USA).sfc', 'Iron Vow, The (USA) [!].sfc', 'Moonwell (Europe).sfc', 'Moonwell (USA).sfc']), [p.name for p in S.iterdir()]); q = port(); press('b'); time.sleep(.6)
    try: http.client.HTTPConnection('127.0.0.1', q, timeout=2).request('GET', '/'); shut = False
    except OSError: shut = True
    ok('B closes it to the network', shut); press('b'); time.sleep(1)
    (DATA / 'library').mkdir(exist_ok=True); lists = DATA / 'roms/psx/.sets/Long Tale.m3u'
    press(*['right'] * 6, 'a'); time.sleep(1.2); press('a'); ok('three discs are one game', until(lambda: 'playing psx ui=0' in state()) and lists.exists() and [pathlib.Path(l).name for l in lists.read_text().split('\n') if l] == [f'Long Tale (USA) (Disc {i}).iso' for i in (1, 2, 3)], (state(), lists.exists() and lists.read_text())); time.sleep(3); ok('it is on the screen', colour()[0] == 'red', colour()); ok("a maker's own start-up file on a stick is taken in, and is no game", (DATA / 'roms/bios/scph5502.bin').exists())
    desk('do', 'tell', 'disc'); ok('the next one goes in when it is asked for', until(lambda: 'Disc 2 of 3 is in' in log())); desk('do', 'quit'); until(lambda: 'state home' in state()); time.sleep(1.8); got = []
    for _ in range(3): press('down', 'a'); until(lambda: 'playing psx ui=0' in state()); got.append([l for l in (DATA / 'library/psx.game').read_text().split('\n') if l.startswith('rom=')][0].split('/')[-1]); time.sleep(.6); desk('do', 'quit'); until(lambda: 'state home' in state()); time.sleep(1.8)
    ok('a disc that is one .bin is a game, and what a .cue names is not another one', got == ['Named Otherwise (USA).cue', 'One Track (USA).bin', 'Two Tracks (USA).cue'], got)
    for k, (e, _) in roms.ALL.items():
        if k in ('snes', 'psx'): continue
        if k in roms.START: put('data/roms/bios/' + roms.START[k][0], roms.START[k][1]())
        p = D / f'data/roms/{k}/One Game.{e}'; put(p, B[k]); (DATA / f'library/{k}.game').write_text(f'rom={p}\nrom_name=One Game\n'); desk('do', 'launch', k); good = until(lambda: f'playing {k} ui=0' in state(), 40); seen = []
        def shows(): seen.append(colour()[0]); return seen[-1] == 'red' or (k == 'ngp' and seen[-1].startswith('(') and max(eval(seen[-1])) < 40)      # (the older Neo Geo Pocket has no red: black)
        ok(f'{k} plays', good and until(shows, 30), seen[-1:] or state()); desk('do', 'quit'); until(lambda: 'state home' in state()); time.sleep(.5)
    (DATA / 'library/nes.game').write_text('rom=/nowhere/a.nes\nrom_name=Gone\n'); desk('do', 'launch', 'nes'); ok('a game that is no longer there is no black screen', until(lambda: 'state home' in state()))
    f = [l for l in log().split('\n') if 'Sanitizer' in l or 'runtime error' in l]; ok('nothing fell over', not f and 'fell' not in state(), f[:3])
finally: desk('stop')
print(f'{bad} faults'); sys.exit(bad > 0)
