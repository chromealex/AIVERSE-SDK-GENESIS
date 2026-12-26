// The way of a sound to the ear (examples/site/space.js) and the ear itself (examples/world/Hearing.h, by numbers put down here): what is known of air, of Mars and of the sea, and that nothing gets louder on its way.
'use strict';
const S = require('../examples/site/space.js'), G = require('../examples/site/sound.js'); let faults = 0; const must = (ok, s) => { if (!ok) { faults++; console.log('FAULT ' + s); } }, near = (x, y, k, s) => must(x > y / k && x < y * k, `${s}: ${x.toPrecision(3)}, known ${y}`);
const of = (w, more = {}) => S.medium({ ...G.air(w), gases: w.gases, ...more }), EARTH = of({ gravity: 1, pressurePa: 101325, meanC: 20, gases: [['N₂', .78], ['O₂', .21], ['Ar', .01]] }), MARS = of({ gravity: .38, pressurePa: 740, meanC: -33, gases: [['CO₂', .95], ['N₂', .03]] }),
  VENUS = of({ gravity: .9, pressurePa: 9.2e6, meanC: 464, gases: [['CO₂', .965], ['N₂', .035]] }), HELIUM = of({ gravity: 1, pressurePa: 101325, meanC: 20, gases: [['He', 1]] }), SEA = S.medium({ water: true, depth: 20 });
// ISO 9613-1, 20 C, 50 % damp, one bar, dB a kilometre.
for (const [f, x] of [[250, 1.3], [500, 2.7], [1000, 4.7], [2000, 9.9], [4000, 29.7], [8000, 105]]) near(S.absorb(EARTH, f) * 1000, x, 1.15, `air at ${f} Hz, dB/km`);
// Thorp 1967 in the sea.
near(S.absorb(SEA, 10000) * 1000, 1.19, 1.15, 'sea at 10 kHz, dB/km');
must(S.absorb(MARS, 1000) > 50 * S.absorb(EARTH, 1000), 'the air of Mars does not swallow'); must(S.absorb(MARS, 84) * 80 < 20, 'the helicopter was heard 80 m off'); must(S.absorb(MARS, 4000) * 50 > 40, 'Mars lets high sounds through');
const base = { hz: 200, reach: 3 }, all = [EARTH, MARS, VENUS, HELIUM, SEA];
for (const m of all) { let was = null; for (const away of [1, 3, 10, 30, 100, 300, 1000]) { const p = S.path(m, { ...base, away }); must(p.gain > 0 && p.gain <= 1 && p.low >= 120 && p.low <= 2e4, 'a way out of bounds'); near(p.late, away / m.speed, 1.001, 'late'); if (was) must(p.gain < was.gain && p.low <= was.low * 1.001, 'louder or clearer from farther'); was = p; } }
const open = S.path(EARTH, { ...base, away: 60 });
for (const [name, w] of [['hill', { over: 4 }], ['house', { wall: 20 }], ['wood', { woods: 1 }], ['snow', { snow: 1 }], ['water', { crosses: true }]]) { const p = S.path(EARTH, { ...base, away: 60, ...w }); must(p.gain < open.gain, name + ' does not hold sound back'); if (name !== 'water' && name !== 'snow') must(p.low < open.low, name + ' does not dull'); }
// The head: right is right, and in water everything draws together.
const ear = { body: 0, right: [0, 0, 1], up: [1, 0, 0], back: [0, 1, 0], eye: [6.4e6, 0, 0], over: 1.7, under: 0, woods: 0, snow: 0, roof: -1, ways: Array.from({ length: 8 }, () => ({ wall: -1, hill: -1, high: 0, water: -1 })) };
must(S.turned(ear, [0, 0, 5])[0] === 5, 'right is not right'); const side = m => S.sided(m, [1, 0, 0])[0]; must(side(EARTH) > .95 && side(SEA) < .3 && side(HELIUM) < .5 && side(MARS) === 1, 'sides'); for (const m of all) near(Math.hypot(...S.sided(m, [3, -2, 1])), 1, 1.0001, 'a direction of one');
for (let k = 0; k < 8; k++) { const c = S.compass(ear, k); near(Math.hypot(...c), 1, 1.0001, 'compass'); must(Math.abs(c[0]) < 1e-9, 'the compass leans'); } must(S.compass(ear, 0)[1] > .999, 'north is not north');
// Echoes: none in the open, one after the time there and back in a canyon, hardly any from snow; a room rings, a small one shorter.
must(!S.echoes(EARTH, ear).length && !S.hall(EARTH, ear), 'the open rings'); const canyon = { ...ear, ways: ear.ways.map((w, k) => k === 2 ? { ...w, hill: 170, high: 200 } : k === 6 ? { ...w, hill: 340, high: 200 } : w) }, back = S.echoes(EARTH, canyon);
must(back.length === 2, 'a canyon of two walls'); if (back[0]) near(back[0].late, 340 / 343, 1.02, 'the nearer wall, seconds'); const white = S.echoes(EARTH, { ...canyon, snow: 1 }); must(!white[0] || white[0].gain < back[0].gain * .5, 'snow throws sound back'); must(!S.echoes(MARS, canyon).length, 'an echo on Mars');
const room = r => S.hall(EARTH, { ...ear, roof: r, ways: ear.ways.map(w => ({ ...w, wall: r })) }); must(room(2) && room(8) && room(8).seconds > room(2).seconds, 'rooms'); must(S.hall(EARTH, { ...ear, woods: .8 }).wet < room(3).wet, 'a wood rings like a room');
must(G.towards(ear, S.compass) === null, 'a sea where none is'); const beach = G.towards({ ...ear, ways: ear.ways.map((w, k) => k === 2 ? { ...w, water: 200 } : w) }, S.compass); must(beach && Math.abs(beach[2] + 200) < 1 && Math.abs(beach[1]) < 1, 'the sea is not where it is'); const cliff = G.towards({ ...ear, brink: 150, ways: ear.ways.map((w, k) => k === 2 ? { ...w, water: 200 } : w) }, S.compass); must(cliff && Math.abs(cliff[0] + 150) < 1, 'the surf hangs in the air before the cliff');
console.log('space: ' + faults + ' faults'); process.exit(faults ? 1 : 0);
