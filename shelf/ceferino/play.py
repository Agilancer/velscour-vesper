# its story, what the pads do, a partner without a pad; two walk, throw and roll, a halt; one alone loses his lives and writes a name among the best; saved: the best lists
import os, struct
SIZE = '960x540'; KEEPS = ['ceferino-best']; PADS = 1
def play(g, ok):
    g.wait(60); t = g.shot('story'); ok('its story begins', drawn(t)); g.tap('a', w=30); a = g.shot('story2'); ok('A turns a page', differ(t, a) > 5, f'{differ(t, a):.1f}'); g.tap('b', w=200); t = g.shot('title'); g.tap('dpdown', w=20); g.tap('dpdown', w=20); g.tap('a', w=30); a = g.shot('pads'); ok('what the pads do', differ(t, a) > 5, f'{differ(t, a):.1f}')
    g.tap('a', w=30); b = g.shot('things'); ok('what the things are for', differ(a, b) > 1, f'{differ(a, b):.1f}'); g.tap('a', w=200); g.tap('dpdown', w=20); a = g.shot('two'); g.tap('a', w=20); b = g.shot('two2'); ok('a partner needs a pad', .2 < differ(a, b) < 8, f'{differ(a, b):.1f}')
    g.pads(2); g.tap('a', w=180); a = g.shot('start'); ok('two gauchos', differ(b, a) > 5, f'{differ(b, a):.1f}'); g.say('pad 0 lx -25000', 'pad 1 rt 30000'); g.wait(12); b = g.shot('walk'); g.say('pad 0 lx 0', 'pad 1 rt 0'); ok('one walks, one throws', differ(a, b) > .3, f'{differ(a, b):.2f}'); g.hold('b', 10, p=1)
    g.tap('start', w=20); a = g.shot('halt'); g.wait(60); b = g.shot('halt2'); ok('START halts it', differ(a, b) < .01, f'{differ(a, b):.3f}'); g.tap('a', w=40); c = g.shot('on'); ok('A lets it go on', differ(b, c) > .3, f'{differ(b, c):.2f}'); g.tap('start', w=20); g.tap('back', w=200); a = g.shot('left'); ok('BACK leaves it', differ(a, t) < 3, f'{differ(a, t):.1f}')
    f = os.path.join(g.home, 'ceferino-best'); open(f, 'wb').write(struct.pack('17s3xi', b'nobody', 0) * 7); g.tap('a', w=130); g.shot('alone')
    for _ in range(60):
        g.tap('a', w=40); a = g.shot('later'); g.wait(140); b = g.shot('later2')      # (the page for a name stands still for longer than "ouch" does; one letter of it blinks)
        if differ(a, b) < .3: break
    ok('he has lost his lives', differ(a, b) < .3, f'{differ(a, b):.3f}')
    for b in ('dpup', 'dpright', 'dpup'): g.tap(b, w=12)
    g.shot('name'); g.tap('start', w=60); g.shot('over'); g.tap('b', w=200); g.shot('end'); n, s = struct.unpack('17s3xi', open(f, 'rb').read(24)); ok('a name and its score are written down', n.startswith(b'gauch') and s > 0, f'{n} {s}')
