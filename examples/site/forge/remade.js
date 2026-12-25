// A world another people is making fit for itself (terra.js), as a story the scene can stand in: view.age(story, story.when(year), base, id) of world/world.js.
//
//   const story = GenesisRemade(o)       null: there is nothing to see, the works stay under roofs
//     o.plan               of GenesisTerra.plan()
//     o.info, o.files      today's globe.json and where its files lie       o.high {v, w, h}: today's heights, m       o.id, o.key, o.seed, o.radiusKm, o.gravityG
//     o.home               it is their own planet, plan is what they do to it: {start, end, keys} with keys[i].seaM; plants are cut down, not sown, and the animals stay
//     o.leaf               {canopy, ground}: colours of the plants they bring, out of the globe.json of their home     o.folk   its numbers: the animals they bring
//     o.paint({t, level, request, cover}) -> {info, pixels}         as past.js has it; cover: GenesisRemade.cover() goes over the map in the worker
//   story.when(year)       the moment of a year, null: nothing has begun      story.made   as of past.js
//
// Seas rise from the lowest ground as the ice melts, plants spread in patches from the places that have water. Where a patch begins nobody can know: it is drawn from the seed.
'use strict';
(root => {
const W = 512, H = 256, MOST = 8, NOW = 1, clamp = (x, a, b) => Math.max(a, Math.min(b, x)), smooth = (a, b, x) => { x = clamp((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }, sig = x => +x.toPrecision(4), round = (x, n) => +x.toFixed(n);

/// Patches over a map of world/age.js (cell() of drift.js, no plates: life on the left): green is the share of the ground that has been sown, iced the share of the sea still under ice; woods: does their home have any. cut: green is what is left of
/// the plants that were there, taken from the water on; ice: what is left of the ice on land, the last of it at the poles.
/// Cleared ground is bare: it takes the colour of the sand, on a planet of mats too, which life.jpg does not have.
function cover(data, w, h, high, { green, iced, seed, woods = true, cut = false, ice = 1 }) {
  const cw = w / 2, hash = (x, y, z) => { let n = Math.imul(x, 374761393) ^ Math.imul(y, 668265263) ^ Math.imul(z, 1440662683) ^ Math.imul(seed, 974711); n = Math.imul(n ^ n >>> 13, 1274126177); return ((n ^ n >>> 16) >>> 0) / 4294967296; }, mix = (a, b, t) => a + (b - a) * t;
  const noise = (x, y, z) => { const X = Math.floor(x), Y = Math.floor(y), Z = Math.floor(z), s = v => v * v * (3 - 2 * v), u = s(x - X), v = s(y - Y), t = s(z - Z), row = (j, k) => mix(hash(X, Y + j, Z + k), hash(X + 1, Y + j, Z + k), u); return mix(mix(row(0, 0), row(1, 0), v), mix(row(0, 1), row(1, 1), v), t); };
  const near = Uint8Array.from({ length: cw * h }), reach = 14; for (let i = 0; i < near.length; i++) near[i] = high[i] <= 0 ? 0 : 255;      // cells to the nearest water, up to `reach`
  for (let r = 1; r <= reach; r++) for (let y = 0; y < h; y++) for (let x = 0; x < cw; x++) { const i = y * cw + x; if (near[i] !== 255) continue; if ([y * cw + (x + 1) % cw, y * cw + (x + cw - 1) % cw, Math.max(0, y - 1) * cw + x, Math.min(h - 1, y + 1) * cw + x].some(j => near[j] === r - 1)) near[i] = r; }
  // Ranks: the ground where they sow first has the lowest; the share `green` of all that can carry plants is taken in that order.
  const rank = new Float32Array(cw * h), list = []; for (let y = 0, i = 0; y < h; y++) { const la = Math.PI * (.5 - (y + .5) / h), c = Math.cos(la); for (let x = 0; x < cw; x++, i++) { const lo = (x + .5) / cw * 2 * Math.PI, a = c * Math.cos(lo), b = Math.sin(la), d = c * Math.sin(lo), n = .6 * noise(a * 5 + 9, b * 5 + 9, d * 5 + 9) + .4 * noise(a * 17 + 31, b * 17 + 31, d * 17 + 31); rank[i] = n + .45 * Math.min(near[i], reach) / reach; if (high[i] > 0 && data[(y * w + x) * 4] + data[(y * w + x) * 4 + 1] > 8) list.push(rank[i]); } }
  list.sort((p, q) => p - q); const least = cut ? 1 - green : green, edge = list.length ? least <= .01 && cut ? -9 : least >= .98 ? 9 : list[Math.min(list.length - 1, Math.floor(least * list.length))] : 0;
  for (let y = 0, i = 0; y < h; y++) for (let x = 0; x < cw; x++, i++) { const o = (y * w + x) * 4, in_ = 1 - smooth(edge - .03, edge + .03, rank[i]), k = cut ? 1 - in_ : green <= 0 ? 0 : in_;
    if (!woods) { data[o + 1] = Math.max(data[o + 1], data[o]); data[o] = 0; } if (cut && high[i] > 0) data[o + cw * 4 + 2] = Math.max(data[o + cw * 4 + 2], 200 * in_);
    data[o] *= cut ? k : k * smooth(.1, .7, green); data[o + 1] *= k; if (cut && ice < 1) { const lat = Math.abs(.5 - (y + .5) / h) * 2; data[o + 2] *= smooth(1 - ice - .05, 1 - ice + .05, .8 * lat + .2 * noise(x / 9, y / 9, 3)); }
    if (iced > 0 && high[i] <= 0) { const lat = Math.abs(.5 - (y + .5) / h) * 2, floe = 1 - smooth(iced - .08, iced + .08, 1 - (.65 * lat + .35 * noise(x / 9, y / 9, 3))); data[o + 2] = Math.max(data[o + 2], 255 * floe); } }
  return data;
}

/// The years that get a map: today, the end, and those that cut what happens between them into even parts.
function chosen(keys, most = MOST) {
  const goal = keys[keys.length - 1], step = (a, b) => Math.abs(b.light - a.light) / Math.max(.05, Math.abs(goal.light - 1)) + 1.5 * Math.abs(b.melted - a.melted) + 3 * Math.abs(b.green - a.green) + Math.abs(b.pressurePa - a.pressurePa) / Math.max(goal.pressurePa, keys[0].pressurePa, 1), sum = [0]; for (let i = 1; i < keys.length; i++) sum.push(sum[i - 1] + step(keys[i - 1], keys[i]));
  const all = sum[sum.length - 1], out = new Set([0, keys.length - 1]); if (all > .05) for (let k = 1; k < most - 1; k++) { const want = all * k / (most - 1); let i = 0; while (sum[i] < want) i++; out.add(i > 0 && want - sum[i - 1] < sum[i] - want ? i - 1 : i); } return [...out].sort((a, b) => a - b).map(i => keys[i]);
}
/// below(z)(share): the height under which that share of the ball lies.
function below(z, w, h) {
  const area = i => Math.sin(((i / w | 0) + .5) / h * Math.PI), order = Array.from(z.keys()).sort((a, b) => z[a] - z[b]), sums = new Float64Array(z.length); let s = 0; order.forEach((i, k) => { s += area(i); sums[k] = s; });
  return share => { if (share <= 0) return null; let a = 0, b = z.length - 1; while (a < b) { const m = a + b >> 1; if (sums[m] < share * s) a = m + 1; else b = m; } return z[order[a]]; };
}

function remade(o) {
  const { plan, info } = o; if (!plan.keys || plan.keys.length < 2) return null; const when = y => y == null || y <= plan.start ? null : round(NOW + (Math.min(y, plan.end) - plan.start) / 1000, 6), years = chosen(plan.keys, o.home ? 5 : MOST), cells = years.map((k, i) => i ? when(k.year) : NOW);
  const k = o.high.w / W, small = new Float32Array(W * H); for (let y = 0, i = 0; y < H; y++) for (let x = 0; x < W; x++, i++) { let s = 0; for (let b = 0; b < k; b++) for (let c = 0; c < k; c++) s += o.high.v[(y * k + b) * o.high.w + x * k + c]; small[i] = s / (k * k); }
  const under = below(small, W, H), first = info.shares.ocean, was = first > .005 ? info.sea : 'none';
  // Where a sea stood frozen it opens; where the ice lay in the ground it runs down and the lowest basins fill.
  const sea = years.map((s, i) => { if (!i) return { sea: was, share: was === 'none' ? 0 : first, iced: was === 'ice' ? 1 : 0, level: was === 'none' ? null : 0 }; const open = s.liquid && s.melted > .02, share = was === 'none' ? open ? s.ocean * s.melted : 0 : Math.max(first, open ? s.ocean : 0), level = share > .001 ? was === 'none' || share > first + .01 ? Math.round(under(share)) : s.seaM || 0 : null; return { sea: level === null ? 'none' : open || was === 'water' ? 'water' : 'ice', share, iced: was === 'ice' ? 1 - s.melted : 0, level }; });
  const done = new Map(), maps = new Map(), sown = o.leaf || {};
  const fill = f => {
    const i = f.map, s = years[i], own = i ? done.get(i) : info; let g = own, far = 99; if (!g) { g = info; for (const [j, q] of done) if (Math.abs(j - i) < far) { far = Math.abs(j - i); g = q; } } const thin = own ? 1 : clamp(s.pressurePa / Math.max(g.pressurePa, 1), 0, 50), p = g.plants || {}, leaf = n => !o.home && s.green > 0 && sown[n] || p[n] && p[n].leafColor || null;
    return Object.assign(f, { sea: sea[i].sea, ocean: sea[i].share, level: sea[i].level, ice: round(g.shares.ice, 3), trees: round((p.canopy && (!i || !o.leaf || o.leaf.canopy) ? g.shares.trees : 0) * (i ? s.green : 1), 3), warm: g.warmC && g.warmC.map(c => Math.round(c + s.surfaceC - g.surfaceC)),
      air: [g.air.rayleighPermille * thin, g.air.rayleighHeightM, g.air.miePermille * Math.min(thin, 4), g.air.mieHeightM, ...g.air.mieTint], soil: g.ground.soil, rock: g.ground.rock, sand: g.ground.sand, cratered: !!info.cratered && sea[i].share < .02, leaf: leaf('canopy'), herb: leaf('ground') });
  };
  const star = info.star, flux = years[0].flux || 1, frames = years.map((s, i) => fill({ t: cells[i], from: 'model', year: s.year, climate: s.climate, stage: i && s.green > .5 && plan.breath && s.year >= plan.breath ? 'animals' : s.stage, locked: !!info.locked, surfaceC: round(s.surfaceC, 1), pressurePa: sig(s.pressurePa), co2: s.co2 / Math.max(s.pressurePa, 1), o2: s.o2 / Math.max(s.pressurePa, 1), ch4: 0, waterOceans: s.water,
    map: i, lum: 1, flux: sig(flux * s.light), starK: Math.round(star.temperatureK), starRad: star.radiusRad, light: star.color, over: 0, grow: 1, disc: 0, melt: 0, steam: 0, swallow: 0 }));
  const end = cells[cells.length - 1], data = { schema: 1, id: o.id, own: true, remade: true, name: info.name, nowGyr: NOW, bornGyr: 0, endGyr: end, mainSequenceGyr: end + 1, measured: false, radiusKm: o.radiusKm, gravityG: o.gravityG, scale: [[0, 0], [NOW, .01], [end, 1]], drift: null, moves: false, maps: cells.length, cell: [W, H], frames, events: [], chances: null, record: null };
  const story = root.GenesisTime.tell(data), listeners = new Set(), queue = [], hands = Math.max(1, o.hands || 1); let busy = 0, over = false;
  const next = () => { while (busy < hands && queue.length && !over) { const j = queue.shift(); busy++; work(j.i).then(j.ok, j.no).finally(() => { busy--; next(); }); } };
  async function work(i) {
    const s = years[i], q = sea[i], ask = i ? { ...s.request, ...(s.request.oceanPermille !== undefined && { oceanPermille: Math.round(1000 * q.share) }) } : o.request || s.request, { info: g, pixels } = await o.paint({ t: cells[i], level: o.home ? 0 : q.level || 0, request: ask, cover: o.home ? { green: s.green, iced: 0, ice: s.ice, seed: o.seed | 0, cut: true } : i || info.stage === 'none' ? { green: i ? s.green : 0, iced: q.iced, seed: o.seed | 0, woods: !o.leaf || !!o.leaf.canopy } : null });
    done.set(i, g); frames.forEach(fill); root.GenesisTime.ready(data); for (const f of listeners) f(); return pixels;
  }
  story.when = when; story.plan = plan; story.made = {
    base: 'mine/' + o.id + '/' + o.key + '/', info, files: o.files, drift: null, cells, ground: t => { let best = info, far = 1e9; for (const [i, g] of done) if (Math.abs(cells[i] - t) < far) { far = Math.abs(cells[i] - t); best = g; } return best; }, get done() { return done.size; },
    map(i, soon = true) { if (!maps.has(i)) { let j; const p = new Promise((ok, no) => { j = { i, ok, no }; }); maps.set(i, p); p.catch(() => maps.delete(i)); queue.push(j); } if (soon) { const n = queue.findIndex(j => j.i === i); if (n > 0) queue.unshift(...queue.splice(n, 1)); } next(); return maps.get(i); },
    has: i => done.has(i), lives: () => [],
    pair(t) { let lo = -1, hi = -1; for (const i of done.keys()) { if (cells[i] <= t && (lo < 0 || cells[i] > cells[lo])) lo = i; if (cells[i] > t && (hi < 0 || cells[i] < cells[hi])) hi = i; } return lo < 0 && hi < 0 ? null : lo < 0 ? [hi, hi, 0] : hi < 0 ? [lo, lo, 0] : [lo, hi, (t - cells[lo]) / (cells[hi] - cells[lo])]; },
    folk: t => o.home ? { e: 0, numbers: info } : story.at(t).stage === 'animals' && o.folk ? { e: 1, numbers: o.folk } : null,
    ahead() { for (const i of [0, cells.length - 1, ...cells.keys()]) story.made.map(i, false).catch(() => {}); }, onpaint(f) { listeners.add(f); return () => listeners.delete(f); }, stop() { over = true; queue.length = 0; listeners.clear(); }
  };
  return story;
}
remade.cover = cover; remade.chosen = chosen; root.GenesisRemade = remade; if (typeof module === 'object') module.exports = remade;
})(typeof self !== 'undefined' ? self : globalThis);
