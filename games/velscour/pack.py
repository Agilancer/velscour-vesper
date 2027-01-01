#!/usr/bin/env python3
"""games/velscour/pack.py <the game's checkout> <out folder> [scripts | assets]: Velscour as the console has it (docs/VELSCOUR.md): its scripts in one file, with what is said of mice and keys said of a pad, the pictures and lists it asks for, its sounds
as Ogg Vorbis (the player unpacks no MP3), its page, its styles and its fonts. ESBUILD=<program> (tools/esbuild.sh). Every change to the game stands in CHANGES, by the exact words it takes the place of: where the game has come to say it otherwise, this stops."""
import json, os, re, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
G, O = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve(); WHAT = sys.argv[3] if len(sys.argv) > 3 else 'scripts assets'; H = Path(__file__).resolve().parent
NO3D = "['serpentine_tower','pirate_seas','depths_edge','snowy_summit','mountainside','ghost_train']"      # places that are drawn in three dimensions from end to end (WebGL 2, which a Pi 3 has not): the portals lead elsewhere
HELP = '''<div><b style="color:#ffe2a0">The controller</b></div><div>Left stick: walk · right stick: aim · A: strike, take, talk, open</div><div>X, Y, B, RT, RB: skills · hold LT for nine more</div><div>LB: healing potion · up, left, right: rejuvenation, mana, fury · down: map</div>
    <div>View: bag, character, skills, talents, quests and the rest · Menu: pause</div><div>Left stick held in: auto-play · right stick pressed: nearer or further</div>
    '''
