SIZE = '960x540'; KEEPS = ['.config/Bugdom/*']
def play(g, ok):
    check = lambda what, yes: ok(what, yes)
    def go(): g.tap('a', w=8); g.tap('a', w=100)
    g.wait(100); g.shot('maker'); g.tap('a', w=60); g.tap('a', w=60); title = g.shot('title'); g.wait(420); g.shot('logo'); g.tap('a', w=60); menu = g.shot('menu'); check('its title and its menu are drawn', drawn(title) and drawn(menu) and differ(title, menu) > 10)
    g.tap('dpright', w=16); g.tap('dpright', w=16); check('the menu goes from one picture to the next', differ(menu, g.shot('next')) > 1); go(); a = g.shot('settings'); g.tap('dpdown', w=16); g.tap('dpdown', w=16); g.tap('dpright', w=16); check('a setting is changed with the cross', differ(a, g.shot('settings2')) > .1); g.tap('dpleft', w=16); g.tap('b', w=100)
    g.tap('dpdown', w=16); go(); g.shot('files'); g.tap('b', w=100); g.tap('dpdown', w=16); g.tap('dpleft', w=16); go(); g.shot('credits'); g.tap('a', w=100); g.shot('pad'); g.tap('b', w=100); g.tap('dpup', w=16); go(); g.shot('level')
    g.tap('a', w=60); g.tap('a', w=60); g.tap('a', w=60); g.wait(100); a = g.shot('lawn'); check('the lawn is drawn', drawn(a) and differ(menu, a) > 15); g.hold('ly', 90, v=-32000); check('he walks', differ(a, g.shot('walk')) > 4); a = g.shot('b'); g.tap('a', w=12); check('he leaps', differ(a, g.shot('leap')) > 1); g.wait(60)
    g.tap('b', w=30); g.say('pad 0 ly -32000'); g.wait(60); g.shot('ball'); g.hold('lx', 50, v=20000); g.wait(100); g.shot('roll'); g.say('pad 0 ly 0'); g.tap('b', w=60); g.tap('x', w=10); g.shot('kick'); g.hold('rx', 60, v=30000); g.shot('look')
    g.tap('start', w=60); a = g.shot('halt'); g.wait(60); check('START halts it', differ(a, g.shot('halt2')) < .5); g.tap('dpdown', w=20); g.shot('halt3'); g.tap('a', w=200); a = g.shot('over'); g.tap('a', w=200); g.shot('end'); g.tap('a', w=200); g.shot('again'); g.tap('a', w=100); check('and back to the menu', differ(menu, g.shot('menu2')) < 12)
