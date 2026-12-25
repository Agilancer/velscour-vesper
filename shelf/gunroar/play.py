# Gunroar: the title and its modes, a game, its guns and its lance, a pause, and two ships at once
SIZE = '960x540'      # (what it looks like at 1920x1080: OWN_SIZE)
def play(g, ok):
    g.wait(230); a = g.shot('title'); g.tap('a'); g.wait(120); b = g.shot('sea'); ok('a game begins', differ(a, b) > 1)
    g.hold('dpup', 40); g.say('pad 0 a 1'); g.say('pad 0 dpright 1'); g.wait(50); g.say('pad 0 dpright 0'); g.wait(60); g.shot('guns'); g.say('pad 0 a 0'); g.tap('b'); g.wait(12); g.shot('lance')
    for i in range(8): g.hold('dpup', 30); g.say('pad 0 a 1'); g.wait(60); g.say('pad 0 a 0'); g.hold('dpleft' if i % 2 else 'dpright', 20)
    g.shot('fight'); g.tap('back'); g.wait(50); c = g.shot('paused'); g.wait(60); d = g.shot('still'); ok('BACK stops it first', differ(c, d) < 3); g.tap('back'); g.wait(230); g.tap('dpdown'); g.wait(20); g.tap('dpdown'); g.wait(30); g.shot('modes')