ALL = [('Right-click or double-tap to', 'X to', 16), ('🔒 Lock', 'Lock', 4), ('🔓 Unlock', 'Unlock', 3), ("'🔒'", "'⚿'", 1), ('Drag onto gear to socket', 'Y picks it up: lay it on a piece to set it', 2)]      # in whatever file it stands
CHANGES = {
    'src/game/render.js': [('  world.floorNow = fc;', '  world.floorNow = fc; if (floorOf_ !== world) { if (floorOf_) floorOf_.floorChunks = floorOf_.floorChunksFlux = floorOf_.floorNow = null; floorOf_ = world; }', 1), ('let chunkBudgetFrame', 'let floorOf_ = null, chunkBudgetFrame', 1),      # the baked floor of a place that was left: 19 MB for each, and as much again on the chip
        (r'\b(lightCanvas|glowCanvas|seeCanvas) = makeCanvas\(([a-zA-Z]*, [a-zA-Z]*)\)', r'\1 = __chip(makeCanvas(\2))', 3)],      # drawn by the graphics chip (games/page/chip.c)
    'src/core/util.js': [("if (typeof createImageBitmap !== 'function') return Promise.resolve(img);", 'return Promise.resolve(img);', 1),      # a browser may forget what it unpacked of a picture; here an unpacked copy of every sheet was 70 MB for nothing
        ('  // read the pixels on a throwaway CPU canvas:', '  return frozen(__recolor(c, src, sx, sy, sw, sh, params));\n  // read the pixels on a throwaway CPU canvas:', 1)],      # done in C, on the drawing thread, without the dots going through the script (three times 20 MB for a wall's)
    'src/core/gearart.js': [("    loadImage(HELMET_DIR[set] + 'atlas.webp' + V),", '    null,', 1), ('if (img.width !== meta.frame[0] * meta.cols || img.height < meta.frame[1] * meta.designs.length) {', 'if (img) {', 1),      # (its helmets: a sheet a class)
        ('helmetColumn(helmetHelms.img, hmeta, hmeta.classes.indexOf(cls))', "helmetColumn(await loadImage(HELMET_DIR[helmetDirOf(cls)] + 'atlas_' + cls + '.webp' + V), hmeta, 0)", 1), ("HELMET_DIR[helmetDirOf(cls)] + 'atlas_hd.webp'", "HELMET_DIR[helmetDirOf(cls)] + 'atlas_hd_' + cls + '.webp'", 1), ('function channel(img) {', 'function cells(img) { const c = makeCanvas(img.width, img.height), x = c.getContext(\'2d\', { willReadFrequently: true }); x.drawImage(img, 0, 0); return { width: img.width, height: img.height, at: (l, t, w, h) => x.getImageData(l, t, w, h).data }; }      // a sheet that is asked for one drawing at a time: the player keeps it packed\nfunction channel(img) {', 1),
        ('armor: pixels(a), amask: channel(am),', 'armor: cells(a), amask: cells(am),', 1), ('return { atlas, boxes };', 'return { atlas: { at: (l, t, w, h) => x.getImageData(l, t, w, h).data }, boxes };', 1), ('let art = data.atlas.data, sy2 = sy;', 'let art = hdImg ? null : data.atlas.at(0, sy, cw, ch), sy2 = 0;', 1),
        ('const sx = ((id - 1) % meta.cols) * fw, sy = Math.floor((id - 1) / meta.cols) * fh, aw = armor.width;', 'const cx = ((id - 1) % meta.cols) * fw, cy = Math.floor((id - 1) / meta.cols) * fh, sx = 0, sy = 0, aw = fw, Ad = armor.at(cx, cy, fw, fh), Md = amask.at(cx, cy, fw, fh);', 1), ('armor.data[', 'Ad[', 4), ('!amask[si]', '!Md[si * 4]', 1),
        ('const m = (u, v) => amask[(oy + clamp(v, 0, fh - 1)) * armor.width + ox + clamp(u, 0, fw - 1)] / 255;', 'const Md = amask.at(ox, oy, fw, fh), m = (u, v) => Md[(clamp(v, 0, fh - 1) * fw + clamp(u, 0, fw - 1)) * 4] / 255;', 1),
        ('t.drawImage(hdImg, sx, sy, cw, ch, 0, 0, cw, ch);', 't.drawImage(hdImg, 0, sy, cw, ch, 0, 0, cw, ch);', 1)],
    'src/core/assets.js': [('  return Promise.all([\n    loadEnemyArt()', '  if (dungeon) for (const k of Object.keys(A.biomeSets)) if (!k.startsWith(biome.id + \'|\')) delete A.biomeSets[k];\n  return Promise.all([\n    loadEnemyArt()', 1), ('while (keys.length >= 2) delete', 'while (keys.length >= 1) delete', 1)],      # (what a level is made of it holds itself: this is only for coming back)
    'src/core/audio.js': [('.mp3`', '.ogg`', 5), ('audio/mpeg', 'audio/ogg', 1)],
    'src/ui/titlefx.js': [('const dpr = Math.min(LITE ? 1.5 : 2, window.devicePixelRatio || 1);', 'const dpr = 2 / Math.max(2, Math.round(Math.min(r.width, r.height) / 240));', 1)],      # its flames are squares of 4.5 dots: drawn as 2, and made larger by the chip (a fifth of the dots)
    'src/data/biomes.js': [("'amber', 'serpentine_tower']", "'amber']", 1), ("3: ['mountainside', 'snowy_summit', ", '3: [', 1)],
    'src/ui/screens.js': [("G.touch ? 'Tap to awaken' : 'Click to awaken'", "'Press any button'", 1), ("${G.touch ? 'Tap anywhere to continue' : 'Click anywhere to continue'}", 'Press A to continue', 1), ('Rough draft · placeholder art · ', 'Rough draft · placeholder art · ', 1),
        ("return 'progress saves in this browser'", "return 'your heroes are kept on this console'", 1), (r'<div><b style="color:#ffe2a0">PC</b></div>.*?(?=<div><b style="color:#ffe2a0">While the hero plays)', HELP, 1), (r'<div><b style="color:#ffe2a0">Mobile</b></div>.*?(?=<div><b style="color:#ffe2a0">Goal)', '', 1),
        ('Click or tap <b', 'Walk up to <b', 1), ('saved in this browser could', 'saved on this console could', 2), ('Free some browser storage (or use another browser) and reload.', 'Make room on the card and start it again.', 1), ("Backups can\\'t be opened in this browser.", "Backups can\\'t be opened.", 2),
        ('<label>Cloud save (Google account)</label><button class="btn small" data-cloud>', '<label style="display:none"></label><button style="display:none" data-cloud>', 1), (r'<label title="Watch the game through the hero.*?data-k="firstPerson"[^\n]*\n', '', 1), (r'<label title="Shockwaves bend the scene[^\n]*\n', '', 1), (r'<label>Standard skill bar on mobile[^\n]*\n', '', 1),
        (', [\'model\', \'Equipped sword (3D)\'], [\'runeblade\', \'Runeblade\']', '', 1), ('&quot;Click to awaken&quot;', 'the first button', 1)],
    'src/ui/vendor.js': [('Drop a backpack item here to sell · Right-click an item to sell it', 'X sells the item you are on · or pick it up with Y and drop it here', 1), ('. Right-click one in your bag to write on it.', '. Press X on one in your bag to write on it.', 1)],
    'src/ui/jewelbox.js': [('Drop a gem or rune here to store it · Right-click a stored gem to take it', 'X takes a stored gem out · pick one up with Y and drop it here to store it', 1), ('Right-click to take', 'X takes it', 1)],
    'src/ui/stash.js': [('Drop a backpack item here to store it · Right-click a stored item to take it', 'X moves an item in or out · or pick it up with Y and drop it here', 1)],
    'src/ui/ui.js': [("'Close (Esc)'", "'Close (B)'", 1)],
    'src/ui/talents.js': [('Click to inspect · double/right-click to spend · ', 'A: look at it · X: spend a point · ', 1), ('Active Skills (K)', 'Active Skills', 1), ('Skill Tree (K)', 'Skill Tree', 1), ('Right-click or double-click to learn', 'X learns it', 1), ("'Passive Talents (T)'", "'Passive Talents'", 1)],
    'src/ui/skills.js': [("'Shift-click: +5 · Ctrl-click: as many as it takes'", "''", 1), ("'Shift-click: +5 · Ctrl-click: max'", "''", 1), ('Talents (T)', 'Talents', 1), ('Talent Tree (T)', 'Talent Tree', 1), (r"G\.touch \? 'Tap a skill to inspect, upgrade & assign' : '[^']*'", "'A: look at a skill, learn it, give it a button · X: learn it at once'", 1),
        ('Drag one onto a skill bar slot (LMB, `, 1–9, 0, -, =, RMB) or hover/tap it to assign a slot.', 'Press A on one to give it a button.', 1)],
    'src/gfx/castle.js': [('loading=null;recolored.clear();}', 'loading=null;recolored.clear();cutCache.clear();tentCache.clear();flipCache.clear();scaledCache.clear();}', 1)],      # what was cut from a castle's sheets goes with them: it held on to one set of them for each colour a castle comes in
    # A blurred shadow takes two more canvases of the whole screen: under a speech bubble that was 7 MB made, painted and sent to the chip for every picture somebody talks in. Three soft rims look the same
    'src/game/townspeech.js': [("ctx.shadowColor='rgba(0,0,0,.55)';ctx.shadowBlur=6;ctx.shadowOffsetY=2;", "ctx.fillStyle='rgba(0,0,0,.16)';for(const g of [4.5,2.5,1]){rounded(bx-3-g,by-1-g,width+6+2*g,height+6+2*g,radius+2+g);ctx.fill();}", 1)],
    'src/gfx/runeblade3d.js': [("if (typeof Image === 'undefined') {", 'if (true) {', 1)],      # its sheets are a 3D model's, and not packed: the flat blade, at once
    'src/gfx/grubs3d.js': [("ctx.lineWidth = 2; ctx.shadowColor = col; ctx.shadowBlur = 5;", "ctx.lineWidth = 2;", 1)],
    'src/gfx/fxkit.js': [('if (G.settings && G.settings.distort === false) return', 'if (!__bend || (G.settings && G.settings.distort === false)) return', 2),      # shockwaves and heat bend a copy of the screen: a chip like the Pi 3's would have to put the whole picture down and take it up again for each. A Pi 5's can (`__bend`, ctx.js: nothing elsewhere)
        ('grab = makeCanvas(Math.max(sw, grab ? grab.width : 0), Math.max(sh, grab ? grab.height : 0));', 'grab = __chip(makeCanvas(Math.max(sw, cv.width, grab ? grab.width : 0), Math.max(sh, cv.height, grab ? grab.height : 0)));', 2),      # as large as it will ever be, and the chip's
        ("      ctx.save();\n      ctx.beginPath(); ctx.ellipse(cx, cy, R, R * ISO, 0, 0, TAU); ctx.ellipse(cx, cy, Math.max(1, r - bw), Math.max(1, (r - bw) * ISO), 0, 0, TAU, true); ctx.clip();\n      ctx.drawImage(grab, bx0 - x0, by0 - y0, w, h, cx - (cx - bx0) * m, cy - (cy - by0) * m, w * m, h * m);\n      ctx.restore();\n", "      __bend(ctx, grab, bx0 - x0, by0 - y0, w, h, cx - (cx - bx0) * m, cy - (cy - by0) * m, w * m, h * m, cx, cy, R, R * ISO, Math.max(1, r - bw), Math.max(1, (r - bw) * ISO));\n", 1),
        ("    ctx.save();\n    ctx.beginPath(); ctx.ellipse(cx, cy, r1 * s, r1 * s * ISO, 0, 0, TAU);\n    if (r0 > 0) ctx.ellipse(cx, cy, r0 * s, r0 * s * ISO, 0, 0, TAU, true);\n    ctx.clip();\n", "", 1), ("    ctx.drawImage(grab, 0, 0, g.sw, g.sh, ox, oy, g.sw * m, g.sh * m);\n    ctx.restore();\n", "    __bend(ctx, grab, 0, 0, g.sw, g.sh, ox, oy, g.sw * m, g.sh * m, cx, cy, r1 * s, r1 * s * ISO, r0 * s, r0 * s * ISO);\n", 1)],
    'src/ui/macros.js': [(': click to take it out', ': A takes it out', 1)],
    'src/ui/itemui.js': [("Right-click or use 'Lock & Equip'", "Use 'Lock & Equip'", 1), ("${G.touch ? 'Tap' : 'Right-click'} or select <b>", 'Choose <b>', 1), ("${G.touch ? 'Tap' : 'Click'} <b>Break the Seal</b>, or the SEALED button on the HUD.", 'Choose <b>Break the Seal</b>.', 1)],
    'src/ui/hud.js': [("Key ${{ hp: 'Z', mp: 'X', rejuv: 'R', fury: 'V' }[map]} · Buy", "${{ hp: 'LB', mp: '◀', rejuv: '▲', fury: '▶' }[map]} · Buy", 1), ("${G.touch ? 'tap' : 'click'} the ground", 'A strikes', 1), ('Click to choose a skill, or drag one here from the Skill Book (B).', 'A: choose a skill for it.', 1), ("`Key [${SLOT_LABELS[map]}] · Click to change`", "`[${SLOT_LABELS[map]}] · A: change it`", 1),
        ("(F)</b>", '</b>', 1), ("Press F or click to arm, then ${G.touch ? 'tap' : 'click'} where to strike.", 'View, then Smite: aim with the left stick, A strikes.', 1), ('(left-click skill)', '(the A button)', 1)],
    'src/ui/inventory.js': [("'Right-click to load into a Tab' : it.inked ? 'Right-click to read' : 'Right-click to write on it'", "'X to load into a Tab' : it.inked ? 'X to read' : 'X to write on it'", 1), ("'Shift-click: +5 · Ctrl-click: every point'", "''", 1)],
    'src/ui/reliquary.js': [('Drop a backpack item here to store it · Tap a stored item to inspect it', 'X moves an item in or out · A looks at it', 1)], 'src/ui/sheets.js': [('right-click to take it out', 'X takes it out', 1)],
    'src/game/autoplay.js': [("${G.touch ? 'Use the controls to take over for a moment; tap Auto to stop.' : 'Move or click to take over for a moment; P or the Auto button stops it.'}", 'Move to take over for a moment; hold the left stick in to stop it.', 1), ('tap one to choose.', 'walk into another to choose that.', 1), ('Tap SEALED (or open them in the inventory)', 'Open them in the bag', 1)],
    'src/game/critters.js': [("${G.touch ? 'Tap' : 'Click'} it before", 'Walk up to it and press A before', 1)],
    'src/ui/loading.js': [('async hide(opts = {}) {', 'async hide(opts = {}) { __sweep();', 1), ('Hold Shift to attack in place, or configure Skill Macros', 'Hold the left stick in to let the hero play by himself, or set up Skill Macros', 1)],
    'src/ui/heresies.js': [('for every hero on this browser', 'for every hero on this console', 1)], 'src/ui/marks.js': [('Every hero on this browser', 'Every hero on this console', 1)], 'src/ui/rifts.js': [('Your best on this browser', 'Your best on this console', 1)],
    'src/game/smite.js': [("press ${ult.title} (F), then ${G.touch ? 'tap' : 'click'} where to strike.", 'View, then Smite, and aim.', 1), ("${G.touch ? 'Tap' : 'Click'} where to strike", 'Aim with the left stick, A strikes', 1)],
    'src/game/raid.js': [('your MADNESS (G) before', 'your MADNESS (View) before', 1), ('unleash it now (G)', 'unleash it now (View)', 1), ('press G (or the MADNESS button)', 'View, then Madness,', 1)],
    'src/game/game.js': [('  buildDungeon(depth, biome, mix = null) {', '  buildDungeon(depth, biome, mix = null) { __sweep();', 1), ('open the Skill Tree (K) to', 'open the Skill Tree (View, then Skills) to', 1), (r"if \(!G\.touch\) UI\.log\('Left-click to move/attack[^\n]*", "if (1) UI.log('Left stick: walk. A: strike, take, talk. X, Y, B, RT, RB: skills. LB: healing potion. View: your bag and all the rest.');", 1), ('Use Hearthstone (H) to escape', 'Use the Hearthstone (View) to escape', 1),
        ("hidden = (id) => id.startsWith('cv_')", f"flat = {NO3D}, hidden = (id) => flat.includes(id) || id.startsWith('cv_')", 1), ('Object.values(REGIONS).flatMap(', 'Object.values(REGIONS).filter((r) => !flat.includes(r.id)).flatMap(', 1), (r"\+ SEA_VARIANTS\.map\(.*?\)\.join\(''\) \+ '</optgroup>'", "+ '</optgroup>'", 1),
        (' (three.js could not be loaded)', '', 3)],
    'index.html': [('<link rel="stylesheet" href="css/style.css">', '<link rel="stylesheet" href="css/style.css">\n<link rel="stylesheet" href="css/pad.css">', 1), (r'<link rel="preconnect"[^\n]*\n', '', 2), (r'<link href="https://fonts[^\n]*\n', '', 1), (r'(title="[^"]*?) \((?:[A-Z]|Esc)\)', r'\1', 11)],
}
# what of assets/ goes along: the folders the game asks for something of; the rest of it is what these were made from, or is only for what is built in three dimensions
KEEP = ('audio', 'fx', 'props', 'sprites', 'tiles', 'ui'); SKIP = re.compile(r'generated_sources|\.(md|zip|glb|psd|txt)$|^fx/runeblade/|^audio/inst/')
def change():
    t = Path(tempfile.mkdtemp(prefix='vs-')); shutil.copytree(G / 'src', t / 'src'); (t / 'tools').mkdir(); [shutil.copy(f, t / 'tools') for f in (G / 'tools').iterdir() if f.suffix in ('.js', '.mjs')]; [shutil.copy(G / f, t) for f in ('index.html',)]; bad = 0
    for f, l in CHANGES.items():
        s = (t / f).read_text()
        for a, b, n in l:
            plain = s.count(a)      # (words are looked for as they are; what is found nowhere so is a pattern)
            if plain: k, s = plain, s.replace(a, b)
            else:
                try: s, k = re.subn(a, b.replace('\\', '\\\\') if '\\1' not in b else b, s, flags=re.S)
                except re.error: k = 0
            if k != n: bad += 1; print(f'FAULT {f}: {k} times and not {n}: {a[:90]}')
        (t / f).write_text(s)
    for a, b, n in ALL:
        k = 0
        for f in (t / 'src').rglob('*.js'):
            s = f.read_text(); c = s.count(a); k += c; c and f.write_text(s.replace(a, b))
        if k != n: bad += 1; print(f'FAULT anywhere: {k} times and not {n}: {a}')
    if bad: sys.exit(1)
    return t
