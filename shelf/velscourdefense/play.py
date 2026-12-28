# with a controller alone: the title, every page by LB and RB, a free pack torn open and its cards seen, a hero's sheet, the campaign, a hero set down, paused, the battle won by the game's own auto-play at three times the speed, what it brought; and it is all kept
import json
LIBS = {'libjavascriptcoregtk-4.1.so.0', 'libwayland-egl.so.1', 'libwayland-client.so.0', 'libEGL.so.1', 'libGLESv2.so.2', 'libasound.so.2'}      # what the page player runs on, as for the card's own games (games/page)
ENV = {'VD_CHIP': '1', 'VD_LINES': '720'}; SIZE = '1280x720'; CHIP = True; KEEPS = ['.local/share/velscourdefense/save.json']; LONG = 400      # as a Pi 3 has it: 720 lines, drawn by the graphics chip (here: Mesa's software in its place)
MOST = 700      # every hero is put together from painted sheets as he comes into view, and some 100 MB of it are Mesa's software at work in the chip's place. From the third round on it is level (tests/defense_soak.py)
def play(g, ok):
    def ask(js): g.say("eval '*'+JSON.stringify((()=>{try{return (" + js + ")??null}catch(e){return 'FAULT '+e}})())"); return json.loads(json.loads(g.hear('"*'))[1:])
    pad = lambda: ask('__pad.state()')
    def until(js, n=60, w=5):
        for _ in range(n):
            if v := ask(js): return v
            g.wait(w)
    until('!!(globalThis.VDEF&&globalThis.__pad&&document.querySelector("#loading")?.style.display!=="")', 30); g.wait(110); a = g.shot('title'); ok('the title', drawn(a), str(pad())); g.tap('a', w=60); b = g.shot('hub'); ok('A leads to the Bastion', pad()['root'] == 'hub' and differ(a, b) > 5, str(pad()))
    seen = [pad()['root']]
    for _ in range(6): g.tap('rb', w=50); seen.append(pad()['root']); g.shot(seen[-1])
    ok('RB goes through every page', len(set(seen)) == 7, str(seen)); g.tap('lb', w=20); ok('LB goes back', pad()['root'] == seen[-2], str(pad()))
    for _ in range(3):
        if pad()['root'] != 'summon': g.tap('lb', w=40)
    had = ask('Object.keys(VDEF.D.save.cards).length'); ok('the summoning altar, on the free pack', pad()['root'] == 'summon' and 'free' in (pad()['text'] or ''), str(pad())); g.tap('a', w=90); c = g.shot('pack'); ok('a pack in the hand', pad()['pack'], str(pad())); g.tap('a', w=70); g.shot('torn'); g.tap('x', w=250); d = g.shot('cards'); ok('its cards', differ(c, d) > 3 and ask('Object.keys(VDEF.D.save.cards).length') > had, f"{differ(c, d):.1f}, {had}, {ask('Object.keys(VDEF.D.save.cards).length')}")
    for _ in range(4):
        if not pad()['pack']: break
        g.tap('b', w=40)
    ok('and back at the altar', pad()['root'] == 'summon', str(pad())); g.tap('lb', w=50); ok('the squad', pad()['root'] == 'squad', str(pad())); g.tap('x', w=60); g.shot('hero'); ok('X opens the sheet of a hero', pad()['root'] == 'hero', str(pad())); g.tap('start', w=40); ok('Menu opens the settings', pad()['root'] == 'settings', str(pad())); g.shot('settings'); g.tap('b', w=40)
    for _ in range(7):
        if pad()['root'] == 'campaign': break
        g.tap('rb', w=50)
    ok('the campaign', pad()['root'] == 'campaign', str(pad())); g.tap('a', w=40); g.shot('stage')
    g.tap('a', w=60); ok('A begins it', until('!!VDEF.ctl()', 30) is True, str(pad())); g.wait(30); g.shot('words'); ok('what is said before it', pad()['root'] == 'dlg', str(pad())); g.tap('a', 'a', w=20); g.tap('y', w=40); ok('Y leaves that out', pad()['root'] is None and ask('VDEF.ctl().paused') is False, str(pad()))
    until('VDEF.ctl().b.valor>=20'); g.tap('rb', w=6); g.tap('a', w=30); g.shot('battle'); ok('a hero is set down', ask('VDEF.ctl().b.units.length') == 1, str(pad())); g.tap('start', w=20); t = ask('VDEF.ctl().b.t'); g.shot('paused'); g.wait(30); ok('Menu stops everything, on Resume', ask('VDEF.ctl().b.t') == t and pad()['text'] == 'Resume', str(pad())); g.tap('a', w=20); ok('and A goes on', ask('VDEF.ctl().b.t') > t)
    g.tap('back', w=10); [(g.hold('rt', 5, v=32000), g.wait(10)) for _ in range(2)]; ok('View: it plays by itself; RT: three times as fast', ask('[VDEF.ctl().auto,VDEF.ctl().speed]') == [True, 3], str(ask('[VDEF.ctl().auto,VDEF.ctl().speed]'))); g.say('time'); g.wait(300); g.say('time'); g.hear(''); cost = g.hear(''); g.shot('fight')
    ok('the battle is won', until('!VDEF.ctl()||VDEF.ctl().b.done', 120, 30) is True and ask('VDEF.ctl()?.b.won??true') is True, str(ask('VDEF.ctl()?[VDEF.ctl().b.waveI,VDEF.ctl().b.heart]:0'))); g.wait(12); g.shot('clear'); until('__pad.state().root'); g.wait(100); g.shot('won'); ok('and what it brought', pad()['root'] is not None, str(pad())); f = ask('VDEF.D.save.frontier'); ok('the next stage is open', f and f > 1, str(f))
    n = held(g.p.pid, True); g.wait(60); log = open(g.home + '/.log').read(); bad = [l for l in log.splitlines() if any(x in l for x in ('FAULT', 'no such', 'not there', 'too many', 'cannot be'))]; ok('nothing to complain of', not bad, ' / '.join(bad[:4])); return f'{n} MB; ' + cost.split(', canvases')[0]
