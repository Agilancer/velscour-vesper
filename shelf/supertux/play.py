# past the intro (START), along the map to the first real level with two players: they run and jump; START halts; out again
KEEPS = ['.local/share/supertux2/config', '.local/share/supertux2/profile1/world1.stsg']; SIZE = '960x540'; PADS = 2
def play(g, ok):
    g.wait(150); g.shot('title'); g.tap('a', w=130); g.shot('intro'); g.tap('start', w=110); g.shot('map'); g.tap('dpdown', w=80); g.tap('a', w=170); g.shot('names'); g.tap('a', w=100); a = g.shot('begin'); g.say('pad 0 lx 32000'); g.wait(16); g.say('pad 1 lx 32000')
    d = 0
    for i in range(3): g.wait(45); g.tap('a', held=30, w=8); g.tap('a', p=1, held=26, w=8); d = max(d, differ(a, g.shot(f'run{i}')))
    ok('two of them run', d > 2, f'{d:.1f}'); g.say('pad 0 lx 0', 'pad 1 lx 0'); g.tap('start', w=50); a = g.shot('halt'); g.wait(50); b = g.shot('halt2'); ok('START halts it', differ(a, b) < .5, f'{differ(a, b):.2f}')
    g.tap('dpup', w=20); g.tap('a', w=60); g.shot('sure'); g.tap('a', w=200); g.shot('out')