def scripts():
    t = change(); shutil.copy(H / 'pad.js', t); O.mkdir(parents=True, exist_ok=True); shutil.copy(t / 'index.html', O); (O / 'css').mkdir(exist_ok=True); shutil.copy(G / 'css/style.css', O / 'css'); shutil.copy(H / 'pad.css', O / 'css'); shutil.copytree(H / 'fonts', O / 'fonts', dirs_exist_ok=True, ignore=shutil.ignore_patterns('*.txt', '*.md'))
    r = subprocess.run([os.environ.get('ESBUILD', str(H.parent.parent / 'build/esbuild')), '--bundle', '--format=iife', '--external:three', '--external:three/addons/*', '--minify-whitespace', '--minify-syntax', '--target=es2022', '--charset=ascii', '--log-override:duplicate-object-key=silent', '--log-level=error', f'--outfile={O}/game.js'], cwd=t, input=(H / 'entry.js').read_bytes()); shutil.rmtree(t); r.returncode and sys.exit(1); print(f'game.js: {(O / "game.js").stat().st_size >> 10} KB')
def ogg(m):
    f, o = m; w = subprocess.run(['mpg123', '-q', '-s', '--no-control', '-w', '-', str(f)], stdin=subprocess.DEVNULL, capture_output=True); r = subprocess.run(['oggenc', '-Q', '-s', '1', '-q', '3' if '/sfx/' in str(f) else '4', '-o', str(o), '-'], input=w.stdout, capture_output=True)
    if r.returncode or not o.exists() or o.stat().st_size < 200: print(f'FAULT {f}: {w.stderr.decode()[-200:]}{r.stderr.decode()[-200:]}'); return 1
    return 0
