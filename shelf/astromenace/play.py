# a pilot, the first mission, a weapon taken up and put down, into space: it flies and shoots; START halts
KEEPS = ['.config/astromenace/*']; SIZE = '960x540'
def play(g, ok):
    g.wait(20); g.tap('a', w=80); g.shot('title'); g.tap('a', w=100); g.shot('tip'); g.tap('a', w=50); g.tap('a', w=40); g.shot('pilot'); g.tap('a', w=70); g.shot('missions'); g.tap('a', w=100); g.shot('arms'); g.tap('b', w=60); g.shot('shop')
    for i in range(3): g.tap('dpleft', w=6)
    for i in range(3): g.tap('dpup', w=6)
    g.tap('a', w=8); g.shot('carry'); g.tap('dpdown', w=6); a = g.shot('over'); g.tap('a', w=20); b = g.shot('put'); ok('a weapon goes into a slot', differ(a, b) > .5, f'{differ(a, b):.2f}')
    for i in range(3): g.tap('dpdown', w=6)
    for i in range(3): g.tap('dpright', w=6)
    g.shot('go'); g.tap('a', w=60); g.shot('how'); g.tap('a', w=170); a = g.shot('space'); g.hold('lx', 30, v=-32000); b = g.shot('left'); ok('it flies', differ(a, b) > .5, f'{differ(a, b):.2f}'); g.say('pad 0 a 1', 'pad 0 b 1', 'wait 40'); g.shot('shoot'); g.say('wait 100'); g.shot('later'); g.say('pad 0 a 0', 'pad 0 b 0')
    g.tap('start', w=60); g.shot('halt'); g.tap('a', w=60); g.shot('goon')
