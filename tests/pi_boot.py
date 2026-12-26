#!/usr/bin/env python3
"""The card in a Raspberry Pi 3 that is not there: QEMU's raspi3b runs the image's own kernel, device tree and system.
   python3 tests/pi_boot.py <vesper.img> <out folder> [fakepad built for arm64] [grim built for arm64]
What it cannot show: the picture chip (QEMU has none: the screens draw into memory here), Wi-Fi, Bluetooth, sound."""
import os, re, select, socket, subprocess, sys, time
img, out = sys.argv[1], sys.argv[2]; extra = sys.argv[3:]; os.makedirs(out, exist_ok=True); T0 = time.time(); bad = 0
def sh(*a, **k): return subprocess.run(a, check=True, **k)
def ok(what, cond, extra=''):
    global bad; print(('ok    ' if cond else 'FAULT ') + f'{what}   [{time.time() - T0:.0f} s]' + (f'\n      {extra}' if not cond else ''), flush=True); bad += not cond
W = os.path.join(out, 'work'); os.makedirs(W, exist_ok=True); card = f'{W}/card.img'; sh('cp', '--sparse=always', img, card); os.truncate(card, 8 << 30); fat = f'{card}@@4M'
for f in ('kernel8.img', 'bcm2710-rpi-3-b.dtb', 'splash.cpio', 'cmdline.txt'): sh('mcopy', '-n', '-o', '-i', fat, f'::/{f}', f'{W}/{f}')
for f in extra: sh('mcopy', '-o', '-i', fat, f, f'::/{os.path.basename(f)}')
args = open(f'{W}/cmdline.txt').read().strip().replace('console=tty3', '').replace('quiet', '').replace('loglevel=3', '')
# a USB stick for later, as a shop sells them: one part, FAT, and on it a game somewhere, one packed in a folder that says whose it is, and what is no game
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import io, roms, zipfile
def stick(f):
    open(f, 'wb').truncate(48 << 20); sh('sfdisk', '--quiet', f, input=b'label: dos\nstart=2048, type=c\n'); sh('mkfs.vfat', '-F', '32', '-n', 'MY STICK', '--offset', '2048', f, str((48 << 10) - 1024), stdout=subprocess.DEVNULL); at = f'{f}@@1M'; z = io.BytesIO()
    with zipfile.ZipFile(z, 'w', zipfile.ZIP_DEFLATED) as q: q.writestr('Little One.gb', roms.ALL['gb'][1]())
    for d in ('My games', 'My games/old', 'Game Boy'): sh('mmd', '-i', at, '::/' + d)
    for n, b in (('My games/old/Moonwell (USA).sfc', roms.ALL['snes'][1]()), ('Game Boy/Little One.zip', z.getvalue()), ('Letter.txt', b'dear all')): sh('mcopy', '-i', at, '-', '::/' + n, input=b)
