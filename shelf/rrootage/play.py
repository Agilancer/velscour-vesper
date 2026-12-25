# rRootage: the title, its four ways, a game, the laser and the bomb, a pause and out
SIZE = '960x540'      # (what it looks like at 1920x1080: OWN_SIZE)
def play(g, ok):
    g.wait(200); a = g.shot('title'); g.tap('dpright'); g.wait(20); g.shot('next'); g.tap('dpleft'); g.wait(20); g.tap('b'); g.wait(30); g.shot('psy'); g.tap('b', 'b', 'b'); g.tap('a'); g.wait(150); b = g.shot('begins'); ok('a game begins', differ(a, b) > .5); g.say('pad 0 a 1')
    for i in range(6): g.hold('dpleft' if i % 2 else 'dpright', 60)
    g.shot('fight'); g.say('pad 0 a 0'); g.tap('b'); g.wait(20); g.shot('special')
    for i in range(6): g.say('pad 0 a 1'); g.hold('dpright' if i % 2 else 'dpleft', 60); g.say('pad 0 a 0')
    g.shot('later'); g.tap('back'); g.wait(50); c = g.shot('paused'); g.wait(128); d = g.shot('still'); ok('BACK stops it first', differ(c, d) < 2); g.tap('back'); g.wait(200); e = g.shot('out'); ok('and then gives it up', differ(d, e) > .5)
