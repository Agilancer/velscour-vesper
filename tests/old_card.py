#!/usr/bin/env python3
"""tests/old_card.py <vesper-system-arm64.tar.xz> <vesperwrithe as its repository has it> [0.1.0]: can a console that is out there take this update? As root, on 64-bit ARM.
   The card of that release is fetched and unpacked. Inside it, its OWN updater fetches the new version, from a GitHub of our making; every new program must find what it needs among the OLD card's
   libraries; the second file of the version, which that updater has never heard of, must come by the new one's own asking (`vesper-update rest`); its games must play, and a home-made one on each of the consoles of old; and Vesperwrithe, which that card never had, must be fetched, put together and played there. Nothing of the running machine is touched."""
import glob, hashlib, http.server, json, os, re, subprocess, sys, tempfile, threading, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import roms
NEW, GAME = (os.path.abspath(a) for a in sys.argv[1:3]); REST = NEW.replace('vesper-system-', 'vesper-rest-'); OLD = sys.argv[3] if len(sys.argv) > 3 else '0.1.0'; ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); bad = 0; W = tempfile.mkdtemp(prefix='vesper-old-', dir='/var/tmp'); R = W + '/root'
def ok(what, cond, extra=''):
    global bad; print(('ok    ' if cond else 'FAULT ') + what + (f'   {str(extra)[-900:]}' if not cond else ''), flush=True); bad += not cond
