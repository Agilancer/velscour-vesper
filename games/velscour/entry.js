// Where the console's version of the game begins: esbuild puts this file and the game's own modules together (tools/vs_pack.sh runs it in the game's folder, so ./src is the game's).
import { G, saveSettings } from './src/state.js';
import { input } from './src/core/input.js';
import { camera } from './src/core/view.js';
import { controls } from './src/game/controls.js';
import { Auto } from './src/game/autoplay.js';
import { BIOMES, BIOME_BY_ID } from './src/data/biomes.js';
import { loadArtFor } from './src/core/enemyart.js';
import { SKILLS } from './src/data/skills.js';
import { SLOT_KEYS, RMB } from './src/data/bar.js';
import { rollItem } from './src/data/items.js';
import './src/main.js';
import { Pad } from './pad.js';
globalThis.VV = { G, saveSettings, input, camera, controls, Auto, BIOMES, BIOME_BY_ID, loadArtFor, SKILLS, SLOT_KEYS, RMB, rollItem, Pad };
