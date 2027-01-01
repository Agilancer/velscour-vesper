#!/usr/bin/env python3
"""Plays a home-made game (tests/roms.py) on each of the consoles of old: is there a picture, does it answer the pad, is it heard, does it find its save the next time,
does a kept moment come back, does a .zip open, and is a broken file turned away with a word?   retro_play.py [player] [cores] [system ...]"""
import concurrent.futures, os, pathlib, subprocess, sys, tempfile, time, zipfile
sys.path.insert(0, str(pathlib.Path(__file__).parent)); import roms
here = pathlib.Path(__file__).resolve().parent.parent; a = sys.argv[1:]; player = a[0] if a else str(here / 'build/retro-game'); cores = a[1] if len(a) > 1 else str(here / 'build/cores'); only = a[2:] or list(roms.ALL)
RED, GREEN, YELLOW = 'red', 'green', 'yellow'; NO_HUM = ('snes', 'psx', 'saturn'); SLOW = ('psx', 'saturn')
NO_SAVE = ('psx', 'saturn', 'dc', 'gc', 'ps2'); DISCS = ('psx', 'saturn', 'dc', 'psp', 'gc', 'ps2')      # their saves lie on a memory card, which wants a long conversation in its maker's own order that the home-made games do not hold; and what is handed to a core by its place (a disc, or a program by itself) is not looked for in a .zip
GREYS = {'ngp': {RED: 'black', YELLOW: 'grey', GREEN: 'white'}}      # the older Neo Geo Pocket has eight greys and no colour
LATE_START = ('psp',)      # PPSSPP gets a game ready beside the pictures it is asked for, however many those are
SETS = {'dc': 'reicast_threaded_rendering=disabled'}      # Flycast runs the machine on a thread of its own and waits 20 ms by the clock for each picture of it, which a busy desk, asking faster than the clock, does not always leave it: here it runs on the thread that asks
class Fell(Exception): pass
class Play:
    def __init__(s, system, rom, home, **env): s.log = tempfile.TemporaryFile('w+', errors='replace'); s.p = subprocess.Popen([player, system, str(rom)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=s.log, text=True, env={**os.environ, 'RT_DRIVE': '1', 'RT_CORES': cores, 'XDG_DATA_HOME': str(home), 'VV_DATA': str(home), **env}); s.hello = s.p.stdout.readline().strip()
    def do(s, *lines):
        try:
            for l in lines: s.p.stdin.write(l + '\n'); s.p.stdin.flush(); r = s.p.stdout.readline().strip()
        except BrokenPipeError: r = ''
        if not r and s.p.poll() is None: time.sleep(.3)
        if not r and s.p.poll() is not None: raise Fell(f'it fell at "{l}" with {s.p.returncode}: {s.said()[-900:]}')
        return r
    def colour(s, greys=False):
        w, h, r, g, b = map(int, (s.do('colour') or '0 0 0 0 0').split()); lo, hi = min(r, g, b), max(r, g, b)
        if greys: return 'black' if hi < 70 else 'white' if lo > 190 else 'grey' if hi - lo < 40 else f'({r}, {g}, {b}) {w}x{h}'
        return RED if r > 140 and g < 90 else GREEN if g > 120 and r < 120 else YELLOW if r > 140 and g > 110 else f'({r}, {g}, {b}) {w}x{h}'
    def said(s): s.log.seek(0); return s.log.read()
    def begun(s, system, warm):
        for i in range(100 if system in LATE_START else 0):
            if not s.colour().startswith('(0, 0, 0)'): break
            time.sleep(.1); s.do('frames 2')
        s.do(f'frames {warm}')
    def end(s): s.p.stdin.write('quit\n'); s.p.stdin.flush(); return s.p.wait(20), s.said()
def one(system, core=''):
    try: return play(system, core)
    except Fell as e: return system + (f' ({core})' if core else ''), [str(e)], ''
def play(system, core=''):
    f, note, env = [], '', {**({'RT_CORE': core} if core else {}), **({'RT_SET': SETS[system]} if system in SETS else {})}; warm = 700 if system in SLOW else 90
    with tempfile.TemporaryDirectory() as d:
        d = pathlib.Path(d); ext, make = roms.ALL[system]; rom = d / f'Test Game (World).{ext}'; rom.write_bytes(make()); n, start = roms.START.get(system, ('', None)); (d / 'roms/bios').mkdir(parents=True) if start else 0; (d / 'roms/bios' / n).write_bytes(start()) if start else 0; g = Play(system, rom, d, **env)
        if not g.hello.startswith('ready'): e = g.said(); return system, [f'{g.hello or "it fell"}: {e[-300:]}'], ''
        def see(what, want):
            m = GREYS.get(system); c = g.colour(bool(m)); want = m[want] if m else want
            if c != want: f.append(f'{what}: {c}, not {want}')
        g.begun(system, warm); see('to begin with', RED); g.do('time'); n0 = int(g.do('heard')); g.do('frames 120'); n = int(g.do('heard')) - n0; note = g.do('time'); fps = float(g.hello.split()[2]); want = 48000 * 120 / fps
        if abs(n / want - 1) > .03: f.append(f'{n} samples of sound in 120 pictures, not {want:.0f}')
        kept = g.do('keep'); g.do('pad 0 0 1', 'frames 20'); see('with A held', GREEN)
        if kept == 'ok': g.do('back', 'frames 1'); g.do('pad 0 0 0', 'frames 20'); see('back at the moment, A let go', RED)
        else: f.append('no moment can be kept'); g.do('pad 0 0 0', 'frames 20')
        if system not in NO_HUM:
            w = d / 'hum.raw'; g.do(f'wav {w}', 'frames 30', 'wav'); b = w.read_bytes(); v = [abs(int.from_bytes(b[i:i + 2], 'little', signed=True)) for i in range(0, len(b) - 1, 2)]
            if not v or max(v) < 500: f.append(f'it is not heard (at most {max(v or [0])})')
        code, e = g.end()
        if code: f.append(f'it ended with {code}: {e[-300:]}')
        if system not in NO_SAVE:
            g = Play(system, rom, d, **env); g.begun(system, warm); see('the second time, its save found', YELLOW); g.end()
        if system not in DISCS:
            z = d / 'Zipped.zip'; zipfile.ZipFile(z, 'w', zipfile.ZIP_DEFLATED).writestr('readme.txt', 'x' * 40); q = zipfile.ZipFile(z, 'a', zipfile.ZIP_DEFLATED); q.writestr('Inner ' + rom.name, rom.read_bytes()); q.close(); g = Play(system, z, d, **env); g.begun(system, warm); see('out of a .zip', RED); g.end()
            (d / 'Empty.zip').write_bytes(b'PK\5\6' + bytes(18)); g = Play(system, d / 'Empty.zip', d, **env)
            if not g.hello.startswith('sorry There is no'): f.append(f'an empty .zip: {g.hello}')
        g = Play(system, d / 'nowhere.xyz', d, **env)
        if not g.hello.startswith('sorry'): f.append(f'a file that is not there: {g.hello}'); g.p.kill()
    return system + (f' ({core})' if core else ''), f, note
if __name__ == '__main__':
    jobs = [(s,) for s in only] + ([('snes', 'snes9x2010')] if 'snes' in only else []); bad = 0
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as x:
        for s, f, note in x.map(lambda j: one(*j), jobs):
            print(f'{s:20}', note, *(f'\n    FAULT {m}' for m in f)); bad += len(f)
    print(f'{bad} faults'); sys.exit(bad > 0)
