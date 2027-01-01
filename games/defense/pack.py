#!/usr/bin/env python3
"""games/defense/pack.py <the game's checkout> <out folder> [scripts | assets]: Velscour Defense as the console has it (docs/DEFENSE.md): its scripts in one file, its packs of cards drawn flat (it used WebGL 2, which a Pi 3's chip has not), its words said of a pad, its sounds
as Ogg Vorbis, its page and styles. ESBUILD=<program> (tools/esbuild.sh). Every change to the game stands in CHANGES, by the exact words it takes the place of: where the game has come to say it otherwise, this stops."""
import os, re, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
G, O = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve(); WHAT = sys.argv[3] if len(sys.argv) > 3 else 'scripts assets'; H = Path(__file__).resolve().parent; V = H.parent / 'velscour'
CHANGES = {
    'index.html': [('<canvas id="bf">', '<canvas id="game">', 1), (r'<link rel="(?:preconnect|manifest|icon|apple-touch-icon)"[^\n]*\n', '', 6), (r'<link href="https://fonts[^\n]*\n', '', 1), ('<link rel="stylesheet" href="css/landscape.css">', '<link rel="stylesheet" href="css/landscape.css">\n<link rel="stylesheet" href="css/pad.css">', 1), (r'<div id="rotate".*?</div></div>\s*(?=<div id="loading")', '', 1), ('<div id="pack3d" class="hidden"></div>', '', 1)],
    'src/core/assets.js': [("const ROOT = new URL('../../', import.meta.url);", '', 1), ('new URL(p, ROOT).href', 'p', 2), ('pixelCache.set(img, d);', '', 1)],
    # a Pi 3 has 1 GB: no sheet is kept as bytes of the script's as well, and fewer pictures put together are kept
    'src/art/heroart.js': [('gear[cls] = { meta, armor: pixelsOf(armor), aw', 'gear[cls] = { meta, img: armor, aw', 1), ("L = pal.k ? luts(pi) : null;\n  for (let y = 0; y < fh; y++) for (let x = 0; x < fw; x++) {\n    const si", "L = pal.k ? luts(pi) : null, P = cellPixels(G.img, sx, sy, fw, fh).data;\n  for (let y = 0; y < fh; y++) for (let x = 0; x < fw; x++) {\n    const si", 1), ('if (!G.armor[si * 4 + 3]) continue;', 'if (!P[o + 3]) continue;', 1), ('out[o] = G.armor[si * 4]; out[o + 1] = G.armor[si * 4 + 1]; out[o + 2] = G.armor[si * 4 + 2];', 'out[o] = P[o]; out[o + 1] = P[o + 1]; out[o + 2] = P[o + 2];', 1), ('lru(armorCache, 96', 'lru(armorCache, 24', 1), ('lru(hdArmorCache, 40', 'lru(hdArmorCache, 6', 1), ('lru(heldHDCache, 48', 'lru(heldHDCache, 12', 1), ('lru(heroCache, big ? 40 : 64', 'lru(heroCache, 12', 1)],
    'src/cards/cardart.js': [('cachePx > 2.4e7', 'cachePx > 5e6', 1), ('wantHD = scale >= 0.45', 'wantHD = scale >= 0.3', 1)],
    'src/ui/cardview.js': [('>= 180 ? 0.5 : 0.34', '>= 180 ? 0.34 : 0.34', 1), ('(opts.scale || 0.34) >= 0.45', 'true', 1)],
    'src/ui/portrait.js': [('makeCanvas(w * 2, h * 2)', 'makeCanvas(w, h)', 1)],
    'src/core/audio.js': [('.mp3`', '.ogg`', 6)],
    'src/main.js': [("document.getElementById('bf')", "__chip(document.getElementById('game'))", 1)],
    'src/ui/kit.js': [(r"  if \(watching\) return; watching = true;\n.*?characterData: true \}\);\n", "  const seen = new Set(), look = () => { const l = [...seen]; seen.clear(); for (const e of l) if (!SKIP.has(e.nodeName)) for (const n of [...e.childNodes]) if (n.nodeType === 3) fixText(n); };\n  globalThis.__mutated = (e) => { if (!seen.size) queueMicrotask(look); seen.add(e); };\n", 1), ("  '∞': ['icons', 'rotate', 'cg'],", "  '∞': ['icons', 'rotate', 'cg'], '🌊': ['spells', 'thunderclap', 'cg'], '🏹': ['icons', 'role_dps', 'cg'], '🏆': ['icons', 'quest_ready', 'cg'], '🥁': ['spells', 'thunder', 'cg'],", 1)],
    'src/ui/battle.js': [("document.getElementById('bf')", "document.getElementById('game')", 3), ('export const battleCtl = () => ctl;', 'export const battleCtl = () => ctl;\nexport const hands = { setPreview, deployAt, postPicker, selectUnit, updateHud, pauseMenu };', 1), ("if (type === 'mouse' || ctl.preview === p)", 'if (true)', 1)],
    'src/ui/title.js': [("${D.touch ? 'Tap' : 'Click'} to begin", 'Press any button', 1), ("addEventListener('resize', onResize);", '', 1), ("addEventListener('keydown', key);", '', 1)],      # (what only leaves when a window changes its size, or at a key, stays for ever here: and with it the whole screen)
    # which foes march in which of its 360 stages is worked out once, for all of them, when the first is asked for: 0.3 s here, three on a Pi 3, with the screen still. It is the same work, a stage for each picture of the title and the pages (entry.js), and whoever asks before it is done has the rest of it done at once
    'src/data/waves.js': [('function buildRosters() {', 'function* rosterSteps() {', 1), ('    out.push(roster);\n  }\n  enrich(out);', '    out.push(roster); yield;\n  }\n  enrich(out);', 1), ('if (!rosters) rosters = buildRosters();', 'if (!rosters) rosterAhead(Infinity);', 2),
        ('let rosters = null;\n', 'let rosters = null, steps_ = null;\nexport function rosterAhead(until) { if (rosters) return false; steps_ = steps_ || rosterSteps(); for (;;) { const s = steps_.next(); if (s.done) { rosters = s.value; steps_ = null; return false; } if (performance.now() > until) return true; } }\n', 1)],
    'css/battlehud.css': [('animation-name: bannerIn2;', 'animation: bannerIn2 1.8s forwards;', 1), ('animation-name: starOff;', 'animation: starOff .34s cubic-bezier(.3,1.5,.5,1) forwards;', 1)],      # (an animation is heeded as a whole: games/velscour/motion.js)
    'src/ui/hub.js': [("addEventListener('resize', onResize);", '', 1)],
    'src/ui/squad.js': [('Tap to add or remove.', 'Choose a hero to add or remove.', 1), ('Tap a hero on the bench', 'Choose from the bench', 1), ("'ⓘ'", "'?'", 1)],
    'src/ui/collection.js': [('Tap a hero to level', 'Choose a hero to level', 1), ('Inspect in 3D ✦', 'Take it in the hand ✦', 1)],
    'src/ui/settings.js': [(r"    \$\{document\.documentElement\.requestFullscreen.*?: ''\}\n", '', 1), ('keeps its save in this browser', 'keeps its save on this console', 1)],
    'src/ui/dialog.js': [('Skip ⏭', 'Skip', 1)],
}
def change():
    t = Path(tempfile.mkdtemp(prefix='vd-')); shutil.copytree(G / 'src', t / 'src'); shutil.copytree(G / 'css', t / 'css'); shutil.copy(G / 'index.html', t); bad = 0
    p = (t / 'src/cards/pack3d.js').read_text(); a, b = p.index('/** The booster\'s wrapper art'), p.index('function ui(html)')      # (the picture of a pack is drawn on a flat canvas: that stays the game's)
    (t / 'src/cards/packart.js').write_text(''.join(re.findall(r'^import (?!.*three).*?;[^\n]*\n', p, flags=re.M)) + p[a:b].replace('async function packTexture', 'export async function packTexture')); shutil.copy(H / 'packs.js', t / 'src/cards/pack3d.js')
    for f, l in CHANGES.items():
        s = (t / f).read_text()
        for x, y, n in l:
            plain = s.count(x)
            if plain: k, s = plain, s.replace(x, y)
            else:
                try: s, k = re.subn(x, y.replace('\\', '\\\\') if '\\1' not in y else y, s, flags=re.S)
                except re.error: k = 0
            if k != n: bad += 1; print(f'FAULT {f}: {k} times and not {n}: {x[:90]}')
        (t / f).write_text(s)
    for f in [*(t / 'src').rglob('*.js'), *(t / 'css').glob('*.css')]: s = f.read_text(); 'Cinzel Decorative' in s and f.write_text(s.replace('Cinzel Decorative', 'Cinzel'))
    big = lambda m: f'{m[1]}{({9: 12, 10: 12.5, 11: 13, 12: 13.5, 13: 14.5, 14: 15.5}).get(int(float(m[2])), float(m[2])) if 8.9 < float(m[2]) < 15 else m[2]}px'      # small print is for a phone in the hand: this is read from a sofa
    for f in [*(t / 'src/ui').glob('*.js'), *(t / 'css').glob('*.css')]: f.write_text(re.sub(r'(font-size: ?)([\d.]+)px', big, f.read_text()).replace('mix-blend-mode: color-dodge', 'mix-blend-mode: screen'))
    if bad: sys.exit(1)
    return t
