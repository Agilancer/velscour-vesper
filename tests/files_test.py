#!/usr/bin/env python3
"""Files: the one who does the work (src/files.c, build/vesper-files) tried alone against everything it must refuse and everything it must get right, and the page (src/ui/files.c) by its buttons on a desk.
   python3 tests/files_test.py          the helper: its guards, hostile names, clashes, links, a stop half way, no room. Ten seconds
   python3 tests/files_test.py desk     the page, on a desk of its own (tools/desk.sh), with sticks that are folders. A minute
   sudo python3 tests/files_test.py mount   as root, with a drive that is really laid out to be read only: it is written to, and is only-read again afterwards. Needs mkfs.ext4 (and mkfs.vfat if there is one)"""
import os, pathlib, shutil, signal, subprocess, sys, tempfile, threading, time
here = pathlib.Path(__file__).resolve().parent; ROOT = here.parent; HELP = ROOT / 'build/vesper-files'; bad = 0; mode = sys.argv[1] if len(sys.argv) > 1 else 'helper'
def ok(what, good, more=''):
    global bad; bad += not good; print('ok   ' if good else 'FAULT', what, '' if good else f'  ({more})', flush=True)
def until(f, s=12):
    t = time.time()
    while time.time() - t < s:
        if f(): return True
        time.sleep(.05)
    return False

# ---- the helper alone ----
T = pathlib.Path(tempfile.mkdtemp(prefix='vvfiles-')); DATA = T / 'data'; RUN = pathlib.Path(tempfile.mkdtemp(prefix='vvfiles-', dir='/dev/shm' if os.path.isdir('/dev/shm') else None)) / 'run'; USB = RUN / 'usb'; CARD = DATA / 'card'
ENV = {**os.environ, 'VV_DEV': '1', 'VV_DATA': str(DATA), 'VV_RUN': str(RUN)}
def status(): return dict(l.split('=', 1) for l in (RUN / 'files.status').read_text(errors='replace').split('\n') if '=' in l) if (RUN / 'files.status').exists() else {}
def job(op, rule, to, *things, env=None, answer=None, stop_at=None, raw=None):
    """one errand; returns how it left and what it said last. answer: what to say when it asks; stop_at: a phase, or seconds, after which it is told to stop"""
    (RUN / 'files.job').write_bytes(raw if raw is not None else b''.join((x if isinstance(x, bytes) else os.fsencode(str(x))) + b'\0' for x in (op, rule, to, *things))); (RUN / 'files.status').unlink(missing_ok=True); p = subprocess.Popen([str(HELP)], env={**ENV, **(env or {})}, stderr=subprocess.DEVNULL); asked = []
    def watch():
        while p.poll() is None:
            s = status()
            if s.get('phase') == 'asking' and s.get('ask'):
                asked.append(s['ask'])
                if stop_at == 'asking': p.send_signal(signal.SIGTERM); return
                if answer: (RUN / 'files.answer').write_text(answer if isinstance(answer, str) else answer.pop(0)); time.sleep(.12)
            time.sleep(.01)
    w = threading.Thread(target=watch); w.start()
    if isinstance(stop_at, float): time.sleep(stop_at); p.send_signal(signal.SIGTERM)
    try: code = p.wait(30)
    except subprocess.TimeoutExpired: p.kill(); code = -9
    w.join(); s = status(); s['asked'] = asked; return code, s
def put(p, d=b'x'): p = pathlib.Path(os.fsdecode(p)); p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(d); return p
def parts(): return [str(p) for r in (DATA, RUN) for p in r.rglob('.vesper-part-*')]
def fresh():
    for d in (DATA, RUN): shutil.rmtree(d, ignore_errors=True)
    for d in (DATA / 'roms/snes', DATA / 'home', DATA / 'library', USB / 'sda1', CARD / 'roms', CARD / 'overlays'): d.mkdir(parents=True)
    put(DATA / 'settings.conf', b'volume=70\n'); put(DATA / 'library/aces.game', b'title=Aces\n'); put(CARD / 'config.txt', b'arm_64bit=1\n'); put(CARD / 'kernel8.img', b'k' * 999); put(CARD / 'vesper.txt', b'country=US\n'); put(CARD / 'bcm2712-rpi-5-b.dtb'); put(CARD / 'notes.txt', b'mine')

