// The herd in the glade on the day the asteroid falls: it walks, sees the fire over the horizon, stands and looks at it, feels the ground shake, wheels round and runs.
//
//   const S = GenesisStampede({ flare, shakes, from, till });      seconds: the sky flares up, the shaking of the ground arrives, the herd is first and last seen
//   S.at(t)       for each animal { x, z, heading, size, gone, was, act, blend, look, raise, bend }
//
// x: metres to the right of the look of the camera, z: ahead of the place it looks at; heading: degrees from the look, to the right. was, act, look, raise, bend: view.drove() of world/world.js.
// Worked out once, step by step, and kept: a second always gives the same picture, so the film can be stopped and wound. universe.js shows it, tests/stampede.js checks it.
//
// Each answers only to what has reached it: light at once, the shaking of the ground later. How fast it does so follows from its weight: eight tonnes on feet that hold by friction turn and gather
// speed slowly, a young one is quicker. How long a signal takes through a body and how fast it runs are laws measured on living animals, taken at its weight (nerves(), fastest(); docs/bygone.md);
// what each adds to that before it has understood is ours.
(() => {
'use strict';
const clamp = (x, a, b) => Math.max(a, Math.min(b, x)), RAD = Math.PI / 180, wrap = d => ((d % 360) + 540) % 360 - 180, soft = k => k * k * (3 - 2 * k);
const STAND = 8, WALK = 1, RUN = 6, STEP = .05, GAIT = 1.077, G = 9.81, GROWN = 8478;      // GROWN: kilograms of a triceratops of size 1 (Hirt et al. 2017, table 1)
/// Kilograms; seconds from what is seen or felt to the push of the leg, 31 ms at a kilogram (More & Donelan 2018, shrew to elephant); metres a second at most (Hirt et al. 2017, land: 26 km/h, 0.26, -0.6;
/// the 21.3 is the one that gives their 24.4 km/h for a triceratops).
const weighs = s => GROWN * s ** 3, nerves = s => .031 * weighs(s) ** .21, fastest = s => 26 / 3.6 * weighs(s) ** .26 * (1 - Math.exp(-21.3 * weighs(s) ** -.6));
// The place it goes to at first, to the right and ahead; size; seconds until it has understood, beside those of its nerves; how far its body goes round for a better look, a share of the way; whose young it is.
const HERD = [[6, 8, 1, .35, .55], [-3, 15, .93, .2, .75], [14, 17, 1.05, .6, .4], [21, 9, .97, .8, .6], [15.5, 5, .55, .15, .7, 3], [2, 29, 1.02, .7, .5], [27, 26, .95, .45, .8], [36, 18, 1.04, .25, .45], [11, 41, 1, .9, .65]];
const FIRE = 4, NECK = 62, EYE = { x: 0, z: -27 }, WIDE = 1.15, LONG = 3.1;      // degrees from the look to the fire; degrees the neck gives to a side; the camera; half the width of a trunk, half its length with the head
/// How far apart two bodies are, metres between their skins: capsules along the trunk.
function gap(p, q) {
  const ends = b => { const s = Math.sin(b.h * RAD), c = Math.cos(b.h * RAD), l = LONG * b.size; return [-1, -.5, 0, .5, 1].map(k => [b.x + s * l * k, b.z + c * l * k]); }; let least = 1e9; for (const [a, b] of ends(p)) for (const [c, d] of ends(q)) least = Math.min(least, Math.hypot(a - c, b - d)); return least - WIDE * (p.size + q.size);
}
function stampede({ flare, shakes, from, till }) {
  const herd = HERD.map(([x, z, size, late, round, dam], i) => { const h = -92 + 5 * Math.sin(i * 2.4), pace = GAIT * size;
    return { i, size, late, round, dam, h, pace, x: x + Math.sin(h * RAD) * pace * from, z: z + Math.cos(h * RAD) * pace * from, w: 0, gone: i * 1.7, act: WALK, was: WALK, since: from - 9, over: .45, look: 0, looks: 0, raise: 0, lifts: 0, bend: 0, side: 0, rows: [] }; });
  const does = (b, act, t, over = .45) => { if (b.act === act) return; b.was = b.act; b.act = act; b.since = t; b.over = over; };
  for (let t = from; t <= till + STEP; t += STEP) {
    for (const b of herd) {
      const dam = b.dam === undefined ? null : herd[b.dam], s = b.size, sees = flare + nerves(s) + b.late, feels = shakes + nerves(s) + b.late * .7, flees = t >= feels;
      // What the feet can push: a third of the weight ahead, a quarter to the side; to wheel round takes the more time the heavier it is.
      const most = 1.15 / Math.sqrt(s), gains = 2.6 / s, push = .2 * G / Math.sqrt(s), hold = .26 * G;
      let want = b.h, haste = GAIT * s, turn = most, gaze = 0, up = 0;
      if (t >= sees && !flees) {      // it stops, the head goes round first, the feet after it as far as it takes for both eyes to see
        haste = 0; gaze = wrap(FIRE - b.h); up = 4 + 5 * soft(clamp((t - flare) / 4, 0, 1)); if (t > sees + .55) { const far = wrap(FIRE - (b.from ??= b.h)); want = b.from + far * b.round; turn = .55 / Math.sqrt(s); }
      }
      if (flees) {
        if (!b.side) b.side = (dam ? dam.side : 0) || (b.x < 0 ? -1 : 1);
        // Away from the fire, through the gap beside the camera; a young one is up first and runs at its mother's shoulder as soon as she comes.
        const off = b.side * (8 + 3.1 * (b.i % 4)); want = b.z > EYE.z + 5 ? Math.atan2(off - b.x, EYE.z - b.z) / RAD : 180 + (b.side > 0 ? -8 : 8);
        haste = fastest(s);
        if (dam && dam.goes !== undefined) { const a = dam.goes * RAD, ax = Math.sin(a), az = Math.cos(a), dx = b.x - dam.x, dz = b.z - dam.z, ahead = dx * ax + dz * az, side = dx * az - dz * ax, to = (b.by ??= side < 0 ? -1 : 1) * 4.4; want = dam.goes + clamp((to - side) * 7, -35, 35); haste = Math.abs(side) < 3 && ahead > 0 ? fastest(1) * .7 : clamp(dam.pace + (1.5 - ahead) * .6, 1.2, fastest(s)); }      // out of her way first
        b.goes = want;
        // Nobody runs into another: it gives way to the side and waits for whoever is before it.
        for (const o of herd) if (o !== b && o.dam !== b.i && o !== dam) { const dx = o.x - b.x, dz = o.z - b.z, d = Math.hypot(dx, dz), near = 7 * (s + o.size) / 2; if (d > near * 1.6) continue; const at = wrap(Math.atan2(dx, dz) / RAD - want), k = clamp(1.6 - d / near, 0, 1); if (Math.abs(at) < 100) want -= (at < 0 ? -1 : 1) * 38 * k * (1 - Math.abs(at) / 100); if (Math.abs(wrap(Math.atan2(dx, dz) / RAD - b.h)) < 50) haste = Math.min(haste, Math.max(.4, o.pace * .9 + (gap(b, o) - .8) * 1.2)); }
        const left = Math.abs(wrap(want - b.h)); haste *= clamp((115 - left) / 75, 0, 1); gaze = clamp(wrap(want - b.h) * .8, -48, 48); up = 9 * Math.exp(-(t - feels) / .5);
      }
      const rest = wrap(want - b.h) * RAD, aim = Math.sign(rest) * Math.min(turn, Math.sqrt(2 * gains * .5 * Math.abs(rest)), hold / Math.max(b.pace, .1)); b.w += clamp(aim - b.w, -gains * STEP, gains * STEP); if (t < sees) b.w = 0;
      haste = Math.min(haste, hold / Math.max(Math.abs(b.w), .01)); b.pace = Math.max(0, b.pace + clamp((haste - b.pace) * 3, -push * 1.3, push) * STEP); if (haste === 0 && b.pace < .04) b.pace = 0;
      // The head is a weight on a spring: it swings round and comes to rest without a jerk.
      const swing = 3.9 / Math.sqrt(Math.sqrt(s)); b.looks += ((clamp(gaze, -NECK, NECK) - b.look) * swing * swing - 2 * swing * b.looks) * STEP; b.look += b.looks * STEP; b.lifts += ((up - b.raise) * 30 - 11 * b.lifts) * STEP; b.raise += b.lifts * STEP;
      b.bend += (clamp(b.w / RAD * .22, -14, 14) - b.bend) * (1 - Math.exp(-STEP * 6));
      if (t >= sees) { if (b.act === WALK && !flees) does(b, STAND, t, .6); else if (flees && b.act === STAND && b.pace > .25) does(b, WALK, t, .5); else if (b.act === WALK && b.pace > 2.3 * Math.sqrt(s)) does(b, RUN, t, .7); }
      b.next = [b.x + Math.sin(b.h * RAD) * b.pace * STEP, b.z + Math.cos(b.h * RAD) * b.pace * STEP, b.h + b.w * STEP / RAD];
      b.rows.push([b.x, b.z, b.h, b.gone, b.was, b.act, clamp((t - b.since) / b.over, 0, 1), b.look, b.raise, b.bend]);
    }
    for (const b of herd) { [b.x, b.z, b.h] = b.next; b.gone += b.pace * STEP; }
  }
  const rows = herd.map(b => b.rows), last = rows[0].length - 2;
  return { herd: HERD, gap, nerves, fastest, at(t) { const k = clamp((t - from) / STEP, 0, last), i = Math.floor(k), f = k - i; return rows.map((r, n) => { const p = r[i], q = r[i + 1], of = j => p[j] + (q[j] - p[j]) * f; return { x: of(0), z: of(1), heading: of(2), size: HERD[n][2], gone: of(3), was: p[4], act: p[5], blend: q[6] >= p[6] ? of(6) : p[6], look: of(7), raise: of(8), bend: of(9) }; }); } };
}
if (typeof module !== 'undefined') module.exports = stampede; else window.GenesisStampede = stampede;
})();
