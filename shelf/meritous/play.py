# its title and the help file; a new dome: the circuit charged and let go, the map, a halt; the journey recorded on its tile, left, and gone on with
import os
SIZE = '960x540'; KEEPS = ['.meritous.sav']
def play(g, ok):
    def walk(x, y, n): g.say(f'pad 0 lx {x * 30000}'); g.say(f'pad 0 ly {y * 30000}'); g.wait(n); g.say('pad 0 lx 0'); g.say('pad 0 ly 0'); g.wait(4)
    g.wait(60); a = g.shot('maker'); ok('its maker', drawn(a)); g.tap('a', w=60); t = g.shot('title'); ok('the title', differ(a, t) > 5, f'{differ(a, t):.1f}'); g.tap('y', w=20); h = g.shot('help'); ok('Y: the help file', differ(t, h) > 5, f'{differ(t, h):.1f}')
    g.tap('dpdown', w=8); g.tap('dpright', w=8); g.tap('dpleft', w=8); g.tap('b', w=30); a = g.shot('back'); ok('B: back from it', differ(a, h) > 9, f'{differ(a, h):.1f}')
    g.tap('start', w=300); a = g.shot('dome'); ok('three thousand rooms, and the first of them', differ(t, a) > 10, f'{differ(t, a):.1f}'); g.wait(200)
    a = g.shot('still'); g.say('pad 0 rt 30000'); g.wait(40); b = g.shot('charged'); g.say('pad 0 rt 0'); ok('RT charges the circuit', differ(a, b) > .3, f'{differ(a, b):.2f}'); g.wait(120); g.shot('let go')
    g.tap('dpdown', w=10); g.tap('y', w=20); b = g.shot('map'); ok('Y: the map', differ(a, b) > 10, f'{differ(a, b):.1f}'); g.tap('y', w=10); g.tap('start', w=10); a = g.shot('halt'); g.wait(60); b = g.shot('halt2'); ok('START halts it', differ(a, b) < .01, f'{differ(a, b):.3f}'); g.tap('start', w=10)
    walk(-1, 0, 40); walk(0, -1, 26); walk(1, 0, 22); a = g.shot('tile'); f = os.path.join(g.home, '.meritous.sav'); ok('nothing is kept unasked', not os.path.exists(f)); g.tap('x', w=60); b = g.shot('recorded'); ok('X on its tile records the journey', os.path.exists(f) and os.path.getsize(f) > 99999, f'{os.path.getsize(f) if os.path.exists(f) else 0}')
    g.tap('start', w=10); g.tap('back', w=10); c = g.shot('leave'); ok('BACK asks', differ(b, c) > 1, f'{differ(b, c):.1f}'); g.tap('a', w=60); c = g.shot('title again'); ok('and A leaves', differ(c, b) > 20, f'{differ(c, b):.1f}'); g.tap('a', w=300); b = g.shot('on'); ok('it goes on where he was', differ(b, a) < differ(b, c) and differ(b, c) > 10, f'{differ(b, a):.1f}')
    walk(0, 1, 60); g.shot('walks')