stick(f'{W}/stick.img')
# the one good serial port belongs to the Bluetooth chip on a real board: here there is no such chip, and the port is our way in
sh('fdtput', '-t', 's', f'{W}/bcm2710-rpi-3-b.dtb', '/soc/serial@7e201000/bluetooth', 'status', 'disabled')
class Pi:
    def __init__(s, n):
        s.log = open(f'{out}/serial-{n}.txt', 'wb'); s.buf = b''; s.n = 0; s.no = n
        s.p = subprocess.Popen(['qemu-system-aarch64', '-M', 'raspi3b', '-accel', 'tcg,thread=' + os.environ.get('PI_THREADS', 'single'), '-kernel', f'{W}/kernel8.img', '-dtb', f'{W}/bcm2710-rpi-3-b.dtb', '-initrd', f'{W}/splash.cpio', '-drive', f'file={card},format=raw,if=sd', '-drive', f'if=none,id=stick,format=raw,file={W}/stick.img', '-display', 'none', '-serial', 'stdio', '-monitor', f'unix:{W}/mon-{n},server=on,wait=off', '-no-reboot',
            '-netdev', 'user,id=n', '-device', 'usb-net,netdev=n', '-device', 'usb-kbd', '-append', args + ' console=ttyAMA1,115200 dwc_otg.fiq_enable=0 dwc_otg.fiq_fsm_enable=0 systemd.debug_shell=ttyAMA1 systemd.default_debug_tty=ttyAMA1 systemd.log_target=kmsg' + (' initcall_debug log_buf_len=4M' if n == 1 else '')], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    def hand(s, line):                                   # something done to the machine from outside, by its monitor
        m = socket.socket(socket.AF_UNIX); m.settimeout(5); m.connect(f'{W}/mon-{s.no}'); m.sendall(line.encode() + b'\n'); time.sleep(1); t = m.recv(65536).decode(errors='replace'); m.close(); return t
    def where(s):                                        # a Pi gone silent: where each of its processors stands, twice, a second apart (the same place, halted: it waits for an interrupt that never came)
        try:
            m = socket.socket(socket.AF_UNIX); m.settimeout(5); m.connect(f'{W}/mon-{s.no}'); t = b''
            for i in range(2):
                m.sendall(b'info cpus\ninfo registers -a\n'); time.sleep(1.2)
                try:
                    while select.select([m], [], [], .5)[0]: t += m.recv(65536)
                except OSError: pass
            t = t.decode(errors='replace'); print('\n'.join(x.strip()[:150] for x in t.splitlines() if re.search(r'thread_id|CPU#|PC=|PSTATE|X30=|halted', x)))
        except OSError as e: print('its monitor does not answer:', e)
    def read(s, until, secs):
        end = time.time() + secs
        while time.time() < end:
            m = re.search(until, s.buf, re.S)
            if m: s.buf = s.buf[m.end():]; return m
            if select.select([s.p.stdout], [], [], .5)[0]:
                b = os.read(s.p.stdout.fileno(), 65536)
                if not b: return None
                s.log.write(b); s.log.flush(); s.buf += b.replace(b'\r', b'')
        return None
    def send(s, t): s.p.stdin.write(t.encode()); s.p.stdin.flush()
    def do(s, cmd, secs=60):                             # one line for the shell: what it says, and how it ended
        s.n += 1; k = f'{s.n:04d}'; s.buf = b''; s.send(f"{cmd}; echo \"@@{k[:2]}\"\"{k[2:]} $?\"\n"); m = s.read(rf'(.*?)@@{k} (\d+)\n'.encode(), secs)
        if not m: return None, '(no answer)'
        t = m[1].decode(errors='replace'); t = t.split('"\n', 1)[-1] if '"\n' in t else t; return int(m[2]), re.sub(r'\x1b\[[0-9;?]*[a-zA-Z]', '', t).strip()
    def shell(s, secs):                                  # not a key before somebody listens: what is typed at the emulated port while nobody has it open leaves it deaf for good (its receiver only calls once, as it fills), and the Pi looks dead though it runs
        end = time.time() + secs
        if not s.read(rb'Started debug-shell[^\n]*\n|root@[^\n]*# $', secs): return False
        time.sleep(1)
        while time.time() < end:
            s.send('\n'); 
            if s.do('stty -echo cols 200 2>/dev/null; dmesg -n 1; PS1=', 6)[0] == 0: return True
            if s.p.poll() is not None: return False
        return False
    def off(s): s.buf = b''; s.do('dmesg -n 7'); s.send('sync; echo written; systemctl poweroff\n')      # (what it says from here on is shown should it not come to its end)
    def wait(s, secs):
        end = time.time() + secs
        while time.time() < end and s.p.poll() is None: s.read(rb'$^', 1)
        r = s.p.poll() is not None
        if not r: s.where(); print('\n'.join('      ' + x[:200] for x in open(f'{out}/serial-{s.no}.txt', 'rb').read()[-6000:].decode(errors='replace').replace('\r', '').splitlines()[-60:]))
        s.p.kill(); s.p.wait(); s.log.close(); return r
def until(pi, cmd, want, secs):
    end = time.time() + secs; t = ''
    while time.time() < end:
        r, t = pi.do(cmd, 40)
        if re.search(want, t or ''): return t
        time.sleep(2)
    print('      last:', (t or '')[-600:]); return None

pi = Pi(1)
try:
    if not pi.shell(420): pi.where(); ok('it starts, and a shell answers', False, open(f'{out}/serial-1.txt', 'rb').read()[-5000:].decode(errors='replace')); raise SystemExit(1)
    ok('it starts, and a shell answers', True)
    t = until(pi, 'systemctl is-active vesper-data vesper seatd dbus | tr "\\n" " "', r'^active active active active', 240); ok('the services are up', bool(t))
    if not t: print(pi.do('for u in vesper-data vesper seatd dbus; do echo "== $u"; systemctl show -p ActiveState,Result,ExecMainStatus $u | tr "\\n" " "; journalctl -b --no-pager -o cat -u $u | head -25; done')[1])
    print('---- how long, and what failed'); print(pi.do('systemd-analyze; systemctl --failed --no-pager; systemd-analyze blame --no-pager | head -25')[1])
    print('---- what the kernel itself takes its time over (microseconds)'); print(pi.do("dmesg | sed -n 's/.*initcall \\([^ ]*\\) returned [-0-9]* after \\([0-9]*\\) usecs.*/\\2 \\1/p' | sort -rn | head -24; dmesg | grep -iE 'isolation|governor|cpufreq' | head; cat /sys/devices/system/cpu/cpufreq/policy0/scaling_governor")[1])
    print('---- in what order'); print(pi.do("journalctl -b --no-pager -o short-monotonic | grep -E 'read ahead|drawing on|vesper-data|seatd started|vesper-start|vesper-later|Reached target|mmcblk0p3' | cut -c1-150 | head -50")[1])
    t = until(pi, 'systemctl is-active iwd systemd-networkd systemd-resolved systemd-timesyncd | tr "\\n" " "', r'^active active active active', 200); ok('the network comes as well, later', bool(t))
    print('---- memory'); print(pi.do('free -m; ps -eo rss,comm --sort=-rss | head -14; swapon --show; cat /sys/block/zram0/comp_algorithm')[1])
    r, t = pi.do('findmnt -no FSTYPE,SIZE,OPTIONS /data; findmnt -no OPTIONS /; ls /data /data/vesper /data/var; touch /x'); ok('/data is the rest of the card', bool(re.search(r'ext4 +5\.', t)), t); ok('the system cannot be written to', r != 0 and 'Read-only' in t, t)
    print('---- the log'); print(pi.do('for u in vesper-data seatd vesper iwd bluetooth systemd-networkd systemd-modules-load; do echo "== $u"; journalctl -b --no-pager -o cat -u $u | tail -14; done')[1])
    print('---- modules'); print(pi.do('lsmod | cut -c1-60 | head -50; ls /dev/uinput /dev/uhid /dev/input /dev/snd; cat /proc/asound/cards')[1])
    # the screens, drawn into memory
    pi.do('mkdir -p /run/vesper-etc; echo "export WLR_BACKENDS=headless WLR_RENDERER=pixman LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=softpipe DRAW_USE_LLVM=0 XDG_CACHE_HOME=/tmp" >/run/vesper-etc/env; systemctl restart vesper')
    t = until(pi, 'journalctl -b --no-pager -o cat -u vesper | tail -12', 'first picture', 300); ok('the screens are up', bool(t)); print(t)
    r, t = pi.do('for p in $(pidof vesper-ui cage); do grep -o "[^ ]*libLLVM[^ ]*" /proc/$p/maps | sort -u; done; grep -E "Rss|Private_Dirty" /proc/$(pidof vesper-ui)/smaps_rollup'); ok('they draw without LLVM', '/usr/lib/vesper/gl/libLLVM' in t and 'aarch64-linux-gnu/libLLVM' not in t, t); print(t)
    ctl = 'VV_RUN=/run/vesper /usr/lib/vesper/vesperd ctl '
    def shot(name):
        r, t = pi.do('cd /tmp && setpriv --reuid=vesper --regid=vesper --init-groups env XDG_RUNTIME_DIR=/run/vesper/xdg WAYLAND_DISPLAY=wayland-0 /boot/firmware/grim -t jpeg -q 80 -s 0.5 /tmp/s.jpg && base64 -w 180 /tmp/s.jpg', 200)
        import base64
        try: open(f'{out}/{name}.jpg', 'wb').write(base64.b64decode(''.join(l for l in t.splitlines() if re.fullmatch(r'[A-Za-z0-9+/=]+', l)))); return True
        except Exception as e: print('no picture:', e, t[-300:]); return False
    if any('grim' in e for e in extra): time.sleep(20); ok('a picture of it', shot('home'))
    if any('fakepad' in e for e in extra):
        pi.do('mkfifo /tmp/pad; (sleep infinity >/tmp/pad &); (/boot/firmware/fakepad 045e 0b13 "Xbox Wireless Controller" </tmp/pad >/tmp/pad.out 2>&1 &); sleep 4')
        t = until(pi, ctl + 'state', r'pads=1', 60); ok('a controller is taken up', bool(t))
        r, t = pi.do('grep -B1 -A8 -i vesper /proc/bus/input/devices | grep -E "Name|Handlers"; ls -l /dev/input'); print(t)
        r, t = pi.do('for i in /dev/input/event* /dev/input/js*; do n=$(cat /sys/class/input/${i##*/}/device/name); setpriv --reuid=vesper --regid=vesper --init-groups test -r $i && echo "open: $n" || echo "shut: $n"; done'); print(t)
        ok('a game may read the console\'s own pad', 'open: Velscour Vesper Pad 1' in t); ok('and nothing else', all('Velscour Vesper Pad' in l for l in t.splitlines() if l.startswith('open:')) and 'shut: Xbox Wireless Controller' in t, t)
        pi.do('echo "hx 1" >/tmp/pad; sleep .3; echo "hx 0" >/tmp/pad; sleep 6'); 
        if any('grim' in e for e in extra): shot('moved')
    pi.do(ctl + 'launch aces'); t0 = time.time(); t = until(pi, ctl + 'state', r'playing aces ui=0', 420); ok('the console\'s own game comes up, and the screens go', bool(t), f'{time.time() - t0:.0f} s')
    if t:
        print(pi.do('ps -eo rss,comm --sort=-rss | head -8; journalctl -b --no-pager -o cat -u vesper | tail -4')[1])
        if any('fakepad' in e for e in extra): pi.do('echo "a 1" >/tmp/pad; sleep 1; echo "a 0" >/tmp/pad'); ok('a button reaches the game', bool(until(pi, 'journalctl -b --no-pager -o cat -u vesper | grep "aces: "', 'the first button', 60))); time.sleep(15)
        if any('grim' in e for e in extra): shot('aces')
        pi.do(ctl + 'quit'); ok('and leaves again for home', bool(until(pi, ctl + 'state', r'home aces ui=[1-9]', 120)))
    pi.do(ctl + 'launch jwj'); t0 = time.time(); t = until(pi, ctl + 'state', r'playing jwj ui=0', 420); ok('the other game comes up as well', bool(t), f'{time.time() - t0:.0f} s')
    if t:
        print(pi.do('ps -eo rss,comm --sort=-rss | head -5; journalctl -b --no-pager -o cat -u vesper | grep "jwj: "')[1])
        if any('fakepad' in e for e in extra): pi.do('echo "a 1" >/tmp/pad; sleep 1; echo "a 0" >/tmp/pad'); ok('a button reaches it', bool(until(pi, 'journalctl -b --no-pager -o cat -u vesper | grep "jwj: "', 'the first button', 60))); time.sleep(20)
        if any('grim' in e for e in extra): shot('jwj')
        pi.do(ctl + 'quit'); ok('it leaves for home, and no fault in it', bool(until(pi, ctl + 'state', r'home jwj ui=[1-9]', 120)) and 'FAULT' not in pi.do('journalctl -b --no-pager -o cat -u vesper | grep "jwj: "')[1])
    pi.do(ctl + 'launch vesperwrithe'); t0 = time.time(); t = until(pi, ctl + 'state', r'playing vesperwrithe ui=0', 600); ok('and Vesperwrithe, with no browser', bool(t) and 'chromium' not in pi.do('ps -eo comm')[1], f'{time.time() - t0:.0f} s')
    if t:
        print(pi.do('ps -eo rss,comm --sort=-rss | head -5; journalctl -b --no-pager -o cat -u vesper | grep "vesperwrithe: "')[1])
        if any('fakepad' in e for e in extra): pi.do('echo "a 1" >/tmp/pad; sleep 1; echo "a 0" >/tmp/pad'); ok('a button reaches it', bool(until(pi, 'journalctl -b --no-pager -o cat -u vesper | grep "vesperwrithe: "', 'the first button', 90))); time.sleep(20)
        if any('grim' in e for e in extra): shot('vesperwrithe')
        pi.do(ctl + 'quit'); ok('it leaves for home, and no fault in it', bool(until(pi, ctl + 'state', r'home vesperwrithe ui=[1-9]', 120)) and 'FAULT' not in pi.do('journalctl -b --no-pager -o cat -u vesper | grep "vesperwrithe: "')[1])
    pi.do(ctl + 'launch cdogs'); t0 = time.time(); t = until(pi, ctl + 'state', r'playing cdogs ui=0', 420); ok('C-Dogs as well, which was made elsewhere', bool(t), f'{time.time() - t0:.0f} s')
    if t:
        print(pi.do('ps -eo rss,comm --sort=-rss | head -5; journalctl -b --no-pager -o cat -u vesper | grep "cdogs: "')[1])
        if any('fakepad' in e for e in extra):      # (C-Dogs shows itself while it loads and takes up the pads only later: what is pressed before that is nobody's. So it is pressed again until it is answered)
            t0 = time.time(); t = None
            while not t and time.time() - t0 < 120: pi.do('echo "a 1" >/tmp/pad; sleep 1; echo "a 0" >/tmp/pad'); t = until(pi, 'journalctl -b --no-pager -o cat -u vesper | grep "cdogs: "', 'the first button', 10)
            ok('a button reaches it', bool(t), f'{time.time() - t0:.0f} s'); time.sleep(20)
        if any('grim' in e for e in extra): shot('cdogs')
        pi.do(ctl + 'quit'); ok('it leaves for home', bool(until(pi, ctl + 'state', r'home cdogs ui=[1-9]', 120)))
    # a stick, put in while it runs, and a game played from it with each of two cores
    print(pi.hand('device_add usb-storage,drive=stick,id=stick1').strip()[-200:]); t = until(pi, ctl + 'sticks >/dev/null; sleep 3; ls -R /run/vesper-usb', 'Moonwell', 120); ok('a USB stick that is put in can be read', bool(t), pi.do('lsblk -o NAME,FSTYPE,LABEL,SIZE; dmesg | tail -20; journalctl -b --no-pager -o cat -u vesper | tail')[1])
    if t:
        print(pi.do('findmnt -no TARGET,FSTYPE,OPTIONS -t vfat')[1]); r, t = pi.do('touch /run/vesper-usb/sda1/x'); ok('and only read', r != 0, t)
        for sy, f in (('snes', 'My games/old/Moonwell (USA).sfc'), ('gb', 'Game Boy/Little One.zip')):
            pi.do(f"mkdir -p /data/vesper/library; printf 'rom=/run/vesper-usb/sda1/{f}\\nrom_name=A game\\n' >/data/vesper/library/{sy}.game; chown -R vesper: /data/vesper/library; " + ctl + 'launch ' + sy); t0 = time.time(); t = until(pi, ctl + 'state', rf'playing {sy} ui=0', 300); ok(f'a game for {sy} is played from it', bool(t), f'{time.time() - t0:.0f} s'); time.sleep(12)
            t = pi.do('journalctl -b --no-pager -o cat -u vesper | grep "retro: " | tail -5; ls -l /data/vesper/home/.local/share/retro/*')[1]; print(t); ok('there is a picture', 'the first picture' in t, t)
            if any('grim' in e for e in extra): shot(sy)
            pi.do(ctl + 'quit'); ok('and it leaves for home', bool(until(pi, ctl + 'state', rf'home {sy} ui=[1-9]', 120)))
    pi.hand('device_del stick1')
    r, t = pi.do('/usr/lib/vesper/vesper-report; echo "code $?"; grep "^== " /boot/firmware/vesper-report.txt; mount | grep firmware', 200); ok('a report is written to the card', 'code 0' in t and '== memory' in t, t)
    pi.do('echo volume=33 >>/data/vesper/settings.conf; echo stays >/data/mark'); pi.off(); ok('it turns off', pi.wait(120))
    sh('mcopy', '-n', '-o', '-i', fat, '::/vesper-report.txt', f'{out}/vesper-report.txt')
    pi = Pi(2); up = pi.shell(300); up or pi.where(); ok('it starts again', up, open(f'{out}/serial-2.txt', 'rb').read()[-4000:].decode(errors='replace') if not up else '')
    if not up: raise SystemExit(1)
    until(pi, 'systemctl is-active vesper-data', '^active', 120); r, t = pi.do('cat /data/mark; findmnt -no FSTYPE /data; journalctl -b -o cat -u vesper-data --no-pager'); ok('what was kept is still there', 'stays' in t and 'first start' not in t, t)
    print('---- the second start, in what order'); print(pi.do("dmesg | awk -F'[][]' '{t = $2 + 0; if (t - was > .25 && t < 30) print was, \"to\", t, substr($0, 1, 90); was = t}'; journalctl -b --no-pager -o short-monotonic | grep -E 'read ahead|drawing on|vesper-data|seatd started|vesper-sound|Finished systemd-modules|sysinit.target|mmcblk0p3' | cut -c1-150 | head -30")[1])
    r, t = pi.do('timeout 60 modprobe -a vc4 v3d xpad snd_soc_hdmi_codec; echo "code $?"; dmesg | grep "Unknown symbol" | head -5; lsmod | grep -E "^(vc4|cec|drm_display_helper) "', 90); ok('every driver a real one needs can be loaded: graphics, sound, controllers', 'code 0' in t and 'Unknown symbol (' not in t and ': Unknown symbol' not in t and 'vc4' in t, t); pi.off()   # (this Pi has no graphics chip, but the driver comes in all the same, and with it all it leans on); pi.wait(90)
finally:
    pi.p.kill(); subprocess.run(['rm', '-rf', W])
print(f'{bad} faults'); sys.exit(bad > 0)