VERSION = re.search(r'VV_VERSION "(.*)"', open(ROOT + '/src/common.h').read())[1]; repo, commit = open(ROOT + '/games/vesperwrithe/SOURCE').read().split()
tree = [{'path': os.path.relpath(p, GAME), 'type': 'blob', 'size': os.path.getsize(p)} for d, _, fs in os.walk(GAME) for p in (os.path.join(d, f) for f in fs)]
for t, s in zip(tree, subprocess.run(['git', 'hash-object', '--no-filters', '--stdin-paths'], input='\n'.join(GAME + '/' + t['path'] for t in tree), capture_output=True, text=True, cwd='/').stdout.split()): t['sha'] = s
class H(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def say(self, body, code=200): self.send_response(code); self.send_header('Content-Length', str(len(body))); self.end_headers(); self.wfile.write(body)
    def do_GET(self):
        p = self.path.split('?')[0]
        if p == '/api/repos/Agilancer/velscour-vesper/releases/latest': return self.say(json.dumps({'url': 'x', 'tag_name': 'v' + VERSION, 'name': 'Velscour Vesper ' + VERSION}).encode())
        if p == f'/api/repos/Agilancer/velscour-vesper/releases/tags/v{VERSION}': return self.say(json.dumps({'url': 'x', 'tag_name': 'v' + VERSION, 'assets': [{'url': 'x', 'name': os.path.basename(f), 'state': 'uploaded', 'size': os.path.getsize(f)} for f in (NEW, REST)]}).encode())
        if p.startswith(f'/rel/Agilancer/velscour-vesper/releases/download/v{VERSION}/'): f = (REST if '/vesper-rest-' in p else NEW) + ('.sha256' if p.endswith('.sha256') else ''); return self.say(open(f, 'rb').read())
        if p == f'/api/repos/{repo}/commits/main': return self.say(commit.encode())
        if p == f'/api/repos/{repo}/git/commits/{commit}': return self.say(b'{"committer":{"date":"2026-12-24T00:00:00Z"}}')
        if p == f'/api/repos/{repo}/git/trees/{commit}': return self.say(json.dumps({'tree': tree, 'truncated': False}).encode())
        if p.startswith(f'/raw/{repo}/{commit}/') and '..' not in p: return self.say(open(GAME + '/' + p.split('/', 5)[5], 'rb').read())
        if p == f'/pack/{repo}/tar.gz/{commit}': self.send_response(200); self.end_headers(); q = subprocess.Popen(f'tar -C "{GAME}" --transform "s,^\\.,game," -c . | gzip -1', shell=True, stdout=subprocess.PIPE); [self.wfile.write(b) for b in iter(lambda: q.stdout.read(1 << 20), b'')]; return
        self.say(b'', 404)
srv = http.server.ThreadingHTTPServer(('127.0.0.1', 0), H); srv.daemon_threads = True; threading.Thread(target=srv.serve_forever, daemon=True).start(); U = f'http://127.0.0.1:{srv.server_port}'
img = f'{W}/old.img'; u = f'https://github.com/Agilancer/velscour-vesper/releases/download/v{OLD}/vesper-{OLD}.img.xz'; subprocess.run(f'curl -fsSL --retry 4 "{u}" | xz -dc >"{img}"', shell=True, check=True); os.mkdir(R)
start = int(re.search(r'start= *(\d+)[^\n]*type=83', subprocess.run(['sfdisk', '-d', img], capture_output=True, text=True).stdout)[1]) * 512; subprocess.run(['debugfs', '-R', f'rdump / {R}', f'{img}?offset={start}'], capture_output=True); os.unlink(img)
os_ = open(R + '/usr/share/vesper/os').read().strip(); ok(f'the card of {OLD} is unpacked', os.path.exists(R + '/usr/lib/vesper/vesper-update') and open(R + '/usr/share/vesper/version').read().strip() == OLD)
for d in ('proc', 'dev', 'tmp', 'data/vesper', 'run'): os.makedirs(f'{R}/{d}', exist_ok=True)
subprocess.run(['mount', '-t', 'proc', 'proc', R + '/proc'], check=True); subprocess.run(['mount', '--bind', '/dev', R + '/dev'], check=True); subprocess.run(['mount', '-t', 'tmpfs', '-o', 'size=1g', 'tmpfs', R + '/dev/shm'], check=True);      # (shared memory, as systemd gives a console: the GameCube's emulator lays the machine's memory there)
lib = '/data/system/current/lib'
def inside(cmd, stdin='', **env): return subprocess.run(['chroot', R, '/usr/bin/env', '-i', 'PATH=/usr/sbin:/usr/bin:/sbin:/bin', 'LC_ALL=C.UTF-8', *[f'{k}={v}' for k, v in env.items()], 'sh', '-c', cmd], input=stdin, capture_output=True, text=True, timeout=600)
try:
    if os.path.islink(R + '/etc/resolv.conf'): pass      # (nothing in there is asked by name)
    r = inside('/usr/lib/vesper/vesper-update', VV_API=U + '/api', VV_RELEASES=U + '/rel'); ok(f'its own updater takes {VERSION}', r.returncode == 0 and os.readlink(R + '/data/system/current') == VERSION, (r.returncode, r.stderr)); mb = os.path.getsize(NEW) / 1e6; ok(f'and it is small enough for it ({mb:.1f} MB; it gives up after 300 seconds: 1.3 Mbit a second will do)', mb < 48)
    late = [s for s in roms.ALL if s not in ('gb', 'gba', 'nes', 'snes', 'sms', 'genesis', 'psx', 'saturn')]; there = lambda s: os.path.exists(f'{R}/data/system/{VERSION}/share/library/{s}.game'); ok('the consoles whose emulators are still to come have no tile yet', not any(map(there, late)), [s for s in late if there(s)])
    r = inside(f'{lib}/vesper-update rest', VV_API=U + '/api', VV_RELEASES=U + '/rel', VV_SHARE='/data/system/current/share', VV_LIB=lib); ok(f'the rest of the version comes by itself afterwards ({os.path.getsize(REST) / 1e6:.1f} MB), and with it their tiles', r.returncode == 0 and all(map(there, late)) and os.path.exists(f'{R}/data/system/{VERSION}/share/rest.here'), (r.returncode, r.stderr))
    r = inside(f'for f in {lib}/* {lib}/cores/*.so; do ldd $f 2>/dev/null | grep "not found" | sed "s,^,$f ,"; done; {lib}/esbuild --version'); ok('every new program finds its libraries on the old card', 'not found' not in r.stdout and re.search(r'^\d+\.\d+', r.stdout), r.stdout + r.stderr)
    env = dict(VV_LIB=lib, VV_SHARE='/data/system/current/share', VV_API=U + '/api', VV_RAW=U + '/raw', VV_PACK=U + '/pack', XDG_DATA_HOME='/tmp/home')
    r = inside(f'exec {lib}/jwj', 'frames 120\ntime\nquit\n', JWJ_DRIVE=1, JWJ_QUERY='level=3', **env); ok("Jamie plays from the old card's files", r.returncode == 0 and ' 0 faults' in r.stdout, r.stdout + r.stderr)
    os.makedirs(R + '/tmp/home', exist_ok=True)
    r = inside('cd /usr/lib/aarch64-linux-gnu; ls libwayland-client.so.0 libwayland-egl.so.1 libwayland-cursor.so.0 libxkbcommon.so.0 libEGL.so.1 libGLESv2.so.2 libasound.so.2'); ok('what SDL opens when it runs is on the old card', r.returncode == 0, r.stderr)
    r = inside(f'exec {lib}/cdogs', 'pads 2\nwait 60\nlook 1\nshot /tmp/c.bmp\nstate\nquit\n', CDOGS_DRIVE=2, HOME='/tmp/home', VV_RUN='/tmp', **env); ok("C-Dogs opens on the old card", r.returncode == 0 and 'pads=2' in r.stdout and os.path.exists(R + '/tmp/c.bmp'), r.stdout + r.stderr)
    r = inside(f'exec {lib}/retro mrboom', 'frames 820\nwav /tmp/m.raw\nframes 60\nwav\nshot /tmp/m.ppm\nquit\n', RT_DRIVE=1, **env); ok('Mr. Boom plays from the old card, with his songs', r.returncode == 0 and 'ready mrboom' in r.stdout and any(open(R + '/tmp/m.raw', 'rb').read()), r.stdout + r.stderr)
    r = inside(f'exec {lib}/retro nes /data/system/current/share/roms/nes/Annalog.nes', 'frames 600\nshot /tmp/a.ppm\nquit\n', RT_DRIVE=1, **env); ok('a free game that came with it plays from the old card', r.returncode == 0 and 'ready fceumm' in r.stdout and len(set(open(R + '/tmp/a.ppm', 'rb').read()[15:])) > 1, r.stdout + r.stderr)
    open(R + '/tmp/model', 'w').write('Raspberry Pi 4 Model B Rev 1.4'); os.makedirs(R + '/tmp/vv/roms/bios', exist_ok=True)      # (as a Pi 4 has them: the machines of three dimensions in their own size, drawn here with no graphics chip)
    for system, (ext, make) in roms.ALL.items():
        if system in roms.START: n, start = roms.START[system]; open(f'{R}/tmp/vv/roms/bios/{n}', 'wb').write(start())
        open(f'{R}/tmp/{system}.{ext}', 'wb').write(make()); say = f'frames {700 if system in ("psx", "saturn") else 90}\ncolour\n'; t = time.time(); play = f'{lib}/retro {system} /tmp/{system}.{ext}' if system not in late else f'(echo frames 20; sleep 1; for i in 1 2 3 4; do echo frames 30; echo colour; sleep .5; done; echo quit) | {lib}/retro {system} /tmp/{system}.{ext}'      # (some get a game ready beside the pictures they are asked for, by the clock)
        r = inside(play, say + 'quit\n', RT_DRIVE=1, VV_MODEL='/tmp/model', VV_DATA='/tmp/vv', **env); c = ([l.split() for l in r.stdout.split('\n') if len(l.split()) == 5 and l.replace(' ', '').isdigit()] or [['0'] * 5])[-1]; red = int(c[2]) > 140 and int(c[3]) < 90 if system != 'ngp' else int(c[0]) > 0 and max(map(int, c[2:])) < 70      # (the older Neo Geo Pocket has no red: black)
        if not red and system in late: r.stderr += inside(play, '', RT_DRIVE=1, RT_STATS=1, VV_MODEL='/tmp/model', VV_DATA='/tmp/vv', **env).stderr[-6000:] + inside(f'ls -laR /tmp/vv/roms/bios | head -40; df -h /dev/shm /tmp').stdout; print(r.stderr[-7000:])
        ok(f'the {system} plays from the old card (red: {" ".join(c[2:])}; {time.time() - t:.0f} s)', r.returncode == 0 and red, r.stdout + r.stderr)
    r = inside(f'exec {lib}/vesperwrithe', 'frames 5\nquit\n', VW_DRIVE=1, **env); ok('Vesperwrithe is not there yet', r.returncode != 0)
    t = time.time(); r = inside(f'exec {lib}/vesper-web renew vesperwrithe', **env); ok(f'it is fetched, put together and tried on the old card ({time.time() - t:.0f} s)', r.returncode == 0, (r.returncode, r.stderr))
    r = inside(f'exec {lib}/vesperwrithe', 'frames 200\ntime\nquit\n', VW_DRIVE=1, VW_QUERY='play=new&room=road', **env); ok('and it plays', r.returncode == 0 and ' 0 faults' in r.stdout, r.stdout + r.stderr); print('      ' + r.stdout.split('\n')[2])
    r = inside(f'exec {lib}/vesper-web renew vesperwrithe', **env); ok('asked again: it is the newest', r.returncode == 10, r.stderr); print('      ' + subprocess.run(['du', '-sh', R + '/data'], capture_output=True, text=True).stdout.split()[0] + ' in /data')
finally: [subprocess.run(['umount', R + d]) for d in ('/dev/shm', '/dev', '/proc')]
if not os.path.ismount(R + '/dev') and not os.path.ismount(R + '/proc'): subprocess.run(['rm', '-rf', W])
print(f'{bad} faults'); sys.exit(bad > 0)
