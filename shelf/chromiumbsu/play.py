# Chromium B.S.U.: the menu and its settings, a flight, fire, a halt, the ship thrown away, the end of a flight and back, and the settings kept
SIZE = '640x360'
KEEPS = ['.chromium-bsu']


def play(g, ok):
    g.wait(150); a = g.shot('menu'); g.wait(40); b = g.shot('menu2'); ok('the menu is drawn and moves', drawn(a) and differ(a, b) > 1)
    g.tap('dpdown', w=6); g.tap('dpdown', w=6); g.tap('dpright', w=30)
    g.say('pad 0 ly 25000'); g.wait(6); g.say('pad 0 ly 0'); g.wait(6); g.tap('dpleft', w=30); g.shot('settings')
    g.tap('start', w=90); a = g.shot('flight'); ok('START flies', differ(a, b) > 5)
    g.say('pad 0 lx -30000'); g.wait(50); b = g.shot('left'); g.say('pad 0 lx 30000'); g.wait(90); c = g.shot('right'); g.say('pad 0 lx 0'); ok('the stick flies the ship', differ(b, c) > .5)
    g.hold('a', 60); g.say('pad 0 rt 30000'); g.wait(60); g.say('pad 0 rt 0'); g.shot('fire')
    g.tap('start', w=60); a = g.shot('halt'); g.tap('start', w=60); b = g.shot('on'); ok('START halts and goes on', differ(a, b) > .3)
    g.tap('start', w=30); g.tap('back', w=90); a = g.shot('menu3'); ok('BACK opens the menu', differ(a, b) > 5); g.tap('b', w=60); b = g.shot('back'); ok('B goes back to the flight', differ(a, b) > 5)
    for n in range(6): g.tap('b', w=12); g.tap('b', w=150)
    g.wait(150); a = g.shot('over'); g.tap('b', w=90); b = g.shot('menu4'); ok('a flight ends when its ships are gone', differ(a, b) > 5)
    f = open(g.home + '/.chromium-bsu').read(); ok('the settings are kept', 'gameSkillBase 0.6' in f and 'gfxLevel 1' in f, f[-260:])
