# sounds.py <assets/sound> <to>: the game's recordings, as the player of this console wants them (games/page/music.c). A browser unpacks each of its 21 packs whole, some 130 MB; here every take is a file of its own, unpacked when it is first heard and let go of again, and a tune is exactly its loop, read as it plays
import array, json, os, subprocess, sys, tempfile, wave
from concurrent.futures import ThreadPoolExecutor
src, to = sys.argv[1:3]; book = json.load(open(src + '/index.json')); os.makedirs(to, exist_ok=True); tmp = tempfile.mkdtemp(); jobs = []
def read(name):
    f = f'{tmp}/{name}.wav'; subprocess.run(['mpg123', '-q', '-w', f, f'{src}/{name}.mp3'], check=True)
    with wave.open(f) as w: p = w.getparams(); d = array.array('h', w.readframes(p.nframes))
    os.unlink(f); return p, d
def ogg(name, p, d, q):
    f = f'{tmp}/{name}.wav'
    with wave.open(f, 'wb') as w: w.setnchannels(p.nchannels); w.setsampwidth(2); w.setframerate(p.framerate); w.writeframes(d.tobytes())
    subprocess.run(['oggenc', '-Q', '-q', str(q), '-o', f'{to}/{name}.ogg', f], check=True); os.unlink(f)
def pack(k):      # each begins with a loud tick at half its lead: where that is now tells how far the decoder has moved everything (as src/audio/bank.js does it)
    p, d = read('fx_' + book['packs'][k]); n, r = p.nchannels, p.framerate; tick = next((i // n for i in range(0, int(book['lead'] * 1.6 * r) * n, n) if abs(d[i]) > .3 * 32768), None); off = tick / r - book['lead'] * .5 if tick is not None else 0
    for id, Q in book['cues'].items():
        for i, (b, at, len_) in enumerate(Q[1:]):
            if b == k: a = max(0, int((at + off - .001) * r)); yield f'{id}-{i}', p, d[a * n:(a + int((len_ + .012) * r)) * n]
def tune(id): p, d = read(id); a = int(book['wrap'] * .6 * p.framerate); return p, d[a * p.nchannels:(a + round(book['loops'][id][0] * p.framerate)) * p.nchannels]
with ThreadPoolExecutor(os.cpu_count()) as x:
    list(x.map(lambda k: [ogg(*c, 2) for c in pack(k)], range(len(book['packs'])))); list(x.map(lambda id: ogg(id, *tune(id), 3), book['loops']))
json.dump({'loops': list(book['loops']), 'cues': {k: [q[0], len(q) - 1] for k, q in book['cues'].items()}}, open(to + '/index.json', 'w')); os.rmdir(tmp); n = len(os.listdir(to)) - 1; want = sum(len(q) - 1 for q in book['cues'].values()) + len(book['loops']); print(f'{n} recordings'); sys.exit(n != want)
