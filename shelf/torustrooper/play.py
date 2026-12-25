# Torus Trooper: the title and its grades, a flight, shots and a charge, a pause and out
SIZE = '960x540'      # (what it looks like at 1920x1080: OWN_SIZE)
def play(g, ok):
    g.wait(200); a = g.shot('title'); g.tap('dpright'); g.wait(20); g.shot('hard'); g.tap('dpleft'); g.wait(20); g.tap('a'); g.wait(120); b = g.shot('begins'); ok('a flight begins', differ(a, b) > 1); g.say('pad 0 dpup 1'); g.say('pad 0 a 1')
    for i in range(6): g.hold('dpleft' if i % 2 else 'dpright', 60)
    g.shot('fast'); g.say('pad 0 a 0'); g.hold('b', 90); g.shot('charge')
    for i in range(4): g.say('pad 0 a 1'); g.hold('dpright' if i % 2 else 'dpleft', 40); g.say('pad 0 a 0')
    g.shot('later'); g.say('pad 0 dpup 0'); g.tap('back'); g.wait(50); c = g.shot('paused'); g.wait(128); d = g.shot('still'); ok('BACK stops it first', differ(c, d) < 2); g.tap('back'); g.wait(200); g.shot('out')
