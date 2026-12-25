#!/usr/bin/env python3
# data.py <the game's data folder> <where ours goes>: SuperTuxKart's data for a small machine. Its renderer for old graphics chips draws neither
# bumps nor gloss, so their pictures stay behind; what is wider than 512 points is made smaller (its own default there), a sky 1024, a track's photo 320; what
# hides nothing behind its colours becomes a JPEG under the name it had (the game looks at what a file holds when its name misleads), and one
# with a see-through part a JPEG with that part, packed, after its end (jpeg.cpp reads both)
import os, re, shutil, struct, sys, zlib
from io import BytesIO
from multiprocessing import Pool
from PIL import Image
A, B = sys.argv[1], sys.argv[2]
PIC = ('.png', '.jpg', '.jpeg')
OUT = ('replay/benchmark_black_forest.replay', 'gamerzilla', 'cacert.pem', 'supertuxkart.icns', 'supertuxkart.ico', 'supertuxkart_1024.png', 'net.supertuxkart.SuperTuxKart.metainfo.xml', 'supertuxkart.desktop',
       'ttf/NotoColorEmoji.ttf', 'po/extract_strings_from_XML.py', 'po/update_pot.sh', 'po/pull_from_transifex.sh', 'optimize_data.sh', 'library/stklib_beachWomen_a')
GONE = re.compile(r'(_normal|_gloss|seagloss|_specular|_spec)\.\w+$')


def names():  # the pictures only a better renderer reads, those of the skies, those whose see-through part means nothing here, and every word of every file
    used, extra, sky, flat, veil, photo, words = set(), set(), set(), set(), set(), set(), []
    for d, _, fs in os.walk(A):
        for f in fs:
            p = os.path.join(d, f)
            if f.lower().endswith(PIC + ('.ogg', '.ttf', '.otf', '.po', '.pem')):
                continue
            b = open(p, 'rb').read().lower()
            words.append(b)
            if f.endswith(('.spm', '.b3d')):  # what a model itself wears, whatever its name says
                used.update(n.decode() for n in re.findall(rb'[\w.()+ -]+?\.(?:png|jpe?g)', b))
            if not f.endswith('.xml'):
                continue
            t = b.decode('utf-8', 'replace')
            for m in re.findall(r'<material\b[^>]*>', t):
                a = dict(re.findall(r'([\w-]+)\s*=\s*"([^"]*)"', m))
                for k, v in a.items():
                    if k in ('name', 'uv-two-tex', 'mask', 'colorization-mask'):
                        used.add(v)
                    elif k in ('normal-map', 'gloss-map') or k.startswith('tex-layer'):
                        extra.add(v)
                plain = a.get('shader', '') in ('solid', 'normalmap', 'normal_map', 'unlit', 'decal', 'splatting') and not a.get('colorizable', 'n').startswith('y')
                (flat if plain else veil).add(a.get('name', ''))
            if f == 'track.xml':
                photo.update(os.path.join(d, x) for x in re.findall(r'\bscreenshot\s*=\s*"([^"]*)"', t))
            for m in re.findall(r'<sky-(?:box|dome)\b[^>]*texture\s*=\s*"([^"]*)"', t):
                sky.update(m.split())
            for m in re.findall(r'<spherical-harmonics\b[^>]*textures?\s*=\s*"([^"]*)"', t):
                extra.update(m.split())
    for d, _, fs in os.walk(os.path.join(A, '..', 'src')):
        words += [open(os.path.join(d, f), 'rb').read().lower() for f in fs if f.endswith(('.cpp', '.hpp'))]
    return extra - used - sky, sky, (flat - veil) | sky, photo, used, b'\n'.join(words)


def one(job):  # -> what it was, what it is
    src, dst, most, flat = job
    raw = open(src, 'rb').read()
    im = Image.open(BytesIO(raw))
    if im.mode in ('P', 'PA', 'LA', 'La', 'I;16', 'I', '1') or 'transparency' in im.info:
        im = im.convert('RGBA')
    elif im.mode not in ('RGB', 'RGBA', 'L'):
        im = im.convert('RGB')
    if im.mode == 'L':
        im = im.convert('RGB')
    if im.mode == 'RGBA' and (flat or im.getchannel('A').getextrema()[0] == 255):
        im = im.convert('RGB')
    w, h = im.size
    big = max(w, h) > most
    if big:
        k = most / max(w, h)
        n = (max(1, round(w * k)), max(1, round(h * k)))
        im = Image.merge(im.mode, [c.resize(n, Image.LANCZOS) for c in im.split()])  # each for itself: what lies under the see-through part keeps its colour
    out = BytesIO()
    if im.mode == 'RGB':
        if min(im.size) >= 32:
            im.save(out, 'JPEG', quality=88, optimize=True)
        else:
            im.save(out, 'PNG', optimize=True)
    else:
        im.save(out, 'PNG', optimize=True)
        if min(im.size) >= 64 and len(out.getvalue()) > 20000:
            two = BytesIO()
            im.convert('RGB').save(two, 'JPEG', quality=88, optimize=True)
            a = zlib.compress(im.getchannel('A').tobytes(), 9)
            two.write(struct.pack('<4sIII', b'VVAL', im.width, im.height, len(a)) + a)
            if len(two.getvalue()) < len(out.getvalue()) * 0.75:
                out = two
    new = out.getvalue()
    if not big and len(new) >= len(raw) * 0.9:
        new = raw
    open(dst, 'wb').write(new)
    return len(raw), len(new)


def main():
    extra, sky, flat, photo, used, words = names()
    jobs, left = [], [0, 0]
    for d, ds, fs in os.walk(A):
        r = os.path.relpath(d, A)
        r = '' if r == '.' else r + '/'
        ds[:] = sorted(x for x in ds if r + x not in OUT)
        os.makedirs(os.path.join(B, r), exist_ok=True)
        for f in sorted(fs):
            p, low = os.path.join(d, f), f.lower()
            if r + f in OUT or low.endswith(('.pot', '.sh', '.py', '.blend', '.xcf')):
                continue
            q = os.path.join(B, r + f)
            if not low.endswith(PIC):
                shutil.copyfile(p, q)
                if r + f == 'tracks/gran_paradiso_island/scene.xml':  # the bathers in next to nothing: an island for the whole family
                    t, n = re.subn(r'  <library name="stklib_beachWomen_a"[^>]*>\s*</library>\n', '', open(q, encoding='utf-8').read())
                    assert n and 'beachWomen' not in t
                    open(q, 'w', encoding='utf-8').write(t)
                if r + f == 'stk_config.xml':  # the coloured signs of the mobile phone: their font cannot be read here
                    t = open(q, encoding='utf-8').read()
                    assert 'color-emoji-ttf="NotoColorEmoji.ttf"' in t
                    open(q, 'w', encoding='utf-8').write(t.replace('color-emoji-ttf="NotoColorEmoji.ttf"', 'color-emoji-ttf=""'))
                continue
            own = r.startswith(('gui/', 'skins/'))
            if not own and (low in extra or (GONE.search(low) and low not in sky and low not in used) or (r.startswith('textures/') and low.encode() not in words)):
                left[0] += 1
                left[1] += os.path.getsize(p)
                continue
            jobs.append((p, q, 1024 if own or low in sky else 320 if p in photo else 512, low in flat and not own))
    with Pool() as pool:
        s = pool.map(one, jobs, 8)
    print(f'{len(jobs)} pictures, {sum(x[0] for x in s) >> 20} -> {sum(x[1] for x in s) >> 20} MB; {left[0]} left out, {left[1] >> 20} MB')


if __name__ == '__main__':
    main()
