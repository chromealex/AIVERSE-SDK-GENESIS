// What nature allows in a system somebody puts together. Nobody can make a world here that could not be: what is asked for goes to the nearest thing that can.
//
//   GenesisNature.settle(system, {last, known, tight})   puts the system right in place; the answer: [{id, why, field}], one for each thing that had to move, `why` a key of the
//                      words of the page. last: {id, field} what the person has just moved: that moves back, not its neighbours. known(p, m): {k, teq, sea, held, mix} of the
//                      answer of the climate to just this world, or nothing yet. tight: ids of planets whose orbits have broken up in the long calculation: they get `room` mutual radii of Hill.
//   GenesisNature.world(system, p, m, known)             the world as GenesisAir asks for it
//   GenesisNature.mix(b), rocks(system, p, m, known)     what is asked of its gases; the colours its ground can have
//
// Solid worlds have core (share of the radius) and water; their mass follows (interior.js) and is written into m, that of a moon into rho. A gas planet has its mass, its size lies
// about what the known ones have. Rare is allowed, impossible is not. Settled twice is settled once (tests/forge.mjs).
(root => {
'use strict';
const need = (name, file) => root[name] || require(file), O = need('GenesisOrbits', './orbits.js'), L = need('GenesisMoons', './moons.js'), I = need('GenesisInterior', './interior.js'), A = need('GenesisAir', './air.js');
const clamp = (x, a, b) => Math.max(a, Math.min(b, x)), four = x => +x.toPrecision(4), GASES = ['co2', 'o2', 'ch4', 'nh3', 'so2', 'h2', 'he', 'ar', 'h2o'];
const MOST_PA = 1.99e7, SOLID = [.01, 10], GAS = [2, 4000];      // Earth masses: a solid world heavier than ten draws gas to itself (Pollack et al. 1996); lighter than two a planet does not keep it
const isGas = p => O.made(p.m, p.r) === 'gas', light = (q, p) => O.star(q.star).light / p.a ** 2, age = (q, s) => Math.min(q.star.age || 4.57, s.lives, 13.8);
/// Nearer than this the star blows a planet's envelope away in the system's life, au: energy-limited, a tenth of the hard light of the Sun's life (Ribas et al. 2005: 5.6e15 J/m2 at 1 au) does the
/// work; how much envelope there is follows from the size (Lopez & Fortney 2014).
function bare(q, p) {
  const s = O.star(q.star), rock = I.radius(Math.min(p.m, 30), .57, 0), over = Math.max(p.r - rock, .1), share = p.m > 30 ? .8 : clamp(.05 * (over / (2.06 * p.m ** -.21)) ** (1 / .59), .001, .8);
  return Math.sqrt(.1 * Math.PI * (p.r * 6.371e6) ** 3 * 5.6e15 * s.light ** .7 / (6.674e-11 * p.m * 5.9722e24 * share * p.m * 5.9722e24));
}
function sizes(q, p) { if (!isGas(p)) return [I.radius(SOLID[0], p.core, p.water), I.radius(SOLID[1], p.core, p.water)]; const mean = O.radius(p.m, 'gas'); return [p.m > 130 ? .75 * mean : Math.max(1.56 * p.m ** (1 / 3.7), .7 * mean), Math.min(22, mean * (light(q, p) > 150 ? 1.7 : 1.25))]; }      // near its star a gas planet swells (Weiss et al. 2013)
const mix = b => { const o = {}; for (const g of GASES) if (b[g] != null) o[g] = b[g] / 1e6; return o; };
const posed = b => GASES.some(g => b[g] != null);
/// All the gases of a world. Somebody has set some: those, and nitrogen for the rest. Nobody has: what the climate has come to (base), or as on the Earth.
function blend(b, base) {
  if (!posed(b)) return { ...(base || A.LIKE.earth) }; const o = mix(b), whole = A.mixed(o, { n2: 1 }); if (b.h2o != null) whole.h2o = o.h2o; else if (o.so2 > 0 && !(b.water > 0)) whole.h2o = 3e-5; return whole;      // the volcanoes that give sulphur give steam as well: as much as Venus has
}
function world(q, p, m, known) {
  const b = m || p, mass = m ? O.moonMass(m.r, m.rho) : p.m, r = m ? m.r / O.RE : p.r, got = known && known(p, m) || {}, flux = light(q, p), teq = got.teq || 278.5 * (flux * .7) ** .25, pa = A.pressure(b.air / 1000 * mass, mass, r);
  const w = { pa, g: mass / r ** 2, flux, xuv: flux * clamp(4.57 / age(q, O.star(q.star)), .3, 20) ** 1.23, escape: 11.186 * Math.sqrt(mass / r), teq, k: got.k || teq * 1.12, sea: !!got.sea, sure: !!got.k };
  w.mix = blend(b, got.mix); return w;
}
function rocks(q, p, m, known) {      // colours of ground, by what makes them
  const b = m || p, w = world(q, p, m, known), heat = m ? L.kneaded(p, m) : 0;
  return ['basalt', 'grey', 'sand', 'olivine', ...(b.air > 0 || b.water > 0 ? ['rust'] : []), ...(heat > .1 || (b.fire ?? 1) >= 2 ? ['sulphur'] : []), ...(w.teq < 260 || b.water > 0 ? ['white'] : [])];      // rust needs water or air, sulphur living volcanoes, white is ice or the salt of a sea
}

function once(q, { last = {}, known = null, tight = [], room = 10 }) {
  const s = O.star(q.star), notes = [], years = age(q, s), note = (b, why, field) => { if (!notes.some(n => n.id === b.id && n.why === why)) notes.push({ id: b.id, why, field }); };
  const keep = (b, k, a, z, why) => { const v = clamp(b[k], a, Math.max(a, z)); if (Math.abs(v - b[k]) > 1e-3 * Math.abs(b[k]) + 1e-9) { b[k] = v === a ? four(a * (1 + 4e-4)) : four(z * (1 - 4e-4)); note(b, why, k); } };
  if (q.star.age > s.lives) { q.star.age = +(s.lives * .95).toPrecision(2); notes.push({ id: 'star', why: 'old', field: 'age' }); }

  for (const p of q.planets) {
    // ---- what it is made of
    if (isGas(p)) {
      delete p.core; keep(p, 'm', ...GAS, 'gas-mass'); const [a, z] = sizes(q, p); keep(p, 'r', a, z, 'gas-size');
      const near = bare(q, p) / (1 - p.e ** 2) ** .25; if (p.a < near) { p.a = four(near * 1.002); note(p, 'bare', 'a'); }
    } else {
      if (p.core == null) { const o = I.of(p.m, p.r, p.water); p.core = +o.core.toFixed(3); p.water = four(o.water); }
      keep(p, 'core', 0, I.MOST_CORE, 'core'); const [a, z] = sizes(q, p); keep(p, 'r', a, z, p.r > z ? 'heavy' : 'small'); keep(p, 'water', 0, I.mostWater(p.r, p.core), 'ice');
      const m = I.mass(p.r, p.core, p.water); if (Math.abs(m / p.m - 1) > 2e-3) p.m = four(m);
    }
    // ---- turning
    const stops = O.locking(p, s.mass), thick = p.air / 1000 * p.m > 10;
    if (p.lock && stops > 10 * years) { delete p.lock; note(p, 'far-lock', 'lock'); }
    if (p.day && !p.lock && stops < years && p.e < .1 && !thick) { p.day = 0; note(p, 'near-lock', 'day'); }      // Mercury keeps its three turns in two years by its drawn out orbit, Venus by its heavy air
    if (p.day) { const least = O.breakup(p) * 1.02; if (p.day < least) { p.day = four(least * 1.001); note(p, 'fast', 'day'); } }
    if (p.ring && !isGas(p) && light(q, p) > 1.5e3) { p.ring = 0; note(p, 'ring-hot', 'ring'); }
  }

  // ---- orbits: the planet that was moved goes to the nearest place where all of them hold
  const hard = i => O.check(q).filter(f => f.moon === undefined && (f.at === i || f.with === i) && (f.what === 'burnt' || f.what === 'cross' || f.what === 'close')), cramped = i => tight.length && O.gaps(q).some(g => (g.at === i || g.with === i) && g.hills < room);
  const free = i => !hard(i).length && !(tight.includes(q.planets[i].id) && cramped(i)), near = p => isGas(p) ? bare(q, p) / (1 - p.e ** 2) ** .25 : 0;
  const order = q.planets.map((p, i) => i).sort((i, j) => (q.planets[i].id === last.id) - (q.planets[j].id === last.id) || q.planets[j].a - q.planets[i].a).reverse();      // first the one that was moved, then from the star outwards
  for (const i of order) {
    if (free(i)) continue; const p = q.planets[i], a = p.a, e = p.e, burnt = hard(i).some(f => f.what === 'burnt'); let done = false;
    if (last.id === p.id && last.field === 'e' || e > .3) for (let x = e; x > 0 && !done;) { x = Math.max(0, x - .01); p.e = +x.toFixed(3); done = free(i); }
    for (let k = 1; k < 700 && !done; k++) for (const x of [a * 1.008 ** k, a / 1.008 ** k]) if (!done && x < 80 && x > .003 && x > near(p)) { p.a = four(x); done = free(i); }
    if (done) note(p, burnt ? 'burnt' : 'crowd', p.a === a ? 'e' : 'a'); else { p.a = a; p.e = e; }
  }
  for (let i = q.planets.length - 1; i >= 0; i--) if (hard(i).length) { notes.push({ id: q.planets[i].id, why: 'no-room', field: 'a', name: q.planets[i].n }); q.planets.splice(i, 1); }

  for (const p of q.planets) {
    // ---- moons
    for (const m of [...p.moons]) {
      if (m.core == null) { const o = m.rho ? I.of(O.moonMass(m.r, m.rho), m.r / O.RE, m.water) : { core: .2, water: m.water }; m.core = +o.core.toFixed(3); m.water = four(o.water); }
      keep(m, 'core', 0, I.MOST_CORE, 'core'); keep(m, 'r', 50, Math.min(8000, .5 * p.r * O.RE), 'moon-big'); keep(m, 'water', 0, I.mostWater(m.r / O.RE, m.core), 'ice');
      const weigh = () => { m.rho = Math.round(I.mass(m.r / O.RE, m.core, m.water) * 5.9722e24 / (4 / 3 * Math.PI * (m.r * 1e3) ** 3)); };
      for (weigh(); O.moonMass(m.r, m.rho) > .13 * p.m && m.r > 50; weigh()) { m.water = four(m.water * .97 ** 3); m.r = four(m.r * .97); note(m, 'moon-big', 'r'); }      // Charon has an eighth of Pluto, the Moon an eightieth of the Earth: heavier ones no blow has left behind
      const least = O.roche(p, m.rho) * 1.02, most = O.leash(p, s.mass) * .98, at = () => [least / (1 - (m.e || 0)), most / (1 + (m.e || 0))];
      if (least >= most) { p.moons.splice(p.moons.indexOf(m), 1); notes.push({ id: p.id, why: 'no-moon', field: 'moon', name: m.n }); continue; }
      let [a, z] = at(); if (m.e && (last.field === 'e' && last.id === m.id || a >= z)) while (m.e > .005 && (m.a < a || m.a > z)) { m.e = +(m.e - .01).toFixed(3); if (m.e < .005) { delete m.e; delete m.w; } [a, z] = at(); note(m, 'moon-e', 'e'); }
      if (m.a < a) { m.a = four(a * 1.001); note(m, 'moon-near', 'a'); } else if (m.a > z) { m.a = four(z * .999); note(m, 'moon-far', 'a'); }
    }
    const clash = m => O.check({ star: q.star, planets: [p] }).some(f => f.what === 'moons' && (p.moons[f.moon] === m || p.moons[f.with] === m));
    for (const m of [...p.moons].sort((x, y) => (y.id === last.id) - (x.id === last.id))) {
      if (!clash(m)) continue; const a = m.a, least = O.roche(p, m.rho) * 1.02 / (1 - (m.e || 0)), most = O.leash(p, s.mass) * .98 / (1 + (m.e || 0)); let done = false;
      for (let k = 1; k < 700 && !done; k++) for (const x of [a * 1.008 ** k, a / 1.008 ** k]) if (!done && x >= least && x <= most) { m.a = four(x); done = !clash(m); }
      if (done) note(m, 'moons', 'a'); else { p.moons.splice(p.moons.indexOf(m), 1); notes.push({ id: p.id, why: 'no-moon', field: 'moon', name: m.n }); }
    }
    // ---- gases and ground
    for (const m of [null, ...p.moons]) {
      const b = m || p; if (!m && isGas(p)) { for (const g of GASES) delete b[g]; delete b.rock; continue; }
      if (b.rock && !rocks(q, p, m, known).includes(b.rock)) { note(b, 'rock-' + b.rock, 'rock'); delete b.rock; }
      if (!(b.air > 0)) { for (const g of GASES) delete b[g]; continue; }
      const got = known && known(p, m), mass = m ? O.moonMass(m.r, m.rho) : p.m, r = m ? m.r / O.RE : p.r, less = (pa, why) => { if (A.pressure(b.air / 1000 * mass, mass, r) > pa * 1.001) { b.air = four(pa / A.pressure(mass / 1000, mass, r)); note(b, why, 'air'); } };
      less(MOST_PA, 'air-heavy'); if (got && posed(b) && got.held != null && b.air > 2.001 * got.held) { b.air = +(2 * got.held).toPrecision(3); note(b, 'air-held', 'air'); }      // Venus has nearly twice what the shoreline leaves it
      if (got && got.k < 64) { const w = world(q, p, m, known); if (w.mix.n2 > .1) less(A.nitrogenPa(got.k) / w.mix.n2, 'air-frost'); } if (!(b.air > .01)) { b.air = 0; for (const g of GASES) delete b[g]; continue; }
      for (const g of GASES) {
        if (b[g] == null) continue; const w = world(q, p, m, known), { share, why } = A.most(g, w), sure = got || ['light', 'flies', 'burns', 'bang', 'light-breaks', 'dust', 'rocks'].includes(why);      // what depends on the warmth waits for the climate
        if (sure && b[g] > share * 1e6 * 1.001) { b[g] = +(share * 1e6 * .999).toPrecision(3); note(b, 'gas-' + (why || 'most'), g); }
      }
      const sum = GASES.reduce((v, g) => v + (g === 'h2o' ? 0 : b[g] || 0), 0); if (sum > 1.001e6) { for (const g of GASES) if (b[g] && g !== 'h2o' && g !== last.field) b[g] = four(b[g] * Math.max(0, 1e6 - (b[last.field] || 0)) / Math.max(1, sum - (b[last.field] || 0))); }
    }
  }
  return notes;
}
/// One thing put right can put another wrong: again until nothing moves.
function settle(q, o = {}) { const all = []; for (let i = 0; i < 8; i++) { const was = JSON.stringify(q), l = once(q, o); for (const n of l) if (!all.some(x => x.id === n.id && x.why === n.why)) all.push(n); if (JSON.stringify(q) === was) break; } return all; }
const out = { MOST_PA, SOLID, GAS, GASES, settle, world, mix, blend, posed, rocks, isGas, sizes, bare };
root.GenesisNature = out; if (typeof module !== 'undefined') module.exports = out;
})(typeof self !== 'undefined' ? self : globalThis);