def helper():
    if not HELP.exists(): print('build/vesper-files is not built: make'); sys.exit(2)
    two = os.stat(T).st_dev != os.stat(RUN.parent).st_dev; fresh(); S = DATA / 'roms/snes'; U = USB / 'sda1'
    # a file, a folder, and names that are somebody else's data
    a = put(S / 'Amber Keep (USA).sfc', os.urandom(300000)); os.utime(a, (1500000000, 1500000000)); c, s = job('copy', 'ask', U, a); ok('a file is copied to a stick, whole, with its date', c == 0 and (U / a.name).read_bytes() == a.read_bytes() and int((U / a.name).stat().st_mtime) == 1500000000 and s.get('phase') == 'done' and s.get('n') == '1', (c, s))
    ok('and nothing is left beside it', not parts(), parts()); odd = [b'with space', b'quo"te\'s', b'new\nline', b'semi;colon $(touch pwned) `id`', b'-rf', b'broken \xff\xfe utf8', b'\xe2\x98\x83 snow', b'x' * 255]; tree = S / 'tree'
    for i, n in enumerate(odd): put(os.fsencode(tree) + b'/' + n + (b'/in/' + n if i % 2 else b''), bytes([65 + i]) * (i * 1000 + 1))
    c, s = job('copy', 'ask', U, tree); got = sorted(os.listdir(os.fsencode(U / 'tree'))); ok('a folder of hostile names is copied name for name: spaces, quotes, a new line, broken letters, 255 of them', c == 0 and got == sorted(odd) and (pathlib.Path(os.fsdecode(os.fsencode(U / 'tree') + b'/' + odd[1] + b'/in/' + odd[1]))).read_bytes() == b'B' * 1001, (c, s, got))
    ok('no name was ever handed to a shell', not list(T.rglob('pwned')) and not pathlib.Path('pwned').exists()); ok('the status is whole lines, whatever the name', all('\n' not in v for v in status().values()))
    c, s = job('copy', 'ask', U, os.fsencode(tree) + b'/' + odd[2]); ok('a thing whose own name has a new line in it is found', c == 0 and os.path.exists(os.fsencode(U) + b'/' + odd[2]), (c, s))
    # a drive that holds fewer names
    fat = {'VV_STRICT': '1'}; shutil.rmtree(U / 'tree'); c, s = job('copy', 'ask', U, tree, env=fat); ok('on a drive that any computer reads, a name it cannot hold is said before anything is begun', c == 2 and not (U / 'tree').exists() and 'cannot hold' in s.get('error', ''), (c, s))
    c, s = job('mkdir', '-', U, 'what?', env=fat); ok('and a folder cannot be called so there', c == 2 and 'cannot hold' in s.get('error', ''), (c, s)); c, s = job('mkdir', '-', U, 'ends in a dot.', env=fat); ok('nor end in a dot', c == 2, (c, s))
    big = S / 'big.iso'; f = open(big, 'wb'); f.truncate(0x100000001); f.close(); c, s = job('copy', 'ask', U, big, env=fat); ok('a file of more than 4 GB is not begun on a FAT drive', c == 2 and '4 GB' in s.get('error', '') and not (U / 'big.iso').exists(), (c, s))
    free = os.statvfs(U).f_bavail * os.statvfs(U).f_frsize; f = open(big, 'wb'); f.truncate(free + (1 << 30)); f.close(); c, s = job('copy', 'ask', U, big); ok('not enough room is said before it begins', c == 2 and 'Not enough room' in s.get('error', '') and not (U / 'big.iso').exists() and not parts(), (c, s)); big.unlink()
    # what is the console's own
    for what, j in (('its settings cannot be deleted', ('delete', '-', '', DATA / 'settings.conf')), ('its library cannot be moved away', ('move', 'ask', U, DATA / 'library')), ('nothing can be put into its library', ('copy', 'ask', DATA / 'library', a)), ('nor a folder made there', ('mkdir', '-', DATA / 'library', 'x')), ('nor a thing in it renamed', ('rename', '-', DATA / 'library/aces.game', 'b.game')),
                    ('what the card starts from cannot be deleted', ('delete', '-', '', CARD / 'config.txt')), ('nor its kernel', ('delete', '-', '', CARD / 'kernel8.img')), ('nor a device tree renamed', ('rename', '-', CARD / 'bcm2712-rpi-5-b.dtb', 'x.txt')), ('nor anything put among its overlays', ('copy', 'ask', CARD / 'overlays', a)), ('nor a file of ours given one of those names', ('rename', '-', CARD / 'notes.txt', 'cmdline.txt')),
                    ('nor a folder called start4.elf made', ('mkdir', '-', CARD, 'start4.elf')), ('the system is not written to', ('copy', 'ask', T, a)), ('nor deleted from', ('delete', '-', '', put(T / 'system-file'))), ('a path with .. in it is no path', ('delete', '-', '', str(S) + '/../../settings.conf')), ('nor one that is not whole', ('delete', '-', '', 'data/roms')), ('a place itself is not deleted', ('delete', '-', '', U)), ('nor the folder of all sticks', ('delete', '-', '', USB))):
        c, s = job(*j); ok(what, c == 2 and s.get('error') and (DATA / 'settings.conf').exists() and (DATA / 'library/aces.game').exists() and (CARD / 'config.txt').exists() and (CARD / 'kernel8.img').exists() and (T / 'system-file').exists() and U.exists(), (c, s))
    c, s = job('copy', 'ask', U, DATA / 'library/aces.game'); ok('but what is only to be looked at can be copied out', c == 0 and (U / 'aces.game').exists(), (c, s)); c, s = job('copy', 'ask', U, T / 'system-file'); ok('the system too', c == 0 and (U / 'system-file').exists(), (c, s))
    c, s = job('copy', 'ask', CARD / 'roms', a); c2, s2 = job('delete', '-', '', CARD / 'notes.txt', CARD / 'vesper.txt'); ok('games go onto the card\'s small part, and what is the person\'s own there is theirs', c == 0 and c2 == 0 and (CARD / 'roms' / a.name).exists() and not (CARD / 'notes.txt').exists(), (c, s, c2, s2))
    # links lead nowhere
    secret = put(T / 'secret/passwords', b'hunter2'); os.symlink(T / 'secret', S / 'door'); os.symlink(secret, S / 'lnk.sfc'); os.symlink(T / 'secret', tree / 'inner'); os.symlink(T / 'secret', USB / 'sdz9')
    c, s = job('copy', 'ask', U, S / 'door/passwords'); ok('a link in the way is not gone through', c == 2 and not (U / 'passwords').exists(), (c, s)); c, s = job('copy', 'ask', S / 'door', a); ok('nor written through', c == 2 and not (T / 'secret' / a.name).exists(), (c, s))
    c, s = job('copy', 'ask', USB / 'sdz9', a); ok('a stick that is a link is no stick', c == 2 and not (T / 'secret' / a.name).exists(), (c, s)); c, s = job('copy', 'ask', U, S / 'lnk.sfc'); ok('a link itself is left out, and that is said', c == 0 and not os.path.lexists(U / 'lnk.sfc') and s.get('left') == '1', (c, s))
    shutil.rmtree(U / 'tree', ignore_errors=True); c, s = job('copy', 'ask', U, tree); ok('so is one inside a folder', c == 0 and not os.path.lexists(U / 'tree/inner') and s.get('left') == '1', (c, s)); c, s = job('delete', '-', '', S / 'door', S / 'lnk.sfc', tree / 'inner'); ok('deleting a link takes the link, never what it leads to', c == 0 and not os.path.lexists(S / 'door') and secret.read_bytes() == b'hunter2', (c, s))
    victim = put(T / 'victim', b'whole'); os.symlink(victim, RUN / 'files.status.new'); c, s = job('mkdir', '-', U, 'made'); ok('its own notes are not written through a link either', victim.read_bytes() == b'whole' and c == 0 and (U / 'made').is_dir(), (c, s))
    (RUN / 'files.job').unlink(missing_ok=True); os.symlink(victim, RUN / 'files.job'); p = subprocess.run([str(HELP)], env=ENV, stderr=subprocess.DEVNULL); ok('and an errand that is a link is none', p.returncode == 2 and victim.exists(), p.returncode); (RUN / 'files.job').unlink(missing_ok=True)
    for what, raw in (('an empty errand is none', b''), ('nor one that is cut off', b'delete\0-\0\0' + os.fsencode(a)), ('nor a deed there is not', b'format\0-\0\0' + os.fsencode(U) + b'\0')): c, s = job(0, 0, 0, raw=raw); ok(what, c == 2 and a.exists() and U.exists(), (c, s))
    # a folder and itself
    (tree / 'sub').mkdir(); c, s = job('copy', 'ask', tree / 'sub', tree); c2, s2 = job('move', 'ask', tree / 'sub', tree); c3, s3 = job('copy', 'ask', tree, tree); ok('a folder is not put into itself, nor into what is in it', c == 2 and c2 == 2 and c3 == 2 and 'into itself' in s.get('error', '') and not (tree / 'sub/tree').exists() and not (tree / 'tree').exists(), (c, s, c2, c3))
    # a name that is there already
    b = put(S / 'Moonwell.sfc', b'new' * 100); put(U / 'Moonwell.sfc', b'old'); c, s = job('copy', 'skip', U, b); ok('skip leaves what is there', c == 0 and (U / 'Moonwell.sfc').read_bytes() == b'old', (c, s)); c, s = job('copy', 'both', U, b); ok('keep both gives the new one a number', c == 0 and (U / 'Moonwell (2).sfc').read_bytes() == b'new' * 100 and (U / 'Moonwell.sfc').read_bytes() == b'old', (c, s))
    c, s = job('copy', 'both', U, b); ok('and the next number after that', c == 0 and (U / 'Moonwell (3).sfc').exists(), (c, s)); c, s = job('copy', 'replace', U, b); ok('replace puts the new one in its place', c == 0 and (U / 'Moonwell.sfc').read_bytes() == b'new' * 100 and not parts(), (c, s))
    put(U / 'Moonwell.sfc', b'old'); put(U / a.name, b'old'); c, s = job('copy', 'ask', U, b, a, answer=['skip', 'replace']); ok('asked, it waits for the answer, one at a time', c == 0 and s['asked'] == ['Moonwell.sfc', a.name] and (U / 'Moonwell.sfc').read_bytes() == b'old' and (U / a.name).read_bytes() == a.read_bytes(), (c, s))
    put(U / 'Moonwell.sfc', b'old'); put(U / a.name, b'old'); c, s = job('copy', 'ask', U, b, a, answer='replace all'); ok('and "for all" is asked once', c == 0 and s['asked'] == ['Moonwell.sfc'] and (U / 'Moonwell.sfc').read_bytes() == b'new' * 100 and (U / a.name).read_bytes() == a.read_bytes(), (c, s))
    c, s = job('copy', 'ask', S, b); ok('pasted where it came from, it is a second one and nothing is asked', c == 0 and (S / 'Moonwell (2).sfc').read_bytes() == b'new' * 100 and not s['asked'], (c, s)); c, s = job('move', 'ask', S, b); ok('moved to where it is, it stays', c == 0 and b.exists(), (c, s))
    put(U / 'tree/extra.txt', b'kept'); put(os.fsencode(U / 'tree') + b'/' + odd[0], b'old'); c, s = job('copy', 'replace', U, tree); ok('a folder laid over one of its name is poured into it', c == 0 and (U / 'tree/extra.txt').read_bytes() == b'kept' and (pathlib.Path(os.fsdecode(os.fsencode(U / 'tree') + b'/' + odd[0]))).read_bytes() == b'A', (c, s))
    c, s = job('copy', 'both', U, tree); ok('or kept beside it', c == 0 and (U / 'tree (2)').is_dir(), (c, s)); put(U / 'swap', b'file'); (S / 'swap').mkdir(); put(S / 'swap/in', b'1'); c, s = job('copy', 'replace', U, S / 'swap'); ok('a folder takes the place of a file of its name', c == 0 and (U / 'swap/in').exists(), (c, s))
    put(S / 'swap2', b'file'); (U / 'swap2').mkdir(); put(U / 'swap2/in', b'1'); c, s = job('copy', 'replace', U, S / 'swap2'); ok('and a file that of a folder', c == 0 and (U / 'swap2').read_bytes() == b'file', (c, s))
    # moving
    m = put(S / 'move me.sfc', b'm' * 5000); ino = m.stat().st_ino; (S / 'sub').mkdir(); c, s = job('move', 'ask', S / 'sub', m); ok('on one drive a move is a new name: the same file, elsewhere', c == 0 and not m.exists() and (S / 'sub/move me.sfc').stat().st_ino == ino, (c, s))
    if two:
        c, s = job('move', 'ask', U, S / 'sub'); ok('to another drive it is copied whole, then taken away', c == 0 and not (S / 'sub').exists() and (U / 'sub/move me.sfc').read_bytes() == b'm' * 5000, (c, s))
        slow = put(S / 'slow.bin', os.urandom(6 << 20)); c, s = job('move', 'ask', U, slow, env={'VV_FILES_SLOW': '150'}, stop_at=.4); ok('stopped half way through a move, the thing is still where it was, and no half of it anywhere', c == 4 and s.get('phase') == 'stopped' and slow.stat().st_size == 6 << 20 and not (U / 'slow.bin').exists() and not parts(), (c, s, parts()))
    else: print('     (the two folders of this test are on one drive here: a move across drives is not tried)')
    slow = put(S / 'slow.bin', os.urandom(6 << 20)); c, s = job('copy', 'ask', U, slow, env={'VV_FILES_SLOW': '150'}, stop_at=.4); ok('stopped half way through a copy, no half file is left under its name, nor beside it', c == 4 and s.get('phase') == 'stopped' and not (U / 'slow.bin').exists() and not parts() and 0 < int(s.get('bytes', 0)) < 6 << 20, (c, s, parts()))
    put(U / 'first.bin', b'old'); f1 = put(S / 'first.bin', b'1'); f0 = put(S / 'aaa.bin', b'0'); (U / 'aaa.bin').unlink(missing_ok=True); c, s = job('copy', 'ask', U, f0, f1, stop_at='asking'); ok('stopped while it asks, what was done is whole and the rest untouched', c == 4 and (U / 'aaa.bin').read_bytes() == b'0' and (U / 'first.bin').read_bytes() == b'old', (c, s))
    left = put(U / '.vesper-part-1-1', b'half'); (S / 'has part').mkdir(); put(S / 'has part/.vesper-part-9-9', b'half'); put(S / 'has part/whole', b'w'); c, s = job('copy', 'ask', U, S / 'has part'); c2, s2 = job('delete', '-', '', left)
    ok('what a pulled plug left half written is never copied on, and can be deleted', c == 0 and (U / 'has part/whole').exists() and not (U / 'has part/.vesper-part-9-9').exists() and c2 == 0 and not left.exists(), (c, s, c2, s2))
    # folders, names, letting go
    c, s = job('mkdir', '-', S, 'My hacks'); c2, s2 = job('mkdir', '-', S, 'My hacks'); ok('a folder is made, once', c == 0 and (S / 'My hacks').is_dir() and c2 == 3 and 'already' in s2.get('error', ''), (c, s, c2, s2)); c, s = job('mkdir', '-', S, 'a/b'); ok('not one with a / in its name', c == 2, (c, s))
    c, s = job('rename', '-', S / 'My hacks', 'Hacks of mine'); ok('and given a new name', c == 0 and (S / 'Hacks of mine').is_dir() and not (S / 'My hacks').exists(), (c, s)); c, s = job('rename', '-', S / 'Hacks of mine', 'tree'); ok('but not one that is taken', c == 2 and (S / 'Hacks of mine').is_dir(), (c, s))
    c, s = job('rename', '-', S / 'Hacks of mine', '..'); ok('nor dots', c == 2 and (S / 'Hacks of mine').is_dir(), (c, s)); n = sum(1 for _ in (U / 'tree').rglob('*')) + 1; c, s = job('delete', '-', '', U / 'tree', U / 'tree (2)'); ok('a folder is deleted with all that is in it, and counted', c == 0 and not (U / 'tree').exists() and not (U / 'tree (2)').exists() and int(s.get('n', 0)) >= n, (c, s, n))
    c, s = job('delete', '-', '', S / 'gone.sfc'); ok('what is not there any more is said', c == 2 and 'not there' in s.get('error', ''), (c, s)); c, s = job('eject', '-', '', U); ok('a stick that is let go is marked as gone', c == 0 and (RUN / 'usb.out/sda1').exists(), (c, s)); c, s = job('eject', '-', '', DATA); ok('the card is no stick', c == 2, (c, s))

