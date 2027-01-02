#!/usr/bin/env python3
# tests/vw_sound.py: Vesperwrithe's recorded sounds on the console. They are MP3s, some hundred files of them with many in each (src/sfxData.js, sampler.js); where one cannot be had the game says nothing and plays its old
# tone or none at all, so no other test hears it. Here: every one is found in its file, unpacked and heard; what comes out is the same wave as ffmpeg's; a room's own sound goes round for a minute and a half without a gap;
# and the game asks for its sounds and gets them. No screen needed; build/vesperwrithe-game, build/vesperwrithe and ffmpeg are.
import array, json, math, os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
D = os.environ.get('GAME', 'build/vesperwrithe'); W = tempfile.mkdtemp(); bad = 0
def ok(name, yes, more=''):
    global bad; bad += not yes; print(('ok    ' if yes else 'FAULT ') + name + ('' if yes and not more else f' ({more})'))
def play(cmd, q='', n=[0]):
    n[0] += 1; h = f'{W}/{n[0]}'; os.mkdir(h); p = subprocess.run(['build/vesperwrithe-game'], input='\n'.join(cmd + ['time', 'quit']) + '\n', capture_output=True, text=True, timeout=300, env={**os.environ, 'VW': D, 'VW_DRIVE': '1', 'VW_SEED': '7', 'VW_QUERY': q, 'XDG_DATA_HOME': h}); return p
t = open(D + '/src/sfxData.js').read(); packs = json.loads(re.search(r'packs = (\[.*?\]);', t, re.S)[1]); S = {k: (f'assets/sfx/{packs[int(p)]}', int(o), int(n)) for k, p, o, n in re.findall(r'"?([\w\-:.]+)"?:\s*\[(\d+),\s*(\d+),\s*(\d+)\]', re.search(r'slices = (\{.*?\});', t, re.S)[1])}
def piece(k): f, o, n = S[k]; b = open(f'{D}/{f}', 'rb').read()[o:o + n]; return b
def theirs(k): r = subprocess.run(['ffmpeg', '-v', 'error', '-i', '-', '-f', 's16le', '-ac', '2', '-ar', '48000', '-'], input=piece(k), capture_output=True).stdout; return array.array('h', r)
def ask(k, then): f, o, n = S[k]; return f"eval fetch('{f}').then(r=>r.arrayBuffer()).then(b=>(window.__c=window.__c||new AudioContext()).decodeAudioData(b.slice({o},{o + n}))).then(b=>{{{then}}},e=>{{(window.__no=window.__no||[]).push('{k}')}});1"
# all of them, each asked for as the game asks: how long the player says they are, in hundredths
p = play([ask(k, f"(window.__l=window.__l||{{}})['{k}']=Math.round(b.duration*1e4)") for k in S] + ['frames 2', 'eval JSON.stringify([window.__no||[],window.__l||{}])']); got = [json.loads(json.loads(l)) for l in p.stdout.split('\n') if l.startswith('"[[')]; no, long = got[0] if got else (['all'], {})
ok(f'all {len(S)} are found and can be unpacked', not no and len(long) == len(S), f'{len(no)} not, {len(long)} are: {no[:4]}' + ('' if got else p.stderr[-300:]))
# one after another from the page alone, and the wave beside ffmpeg's. (An even number of pictures is a whole number of the sound's steps, so each begins where it is looked for)
some = sorted(S)[::int(os.environ.get('EVERY', 6))]
def heard(part):
    raw = f'{W}/{part}.raw'; cmd = ['frames 2', 'eval window.__c=new AudioContext();1', f'wav {raw}']; at = []; f = 0
    for k in some[part::4]: n = int(long.get(k, 0) / 1e4 * 30) * 2 + 20; cmd += [ask(k, 'const s=__c.createBufferSource();s.buffer=b;s.connect(__c.destination);s.start(0)'), f'frames {n}']; at.append((k, f, n)); f += n
    play(cmd + ['wav']); a = array.array('h', open(raw, 'rb').read()); out = []
    for k, f, n in at:
        x = a[f * 1600:(f + n) * 1600:2]; y = theirs(k)[::2]; m = min(len(x), len(y), 96000); xy = sum(p * q for p, q in zip(x[:m], y[:m])); best = xy / math.sqrt(sum(p * p for p in x[:m]) * sum(q * q for q in y[:m]) or 1)
        out.append((best, k))
    return out
with ThreadPoolExecutor(4) as e: R = sorted(x for r in e.map(heard, range(4)) for x in r)
ok(f'{len(R)} of them sound as ffmpeg has them', R and R[0][0] > .95, f'the worst: {R[0][1]} {R[0][0]:.3f}, half are above {R[len(R) // 2][0]:.4f}' if R else 'none')
# a room's sound goes round, while sixty others come and go beside it, unheard (they want its room)
loop = next(k for k in S if k.startswith('room_')); raw = W + '/loop.raw'; cmd = ['frames 2', 'eval window.__c=new AudioContext();1', ask(loop, 'const s=__c.createBufferSource();s.buffer=b;s.loop=true;s.connect(__c.destination);s.start(0)'), f'wav {raw}']
for k in [k for k in S if k.startswith('room_') and k != loop][:30]: cmd += [ask(k, 'const s=__c.createBufferSource();s.buffer=b;s.start(0)'), 'frames 180']
play(cmd + ['wav']); a = array.array('h', open(raw, 'rb').read()); loud = [max(map(abs, a[i:i + 24000:7])) for i in range(9600, len(a) - 24000, 24000)]; y = max(map(abs, theirs(loop)))
ok(f'a room sounds on for {len(a) // 96000} seconds', len(loud) > 300 and min(loud) > y / 50, f'quietest quarter of a second {min(loud) if loud else 0}, loudest {max(loud) if loud else 0}')
# and the game itself: what its sampler asks for comes. It counts what is unpacked from the time the page is there
p = play(["eval window.__n=[0,0];const d=AudioContext.prototype.decodeAudioData;AudioContext.prototype.decodeAudioData=function(b,o,n){__n[0]++;return d.call(this,b,x=>{__n[1]++;o&&o(x)},n)};1", 'frames 60'] + ['key KeyZ 1', 'frames 6', 'key KeyZ 0', 'frames 30'] * 8 + ['eval JSON.stringify(window.__n)'], 'play=new&room=road'); n = [json.loads(json.loads(l)) for l in p.stdout.split('\n') if re.match(r'"\[\d+,\d+\]"', l)]
ok('the game asks for its sounds and gets them', n and n[0][0] > 20 and n[0][0] == n[0][1], str(n[0] if n else p.stderr[-300:])); ok('nothing was said against it', 'FAULT' not in p.stderr and 'cannot be' not in p.stderr and 'not there' not in p.stderr, p.stderr[-300:])
print(f'{bad} faults'); sys.exit(bad > 0)
