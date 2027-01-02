#!/usr/bin/env python3
"""tools/sound_bake.py <vesperwrithe pack> <jwj pack> <aces pack> <out folder>: effects out of the games on this card, to choose from in Settings, Sound.
Each game makes its own (Vesperwrithe and Jump World Jamie in their players, sound by sound; those of Aces lie ready in its pack). Out come <name>.wav, 48 kHz, one channel, and list.txt: `name|What it is called|Whose it is`."""
import os, re, shutil, subprocess, sys, tempfile, wave, array
VW, JW, AC, OUT = map(os.path.abspath, sys.argv[1:5]); ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); B = ROOT + '/build/'
V = """swing Sword|stab Quick blade|clang Clang|anvil Anvil|relic Relic|candle Candle|vial Vial|get Found|rise Rising|orbChime Orb|orbTake Orb taken|wayWake Wayring wakes|wayGo Wayring leaves|toll Bell toll|knock Knock|door Door|lever Lever|caw Crow|creak Creak|tell Glint|ting Ting|slam Slam|cast Cast|squeal Squeal"""
J = """jump Jump|coin Coin|stomp Stomp|kick Kick|pop Pop|powerup Power up|oneup One up|secret Secret|gem Gem|checkpoint Checkpoint|bell Bell|select Select|move Move|pause Pause|win Win|lose Lose|sparkle Sparkle|bubble Bubble|chomp Chomp|squeak Squeak|laser Laser|warp Warp|laugh Laugh|buzz Buzz|clap Clap"""
A = """ui_click Click|ui_open Open|ui_close Close|equip Equip|coin Gold|loot Loot|potion Potion|bell Tavern bell|levelup Level up|whoosh Whoosh|thud Thud|crit Critical hit|holy Holy|arcane Arcane|heal Heal|buff Blessing|cold Frost|summon Summon|note Note|chord Chord"""
def names(s): return [tuple(x.split(' ', 1)) for x in s.split('|')]
shutil.rmtree(OUT, ignore_errors=True); os.makedirs(OUT); W = tempfile.mkdtemp(); out = []
def put(name, called, whose, s):
    top = max((abs(x) for x in s), default=0)
    if top < 300: print('silent:', whose, name); return
    a = 0
    while abs(s[a]) < top * .01: a += 1
    b = len(s)
    while abs(s[b - 1]) < top * .008: b -= 1
    s = s[max(0, a - 48):min(b, a + 48000 * 2)]; n = min(len(s), 4800); k = 11500 / top                          # (as loud as the owner's own, near enough)
    for i in range(len(s)): f = min(1, (len(s) - i) / n); s[i] = max(-32767, min(32767, int(s[i] * k * f)))
    with wave.open(f'{OUT}/{name}.wav', 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(48000); w.writeframes(s.tobytes())
    out.append(f'{name}|{called}|{whose}')
def play(who, env, first, sfx, L, pre, whose):
    q = ['frames 40', f'eval {first}', 'frames 6']
    for n, _ in L: q += [f'wav {W}/{pre}{n}', f'eval ({sfx}("{n}"),1)', 'frames 150', 'wav', 'frames 20']
    r = subprocess.run([B + who], input='\n'.join(q) + '\nquit\n', env={**os.environ, **env}, capture_output=True, text=True, timeout=300)
    for n, called in L:
        a = array.array('h', open(f'{W}/{pre}{n}', 'rb').read()) if os.path.exists(f'{W}/{pre}{n}') else []; put(pre + n.lower(), called, whose, array.array('h', [(a[i] + a[i + 1]) // 2 for i in range(0, len(a) - 1, 2)]))
t = W + '/vw'; os.makedirs(t); shutil.copytree(VW + '/src', t + '/src'); p = t + '/src/main.js'; m = open(p).read(); a = t + '/src/audio.js'; k = open(a).read(); shutil.copy(ROOT + '/games/vesperwrithe/slab.js', t + '/src/vendor/three.min.js')
assert 'opts.music * 0.5' in k; open(a, 'w').write(k.replace('opts.music * 0.5', '0')); open(p, 'w').write("import { sfx as __sfx } from './audio.js';\n" + m + '\nglobalThis.__S = { G, sfx: __sfx };\n')
b = t + '/src/sampler.js'; k = open(b).read(); h = 'function ambience(key, retry = true) {'; assert k.count(h) == 1; open(b, 'w').write(k.replace(h, h + ' return;'))      # (the hall's own hum, which never ends: it lay under every one, and each was two seconds long for it)
subprocess.run([B + 'esbuild', p, '--bundle', '--format=iife', '--target=es2022', '--charset=utf8', '--log-level=error', '--log-override:duplicate-object-key=silent', f'--outfile={t}/game.js'], check=True)
play('vesperwrithe-game', {'VW': VW, 'VW_OVER': t, 'VW_DRIVE': '1', 'VW_SEED': '3', 'VW_QUERY': 'play=new&room=hall'}, '{const G=__S.G;for(const k of ["enemies","shots","ents"])if(Array.isArray(G[k]))G[k].length=0;G.boss=null;"ok"}', '__S.sfx', names(V), 'v-', 'Vesperwrithe')
play('jwj-game', {'JWJ': JW, 'JWJ_DRIVE': '1', 'JWJ_SEED': '3', 'JWJ_QUERY': ''}, '(J.save.opts.music&&J.audio.toggleMusic(),globalThis.__p=J.audio.play,J.audio.play=()=>{},"ok")', '__p', names(J), 'j-', 'Jump World Jamie')
raw = array.array('h', open(AC + '/sounds.raw', 'rb').read()); T = {}
for l in open(AC + '/sounds.txt'): f = l.split(); T.setdefault(f[0], (int(f[2]), int(f[3])))
R = 44100
for n, called in names(A):
    at, ln = T[n]; s = raw[at:at + ln]; r = R / 48000; put('a-' + n, called, 'Aces of the Hollow', array.array('h', [int(s[int(i * r)] * (1 - (i * r) % 1) + s[min(ln - 1, int(i * r) + 1)] * ((i * r) % 1)) for i in range(int(ln / r))]))
open(OUT + '/list.txt', 'w').write('\n'.join(out) + '\n'); shutil.rmtree(W); k = sum(os.path.getsize(OUT + '/' + f) for f in os.listdir(OUT)) // 1024; print(f'{len(out)} sounds to choose from, {k} KB')
if k > 5000: sys.exit('FAULT they are far larger than they were (4.3 MB): does something sound on under them? They go into the update, which has to stay under 48 MB')
