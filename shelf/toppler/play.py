# its title, how it is played, one life by the options; a tower: a door, a walk, a jump, a halt; lost, with a name; the points and all that was chosen kept
import os
SIZE = '854x480'; KEEPS = ['.toppler/.toppler.rc', '.toppler/toppler.hsc']
def play(g, ok):
    kept = lambda f: open(os.path.join(g.home, '.toppler', f), 'rb').read()
    g.wait(60); t = g.shot('title'); ok('the title', drawn(t))
    for i in range(3): g.tap('dpup', w=6)
    g.tap('a', w=20); a = g.shot('how'); ok('how it is played', differ(a, t) > 3, f'{differ(a, t):.1f}'); g.tap('b', w=6); g.tap('dpdown', w=6); g.tap('a', w=20); a = g.shot('options'); ok('the options', differ(a, t) > 3, f'{differ(a, t):.1f}')
    g.tap('dpleft', w=6); g.tap('dpleft', w=20); g.shot('one'); ok('one life, kept at once', b'start_lives: 1' in kept('.toppler.rc'))
    g.tap('b', w=20); g.tap('dpdown', w=6); g.tap('dpdown', w=6); g.tap('a', w=60); a = g.shot('comes'); g.tap('a', w=20); b = g.shot('there'); ok('a tower', differ(t, b) > 3 and differ(a, b) > 1, f'{differ(t, b):.1f} {differ(a, b):.1f}')
    g.tap('dpup', w=60); a = g.shot('door'); ok('up: through the door', differ(a, b) > 1, f'{differ(a, b):.1f}'); g.say('pad 0 lx 30000'); g.wait(24); b = g.shot('walks'); ok('he walks, and the tower turns', differ(a, b) > 1, f'{differ(a, b):.1f}')
    g.tap('a', w=26); a = g.shot('jumps'); ok('a jump', differ(a, b) > 1, f'{differ(a, b):.1f}'); g.say('pad 0 lx 0'); g.wait(20)
    g.tap('start', w=20); a = g.shot('halt'); g.say('pad 0 lx 30000'); g.wait(40); b = g.shot('halt2'); ok('START halts it', differ(a, b) < 3, f'{differ(a, b):.2f}'); g.say('pad 0 lx 0'); g.wait(4); g.tap('start', w=6)
    g.say('pad 0 lx -30000'); g.wait(300); g.say('pad 0 lx 0'); g.wait(60); a = g.shot('name'); g.tap('dpup', w=10); b = g.shot('letter'); ok('he fell; a letter more to the name', 0 < differ(a, b) < 3, f'{differ(a, b):.2f}'); g.tap('a', w=60); g.shot('scores')
    ok('the points are kept', b'PlayerA' in kept('toppler.hsc')); ok('and the name', b'"PlayerA"' in kept('.toppler.rc')); g.tap('a', w=30); a = g.shot('again'); ok('the title again', differ(a, t) < 8, f'{differ(a, t):.1f}')
