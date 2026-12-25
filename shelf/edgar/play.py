# its first lesson, by the names of a pad's buttons, then out of it to the title and into the game
def play(g, ok):
    g.wait(60); t = g.shot('title'); ok('it begins with its name', drawn(t)); g.tap(*['a'] * 7, w=30); g.hold('dpright', 60); g.tap('a', w=10); a = g.shot('walk'); ok('he walks', differ(t, a) > 1, f'{differ(t, a):.1f}'); g.tap('start', w=40); g.shot('menu'); g.tap('dpdown', 'dpdown', 'dpdown', 'a', w=40); g.shot('menu2')
