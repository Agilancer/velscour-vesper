# PARSEC47: the title with its grades and its two ways, a game, shots, the roll, a pause and out
SIZE = '960x540'      # (what it looks like at 1920x1080: OWN_SIZE)
def play(g, ok):
    g.wait(200); a = g.shot('title'); g.tap('b'); g.wait(30); g.shot('lock'); g.tap('b'); g.wait(30); g.tap('dpdown'); g.wait(30); g.shot('grade'); g.tap('a'); g.wait(150); b = g.shot('begins'); ok('a game begins', differ(a, b) > .5); g.say('pad 0 a 1')
    for i in range(6): g.hold('dpleft' if i % 2 else 'dpright', 50)
    g.shot('fight'); g.hold('b', 90); g.wait(20); g.shot('roll')
    for i in range(6): g.hold('dpright' if i % 2 else 'dpleft', 50)
    g.shot('later'); g.say('pad 0 a 0'); g.tap('back'); g.wait(50); c = g.shot('paused'); g.wait(120); d = g.shot('still'); ok('BACK stops it first', differ(c, d) < 2); g.tap('back'); g.wait(200); g.shot('out')
