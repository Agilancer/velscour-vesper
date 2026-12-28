# Orphaxon: the game's own scripts, made one file, and its pictures, at one commit; and the player they run in (games/page, games/orphaxon; docs/NATIVE_GAMES.md)
src Agilancer/Orphaxon f5c1384d83849987aaaaf91b34389e2949f20648; cd game
swap src/big.js 'function paint(r, s, q, cx, cy) { const' 'function paint(r, s, q, cx, cy) { if (globalThis.__rock) return globalThis.__rock(r, s, q, cx, cy, NOI, canvas); const'      # (games/orphaxon/orphaxon.c)
swap src/engine.js 'if (kk % 1 && n > 1) [mid, mctx]' 'if (false) [mid, mctx]'      # the graphics chip makes it as large as the television, whatever that is
swap src/engine.js "'(pointer: coarse)').matches, pad: false, force" "'(pointer: coarse)').matches, pad: true, force"      # a console has a pad: its buttons are named from the first word on
swap src/world.js "dc.globalCompositeOperation = 'source-over'; dc.globalAlpha = 1;" "if (globalThis.__dark) globalThis.__dark(g.canvas, p.big ? p.dark : DARK[W.room], [[W.hero.x - CX, W.hero.y - 30 - CY, 150, 1], ...all.map(([x, y, rr, , k]) => [x - CX, y - CY, rr * 1.25, Math.min(1, k)])]); else { dc.globalCompositeOperation = 'source-over'; dc.globalAlpha = 1;"
swap src/world.js 'g.drawImage(dk, 0, 0);' 'g.drawImage(dk, 0, 0); }'
swap src/engine.js 'for (let j = 0; j < r * 2; j++) for' "if (globalThis.__glow) globalThis.__glow(d.data, r, R, G, B, col === 'dark' ? 255 : 118); else for (let j = 0; j < r * 2; j++) for"
swap src/main.js 'W.leave.t++ / 12' 'W.leave.t++ * (1 / 12)'      # (games/page/lists.c takes a stroke after ++ for the beginning of a pattern, and leaves the whole script as it is)
swap src/ui.js 'Arrows, Space, J    or a gamepad    or a touch screen' 'The stick to run,  A to jump,  X to fire'
swap src/ui.js "text('The stick to run,  A to jump,  X to fire'" "text(__btn('The stick to run,  A to jump,  X to fire')"      # by the names on the controller in hand (games/orphaxon/own.js)
swap src/ui.js '=> NAME[k][input.touch ? 2 : input.pad ? 1 : 0]' "=> k === 'move' ? NAME[k][1] : __btn(NAME[k][1])"
swap src/ui.js 'text(b, 458, 225' 'text(__btn(b), 458, 225'
swap src/ui.js "'Arrows or W A S D'], ['Jump', 'Space, K or Z'], ['Fire, hold to charge', 'J or X'], ['Slide, air dash', 'L, C or Shift'], ['Blade, counter', 'U or F'], ['Missile', 'I or V'], ['Stand and aim', 'Q'], ['Map', 'M']" "'Stick or cross'], ['Jump', 'A'], ['Fire, hold to charge', 'X or RB'], ['Slide, air dash', 'B or RT'], ['Blade, counter', 'Y'], ['Missile', 'LB'], ['Stand and aim', 'LT'], ['Map', 'View']"
swap src/ui.js "'Press Enter'" "__btn('Press A')"
"$R/tools/esbuild.sh" "$B/esbuild"; "$B/esbuild" src/main.js --bundle --format=iife --charset=utf8 --log-level=warning --outfile="$O/game.js"; cp -R assets "$O/"
cd "$R"; make -s CFLAGS="-O2 -pipe $CPU" build/orphaxon-game; install -s -m755 build/orphaxon-game "$O/orphaxon"
