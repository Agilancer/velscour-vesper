# Titanion: the title and its three ways, a game, shots and the beam, a pause and out
SIZE = '960x540'      # (what it looks like at 1920x1080: OWN_SIZE)
def play(g, ok):
    g.wait(200); a = g.shot('title'); g.tap('dpdown'); g.wait(20); g.shot('basic'); g.tap('dpup'); g.wait(20); g.tap('a'); g.wait(150); b = g.shot('begins'); ok('a game begins', differ(a, b) > .5); g.say('pad 0 a 1')
    for i in range(6): g.hold('dpleft' if i % 2 else 'dpright', 60)
    g.shot('fight'); g.say('pad 0 a 0'); g.tap('b'); g.wait(20); g.shot('beam')
    for i in range(6): g.say('pad 0 a 1'); g.hold('dpright' if i % 2 else 'dpleft', 60); g.say('pad 0 a 0')
    g.shot('later'); g.tap('back'); g.wait(50); c = g.shot('paused'); g.wait(120); d = g.shot('still'); up = (0, 0, c.width, c.height // 2); ok('BACK stops it first', differ(c.crop(up), d.crop(up)) < 1)
    g.tap('back'); g.wait(200); g.shot('out')
