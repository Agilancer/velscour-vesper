# from its menu into the first level: a run, a jump, a shot
def play(g, ok):
    g.wait(120); t = g.shot('menu'); ok('its menu is there', drawn(t)); g.tap('a', w=60); g.tap('a', w=120); a = g.shot('level'); ok('A begins', differ(t, a) > 10, f'{differ(t, a):.1f}'); g.hold('dpright', 90); g.tap('a', w=6); b = g.shot('jump'); ok('he runs and jumps', differ(a, b) > 5, f'{differ(a, b):.1f}'); g.hold('x', 8); g.shot('shot')
