// tools/shot_svg.mjs: draws SVG files as pictures with whatever Chromium Playwright has. Standard input: [{"svg": file, "w": .., "h": .., "out": file.png}, ...]; what is not painted stays see-through.
import { createRequire } from 'node:module'; import { readFileSync } from 'node:fs';
const { chromium } = createRequire(import.meta.url)('playwright'), jobs = JSON.parse(readFileSync(0, 'utf8')), b = await chromium.launch(), p = await b.newPage();
for (const j of jobs) { await p.setViewportSize({ width: j.w, height: j.h }); await p.setContent(`<style>html,body{margin:0;background:transparent}svg{display:block}</style>${readFileSync(j.svg, 'utf8')}`); await p.screenshot({ path: j.out, omitBackground: true }); }
await b.close();
