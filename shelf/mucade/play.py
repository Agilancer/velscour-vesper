# Mu-cade: the title and its table, a game, a pause and out; and another: shots with a button and with the right stick, the tail cut off
SIZE = '960x540'      # (what it looks like at 1920x1080: OWN_SIZE)
def play(g, ok):
    g.wait(300); a = g.shot('title'); g.tap('a'); g.wait(60); b = g.shot('begins'); ok('a game begins', differ(a, b) > .5)
    g.tap('back'); g.wait(50); c = g.shot('paused'); g.wait(120); d = g.shot('still'); ok('BACK stops it first', differ(c, d) < 2); g.tap('back'); g.wait(200); e = g.shot('out'); ok('and then gives it up', differ(d, e) > .5)
    g.tap('a'); g.wait(60); g.say('pad 0 a 1')
    for i in range(6): g.hold('dpleft' if i % 2 else 'dpright', 25)
    g.shot('fight'); g.say('pad 0 a 0'); g.tap('b'); g.wait(20); g.shot('tail')
    for i in range(6): g.say('pad 0 ry -30000'); g.hold('dpup' if i % 2 else 'dpdown', 25); g.say('pad 0 ry 0')
    g.shot('later')
