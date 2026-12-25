// The body at another age, on the engine: view.age(story, t) of world.js. story: await GenesisTime.story(base) of examples/atlas/time.js,
// t: billions of years after birth. The numbers are the story's; here the shown ones only drift towards the wanted ones, and the maps with them.
(function () {
'use strict';
const lerp = (a, b, k) => a + (b - a) * k, clamp = (x, a, b) => Math.min(b, Math.max(a, x)), smooth = (a, b, x) => { x = clamp((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); };
const calm = matchMedia('(prefers-reduced-motion:reduce)');
const file = async u => { const r = await fetch(u); if (!r.ok) throw new Error(u + ': ' + r.status); return r.blob(); };
const picture = async u => createImageBitmap(await file(u), { colorSpaceConversion: 'none' });
// createImageBitmap() of Safari dithers a grey PNG by 1 or 2: numbers of plates come through an <img>, which keeps every byte.
const exact = async u => { const i = new Image(); i.crossOrigin = 'anonymous'; i.src = u; await i.decode(); return i; };
const pixels = (image, w, h, y = 0, high = image.height) => { const c = new OffscreenCanvas(w, h), g = c.getContext('2d', { willReadFrequently: true }); g.drawImage(image, 0, y, image.width, high, 0, 0, w, h); const out = g.getImageData(0, 0, w, h).data; if (image.close && high === image.height) image.close(); c.width = c.height = 1; return out; };
// A sheet of cells one under another. Open, that of the Earth's plates takes 137 MB, twice while it is read, and the page of an iPhone fell from it:
// only the cells in use are opened (cutter() of world.js). A file without cuts is opened whole, as before.
const cellsOf = async (blob, cut, wide, h) => { const one = cut && await cut(blob); let all = null; if (one && one.high === h) return async i => pixels(await one(i), wide, h); return async i => pixels(await (all = all || createImageBitmap(blob, { colorSpaceConversion: 'none' })), wide, h, i * h, h); };

const PLATES = 128, decode = b => { const a = b * 2 / 255 - 1.00392; return Math.sign(a) * a * a * 7000; };      // code() of Epoch.h
const halves = v => { const half = new Uint16Array(v.length), f = new Float32Array(1), n = new Int32Array(f.buffer); for (let i = 0; i < half.length; i++) { f[0] = v[i]; const x = n[0], e = (x >> 23 & 255) - 112; half[i] = e <= 0 ? 0 : x >> 16 & 0x8000 | e << 10 | x >> 13 & 1023; } return new Uint8Array(half.buffer); };

// The plates of a planet (docs/planet-time.md): turns of every plate by age, the maps of drift.jpg, whose first half lies in the places of today.
const drifts = base => { const all = Promise.all([fetch(base + 'evolution/drift.json').then(r => r.json()), file(base + 'evolution/drift.jpg'), exact(base + 'evolution/plates.png')]); all.catch(() => {}); return all; };
async function plates(files, z, map, sheets, cut) {
  const [d, sheet, names] = await files, [w, h] = d.cell, one = await cellsOf(sheet, cut, w * 3, h);
  const W = names.width, H = names.height, rgba = pixels(names, W, H), id = new Uint8Array(W * H); for (let i = 0; i < id.length; i++) id[i] = rgba[i * 4]; map(4, W, H, id);
  // Sheets of 2 x 2 degrees wherever the plate has any ground or has it two cells away: the shader tears the edge by less and cuts them to the plate.
  const S = 2, out = [], corner = (i, j, p) => { const a = (90 - j * S) * Math.PI / 180, o = (i * S - 180) * Math.PI / 180, c = Math.cos(a); out.push(c * Math.cos(o), Math.sin(a), -c * Math.sin(o), p); };
  const list = []; for (let j = 0; j < 180 / S; j++) for (let i = 0; i < 360 / S; i++) {
    const has = new Set(); for (let y = Math.max(0, Math.floor(j * S * H / 180) - 2); y < Math.min(H, (j + 1) * S * H / 180 + 2); y++) for (let x = Math.floor(i * S * W / 360) - 2; x < (i + 1) * S * W / 360 + 2; x++) { const p = id[y * W + (x + W) % W]; if (p < d.plates) has.add(p); }
    for (const p of has) list.push([p, i, j]); }
  list.sort((a, b) => a[0] - b[0]);
  for (const [p, i, j] of list) for (const [x, y] of [[i, j], [i, j + 1], [i + 1, j], [i + 1, j + 1]]) corner(x, y, p);
  if (!sheets(new Uint8Array(new Float32Array(out).buffer), out.length / 4)) throw new Error('drift: too many sheets');
  // Today's small relief is what the coarse heights of today leave out.
  const now = d.cells.reduce((a, c, i) => Math.abs(c - d.now) < Math.abs(d.cells[a] - d.now) ? i : a, 0), all = await one(now), fine = new Float32Array(z.v.length);
  const code = (x, y) => all[(clamp(y, 0, h - 1) * w * 3 + w * 2 + (x + w) % w) * 4];
  for (let y = 0, i = 0; y < z.h; y++) { const v = (y + .5) * h / z.h - .5, y0 = Math.floor(v), fy = v - y0; for (let x = 0; x < z.w; x++, i++) { const u = (x + .5) * w / z.w - .5, x0 = Math.floor(u), fx = u - x0;
    fine[i] = smooth(-900, -50, z.v[i]) * (z.v[i] - decode(lerp(lerp(code(x0, y0), code(x0 + 1, y0), fx), lerp(code(x0, y0 + 1), code(x0 + 1, y0 + 1), fx), fy))); } }      // edges of today's shelf are left out: they were not there
  map(0, z.w, z.h, halves(fine));
  const find = (a, t) => { let i = 0; while (i < a.length - 2 && a[i + 1] <= t) i++; return [i, clamp((t - a[i]) / (a[i + 1] - a[i]), 0, 1)]; };
  return {
    d, one, find, id: { w: W, h: H, at: id }, small: fine,
    turns(t) {
      const [i, k] = find(d.ages, t), a = d.turns[i], b = d.turns[i + 1], q = new Float32Array(d.plates * 4);
      for (let p = 0; p < q.length; p += 4) { const s = a[p] * b[p] + a[p + 1] * b[p + 1] + a[p + 2] * b[p + 2] + a[p + 3] * b[p + 3], sign = s < 0 ? -1 : 1, o = Math.acos(Math.min(1, Math.abs(s))), f = Math.sin(o);
        const x = f < 1e-4 ? 1 - k : Math.sin((1 - k) * o) / f, y = sign * (f < 1e-4 ? k : Math.sin(k * o) / f); let l = 0; for (let c = 0; c < 4; c++) { q[p + c] = a[p + c] * x + b[p + c] * y; l += q[p + c] ** 2; } l = Math.sqrt(l); for (let c = 0; c < 4; c++) q[p + c] /= l; }
      return q;
    },
    fine: t => lerp(1, .06, smooth(0, .1, Math.abs(t - d.now))),            // hills and valleys of today are young
    photo: t => 1 - smooth(.005, .06, Math.abs(t - d.now))
  };
}

/// tell(numbers), lay(which map, width, height, bytes), spread(corners of the sheets as floats, count), spin(quaternions, count, share of small
/// relief): the engine's side. Nothing reaches it before begin(): the body that stands at another age now keeps its maps while the next one is
/// made ready on the way to it.
async function open(story, base, tell, lay, spread, spin, cut) {
  let live = false; const kept = new Map(), later = (key, f) => { if (live) return f(); kept.set(key, f); return 1; };
  const send = s => later('numbers', () => tell(s)), map = (k, w, h, b) => { const c = live ? b : b.slice(); return later('map' + k, () => lay(k, w, h, c)); };
  const sheets = spread && ((b, n) => later('sheets', () => spread(b, n))), turns = spin && ((q, n, fine) => { const c = live ? q : q.slice(); return later('turns', () => spin(c, n, fine)); });
  // All files at once: one after another they took a quarter of a minute. The maps of still continents are not needed beside those that move.
  const d = story.data, [w, h] = d.cell, moves = d.drift && sheets ? drifts(base) : null, globe = await (await fetch(base + 'globe/globe.json')).json(), measured = globe.color === 'measured';
  const [sheet, ground, colour, raw] = await Promise.all([moves ? null : file(base + 'evolution/maps.jpg'), picture(base + 'globe/ground.jpg'), measured ? picture(base + 'globe/color.jpg') : null, fetch(base + 'globe/height.bin').then(r => r.blob())]);
  const z = await GenesisTime.heights(raw), drift = moves ? await plates(moves, z, map, sheets, cut) : null, one = drift ? drift.one : await cellsOf(sheet, cut, w * 2, h);
  if (!drift) { if (sheets) sheets(null, 0); map(0, z.w, z.h, halves(z.v)); }
  const W = Math.min(2048, (colour || ground).width), tone = new Uint8Array(W * W / 2);      // the lightness of the ground alone is kept, for then.js
  { const of = pixels(ground, W, W / 2), rgb = colour ? pixels(colour, W, W / 2) : of; for (let i = 0; i < tone.length; i++) rgb[i * 4 + 3] = tone[i] = of[i * 4 + 2]; map(3, W, W / 2, rgb); }
  // Cells already open are given at once, others are a promise: go() then waits for them, and what is shown stands meanwhile.
  const cells = new Map(), cell = i => { if (!cells.has(i)) { if (cells.size > 5) cells.delete(cells.keys().next().value); const p = one(i).then(v => { if (cells.get(i) === p) cells.set(i, v); return v; }, e => { if (cells.get(i) === p) cells.delete(i); throw e; }); cells.set(i, p); } return cells.get(i); };
  const now = new Float32Array(w * h * 8), a = new Uint8Array(w * h * 4), b = new Uint8Array(w * h * 4); let want = null, shown = null, goal = null, late = 0, turn = 0, settled = true, aim = 0, stands = null;
  // Eight channels of the two maps and where they lie in a cell: panel, colour.
  const WHERE = drift ? [[0, 0], [0, 1], [0, 2], [2, 0], [1, 0], [1, 1], [1, 2], [2, 1]] : [[0, 0], [0, 1], [0, 2], null, [1, 0], [1, 1], [1, 2], null], wide = drift ? 3 : 2;
  const numbers = s => {
    const o = new Float32Array(40), over = s.over, air = s.air, dead = s.climate === 'giant-star', thick = air[0] / 1000, big = smooth(0, Math.log(8), Math.log(s.starRad / d.radNow));
    const kr = lerp(dead ? 0 : Math.min(thick, 60), .55 / d.gravityG, over), on = ((s.pressurePa ?? 1e5) < 60 ? 0 : 1) * smooth(.97, 1, s.grow) * (1 - s.disc) * (1 - .9 * s.melt) * (1 - smooth(.05, .3, s.starRad));
    const l = s.light, y = l[0] * .25 + l[1] * .65 + l[2] * .1;
    o.set([...s.soil, s.grow, ...s.rock, s.melt, ...s.sand, s.steam, ...s.leafC, s.wet, ...s.herbC, s.firn, drift && s.t <= d.nowGyr ? 0 : s.level, over, measured ? (1 - s.melt) * (drift ? drift.photo(s.t) : photo(s)) : 0, clamp(Math.pow(s.flux / d.fluxNow, .45), .7, 1.35),
      s.disc, s.swallow, s.starRad / d.radNow, s.starK, ...l.map(v => Math.pow(v / y, lerp(.55, 1, big))), s.t >= (d.events.find(e => e.id === 'moon') || { t: d.bornGyr }).t ? 1 : 0,
      1000 * kr * on, lerp(air[1], Math.min(air[1], 6500), over), 1000 * lerp(dead ? 0 : Math.min(air[2] / 1000, 5), 1e-5 / 4.4e-6, over) * on, lerp(air[3], 4200, over), ...[4, 5, 6].map((i, q) => 1000 * lerp(air[i] / 1000, [1, .93, .76][q], over)), s.stage === 'animals' ? 1 : 0]);
    return o;
  };
  // A photograph of today tells nothing of a surface with seas, and the plains of Venus are younger than a billion years.
  const dry = !story.at(d.nowGyr).wet, photo = s => (dry ? 1 - s.wet : 1) * (d.id === 'venus' ? 1 - smooth(.3, 1, d.nowGyr - s.t) : 1);
  const LOG = new Set([26, 27]), STEP = new Set([31, 39]);
  return {
    base,
    /// May one go down to the ground of this moment? Not while it melts, grows, or lies under a deck of sulphur clouds; age.js draws those from afar.
    get solid() { return !!want && want[3] > .995 && want[7] < .02 && want[11] < .02 && want[21] < .01 && want[24] < .01 && want[25] < .01; },
    get why() { return !want ? 'soon' : want[7] >= .02 ? 'melt' : want[3] <= .995 || want[24] >= .01 ? 'grow' : want[11] >= .02 ? 'steam' : want[21] >= .01 ? 'cloud' : 'melt'; },
    get settled() { return settled; }, get t() { return aim; },
    /// The moment as shown, for then.js: the maps of the cell and what they are laid on.
    parts: () => ({ id: d.id, nowGyr: d.nowGyr, state: story.at(aim), globe, cell: [w, h], now: now.slice(), z, tone: { w: W, h: W / 2, at: tone }, air: [...want.slice(32, 39)], photo: want[22],
      drift: drift && { plates: drift.d.plates, id: drift.id, fine: drift.small, turns: drift.turns(aim), share: drift.fine(aim) } }),
    /// Where the plates are at this moment, for bygone.js.
    get plates() { return { id: d.id, nowGyr: d.nowGyr, state: { t: aim }, drift: drift && { plates: drift.d.plates, id: drift.id, turns: drift.turns(aim) } }; },
    begin() { if (live) return; live = true; for (const [k, f] of kept) if (!f() && k === 'sheets' && drift) console.warn('world: the sheets of the plates were refused: continents stand still'); kept.clear(); },
    /// To this moment. A promise when its maps have yet to be opened; before the first step() it has to be waited for.
    go(t) {
      const s = story.at(t); want = numbers(s); aim = t; settled = false;
      let to; if (drift) { const [i, k] = drift.find(drift.d.cells, t); to = [cell(i), cell(i + 1), k]; } else to = [cell(d.frames[s.i].map), cell(d.frames[s.j].map), s.k];
      const my = ++turn; late = 0; if (!to[0].then && !to[1].then) { goal = to; return; }
      late = my; return Promise.all(to.slice(0, 2)).then(([a, b]) => { if (my !== turn) return; goal = [a, b, to[2]]; late = 0; }, e => { if (my === turn) { late = 0; settled = true; } throw e; });
    },
    /// Once a frame; dt: seconds. False: nothing moves any more.
    step(dt) {
      if (settled) return false; if (late) return true;
      const k = calm.matches || !shown ? 1 : 1 - Math.exp(-dt / .22), [p, q, m] = goal; let far = 0;
      if (!shown) shown = want.slice(); else for (let i = 0; i < 40; i++) { const x = STEP.has(i) ? want[i] : LOG.has(i) ? Math.exp(lerp(Math.log(shown[i]), Math.log(want[i]), k)) : lerp(shown[i], want[i], k); far = Math.max(far, Math.abs(x - want[i]) / Math.max(Math.abs(want[i]), .3)); shown[i] = x; }
      if (drift && stands != null) far = Math.max(far, Math.abs(aim - stands));
      const end = far < .002 && k < 1 ? 1 : k; if (end === 1) shown.set(want);
      // No ground at one of the two ages: between them it is there or not, a mean would be a pool on a seam.
      WHERE.forEach((at, c) => { if (!at) return; const out = c < 4 ? a : b, [panel, colour] = at;
        for (let r = 0, j = 0; r < h; r++) for (let x = 0, i = (r * w * wide + panel * w) * 4 + colour; x < w; x++, i += 4, j++) { const o = j * 8 + c, none = drift && c === 3 && (p[i] < 8 || q[i] < 8), v = now[o] += ((none ? m < .5 ? p[i] : q[i] : p[i] + (q[i] - p[i]) * m) - now[o]) * end; out[j * 4 + c % 4] = v + .5; } });
      if (drift) { stands = stands == null || end === 1 ? aim : lerp(stands, aim, end); turns(new Uint8Array(drift.turns(stands).buffer), drift.d.plates, drift.fine(stands)); }
      send(shown); map(1, w, h, a); map(2, w, h, b); settled = end === 1; return true;
    }
  };
}
window.GenesisAge = { open };
})();
