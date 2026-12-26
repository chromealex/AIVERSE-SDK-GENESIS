/* Beautiful places of a planet somebody has put together: what kinds its nature has, and where their mouths are (examples/world/Grotto.h, docs/own-system.md, «Места»).
 * The same maps and seed give the same places. Everything here is imagined: only the conditions come from the model of the planet.
 *   GenesisPlaces.of(info, heights, width, ice)  ->  [{kind: 'glow' | 'deep' | 'ice' | 'crystal' | 'kelp' | 'garden' | 'vents' | 'abyss', lat, lon, turn, seed, pull, life, rock, soil, leaf}]      info: globe.json, heights: metres, rows from the north, ice: (lat, lon) -> 0..1, how much of the ground there lies under it
 */
(self => {
  'use strict';
  const dice = (seed, i) => { let h = Math.imul(seed ^ Math.imul(i + 1, 0x9E3779B1), 0x85EBCA6B); h ^= h >>> 13; h = Math.imul(h, 0xC2B2AE35); return ((h ^ h >>> 16) >>> 0) / 4294967296; };
  // Belts of the sea: the best depth, m, and the least and the most. An abyss wants a slope beside it, the forest a shore.
  const BELTS = { deep: [140, 45, 1e9], kelp: [38, 12, 90], garden: [320, 120, 900], vents: [2400, 1100, 1e9], abyss: [700, 200, 2600] };
  const LIFE = new Set(['microbial', 'plants', 'animals']);
  // What there must be: light of living things needs life and running water, a hall under the sea a sea that is not frozen over, a grotto in ice ice that lasts, prisms only rock with some heat in it.
  function kinds(info, wet) {
    const g = info.plants || {}, alive = !!(g.canopy || g.ground || g.aquatic || LIFE.has(info.stage)), c = info.surfaceC ?? 15, water = info.sea === 'water' && wet > .02, molten = /\bmelt\b/.test(info.vistas || '') || info.ground && info.ground.kind === 'lava', frozen = info.sea === 'ice' || (water || info.rainMm > 0) && c < 24, out = [];
    if (alive && c > 0 && c < 60 && !molten) out.push('glow'); if (water && c > -6 && c < 90) out.push('deep'); if (water && alive && c > 0 && c < 40) out.push('kelp', 'garden'); if (water && c > -6 && c < 90) out.push('vents', 'abyss'); if (frozen && !molten) out.push('ice'); out.push('crystal'); return { list: out, alive };
  }
  const belt = (q, here) => q ? -Math.abs(Math.log(Math.max(-here, 1) / q[0])) * 400 + (-here < q[1] || -here > q[2] ? -3000 : 0) : 0;
  function of(info, z, w, ice) {
    if (!info || !info.rocky) return []; const n = z.length, h = n / w, seed = (Number(BigInt(Number(info.seed || 1)) % 16777213n) + 16777213) % 16777213; let wet = 0; for (let i = 0; i < n; i++) wet += z[i] <= 0; wet = info.sea === 'none' ? 0 : wet / n;
    const { list, alive } = kinds(info, wet), sea = info.sea !== 'none' && wet > 0, c = info.surfaceC ?? 15, cold = c < -8 ? 0 : c < 8 ? 58 : 70, taken = [], out = [];
    const at = (x, y) => z[Math.max(0, Math.min(h - 1, y)) * w + (x % w + w) % w], far = (lat, lon) => taken.every(q => { const r = Math.PI / 180, d = Math.sin(lat * r) * Math.sin(q.lat * r) + Math.cos(lat * r) * Math.cos(q.lat * r) * Math.cos((lon - q.lon) * r); return d < .97; });
    list.forEach((kind, k) => {
      let best = null; const own = (seed * 31 + k * 7919 + 17) % 16777213;
      for (let i = 0; i < (kind === 'ice' ? 24000 : 6000); i++) {      // drawn all over the ball, so that no planet has them in a row
        const lat = Math.asin(dice(own, i * 2) * 2 - 1) * 180 / Math.PI, lon = dice(own, i * 2 + 1) * 360 - 180, a = Math.abs(lat), under = BELTS[kind]; if (a > (kind === 'ice' ? 88 : 84) || (kind === 'ice' ? (ice ? false : a < cold) : a > 58) || !far(lat, lon)) continue;
        const y = Math.floor((90 - lat) / 180 * h), x = Math.floor((lon + 180) / 360 * w), here = at(x, y); if (sea && !!under !== here <= 0) continue; const white = ice && info.sea !== 'ice' ? ice(lat, lon) : null; if (white !== null && (kind === 'ice' ? white < .55 : white > (under ? .05 : .3))) continue; let high = -1e9, low = 1e9, to = 0;
        for (let q = 0; q < 16; q++) { const t = q / 16 * 2 * Math.PI, v = at(Math.round(x + 3 * Math.sin(t)), Math.round(y - 3 * Math.cos(t))); if (v > high) { high = v; to = t; } low = Math.min(low, v); } if (sea && !under && (here < 40 || low < 10)) continue;      // well inland: a mouth on the shore would stand in the water
        const score = kind === 'abyss' ? belt(under, here) + Math.min(high - low, 2500) * .3 - a * 3 : kind === 'garden' || kind === 'vents' ? belt(under, here) - a * 3 : under ? belt(under, here) + (high > 0 ? 300 : 0) - (high > 0 && low > -30 && kind === 'deep' ? 500 : 0) - a * 6      // off a coast, over a bed that a hall still fits under
          : Math.min(high - here, 1800) - (sea ? Math.max(0, here - 900) * .5 : 0) - (kind === 'ice' ? 0 : Math.abs(a - 24) * 9);      // at the foot of a slope, the mouth in it
        if (!best || score > best.score) best = { score, lat, lon, turn: to * 180 / Math.PI };
      }
      if (!best || BELTS[kind] && best.score < -2000) return; taken.push(best); const G = info.ground || {}, p = info.plants || {}, leaf = (p.ground || p.canopy || {}).leafColor;
      out.push({ kind, lat: +best.lat.toFixed(4), lon: +best.lon.toFixed(4), turn: +best.turn.toFixed(1), seed: own, pull: +(info.gravityG || 1).toFixed(2), life: alive, ...(G.rock && { rock: G.rock }), ...(G.soil && { soil: G.soil }), ...(leaf && { leaf }) });
    });
    return out;
  }
  self.GenesisPlaces = { of, kinds };
  if (typeof module !== 'undefined') module.exports = self.GenesisPlaces;
})(typeof self !== 'undefined' ? self : globalThis);
