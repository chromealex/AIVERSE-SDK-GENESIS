// The herd that sees the asteroid fall (examples/site/stampede.js): it answers to what has reached it, turns and gathers speed as its weight allows, and nobody runs through another.
//   node tests/stampede.js
'use strict';
const fail = [], C = require('../examples/world/cosmos.js'), stampede = require('../examples/site/stampede.js');
const flare = C.FLARE - C.TROD, shakes = flare + 4.2, till = C.EYED - C.TROD, from = -C.TROD, S = stampede({ flare, shakes, from, till }), wrap = d => ((d % 360) + 540) % 360 - 180, D = .05, n = S.herd.length;
if (JSON.stringify(S.at(12.34)) !== JSON.stringify((S.at(20), S.at(12.34)))) fail.push('a second does not always give the same picture');
const film = []; for (let t = from + D; t < till - D; t += D) film.push([t, S.at(t)]);
const saw = Array(n).fill(null), fled = Array(n).fill(null);
film.forEach(([t, all], k) => { if (k < 1) return; const was = film[k - 1][1], next = film[k + 1] && film[k + 1][1]; all.forEach((b, i) => {
  const s = b.size, turn = wrap(b.heading - was[i].heading) / D, pace = (b.gone - was[i].gone) / D, say = `animal ${i} at ${t.toFixed(2)}: `;
  for (const q in b) if (!Number.isFinite(b[q])) fail.push(say + q);
  if (t < flare && (Math.abs(b.look) > .01 || b.act !== 1 || Math.abs(turn) > .01)) fail.push(say + 'answers before there is anything to see');
  if (t < shakes && b.act === 6) fail.push(say + 'runs before the ground shakes');
  if (saw[i] === null && Math.abs(b.look) > 20) saw[i] = t; if (fled[i] === null && pace > 1.5 && t > shakes) fled[i] = t;
  if (Math.abs(turn) > 70 / Math.sqrt(s)) fail.push(say + `turns at ${turn.toFixed(0)} degrees a second`); if (Math.abs(turn) * Math.PI / 180 * pace > .3 * 9.81) fail.push(say + 'its feet would slip in the turn');
  if (next) { const gains = ((next[i].gone - b.gone) / D - pace) / D; if (gains > 2.3 / Math.sqrt(s)) fail.push(say + `gathers speed at ${gains.toFixed(1)} m/s2`); }
  if (Math.abs(b.look - was[i].look) / D > 170) fail.push(say + 'the head leaps'); if (Math.abs(b.look) > 70) fail.push(say + 'the neck is wrung');
  if (Math.abs(Math.hypot(b.x - was[i].x, b.z - was[i].z) - pace * D) > .004) fail.push(say + 'goes another way than its feet');
  if (b.x ** 2 + (b.z + 27) ** 2 < 25) fail.push(say + 'runs over the camera');
  for (let j = 0; j < i; j++) if (S.gap({ ...b, h: b.heading }, { ...all[j], h: all[j].heading }) < 0) fail.push(say + `is inside animal ${j}`);
}); });
{ const all = S.at(shakes - .1); all.forEach((b, i) => { const off = Math.abs(wrap(4 - b.heading - b.look)); if (off > 12) fail.push(`animal ${i} looks ${off.toFixed(0)} degrees beside the fire`); }); }
{ const all = S.at(till - 1); all.forEach((b, i) => { if (Math.abs(wrap(b.heading - 184)) > 60) fail.push(`animal ${i} does not run from the fire`); }); }
if (new Set(saw.map(t => t && t.toFixed(1))).size < 5 || saw.some(t => t === null) || fled.some(t => t === null)) fail.push(`they do not each answer in their own time: ${saw} / ${fled}`);
// Nobody is quicker than its nerves or its legs; the law gives a triceratops of 8478 kg the 24.4 km/h of Hirt et al. 2017 and an elephant of 5 t the 0.18 s of More & Donelan 2018.
if (Math.abs(S.fastest(1) * 3.6 - 24.36) > .1 || Math.abs(S.nerves((5000 / 8478) ** (1 / 3)) - .185) > .01) fail.push(`the laws are off: ${S.fastest(1) * 3.6} km/h, ${S.nerves(1)} s`);
let top = 0; film.forEach(([t, all], k) => { if (k) all.forEach((b, i) => { const pace = (b.gone - film[k - 1][1][i].gone) / D, s = b.size; top = Math.max(top, pace); if (pace > S.fastest(s) + .01) fail.push(`animal ${i} at ${t.toFixed(2)} runs at ${pace.toFixed(1)} m/s`); if (t < flare + S.nerves(s) && b.act !== 1 || t < shakes + S.nerves(s) && b.act === 6) fail.push(`animal ${i} is quicker than its nerves`); }); });
console.log(fail.length ? [...new Set(fail)].slice(0, 40).join('\n') + `\n${fail.length} FAILED` : `ok: ${n} animals look after ${saw.map(t => (t - flare).toFixed(1))} s, run ${fled.map(t => (t - shakes).toFixed(1))} s after the shaking, at ${(top * 3.6).toFixed(0)} km/h at most`); process.exit(fail.length ? 1 : 0);
