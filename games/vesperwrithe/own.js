// What Vesperwrithe's page has of its own: its two canvases (index.html: the world below, the HUD, the book and the title over it), and its doors, which
// turn on their hinges without WebGL (slab.js stands in for three.js; vw.c draws them).
'use strict';
(() => {
const { H, G, Canvas, byId, page, out } = globalThis.__page; delete globalThis.__page;
byId.world = new Canvas(); byId.view = new Canvas(); page.layers = [{ canvas: byId.world, seen: () => G.document.body.classList.contains('playing') }, { canvas: byId.view }];      // (src/game.css: the world is hidden until he plays)
const plain = Canvas.prototype.getContext, gl2 = { isContextLost: () => false }; Canvas.prototype.getContext = function (k, o) { return k === 'webgl2' ? gl2 : plain.call(this, k, o); };      // (src/doors.js asks whether there is any; src/postfx.js asks for the older one, and does without)
G.__slab = (c, ...a) => { out(); H.slab(c._i, ...a); };
})();
