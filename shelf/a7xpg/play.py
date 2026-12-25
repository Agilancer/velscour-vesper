# A7Xpg: the title, the first stage, a boost, a pause and out
SIZE = '960x540'      # (what it looks like at 1920x1080: OWN_SIZE)
def play(g, ok):
    g.wait(200); a = g.shot('title'); g.tap('a'); g.wait(150); b = g.shot('begins'); ok('a game begins', differ(a, b) > .5)
    for i, d in enumerate(['dpup', 'dpright', 'dpdown', 'dpleft'] * 3): g.say('pad 0 a 1'); g.hold(d, 30); g.say('pad 0 a 0'); g.wait(4)
    g.shot('run'); g.tap('back'); g.wait(50); c = g.shot('paused'); g.wait(120); d = g.shot('still'); ok('BACK stops it first', differ(c, d) < 2); g.tap('back'); g.wait(200); g.shot('out')
