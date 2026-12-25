# its menu by the pad's cross; a duel, its halt; from a kept game: the stampede, the shoot-out with its crosshairs, and after the last life a name for the list
import struct
from pathlib import Path
SIZE = '960x540'; KEEPS = ['.config/BillyFrontier/BillySave0', '.config/BillyFrontier/HighScores']
def play(g, ok):
    def light(im): a = im.resize((16, 9)).convert('L').tobytes(); return sum(a) / len(a)
    def lit(most=60):      # until the picture has come up out of the dark and stays
        g.wait(20); was = 0
        for i in range(most):
            g.wait(10); b = light(g.shot('lit'))
            if b > 12 and abs(b - was) < .4: return
            was = b
    d = Path(g.home) / '.config/BillyFrontier'; d.mkdir(parents=True, exist_ok=True); (d / 'BillySave0').write_bytes(b'NewBillySaveV01\0' + struct.pack('<IBBBB', 4000, 0, 0b111110, 0, 0))      # (four duels won and no life to spare; the first duel is still to come)
    g.wait(100); g.tap('a', w=80); a = g.shot('menu'); g.tap('dpdown', w=15); g.tap('dpdown', w=15); g.shot('menu2'); g.tap('a', w=40); g.shot('settings'); g.tap('b', w=40)
    g.tap('dpdown', w=15); g.tap('a', w=40); g.shot('kept'); g.tap('a', w=20); lit(); a = g.shot('board'); g.tap('a', w=20); lit(); g.wait(200); g.shot('duel'); [g.tap(b, w=6) for b in ('dpup', 'dpdown', 'dpleft', 'dpright')]; g.shot('duel2')
    g.tap('start', w=30); a = g.shot('halt'); g.wait(60); b = g.shot('halt2'); ok('START halts it', differ(a, b) < 1.5, f'{differ(a, b):.2f}'); g.tap('dpdown', w=15); g.tap('a', w=20); lit(); g.shot('back')
    g.tap('dpdown', w=15); g.tap('a', w=40); g.tap('a', w=20); lit(); g.tap('dpright', 'dpright', w=15); g.shot('board2'); g.tap('a', w=20); lit(); g.wait(60); a = g.shot('swamp'); g.hold('lx', 30, v=26000); g.tap('a', w=8); g.shot('aim'); g.hold('rx', 40, v=32000); b = g.shot('round'); ok('the right stick turns him', differ(a, b) > 8, f'{differ(a, b):.1f}'); g.tap('start', w=30); g.tap('dpdown', w=15); g.tap('a', w=20); lit()
    g.tap('dpdown', w=15); g.tap('a', w=40); g.tap('a', w=20); lit(); g.tap('dpright', w=15); g.tap('a', w=20); lit(); a = g.shot('cows'); g.hold('lx', 30, v=26000); b = g.shot('cows2'); ok('they run', differ(a, b) > 4, f'{differ(a, b):.1f}'); g.wait(500); lit(); g.wait(260); g.tap('dpup', w=20); g.tap('a', w=20); g.tap('dpup', w=20); g.shot('name'); g.tap('start', w=20); lit(); g.shot('menu3')