def mount():      # a drive that is really only to be read, as vesper-sticks lays it out
    if os.geteuid(): print('this part wants root: sudo python3 tests/files_test.py mount'); sys.exit(2)
    fresh(); a = put(DATA / 'roms/snes/Amber Keep.sfc', os.urandom(200000)); env = {'VV_MOUNTS': '1'}
    for kind, mk, opt in (('ext4', ['mkfs.ext4', '-q', '-F'], 'ro,nosuid,nodev,noexec,noatime,noload'), ('vfat', ['mkfs.vfat'], 'ro,nosuid,nodev,noexec,noatime,utf8=1,umask=022')):
        if not shutil.which(mk[0]): print(f'     (no {mk[0]} here: a {kind} drive is not tried)'); continue
        img = T / f'{kind}.img'; f = open(img, 'wb'); f.truncate(40 << 20); f.close(); subprocess.run([*mk, str(img)], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL); U = USB / f'loop{kind}'; U.mkdir(parents=True, exist_ok=True)
        loop = subprocess.run(['losetup', '-f', '--show', str(img)], stdout=subprocess.PIPE, text=True).stdout.strip()      # (the drive itself can be written to, as a stick can; it is only laid out to be read, with the very words of system/bin/vesper-sticks)
        if not loop or subprocess.run(['mount', '-t', kind, '-o', opt, loop, str(U)]).returncode: print(f'     (a {kind} picture cannot be laid out here)'); loop and subprocess.run(['losetup', '-d', loop]); continue
        how = lambda: [l.split()[3].split(',')[0] for l in open('/proc/mounts') if l.split()[1] == str(U)][-1]
        try:
            c, s = job('copy', 'ask', U, a, env=env); ok(f'{kind}: a stick laid out to be read is written to', c == 0 and (U / a.name).read_bytes() == a.read_bytes(), (c, s)); ok(f'{kind}: and is only to be read again afterwards', how() == 'ro', how())
            c, s = job('mkdir', '-', U, 'made', env=env); c2, s2 = job('rename', '-', U / 'made', 'named', env=env); c3, s3 = job('delete', '-', '', U / 'named', U / a.name, env=env); ok(f'{kind}: folders made, named, deleted there', (c, c2, c3) == (0, 0, 0) and not (U / a.name).exists() and how() == 'ro', (s, s2, s3))
            slow = put(DATA / 'roms/snes/slow.bin', os.urandom(6 << 20)); c, s = job('copy', 'ask', U, slow, env={**env, 'VV_FILES_SLOW': '150'}, stop_at=.4); ok(f'{kind}: stopped half way, it is only-read again all the same, and no half file on it', c == 4 and how() == 'ro' and os.listdir(U) in ([], ['lost+found']), (c, s, os.listdir(U)))
            plain = USB / 'sdq1'; plain.mkdir(exist_ok=True); c, s = job('copy', 'ask', plain, a, env=env); ok(f'{kind}: a folder where a stick was is no stick', c == 2 and not (plain / a.name).exists(), (c, s))
            c, s = job('eject', '-', '', U, env=env); ok(f'{kind}: let go, it is not laid out any more', c == 0 and not os.path.ismount(U) and (RUN / f'usb.out/loop{kind}').exists(), (c, s))
        finally: subprocess.run(['umount', str(U)], stderr=subprocess.DEVNULL); subprocess.run(['losetup', '-d', loop], stderr=subprocess.DEVNULL)

