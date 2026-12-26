#!/usr/bin/env python3
"""tests/no_cursor.py: no mouse arrow, ever. The whole console on a virtual screen gets a made-up mouse (the compositor's own protocol for one, spoken here by hand), which is moved about over the start-up,
home, a game, the menu and a web page; each time a picture with the arrow drawn in must be the picture without it. Needs what tools/desk.sh needs. SEEN=1 gives the arrow back: then it must report the web page (our own screens and games hide it themselves)."""
import os, socket, struct, subprocess, sys, tempfile, time
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); D = tempfile.mkdtemp(); E = dict(os.environ, DESK=D); bad = 0
def sh(*a): return subprocess.run(a, env=E, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, stdin=subprocess.DEVNULL, timeout=90).stdout
def do(*a): return sh('tools/desk.sh', 'do', *a)
def until(w, s=30):
    t = time.time()
    while time.time() - t < s:
        if w in do('state'): return True
        time.sleep(.3)
    global bad; bad += 1; print('FAULT it never came to', w, do('state')); return False
class Mouse:
    def __init__(m, path):
        m.s = socket.socket(socket.AF_UNIX); m.s.connect(path); m.n = 2; m.names = {}; m.call(1, 1, struct.pack('<I', 2)); m.sync()                                 # wl_display.get_registry -> 2
        m.seat = m.bind('wl_seat'); m.man = m.bind('zwlr_virtual_pointer_manager_v1'); m.p = m.new(); m.call(m.man, 0, struct.pack('<II', m.seat, m.p)); m.sync()   # create_virtual_pointer
    def new(m): m.n += 1; return m.n
    def call(m, obj, op, body=b''): m.s.sendall(struct.pack('<II', obj, (8 + len(body)) << 16 | op) + body)
    def bind(m, what): name = m.names[what]; i = m.new(); t = what.encode() + b'\0'; m.call(2, 0, struct.pack('<II', name, len(t)) + t + b'\0' * (-len(t) % 4) + struct.pack('<II', 1, i)); return i
    def sync(m):
        cb = m.new(); m.call(1, 0, struct.pack('<I', cb)); b = b''
        while True:
            while len(b) < 8 or len(b) < struct.unpack_from('<I', b, 4)[0] >> 16: b += m.s.recv(65536)
            o, h = struct.unpack_from('<II', b); q = b[8:h >> 16]; b = b[h >> 16:]
            if o == 2 and h & 0xffff == 0: name, n = struct.unpack_from('<II', q); m.names[q[8:8 + n - 1].decode()] = name
            if o == 1 and h & 0xffff == 0: raise SystemExit('the compositor says no: ' + repr(q))
            if o == cb: return
    def to(m, x, y): t = int(time.time() * 1000) & 0xffffffff; m.call(m.p, 1, struct.pack('<IIIII', t, x, y, 1000, 1000)); m.call(m.p, 4); m.sync()                 # motion_absolute, frame
def look(where):                                          # the same place with the mouse on it, and with the mouse far off. The picture itself may move meanwhile, so the calmest of a few counts
    global bad; R = dict(os.environ, XDG_RUNTIME_DIR=X, WAYLAND_DISPLAY=os.path.basename(path)); best = 1e9; N = 28 * 28 * 3
    for x, y in ((500, 500), (300, 120), (760, 900)) * 2:
        def shot(a, b): m.to(a, b); time.sleep(.12); q = subprocess.run(['grim', '-t', 'ppm', '-c', '-g', f'{x * 1280 // 1000 - 4},{y * 720 // 1000 - 4} 28x28', '-'], env=R, capture_output=True).stdout; assert len(q) > N, 'no picture'; return q[-N:]
        best = min(best, sum(abs(p - q) > 40 for p, q in zip(shot(x, y), shot(990, 10))))
    print(('ok    ' if best <= 30 else 'FAULT ') + where + f'   ({best} dots of an arrow)', flush=True); bad += best > 30
if os.environ.get('SEEN'): E['VV_ARROW'] = '1'
os.makedirs(D + '/web'); open(D + '/web/index.html', 'w').write('<body style="margin:0;background:#333;cursor:pointer"><div style="width:100vw;height:50vh;cursor:text">words</div>'); os.makedirs(D + '/data/library', exist_ok=True)
srv = subprocess.Popen([sys.executable, '-m', 'http.server', '7799', '-b', '127.0.0.1', '-d', D + '/web'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL); open(D + '/data/library/page.game', 'w').write('title=Page\ntype=web\nurl=http://127.0.0.1:7799/\nplayed=9999999999\n')
sh('tools/desk.sh', 'start', '1280x720'); t = time.time(); path = ''; X = D + '/run/xdg'
while time.time() - t < 20 and not path: path = next((f'{X}/{f}' for f in (os.listdir(X) if os.path.isdir(X) else []) if f.startswith('wayland-') and not f.endswith('.lock')), ''); time.sleep(.05)
try:
    m = Mouse(path); look('while it starts'); until('home'); do('press', 'b'); time.sleep(2); look('home')
    own = sum('own=1' in open('share/library/' + f).read().split('\n') for f in os.listdir('share/library') if f.endswith('.game'))      # (the owner's own games stand before it, by the setting own_first; and the folder of the ports)
    for _ in range(own + 1): do('press', 'right'); time.sleep(.35)
    do('press', 'a'); until('playing page ui=0', 40); time.sleep(3); look('a web page that asks for a hand and a text mark'); srv.kill(); do('quit'); until('home page')
    do('launch', 'jwj'); until('playing jwj ui=0'); time.sleep(1); look('a game'); do('press', 'guide'); until('held jwj ui='); time.sleep(1.5); look('the menu over it'); do('quit'); until('home jwj')
    if bad: print(open(D + '/log').read()[-1500:])
finally: sh('tools/desk.sh', 'stop'); time.sleep(1); subprocess.run(['rm', '-rf', D])
print(f'{bad} faults'); sys.exit(bad > 0)
