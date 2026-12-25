// A system somebody has put together: what is kept of it, how it is written down, and what the scene and the model are told about it.
//
//   GenesisSystem.clean(data)            anything read from a file, a link or the browser: numbers within their limits, or an error
//   GenesisSystem.encode(sys), decode(text)   the whole system in one line for a link (both async)
//   GenesisSystem.alike(a, b)            the same worlds, wherever they stand on their orbits
//   GenesisSystem.moons(star, p, dice)   invented moons for a planet without any (moons.js)
//   GenesisSystem.STARTS                 ready systems;  GenesisSystem.random(dice)   one nobody has seen
//   GenesisSystem.climate(sys, p, moon)  the request of docs/exoplanet.md for a planet or its moon
//   GenesisSystem.posed(body)            what is asked of the ground beside the climate: the entry `globe` of examples/Globe.cpp, or null
//   GenesisSystem.advance(sys, days)     every body goes on along its orbit
//
// {v: 1, name, place, star: {m, k, r, age}, planets: [{id, n, m, r, a, e, w, f, water, air, ring, day, tilt, seed, moons: [{id, n, r, a, f, water, air, seed}]}]}
// place: where in the Universe it stands (universe.js), only where somebody has chosen it.
// m, r of a planet in the Earth's, a in au, of a moon km; w place of the pericentre and f mean anomaly, radians; water in the Earth's oceans
// and air in thousandths of the Earth's, both as they are today (inventoryNow of docs/exoplanet.md); day in hours, 0: as the model says; k, r of a star only where they are measured.
// What only some bodies have (OWN below): without it the model decides. Of both: core: how much of the radius the iron core takes (interior.js; the
// mass follows from it); co2, o2, ch4, nh3, so2, h2, he, ar: parts of the atmosphere in millionths, h2o of a dry world the same: with any of them the rest is nitrogen; cloud 0..1, how much of the sky;
// rock: colour of the ground (ROCKS); rise, craters, fire: mountains, craters and volcanoes against what the model draws (1). Of a planet: lock 1: one side to the star;
// tip: degrees of its orbit from the common plane; ringw 0..1, ringd: how wide and how thick its rings are. Of a moon: rho kg/m3, e, w and tip of its orbit (over 90: it goes backwards).
(root => {
'use strict';
const O = root.GenesisOrbits || require('./orbits.js'), L = root.GenesisMoons || require('./moons.js'), A = root.GenesisAir || require('./air.js'), N = root.GenesisNature || require('./nature.js'), D = root.GenesisLava || require('./lava.js'), W = root.GenesisUniverse || require('./universe.js'), VERSION = 1, TAU = 2 * Math.PI, MOST = 12, MOONS = 8, YOUNGEST = .003;      // Gyr: half of the young stars have lost their disc by then, a planet stands clear (Haisch, Lada & Lada 2001, ApJ 553, L153)
const clamp = (x, a, b) => Math.max(a, Math.min(b, x)), num = (x, a, b, d) => Number.isFinite(+x) && x !== null && x !== '' ? clamp(+x, a, b) : d, turn = x => ((x % TAU) + TAU) % TAU;
const LIMITS = { m: [.01, 4000], a: [.005, 80], e: [0, .9], water: [0, 2e4], air: [0, 2e5], moonR: [50, 8000], day: [0, 5000], tilt: [0, 180] };
// Each: least, most, and what it is when nobody has asked (that is not written down).
const GASES = ['co2', 'o2', 'ch4', 'nh3', 'so2', 'h2', 'he', 'ar'], BOTH = { core: [0, .87], ...Object.fromEntries(GASES.map(g => [g, [0, 1e6]])), h2o: [0, 5e5], cloud: [.3, .7], rise: [.5, 2, 1], craters: [.3, 3, 1], fire: [.2, 3, 1] }, OWN = { planet: { ...BOTH, lock: [0, 1, 0], tip: [0, 60], ringw: [.1, 1, 1], ringd: [.1, 2, 1] }, moon: { ...BOTH, rho: [900, 1.5e4], e: [0, .6, 0], w: [0, TAU, 0], tip: [0, 180, 0] } };
// Colours of bare ground: shares of light given back, linear red, green and blue. Basalt: lunar seas; grey: lunar highlands; rust: dust of Mars; sulphur: Io; white: salt or hoarfrost.
const tint = (soil, rock, sand) => ({ soil, rock, sand }), ROCKS = { basalt: tint([.07, .065, .06], [.055, .052, .05], [.06, .056, .05]), grey: tint([.13, .118, .104], [.15, .138, .124], [.12, .108, .095]), rust: tint([.30, .13, .06], [.20, .10, .06], [.36, .17, .08]), sand: tint([.42, .32, .17], [.30, .23, .15], [.50, .39, .22]),
  olivine: tint([.20, .24, .10], [.14, .17, .08], [.30, .34, .16]), sulphur: tint([.52, .42, .17], [.20, .13, .07], [.60, .54, .36]), white: tint([.62, .60, .57], [.40, .385, .36], [.70, .68, .65]) };
function own(q, kind) {      // only what is asked for, within its limits, always in the same order
  const o = {}; for (const [k, [a, b, plain]] of Object.entries(OWN[kind])) { const v = num(q[k], a, b, null); if (v !== null && v !== plain) o[k] = v; }
  const gas = GASES.reduce((s, g) => s + (o[g] || 0), 0); if (gas > 1.001e6) for (const g of GASES) if (o[g]) o[g] = +(o[g] * 1e6 / gas).toPrecision(4);      // no more than the whole air
  if (Object.hasOwn(ROCKS, q.rock)) o.rock = q.rock; return o;
}
const text = (s, n = 40) => String(s ?? '').replace(/[\u0000-\u001f\u007f<>]/g, '').trim().slice(0, n);

function clean(q) {
  if (!q || typeof q !== 'object' || !Array.isArray(q.planets) || !q.star) throw new Error('not a system'); if (q.v > VERSION) throw new Error('newer version');
  const s = q.star, out = { v: VERSION, name: text(q.name) || 'Nemi Space', star: { m: num(s.m, O.LIGHTEST, O.HEAVIEST, 1) }, planets: [] }, ids = new Set();
  if (s.k) out.star.k = num(s.k, 2000, 5e4, 5772); if (s.r) out.star.r = num(s.r, .05, 30, 1); if (s.age) out.star.age = num(s.age, YOUNGEST, 2e4, 4.57); const place = W.clean(q.place); if (place) out.place = place;
  const name = (id, sign) => { let k = /^[a-z]\d{1,4}$/.test(id) && id[0] === sign && !ids.has(id) ? id : null; for (let i = 1; !k; i++) if (!ids.has(sign + i)) k = sign + i; ids.add(k); return k; };
  for (const p of q.planets.slice(0, MOST)) {
    const m = num(p.m, ...LIMITS.m, 1), [low, high] = O.limits(m);
    out.planets.push({ id: name(p.id, 'p'), n: text(p.n, 24), m, r: num(p.r, low * .85, high, O.radius(m)), a: num(p.a, ...LIMITS.a, 1), e: num(p.e, ...LIMITS.e, 0), w: turn(num(p.w, -1e6, 1e6, 0)), f: turn(num(p.f, -1e9, 1e9, 0)), water: num(p.water, ...LIMITS.water, 1), air: num(p.air, ...LIMITS.air, 1000),
      ring: p.ring ? 1 : 0, day: num(p.day, ...LIMITS.day, 0), tilt: num(p.tilt, ...LIMITS.tilt, 23), seed: Math.round(num(p.seed, 0, 2 ** 31, 1)), moons: (Array.isArray(p.moons) ? p.moons : []).slice(0, MOONS).map(o => ({ id: name(o.id, 'm'), n: text(o.n, 24), r: num(o.r, ...LIMITS.moonR, 1500), a: num(o.a, 100, 5e8, 4e5), f: turn(num(o.f, -1e9, 1e9, 0)), water: num(o.water, ...LIMITS.water, 0), air: num(o.air, ...LIMITS.air, 0), seed: Math.round(num(o.seed, 0, 2 ** 31, 1)), ...own(o, 'moon') })), ...own(p, 'planet') });
  }
  return out;
}

// ---- one line for a link: a list instead of names, packed. The first letter says how: z packed, j plain -----------------------
// Whatever the climate and the ground are counted from goes in full: rounded, a friend would open another coast. Only the places on the orbits have four figures.
// ids: written when they are not the ones clean() gives out in order, for the look of a world is drawn from its id too, and a link names the world it leads to by it.
const four = x => +(+x || 0).toPrecision(4);
const full = x => +x || 0, rare = (b, kind, ids) => { const o = { ...own(b, kind), ...(ids && { id: b.id }) }; return Object.keys(o).length ? [o] : []; };      // at the end of a body's list, where a page that does not know it reads on
const inOrder = q => { let m = 0; return q.planets.every((p, i) => p.id === 'p' + (i + 1) && p.moons.every(o => o.id === 'm' + ++m)); };
function pack(q) {
  const ids = q.planets.every(p => p.id && p.moons.every(o => o.id)) && !inOrder(q), row = (b, keys) => keys.map(k => (/^[wf]$/.test(k) ? four : full)(b[k]));
  return [VERSION, q.name, row(q.star, ['m', 'k', 'r', 'age']), q.planets.map(p => [p.n, ...row(p, ['m', 'r', 'a', 'e', 'w', 'f', 'water', 'air', 'ring', 'day', 'tilt']), p.seed, p.moons.map(o => [o.n, ...row(o, ['r', 'a', 'f', 'water', 'air']), o.seed, ...rare(o, 'moon', ids)]), ...rare(p, 'planet', ids)]), ...(q.place ? [q.place] : [])];
}
/// The same worlds, wherever they stand on their orbits just now.
const alike = (a, b) => { const [x, y] = [a, b].map(q => JSON.stringify(pack({ ...q, planets: q.planets.map(p => ({ ...p, f: 0, moons: p.moons.map(o => ({ ...o, f: 0 })) })) }))); return x === y; };
function unpack(l) {
  if (!Array.isArray(l) || !Array.isArray(l[2]) || !Array.isArray(l[3])) throw new Error('not a system'); const [v, name, [m, k, r, age], planets, place] = l;
  return clean({ v, name, place, star: { m, k: k || undefined, r: r || undefined, age: age || undefined }, planets: planets.map(([n, m, r, a, e, w, f, water, air, ring, day, tilt, seed, moons, more]) => ({ ...more, n, m, r, a, e, w, f, water, air, ring, day, tilt, seed, moons: (moons || []).map(([n, r, a, f, water, air, seed, more]) => ({ ...more, n, r, a, f, water, air, seed })) })) });
}
const to64 = b => { let s = ''; for (const c of b) s += String.fromCharCode(c); return btoa(s).replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, ''); }, from64 = s => Uint8Array.from(atob(s.replace(/-/g, '+').replace(/_/g, '/')), c => c.charCodeAt(0));
const WIDEST = 2e5;      // bytes of a system unpacked: twelve planets with all their moons take a tenth of it, a link made to choke the page is left at that
async function through(b, T) {
  const from = new Blob([b]).stream().pipeThrough(T).getReader(), l = []; let n = 0;
  for (;;) { const { done, value } = await from.read(); if (done) break; if ((n += value.length) > WIDEST) { from.cancel().catch(() => {}); throw new Error('too long'); } l.push(value); }
  const out = new Uint8Array(n); n = 0; for (const c of l) { out.set(c, n); n += c.length; } return out;
}
async function encode(q) { const b = new TextEncoder().encode(JSON.stringify(pack(q))); try { return 'z' + to64(await through(b, new CompressionStream('deflate-raw'))); } catch (e) { return 'j' + to64(b); } }
async function decode(s) { if (s.length > 2e4) throw new Error('too long'); let b = from64(s.slice(1)); if (s[0] === 'z') b = await through(b, new DecompressionStream('deflate-raw')); else if (s[0] !== 'j') throw new Error('not a system'); return unpack(JSON.parse(new TextDecoder().decode(b))); }

// ---- ready systems -----------------------------------------------------------------------------------------------------
// The Sun's: NASA planetary fact sheets, water and air chosen so that the model comes to what is there. TRAPPIST-1: Agol et al. 2021 (PSJ 2, 1).
const P = (n, m, r, a, e, water, air, more = {}) => ({ n, m, r, a, e, water, air, ...more }), M = (n, r, a, more = {}) => ({ n, r, a, ...more });
const STARTS = {
  // What somebody sees who comes for the first time: one of each kind, everything holds.
  first: { name: 'Новая система', star: { m: .86, age: 4.2 }, planets: [
    P('Арра', .3, .64, .3, .05, 0, 0, { f: .9, seed: 11 }), P('Велора', 1.1, 1.02, .64, .02, 1, 1000, { f: 5.4, w: 1, tilt: 21, seed: 42, moons: [M('Мира', 1500, 310000, { f: 2, seed: 5 })] }), P('Норис', 3.2, 1.72, 1.3, .03, 300, 1000, { f: 2.4, w: 4, tilt: 9, seed: 7 }),
    P('Зелдон', 240, 11.2, 2.9, .04, 0, 1000, { f: 3.6, w: 2, tilt: 24, day: 11, ring: 1, seed: 3, moons: [M('Кида', 1900, 520000, { f: 1, seed: 8 }), M('Тарна', 2400, 1100000, { f: 4, water: .2, air: 1200, seed: 9 })] }), P('Ориса', 16, 4, 5.4, .02, 0, 1000, { f: 0.2, day: 16, tilt: 40, seed: 12, moons: [M('Велтис', 386, 225400, { f: 3.3, water: .13, seed: 21 }), M('Тамерис', 538, 584100, { f: 4.3, water: .35, seed: 22 }), M('Арторис', 518, 1657000, { f: 2.1, water: .31, seed: 23 })] })] },
  sun: { name: 'Солнечная система', star: { m: 1, age: 4.57 }, planets: [
    P('Меркурий', .0553, .383, .387, .206, 0, 0, { day: 1407.6, tilt: 0, w: 1.35, f: 3 }), P('Венера', .815, .95, .723, .007, 0, 90000, { day: 2802, tilt: 3, w: 2.3, f: 1 }), P('Земля', 1, 1, 1, .017, 1, 1000, { day: 23.93, tilt: 23.4, w: 1.8, f: 0, moons: [M('Луна', 1737, 384400, { rho: 3344 })] }),
    P('Марс', .107, .532, 1.524, .093, .01, 20, { day: 24.6, tilt: 25, w: 5.87, f: 4.4, moons: [] }), P('Юпитер', 317.8, 10.97, 5.203, .048, 0, 1000, { day: 9.93, tilt: 3, w: .26, f: .4, moons: [M('Ио', 1822, 421800, { rho: 3528 }), M('Европа', 1561, 671100, { rho: 3013, water: 2 }), M('Ганимед', 2634, 1070400, { rho: 1936, water: 25 }), M('Каллисто', 2410, 1882700, { rho: 1834, water: 18 })] }),
    P('Сатурн', 95.2, 9.14, 9.54, .054, 0, 1000, { day: 10.7, tilt: 26.7, ring: 1, w: 1.6, f: 5.3, moons: [M('Титан', 2575, 1221900, { rho: 1881, water: 25, air: 30000 })] }), P('Уран', 14.5, 3.98, 19.19, .047, 0, 1000, { day: 17.2, tilt: 82, w: 3, f: 2.5 }), P('Нептун', 17.1, 3.86, 30.07, .009, 0, 1000, { day: 16.1, tilt: 28.3, w: .8, f: 5, moons: [M('Тритон', 1353, 354800, { rho: 2061, water: 2 })] })] },
  trappist: { name: 'TRAPPIST-1', star: { m: .0898, k: 2566, r: .1192, age: 7.6 }, planets: [
    P('TRAPPIST-1 b', 1.374, 1.116, .01154, .006, 0, 0, { f: 0 }), P('TRAPPIST-1 c', 1.308, 1.097, .0158, .007, 0, 0, { f: 1.9 }), P('TRAPPIST-1 d', .388, .788, .02227, .008, .5, 500, { f: 4 }), P('TRAPPIST-1 e', .692, .92, .02925, .005, 1, 1000, { f: 5.6 }), P('TRAPPIST-1 f', 1.039, 1.045, .03849, .01, 5, 1000, { f: 2.8 }), P('TRAPPIST-1 g', 1.321, 1.129, .04683, .002, 10, 1000, { f: .8 }), P('TRAPPIST-1 h', .326, .755, .06189, .006, 5, 500, { f: 3.6 })] },
  empty: { name: '', star: { m: 1, age: 4.57 }, planets: [] },
};
// Sounds of invented names, the same in both alphabets.
const PARTS = [['Ар', 'Ar'], ['Вел', 'Vel'], ['Нор', 'Nor'], ['Ки', 'Ki'], ['Лу', 'Lu'], ['Та', 'Ta'], ['Эл', 'El'], ['Си', 'Si'], ['Ор', 'Or'], ['Ми', 'Mi'], ['Зе', 'Ze'], ['Рай', 'Rai']], MIDDLE = [['ри', 'ri'], ['да', 'da'], ['ло', 'lo'], ['ме', 'me'], ['то', 'to'], ['ви', 'vi'], ['', '']], TAILS = [['на', 'na'], ['рис', 'ris'], ['ра', 'ra'], ['тис', 'tis'], ['лия', 'lia'], ['дон', 'don'], ['ния', 'nia'], ['к', 'k']];
const names = dice => { const l = [PARTS, MIDDLE, TAILS].map(l => l[Math.floor(dice() * l.length)]); return { ru: l.map(p => p[0]).join(''), en: l.map(p => p[1]).join('') }; }, name = (dice = Math.random, ru = true) => names(dice)[ru ? 'ru' : 'en'];
const TONE = { sulphur: 'sulphur', ice: 'white', fresh: 'white' };
/// Moons for a planet that has none yet, by the laws of moons.js, as they are kept here.
const moons = (star, p, dice = Math.random, ru = true) => L.invent({ star, planet: { ...p, day: p.day || 24 }, dice, most: MOONS }).map(o => ({ n: name(dice, ru), r: Math.max(LIMITS.moonR[0], o.r), a: o.a, f: o.f, water: o.water, air: o.air, seed: Math.floor(dice() * 1e6), ...(TONE[o.kind] ? { rock: TONE[o.kind] } : {}) }));
const pick = (l, dice) => l[Math.floor(dice() * l.length)], between = (a, b, dice) => a * (b / a) ** dice();
function random(dice = Math.random, ru = true) {
  // The commonest stars are small, but a wheel of red dwarfs is dull: half of them are here like the Sun.
  const s = { m: +(dice() < .4 ? between(.09, .55, dice) : between(.6, 1.7, dice)).toPrecision(3) }, star = O.star(s), ice = 2.7 * Math.sqrt(star.light), planets = []; s.age = +(star.lives * (.2 + .5 * dice())).toPrecision(2); if (s.age > 10) s.age = 6;
  for (let a = Math.max(.02, .35 * Math.sqrt(star.light)) * between(.5, 1.3, dice), n = 3 + Math.floor(dice() * 6), i = 0; i < n && a < 60; i++, a *= between(1.45, 2.3, dice)) {
    const far = a > ice, big = dice() < (far ? .7 : .12), m = big ? between(far ? 12 : 6, far ? 900 : 60, dice) : between(.08, 4, dice), of = big ? 'gas' : far ? 'water' : 'rock', wet = Math.abs(Math.log(a / Math.sqrt(star.light))) < .45;
    const p = { n: name(dice, ru), m: +m.toPrecision(3), r: O.radius(m, of) * between(.94, 1.06, dice), a: +a.toPrecision(3), e: +(dice() ** 3 * .2).toFixed(3), w: dice() * TAU, f: dice() * TAU, water: big ? 0 : wet || far ? +between(.2, 6, dice).toPrecision(2) : 0, air: big ? 1000 : m < .15 ? 0 : +between(300, 3000, dice).toPrecision(2), ring: big && dice() < .45 ? 1 : 0, day: 0, tilt: Math.round(dice() * 40), seed: Math.floor(dice() * 1e6), moons: [] };
    if (p.a * (1 - p.e) < 1.2 * Math.max(O.torn(p, star), star.radius * O.SUN / O.AU)) continue;
    p.moons = moons(s, p, dice, ru); planets.push(p);
  }
  const q = clean({ v: 1, name: name(dice, ru), star: s, planets }); N.settle(q); return clean(q);
}

// ---- for the model and along the orbits -----------------------------------------------------------------------------------
const days = (q, p) => O.period(p.a, q.star.m), moonDays = (p, o) => TAU * Math.sqrt((o.a / O.AU) ** 3 / (O.G * (p.m + O.moonMass(o.r, o.rho)) * O.EARTH));
// A moon smaller than that gets its water by the share of its mass: shrunk() is what one such ocean is in truth.
const shrunk = o => Math.min(1, O.moonMass(o.r, o.rho) / .001);
const SEA = .12;      // of the sea and what floats on it: with land of .21 on 29 % it makes the model's own ground of the Earth, .147
/// An atmosphere somebody has composed, for the model: its pressure from its mass and the pull of the world, and every gas the model knows. Ammonia, sulphur dioxide, helium and argon
/// weigh there but hold no warmth: src/ExoplanetColumn.h has no lines of them. The deck of acid and the haze of tar have the albedo measured on Venus (.76) and Titan (.265). Farther out than 1.1 of the
/// Earth's light the deck stays out of the balance: so bright a cover would freeze a world whose sulphur then makes none.
function air(b, mass, radius, flux) {
  const mix = N.blend(b), pa = A.pressure(b.air / 1000 * mass, mass, radius), ppm = g => +((mix[g] || 0) * 1e6).toPrecision(4), out = { pressurePa: +pa.toPrecision(4), carbonDioxidePpm: ppm('co2'), oxygenPpm: ppm('o2'), methanePpm: ppm('ch4') }, haze = A.haze(mix);
  if (mix.h2 > 0) out.hydrogenPpm = ppm('h2'); if (!(b.water > 0) && mix.h2o > 0) out.waterVapourPpm = ppm('h2o');
  if (pa > 1e6 && mix.co2 > .5 && mix.so2 >= 1e-6 && !(b.water > 0) && mix.h2o > 1e-6 && flux > 1.1) Object.assign(out, { acidClouds: 1, bondAlbedo: .76 }); else if (haze > .05 && pa > 3e4) Object.assign(out, { hazeAbsorbedShare: haze, ...(haze > .3 && { bondAlbedo: .265 }) });
  return out;
}
function climate(q, p, moon) {      // the model takes no body lighter than a thousandth of the Earth: a small moon answers as one of 640 km, both have no air
  const s = O.star(q.star), out = { starTemperatureK: Math.round(s.kelvin), starRadiusSun: +s.radius.toPrecision(5), starMassSun: s.mass, ageGyr: Math.max(.01, Math.min(q.star.age || 4.57, s.lives, 13.8)), semiMajorAU: +p.a.toPrecision(5), eccentricity: +p.e.toFixed(4), tiltDeg: moon ? 0 : Math.round(p.tilt), evolve: false, biomes: false, future: false };
  const b = moon ? { massEarth: Math.max(.001, O.moonMass(moon.r, moon.rho)), radiusEarth: Math.max(.1, moon.r / O.RE), water: Math.min(1000, moon.water / shrunk(moon)), air: moon.air } : { massEarth: p.m, radiusEarth: p.r, water: Math.min(1000, p.water), air: p.air };      // more than a thousand oceans change nothing on the ground
  const day = moon ? moonDays(p, moon) * 24 : p.day, y = moon || p; if (!moon && p.lock) out.locked = true; else if (day) out.rotationHours = +(moon ? day : Math.max(day, 1, O.breakup(p))).toPrecision(5);
  if (D.molten(q, p, moon)) out.temperatureC = 1250;      // not yet set after its birth (lava.js): the model has no clock for that
  if (y.fire != null) out.volcanismEarth = +y.fire.toPrecision(4); if (y.cloud != null) out.cloudCover = +y.cloud.toFixed(3); if (N.posed(y) && y.air > 0) Object.assign(out, air(y, b.massEarth, b.radiusEarth, O.star(q.star).light / p.a ** 2));
  // The model's albedo is of the whole ground, the sea in it: another colour of the land counts for the share of land (as src/Exoplanet.h has it from the water).
  if (ROCKS[y.rock]) { const s = ROCKS[y.rock].soil, land = Math.exp(-1.238 * b.water * Math.max(.35, b.massEarth / b.radiusEarth ** 2) / b.radiusEarth ** 2), light = .3 * s[0] + .5 * s[1] + .2 * s[2]; out.surfaceAlbedo = +(land * light + (1 - land) * SEA).toFixed(3); }
  return Object.assign(out, { massEarth: +b.massEarth.toPrecision(4), radiusEarth: +b.radiusEarth.toPrecision(4), waterOceans: b.water, inventoryNow: true, volatilesPermille: Math.min(1e5, Math.round(b.air)) });
}
const posed = b => { const o = { ...(b.rise != null && { rise: +b.rise.toFixed(2) }), ...(b.craters != null && { cratering: +b.craters.toFixed(2) }), ...(b.fire != null && { volcanoes: +b.fire.toFixed(2) }), ...ROCKS[b.rock] }; return Object.keys(o).length ? o : null; };
function advance(q, t) { for (const p of q.planets) { p.f = turn(p.f + TAU * t / days(q, p)); for (const o of p.moons) o.f = turn(o.f + TAU * t / moonDays(p, o)); } return q; }
/// The mark of one body of a system: the same for the same planet or moon, here and by a link at a friend's. Its name, its number and where it stands on its
/// orbit are left out: they change by themselves (docs/journal.md). A moon is marked with the planet it goes round. null: no such body.
function key(q, id) {
  const p = q.planets.find(p => p.id === id || p.moons.some(o => o.id === id)); if (!p) return null; const o = p.id === id ? null : p.moons.find(o => o.id === id), sorted = b => rare(b, b === p ? 'planet' : 'moon').map(r => Object.keys(r).sort().map(k => [k, r[k]]));
  const mark = JSON.stringify([['m', 'k', 'r', 'age'].map(k => four(q.star[k])), ['m', 'r', 'a', 'e', 'water', 'air', 'ring', 'day', 'tilt'].map(k => four(p[k])), p.seed, sorted(p), ...(o ? [['r', 'a', 'water', 'air'].map(k => four(o[k])), o.seed, sorted(o)] : [])]);
  let a = 2166136261, b = 5381; for (let i = 0; i < mark.length; i++) { const c = mark.charCodeAt(i); a = Math.imul(a ^ c, 16777619); b = Math.imul(b, 33) + c | 0; } return (a >>> 0).toString(36) + (b >>> 0).toString(36);
}
const out = { VERSION, MOST, MOONS, YOUNGEST, LIMITS, OWN, ROCKS, GASES, posed, clean, encode, decode, pack, unpack, alike, key, STARTS, name, names, moons, random, climate, shrunk, days, moonDays, advance };
root.GenesisSystem = out; if (typeof module !== 'undefined') module.exports = out;
})(typeof self !== 'undefined' ? self : globalThis);
