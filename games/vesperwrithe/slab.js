// What src/doors.js asks of three.js, and no more: one slab at a time, on its hinge, seen from in front. It stands in for src/vendor/three.min.js when the
// console puts the game together (system/bin/vesperwrithe-build); the drawing is done in C (vw.c: h_slab).
export const ColorManagement = { enabled: true }, LinearSRGBColorSpace = 'srgb-linear', NoColorSpace = '', NearestFilter = 1003, DoubleSide = 2;
class Vec { constructor() { this.x = this.y = this.z = 0; } set(x, y, z) { this.x = x; this.y = y; this.z = z; return this; } }
class Thing { constructor() { this.children = []; this.visible = true; this.position = new Vec(); this.rotation = new Vec(); } add(c) { this.children.push(c); return this; } remove(c) { const i = this.children.indexOf(c); if (i >= 0) this.children.splice(i, 1); return this; } }
export class Scene extends Thing {} export class Group extends Thing {}
export class Mesh extends Thing { constructor(g, m) { super(); this.geometry = g; this.material = m; } }
class Attribute { constructor(a, n) { this.array = a instanceof Float32Array ? a : new Float32Array(a); this.itemSize = n; } }
class Geometry { constructor() { this.attributes = {}; this.groups = []; } setAttribute(k, a) { this.attributes[k] = a; return this; } addGroup(start, count, materialIndex = 0) { this.groups.push({ start, count, materialIndex }); } dispose() {} }
export class BoxGeometry extends Geometry { constructor() { super(); this.setAttribute('position', new Attribute([], 3)); } }
export class MeshBasicMaterial { constructor(o) { Object.assign(this, o); this.map = null; } }
export class CanvasTexture { constructor(c) { this.image = c; } dispose() {} }
export class PerspectiveCamera {
  constructor(fov, aspect, near, far) { this.fov = fov; this.aspect = aspect; this.near = near; this.far = far; this.position = new Vec(); this.view = null; }
  setViewOffset(w, h, x, y, vw, vh) { this.view = { w, h, x, y, vw, vh }; } updateProjectionMatrix() {}
}
export class WebGLRenderer {
  constructor() { this.domElement = document.createElement('canvas'); this.domElement.getContext('2d'); }
  setPixelRatio() {} setClearColor() {} getContext() { return this.domElement.getContext('webgl2'); } setSize(w, h) { this.domElement.width = w; this.domElement.height = h; }
  render(scene, cam) {
    const c = this.domElement, v = cam.view, far = v.h / 2 / Math.tan(cam.fov * Math.PI / 360);      // how many dots one is long, one away
    for (const p of scene.children) { if (!p.visible) continue; const m = p.children[0], g = m.geometry, parts = new Int32Array(g.groups.length * 3); g.groups.forEach((q, i) => parts.set([q.start, q.count, m.material[q.materialIndex].map.image._i], i * 3));
      globalThis.__slab(c, c.width, c.height, v.w / 2 - v.x, v.h / 2 - v.y, far, cam.position.z, p.position.z, p.rotation.y, g.attributes.position.array, g.attributes.uv.array, parts); return; }
  }
}