def scripts():
    t = change(); shutil.copy(H / 'pad.js', t); shutil.copy(H / 'eyes.js', t); O.mkdir(parents=True, exist_ok=True); shutil.copy(t / 'index.html', O); shutil.copytree(t / 'css', O / 'css', dirs_exist_ok=True); shutil.copy(H / 'pad.css', O / 'css'); shutil.copytree(V / 'fonts', O / 'fonts', dirs_exist_ok=True, ignore=shutil.ignore_patterns('*.txt', '*.md'))
    r = subprocess.run([os.environ.get('ESBUILD', str(H.parent.parent / 'build/esbuild')), '--bundle', '--format=iife', '--minify-whitespace', '--minify-syntax', '--target=es2022', '--charset=ascii', '--log-level=error', f'--outfile={O}/game.js'], cwd=t, input=(H / 'entry.js').read_bytes()); shutil.rmtree(t); r.returncode and sys.exit(1); print(f'game.js: {(O / "game.js").stat().st_size >> 10} KB')
def ogg(m):
    f, o = m; w = subprocess.run(['mpg123', '-q', '-s', '--no-control', '-w', '-', str(f)], stdin=subprocess.DEVNULL, capture_output=True); r = subprocess.run(['oggenc', '-Q', '-s', '1', '-q', '3' if '/music/' not in str(f) else '4', '-o', str(o), '-'], input=w.stdout, capture_output=True)
    if r.returncode or not o.exists() or o.stat().st_size < 200: print(f'FAULT {f}: {w.stderr.decode()[-200:]}{r.stderr.decode()[-200:]}'); return 1
    return 0
def assets():
    n = z = 0; snd = []
    for f in sorted([*(G / 'assets').rglob('*'), G / 'data/art_index.json']):
        r = f.relative_to(G); o = O / r
        if not f.is_file() or r.parts[1] == 'icon': continue
        o.parent.mkdir(parents=True, exist_ok=True)
        if f.suffix == '.mp3': snd.append((f, o.with_suffix('.ogg'))); continue
        shutil.copyfile(f, o); n += 1; z += f.stat().st_size
    with ThreadPoolExecutor(os.cpu_count()) as p: bad = sum(p.map(ogg, [m for m in snd if not m[1].exists()]))
    (O / 'coarse').write_text(''); print(f'{n} files, {z >> 20} MB; {len(snd)} sounds, {sum(o.stat().st_size for _, o in snd if o.exists()) >> 20} MB'); bad and sys.exit(1)
if 'scripts' in WHAT: scripts()
if 'assets' in WHAT: assets()
