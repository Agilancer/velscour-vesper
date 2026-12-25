# its menu; two lives' worth of the first level: a ball let go, the paddle by the stick, a halt, a brick taken out, left and gone on with; a mini game; what was chosen, the game and the points kept
import os
SIZE = '854x480'; KEEPS = ['.lbreakouthd/lbreakouthd.conf', '.lbreakouthd/lbreakouthd.hscr']
def play(g, ok):
    f = lambda n: os.path.join(g.home, '.lbreakouthd', 'lbreakouthd.' + n); kept = lambda n: open(f(n)).read()
    g.wait(60); t = g.shot('title'); ok('the title', drawn(t))
    g.tap('dpdown', w=8); g.tap('dpdown', w=8); g.tap('a', w=30); a = g.shot('settings'); ok('the settings', differ(a, t) > .5, f'{differ(a, t):.1f}'); g.tap('dpdown', w=8); g.tap('dpleft', w=8); g.tap('b', w=20); g.shot('back'); ok('the volume, kept at once', 'volume=90' in kept('conf'))
    g.tap('dpup', w=8); g.tap('dpup', w=20); g.tap('a', w=20); g.tap('a', w=100); a = g.shot('level'); ok('the first level, and it is kept', differ(a, t) > 5 and 'level=0' in kept('sav'), f'{differ(a, t):.1f}')
    g.say('pad 0 lx 30000'); g.wait(20); g.say('pad 0 lx 0'); g.wait(5); b = g.shot('moves'); ok('the stick moves the paddle', differ(a, b) > .2, f'{differ(a, b):.2f}'); g.tap('a', w=36); a = g.shot('flies'); ok('the ball is off', differ(a, b) > .1, f'{differ(a, b):.2f}')
    g.tap('start', w=40); a = g.shot('halt'); g.wait(60); b = g.shot('halt2'); ok('START halts it', differ(a, b) == 0, f'{differ(a, b):.2f}')
    g.tap('dpdown', w=8); g.tap('dpdown', w=8); g.tap('a', w=30); a = g.shot('which'); g.tap('dpright', w=10); b = g.shot('that'); ok('a brick to take out', 0 < differ(a, b) < 3, f'{differ(a, b):.2f}'); g.tap('a', w=20); g.tap('start', w=40); g.tap('dpup', w=20); g.tap('a', w=80); a = g.shot('left'); ok('left, with the game kept', differ(a, t) < 8 and os.path.exists(f('sav')), f'{differ(a, t):.1f}')
    g.tap('dpdown', w=8); g.tap('a', w=100); b = g.shot('on'); ok('and gone on with', differ(a, b) > 5, f'{differ(a, b):.1f}'); g.tap('start', w=40); g.tap('dpup', w=20); g.tap('a', w=80)
    g.tap('a', w=20); g.tap('dpdown', w=20); g.tap('a', w=60); a = g.shot('sets'); g.tap('rb', w=20); b = g.shot('page'); ok('the level sets', differ(a, b) > 1, f'{differ(a, b):.1f}'); g.tap('lb', w=8); g.tap('dpdown', w=8); g.tap('dpdown', w=20); g.tap('a', w=100); a = g.shot('mini'); ok('a mini game', differ(a, b) > 5 and 'levelset=!OUTBREAK!' in kept('sav'), f'{differ(a, b):.1f}')
