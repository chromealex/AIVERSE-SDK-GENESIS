// Who lived on the Earth of another age: takes the species of bygone.json whose time it is and carries the places of their finds to where the
// plates stood then (Cao et al. 2024, the turns of age.js). The answer is a table like fauna.json, for Fauna.h.
//
//   GenesisBygone.table(list, parts)     // parts: parts() of age.js; null: no animals of that time are in the list
//
// `sites` of a kind: [latitude, longitude, degrees around, from, to] of today's land where it is found, the last
// two, millions of years ago, where a find has narrower dates than the kind. An animal lives round its sites and nowhere else:
// what the fossils do not tell is left empty. Pages say what is known and what is drawn by guess: `known`, `guess` of a kind (docs/bygone.md).
(() => {
'use strict';
const RAD = Math.PI / 180, clamp = (x, a, b) => Math.min(b, Math.max(a, x));
const spin = (q, [x, y, z]) => { const [a, b, c, w] = q, tx = b * z - c * y + w * x, ty = c * x - a * z + w * y, tz = a * y - b * x + w * z; return [x + 2 * (b * tz - c * ty), y + 2 * (c * tx - a * tz), z + 2 * (a * ty - b * tx)]; };
/// The plate a place of today belongs to; where the map has none at that very point, the nearest one within about three degrees.
function plateOf({ id, plates }, lat, lon) {
  const x = Math.floor((lon + 180) / 360 * id.w), y = Math.floor((90 - lat) / 180 * id.h), most = Math.ceil(id.h / 60);
  for (let r = 0; r <= most; r++) for (let j = -r; j <= r; j++) for (let i = -r; i <= r; i += Math.abs(j) === r ? 1 : 2 * r || 1) {
    const p = id.at[clamp(y + j, 0, id.h - 1) * id.w + ((x + i) % id.w + id.w) % id.w]; if (p < plates) return p; }
  return -1;
}
/// Where a place of today lay at the moment of `drift`; null: its plate had not been there yet, or is not known.
function carried(drift, lat, lon) {
  if (!drift) return null; const p = plateOf(drift, lat, lon); if (p < 0) return null; const c = Math.cos(lat * RAD), q = Array.from(drift.turns.slice(p * 4, p * 4 + 4)); if (!(Math.hypot(...q) > .5)) return null;
  const n = spin(q, [c * Math.cos(lon * RAD), Math.sin(lat * RAD), -c * Math.sin(lon * RAD)]); return [Math.asin(clamp(n[1], -1, 1)) / RAD, Math.atan2(-n[2], n[0]) / RAD];
}
/// A box of latitudes and longitudes round a place, as `lands` of fauna.json has it.
const box = ([lat, lon], r) => { const wide = Math.min(180, r / Math.max(.05, Math.cos(Math.min(89, Math.abs(lat) + r / 2) * RAD))); return [Math.max(-90, lat - r), Math.min(90, lat + r), lon - wide, lon + wide]; };
function table(list, parts) {
  const ma = Math.round((parts.nowGyr - parts.state.t) * 1e6) / 1e3, kinds = [];
  if (parts.id !== 'earth') return null;
  for (const { sites, ma: [from, to], ...k } of list.kinds) {
    if (ma > from || ma < to) continue;
    const lands = sites.filter(([, , , a = from, b = to]) => ma <= a && ma >= b).map(([lat, lon, r]) => { const at = carried(parts.drift, lat, lon); return at && box(at, r); }).filter(Boolean); if (lands.length) kinds.push({ ...k, lands, ma: [from, to] });
  }
  return kinds.length ? { grounds: list.grounds, planets: { earth: { real: true, past: true, ma, kinds } } } : null;
}
globalThis.GenesisBygone = { table, carried, plateOf };
})();
