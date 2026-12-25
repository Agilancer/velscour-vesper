"""The hand that plays TecnoballZ."""
import os
SIZE = '960x540'


def play(g, ok):
    g.wait(60); a = g.shot('title'); g.tap('dpdown', 'a', w=30); b = g.shot('options'); ok('the options open', a != b)
    g.tap('dpright', w=10); g.tap('dpdown', 'a', w=10); g.tap('dpup', 'dpright', 'dpdown', w=10); g.tap('a', w=10); g.shot('name'); g.tap('b', w=30); g.tap(*['dpdown'] * 3, w=8); g.tap('a', w=30); g.shot('infos'); g.tap('a', w=30); g.tap(*['dpup'] * 4, w=8)
    g.tap('a', w=120); a = g.shot('level'); g.hold('lx', 30, v=-32000); b = g.shot('left'); ok('the stick moves the paddle', a != b); g.hold('dpright', 40); g.shot('cross'); g.tap('b', w=60); c = g.shot('ball'); ok('the ball flies', b != c)
    g.hold('rt', 40, v=32000); g.shot('fire'); g.hold('x', 330); g.shot('gigablitz'); g.tap('start', w=20); a = g.shot('halt'); g.wait(60); g.shot('halt2'); g.tap('b', w=20); ok('B goes on', g.shot('on') != a)
    for i in range(12): g.tap('a', w=10); g.hold('lx', 25, v=32000 if i % 2 else -32000); g.wait(130); g.shot(f'on{i}')
    g.tap('start', w=20); g.tap('dpdown', 'a', w=250); g.shot('the second player, or over'); g.tap('a', w=60); g.tap('start', w=20); g.shot('halt3'); g.tap('dpdown', 'dpdown', 'a', w=60); g.shot('title2'); g.tap('dpdown', w=8); g.tap(*['dpdown'] * 4, w=8); g.tap('a', w=60); g.shot('scores')
    ok('it keeps what was chosen', os.path.getsize(f'{g.home}/.tecnoballz/scores') > 100)
