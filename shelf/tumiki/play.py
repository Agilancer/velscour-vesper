# TUMIKI Fighters: the title, the first stage, shots and pieces, a pause and out
SIZE = '960x540'      # (what it looks like at 1920x1080: OWN_SIZE)
def play(g, ok):
    g.wait(200); a = g.shot('title'); g.tap('a'); g.wait(200); b = g.shot('begins'); ok('a game begins', differ(a, b) > 1); g.say('pad 0 a 1')
    for i in range(8): g.hold('dpup' if i % 2 else 'dpdown', 50); g.hold('dpright' if i % 4 < 2 else 'dpleft', 30)
    g.shot('fight'); g.say('pad 0 b 1'); g.wait(40); g.shot('pulled-in'); g.say('pad 0 b 0')
    for i in range(8): g.hold('dpdown' if i % 2 else 'dpup', 50)
    g.shot('later'); g.say('pad 0 a 0'); g.tap('back'); g.wait(50); c = g.shot('paused'); g.wait(120); d = g.shot('still'); ok('BACK stops it first', differ(c, d) < 2); g.tap('back'); g.wait(200); g.shot('out')
