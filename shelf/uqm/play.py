import time
from pathlib import Path
SIZE, REAL = '1280x720', True      # (its two threads would each push a made-up clock on)
def play(g, ok):
    def rest(s): g.state(); time.sleep(s)
    def tap(*b, p=0, s=.35):
        for x in b: g.tap(x, p=p, w=1, held=8); rest(s)
    def hold(b, s, v=1): g.say(f'pad 0 {b} {v}'); time.sleep(s); g.say(f'pad 0 {b} 0')
    g.pads(2, 1); rest(2); a = g.shot('title'); ok('its title', drawn(a)); rest(4); b = g.shot('choice'); ok('the first choice', differ(a, b) > 15, f'{differ(a, b):.1f}')
    tap('dpdown', 'dpdown', 'dpdown', 'a'); tap('dpdown', 'dpdown', 'dpdown', 'a'); c = g.shot('buttons'); ok('a page that says what the buttons do', differ(b, c) > 15, f'{differ(b, c):.1f}'); tap('b', 'b', 'dpup')
    tap('a', s=3); d = g.shot('melee'); ok('Super Melee', differ(c, d) > 15, f'{differ(c, d):.1f}'); tap('a', s=1.5); tap('a'); tap('a', p=1, s=2.5); e = g.shot('fight'); ok('two fight', differ(d, e) > 15, f'{differ(d, e):.1f}')
    tap('start'); f = g.shot('pause'); time.sleep(.5); h = g.shot('pause-on'); ok('START stops it', differ(f, h) < .1, f'{differ(f, h):.2f}'); tap('start'); hold('rt', 1.2, 30000); tap('a', 'b'); tap('a', p=1); i = g.shot('fight-on'); ok('and lets it go on', differ(h, i) > .3, f'{differ(h, i):.2f}')
