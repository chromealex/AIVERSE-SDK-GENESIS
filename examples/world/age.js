// The body at another age, on the engine: view.age(story, t) of world.js. story: await GenesisTime.story(base) of examples/atlas/time.js,
// t: billions of years after birth. The numbers are the story's; here the shown ones only drift towards the wanted ones, and the maps with them.
(function () {
'use strict';
const lerp = (a, b, k) => a + (b - a) * k, clamp = (x, a, b) => Math.min(b, Math.max(a, x)), smooth = (a, b, x) => { x = clamp((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); };
const calm = matchMedia('(prefers-reduced-motion:reduce)');
const picture = async u => { const r = await fetch(u); if (!r.ok) throw new Error(u + ': ' + r.status); return createImageBitmap(await r.blob(), { colorSpaceConversion: 'none' }); };
const pixels = (image, w, h, y = 0, high = image.height) => { const c = new OffscreenCanvas(w, h), g = c.getContext('2d', { willReadFrequently: true }); g.drawImage(image, 0, y, image.width, high, 0, 0, w, h); return g.getImageData(0, 0, w, h).data; };

/// send(numbers), map(which, width, height, bytes): the engine's side. Nothing reaches it before begin(): the body that stands at another age
/// now keeps its maps while the next one is made ready on the way to it.
async function open(story, base, tell, lay) {
  let live = false; const kept = new Map(); let last = null;
  const send = s => { last = s; if (live) tell(s); }, map = (k, w, h, b) => { if (live) lay(k, w, h, b); else kept.set(k, [k, w, h, b.slice()]); };
  const d = story.data, [w, h] = d.cell, globe = await (await fetch(base + 'globe/globe.json')).json(), measured = globe.color === 'measured';
  const [sheet, ground, colour, raw] = await Promise.all([picture(base + 'evolution/maps.jpg'), picture(base + 'globe/ground.jpg'), measured ? picture(base + 'globe/color.jpg') : null, fetch(base + 'globe/height.bin').then(r => r.blob())]);
  const z = await GenesisTime.heights(raw), half = new Uint16Array(z.v.length), f = new Float32Array(1), n = new Int32Array(f.buffer);
  for (let i = 0; i < half.length; i++) { f[0] = z.v[i]; const x = n[0], e = (x >> 23 & 255) - 112; half[i] = e <= 0 ? 0 : x >> 16 & 0x8000 | e << 10 | x >> 13 & 1023; }
  map(0, z.w, z.h, new Uint8Array(half.buffer));
  const W = Math.min(2048, (colour || ground).width), tone = pixels(ground, W, W / 2), rgb = colour ? pixels(colour, W, W / 2) : tone.slice(); for (let i = 0; i < tone.length; i += 4) rgb[i + 3] = tone[i + 2];
  map(3, W, W / 2, rgb);
  const cells = new Map(), cell = i => { if (!cells.has(i)) { if (cells.size > 5) cells.delete(cells.keys().next().value); cells.set(i, pixels(sheet, w * 2, h, i * h, h)); } return cells.get(i); };
  const now = new Float32Array(w * h * 8), a = new Uint8Array(w * h * 4), b = new Uint8Array(w * h * 4); let want = null, shown = null, goal = null, from = null, settled = true;
  const numbers = s => {
    const o = new Float32Array(40), over = s.over, air = s.air, dead = s.climate === 'giant-star', thick = air[0] / 1000, big = smooth(0, Math.log(8), Math.log(s.starRad / d.radNow));
    const kr = lerp(dead ? 0 : Math.min(thick, 60), .55 / d.gravityG, over), on = ((s.pressurePa ?? 1e5) < 60 ? 0 : 1) * smooth(.97, 1, s.grow) * (1 - s.disc) * (1 - .9 * s.melt) * (1 - smooth(.05, .3, s.starRad));
    const l = s.light, y = l[0] * .25 + l[1] * .65 + l[2] * .1;
    o.set([...s.soil, s.grow, ...s.rock, s.melt, ...s.sand, s.steam, ...s.leafC, s.wet, ...s.herbC, s.firn, s.level, over, measured ? 1 - s.melt : 0, clamp(Math.pow(s.flux / d.fluxNow, .45), .7, 1.35),
      s.disc, s.swallow, s.starRad / d.radNow, s.starK, ...l.map(v => Math.pow(v / y, lerp(.55, 1, big))), s.t >= (d.events.find(e => e.id === 'moon') || { t: d.bornGyr }).t ? 1 : 0,
      1000 * kr * on, lerp(air[1], Math.min(air[1], 6500), over), 1000 * lerp(dead ? 0 : Math.min(air[2] / 1000, 5), 1e-5 / 4.4e-6, over) * on, lerp(air[3], 4200, over), ...[4, 5, 6].map((i, q) => 1000 * lerp(air[i] / 1000, [1, .93, .76][q], over)), s.stage === 'animals' ? 1 : 0]);
    return o;
  };
  const LOG = new Set([26, 27]), STEP = new Set([31, 39]);
  return {
    base,
    begin() { if (live) return; live = true; for (const m of kept.values()) lay(...m); kept.clear(); if (last) tell(last); },
    go(t) {
      const s = story.at(t); want = numbers(s); const p = cell(d.frames[s.i].map), q = cell(d.frames[s.j].map); goal = [p, q, s.k]; settled = false;
    },
    /// Once a frame; dt: seconds. False: nothing moves any more.
    step(dt) {
      if (settled) return false;
      const k = calm.matches || !shown ? 1 : 1 - Math.exp(-dt / .22), [p, q, m] = goal; let far = 0;
      if (!shown) shown = want.slice(); else for (let i = 0; i < 40; i++) { const x = STEP.has(i) ? want[i] : LOG.has(i) ? Math.exp(lerp(Math.log(shown[i]), Math.log(want[i]), k)) : lerp(shown[i], want[i], k); far = Math.max(far, Math.abs(x - want[i]) / Math.max(Math.abs(want[i]), .3)); shown[i] = x; }
      const end = far < .002 && k < 1 ? 1 : k; if (end === 1) shown.set(want);
      for (let r = 0, i = 0; r < h; r++) for (let c = 0; c < w * 2; c++, i += 4) for (let u = 0, j = ((r * w + c % w) * 4), out = c < w ? a : b, base_ = c < w ? 0 : 4; u < 3; u++) { const x = (now[(j >> 2) * 8 + base_ + u] += (p[i + u] + (q[i + u] - p[i + u]) * m - now[(j >> 2) * 8 + base_ + u]) * end); out[j + u] = x + .5; }
      send(shown); map(1, w, h, a); map(2, w, h, b); settled = end === 1; return true;
    }
  };
}
window.GenesisAge = { open };
})();
