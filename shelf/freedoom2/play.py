# the title, the menu, the first level; walking, turning, a shot; and what it keeps
KEEPS = ['freedoom*/default.cfg', 'freedoom*/more.cfg']
def play(g, ok):
    g.wait(60); t = g.shot('title'); ok('its title is there', drawn(t)); g.tap('a', w=20); m = g.shot('menu'); ok('A brings the menu', differ(t, m) > 1, f'{differ(t, m):.1f}'); g.tap(*('aa' if g.id == 'freedoom1' else 'a'), w=140); g.tap('a', w=150); a = g.shot('level'); ok('and through it into a level', differ(m, a) > 10, f'{differ(m, a):.1f}')
    g.hold('ly', 40, v=-32000); b = g.shot('walk'); ok('the left stick walks', differ(a, b) > 1, f'{differ(a, b):.1f}'); g.hold('rx', 20, v=30000); c = g.shot('turn'); ok('the right one turns', differ(b, c) > 2, f'{differ(b, c):.1f}'); g.say('pad 0 rt 32000', 'wait 14'); g.shot('shot'); g.say('pad 0 rt 0', 'wait 5')