# ---- the page, by its buttons ----
def desk():
    D = pathlib.Path(tempfile.mkdtemp(prefix='vvdesk-')); seen = os.environ.get('SEEN'); env = {**os.environ, 'DESK': str(D), 'VV_NOINTRO': '1', 'VV_FILES_SLOW': '120'}; env.pop('VV_SHOW', None); tool = str(ROOT / 'tools/desk.sh'); A, B, C = D / 'run/usb/sda1', D / 'run/usb/sdb1', D / 'run/usb/sdc1'
    def run(*a, out=False): return subprocess.run([tool, *a], env=env, stdout=subprocess.PIPE if out else subprocess.DEVNULL, stderr=subprocess.DEVNULL, text=True, timeout=90).stdout
    def state(): return (run('do', 'state', out=True) or '').strip()
    def press(*k, wait=.33):
        for x in k: run('do', 'press', x); time.sleep(wait)
    def shot(n): seen and run('shot', f'{seen}/{n}.png')
    def names(d): return sorted(p.name for p in d.iterdir()) if d.is_dir() else None
    g1, g2 = os.urandom(300000), os.urandom(200000); n1, n2 = 'Amber Keep (USA).sfc', 'Zephyr Lance (USA).sfc'
    for p, d in ((A / 'Super Nintendo' / n1, g1), (A / 'Super Nintendo' / n2, g2), (A / 'A big one.iso', os.urandom(1 << 20) * 48), (A / 'read me.txt', b'mine\n')): p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(d)
    (B / 'Box').mkdir(parents=True); box = B / 'Box'
    try:
        run('start', os.environ.get('SIZE', '1280x720')); ok('home is up', until(lambda: 'state home' in state() and 'ui=0' not in state(), 20)); time.sleep(3); ui = state().split('ui=')[1].split()[0]
        press('down', 'right', 'right', 'a'); time.sleep(.8); press('up', 'a', 'down', 'down', 'down', 'a'); time.sleep(1.8); shot('places')
        press('down', 'a'); time.sleep(.6); shot('stick'); press('a'); time.sleep(.6); press('x', 'x'); shot('marked'); press('y'); time.sleep(.6); shot('deeds'); press('a')      # the first stick, its folder of games, both marked, Copy
        press('b', 'b', 'down', 'a', 'a'); time.sleep(.6); shot('empty'); press('y', 'a')      # up and out, the second stick, its empty folder, Paste here
        ok('two games marked on one stick are pasted onto the other, whole', until(lambda: names(box) == [n1, n2] and (box / n1).read_bytes() == g1 and (box / n2).read_bytes() == g2), names(box)); ok('the first stick still has them', names(A / 'Super Nintendo') == [n1, n2]); time.sleep(1)
        press('y', 'down', 'down', 'a'); time.sleep(1.2); shot('already'); press('down', 'down', 'down', 'a', 'up', 'up', 'a')      # Paste here once more: it asks. The same for all: yes. Keep both
        k1, k2 = n1.replace('.sfc', ' (2).sfc'), n2.replace('.sfc', ' (2).sfc'); ok('pasted again it asks once, and Keep both for all gives each a number', until(lambda: names(box) == sorted([n1, n2, k1, k2])), names(box)); time.sleep(1); shot('four')
        press('up', 'y', 'down', 'down', 'down', 'a'); time.sleep(.8); run('do', 'type', 'z'); time.sleep(.3); shot('name'); press('start')      # up to the first, for what was in hand stays in hand: Rename
        ok('Rename gives the one in hand the name that was typed, and its ending stays', until(lambda: (box / k1.replace('.sfc', 'z.sfc')).exists() and not (box / k1).exists()), names(box)); time.sleep(1)
        press('y', 'down', 'down', 'down', 'down', 'a'); time.sleep(.8); run('do', 'type', 'Mine'); time.sleep(.3); press('start'); ok('New folder makes one', until(lambda: (box / 'Mine').is_dir()), names(box)); time.sleep(1)
        press('y', 'down', 'down', 'down', 'down', 'down', 'down', 'a'); time.sleep(1.2); shot('delete'); press('a'); time.sleep(1); ok('Delete asks first, and Go back is what lies under the thumb', (box / 'Mine').is_dir(), names(box))
        press('y', 'down', 'down', 'down', 'down', 'down', 'down', 'a'); time.sleep(1.2); press('right', 'a'); ok('asked again and answered Delete, it is gone', until(lambda: not (box / 'Mine').exists()), names(box)); time.sleep(1)
        press('b', 'b', 'y', 'down', 'a'); ok('a stick that is let go is marked, and what was on it is whole', until(lambda: (D / 'run/usb.out/sdb1').exists()) and (box / n1).read_bytes() == g1, names(D / 'run')); time.sleep(.5)
        C.mkdir(); time.sleep(3.2); shot('third'); press('up', 'a', 'y', 'a')      # a third stick is put in, above the place that is in hand, which stays in hand. What was copied at the start is still in hand
        ok('a stick that is put in appears by itself, and what was copied long ago can still be pasted there', until(lambda: names(C) == [n1, n2] and (C / n2).read_bytes() == g2), names(C)); time.sleep(1)
        press('b', 'up', 'a', 'down', 'x', 'y', 'a', 'b', 'down', 'a', 'y', 'down', 'down', 'a'); time.sleep(.5); shot('copying'); press('y'); time.sleep(.4); shot('stop'); press('a')      # the large file of the first stick, to the third; and Stop while it is on its way
        ok('stopped on its way, a large file leaves nothing behind', until(lambda: not working(D), 8) and names(C) == [n1, n2], names(C)); time.sleep(1); shot('stopped')
        ok('the screens are the same ones as at the start', state().split('ui=')[1].split()[0] == ui, state()); ok('and nothing fell', 'fell' not in (D / 'log').read_text(errors='replace') and 'Sanitizer' not in (D / 'log').read_text(errors='replace'))
    finally: run('stop'); time.sleep(.5); shutil.rmtree(D, ignore_errors=True)
def working(D):
    try: return 'phase=working' in (D / 'run/files.status').read_text(errors='replace') or 'phase=counting' in (D / 'run/files.status').read_text(errors='replace')
    except OSError: return True

if mode == 'helper': helper()
elif mode == 'mount': mount()
elif mode == 'desk': desk()
shutil.rmtree(T, ignore_errors=True); shutil.rmtree(RUN.parent, ignore_errors=True)
print(f'{bad} faults'); sys.exit(bad > 0)