def assets():
    A = G / 'assets'; n = z = 0; snd = []
    for f in sorted(A.rglob('*')):
        r = str(f.relative_to(A)); o = O / 'assets' / r
        if not f.is_file(): continue
        if f.suffix == '.mp3' and r.startswith('audio/') and not SKIP.search(r): o = o.with_suffix('.ogg'); o.parent.mkdir(parents=True, exist_ok=True); snd.append((f, o)); continue
        if SKIP.search(r) or r.split('/')[0] not in KEEP: continue
        o.parent.mkdir(parents=True, exist_ok=True); shutil.copyfile(f, o); n += 1; z += f.stat().st_size
    from PIL import Image; Image.MAX_IMAGE_PIXELS = None
    for d in ('helmets', 'helmets_martial'):      # a class's column of the helmets by itself: the game takes one out of the sheet, and the whole sheet is 54 MB
        D = O / 'assets/sprites/gear' / d; m = json.loads((D / 'index.json').read_text()); w = m['frame'][0]
        for f in ('atlas', 'atlas_hd'):
            im = Image.open(D / f'{f}.webp').convert('RGBA'); [im.crop((i * w, 0, i * w + w, im.height)).save(D / f'{f}_{c}.webp', lossless=f == 'atlas', quality=100 if f == 'atlas' else 92, method=4) for i, c in enumerate(m['classes'])]; (D / f'{f}.webp').unlink()
    big = []      # what a machine of 1 GB reads at half its size (games/page/load.c: ld_rough): the sheets of more than two million dots, three where they are creatures. The town's houses are drawn at nearly their size: not they
    for f in (O / 'assets').rglob('*'):
        if f.suffix in ('.webp', '.png') and '/tiles/town/' not in str(f):
            with Image.open(f) as im: im.width * im.height > (2 if '/tiles/' in str(f) else 3) << 20 and big.append(str(f.relative_to(O)))
    (O / 'coarse').write_text('\n'.join(sorted(big)) + '\n'); print(f'{len(big)} large sheets')
    with ThreadPoolExecutor(os.cpu_count()) as p: bad = sum(p.map(ogg, [m for m in snd if not m[1].exists()]))
    print(f'{n} files, {z >> 20} MB; {len(snd)} sounds, {sum(o.stat().st_size for _, o in snd if o.exists()) >> 20} MB'); bad and sys.exit(1)
if 'scripts' in WHAT: scripts()
if 'assets' in WHAT: assets()
