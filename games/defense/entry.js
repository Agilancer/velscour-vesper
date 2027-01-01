// Where the console's version of the game begins (pack.py puts this file beside its src/)
import './eyes.js';
import './src/main.js';
import './pad.js';
import { rosterAhead } from './src/data/waves.js';
import { ART } from './src/core/assets.js';
import { battleActive } from './src/ui/battle.js';
// (pack.py: which foes march where, a few milliseconds a picture, from two seconds after the first page is there)
let n = 0; const more = () => { if (!ART.monsters || battleActive() || ++n < 120 || rosterAhead(performance.now() + 3)) requestAnimationFrame(more); }; requestAnimationFrame(more);
