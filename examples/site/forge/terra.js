// A people that has ships makes other bodies of its system fit for itself: not a second Earth, but the air, the warmth and the water its own body knows from home.
//
//   const plan = await GenesisTerra.plan(o)
//     o.ask(request)   the answer of the model (docs/exoplanet.md)      o.request   of the body as it is today, inventoryNow
//     o.body           {coldC, bestC, hotC, leastPa, bestPa, mostPa, leastO2Pa, bestO2Pa, mostO2Pa, leastG, mostG}: what they can live in, nation::Remaking of src/Nation.h, or GenesisTerra.body(home)
//     o.start, o.end   years: when they are able to begin, where the history ends        o.spare(year)   watts they can give to this one work; without it GenesisTerra.power
//   plan.verdict       whole: they live there under the open sky; partly: something is still missing at the end; roofs: only under roofs; alive: it suits them as it is
//   plan.why           keys of the reasons (WHY)        plan.needs   {airKg, oxygenKg, importKg, removeKg, mirrorM2, joules, leakYears}
//   plan.states        every STEP years: {year, pressurePa, o2, co2, light, melted, green, native, share: {...}}; keyframes also hold what the model says: surfaceC, stage, ocean
//   plan.at(year)      the numbers of any year, between keyframes in a straight line
//
// The climate of every keyframe is the model's. What the works cost follows from masses and energies; what nobody can know (ASSUMED) is said on the page.
'use strict';
(root => {
const YEAR = 3.156e7, STEP = 5, RE = 6.371e6, G0 = 9.80665, SUN = 1361, clamp = (x, a, b) => Math.max(a, Math.min(b, x)), smooth = (a, b, x) => { x = clamp((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); };
const ASSUMED = {
  share: .15,             // of the power of the people that goes into one such work, where their history does not tell
  importJ: 2.5e7,         // J/kg: ice and nitrogen from the outer bodies, 5 km/s at half efficiency
  splitJ: 3e7,            // J/kg of oxygen out of water, 15.9 MJ/kg at half efficiency
  bindJ: 5e6,             // J/kg to bind too thick an atmosphere into rock
  mirrorJ: 1e6,           // J/m2 of mirror or shade, ten grams a square metre
  fleet: 10,              // years in which the yards in space make twice as much mirror as before, from the first square kilometre on
  mirrorPower: .02,       // of the light of the mirrors that the works on the ground make use of
  groundCO2: 2000,        // Pa of carbon dioxide the ground and the caps give away when warmed: what is known of Mars (Jakosky & Edwards 2018, doi:10.1038/s41550-018-0529-6)
  meltW: 25,              // W/m2 of the light that goes into melting old ice
  spread: 45,             // years in which sown plants take e times more ground
  buried: .03             // kg of oxygen per square metre and year that a full cover of plants leaves in the air
};
const STAGES = ['none', 'subsurface', 'microbial', 'plants', 'animals'];
const val = (r, k) => r.derived[k] && r.derived[k].value !== undefined ? r.derived[k].value : null;
const told = r => ({ surfaceC: val(r, 'surfaceK') - 273.15, climate: r.verdict.climate, stage: r.verdict.stage, liquid: !!r.verdict.liquidWater, ocean: (val(r, 'oceanPermille') || 0) / 1000, flux: val(r, 'fluxEarth') });

/// Power of a people whose history gives none: some 2e13 W when the first ship leaves, 1.2 % more every year, never above a hundredth of the light its planet
/// gets, where the waste heat alone would warm it by most of a degree.
const power = (home, start) => { const cap = .01 * Math.PI * (home.radiusKm * 1000) ** 2 * SUN * home.fluxEarth; return y => y < start ? 0 : ASSUMED.share * Math.min(cap, 2e13 * Math.exp(.012 * (y - start))); };

/// What a people can live in, from the numbers of its planet, where its history does not tell.
const body = h => ({ coldC: h.surfaceC - 12, bestC: h.surfaceC, hotC: h.surfaceC + 12, leastPa: .6 * h.pressurePa, bestPa: h.pressurePa, mostPa: 3 * h.pressurePa, leastO2Pa: .7 * h.oxygenPa, bestO2Pa: h.oxygenPa, mostO2Pa: 2.5 * h.oxygenPa, leastG: 0, mostG: 1.6 * h.gravityG });

async function plan(o) {
  const A = ASSUMED, q0 = o.request, R = q0.radiusEarth * RE, g = q0.massEarth / q0.radiusEarth ** 2 * G0, area = 4 * Math.PI * R * R, heavy = area / g, now = await o.ask(q0), first = told(now), P0 = val(now, 'pressurePa') || 0, ppm = k => (val(now, k) || 0) / 1e6;
  const B = o.body, start = o.start, end = o.end, why = [];
  const co2Now = P0 * ppm('carbonDioxidePpm'), o2Now = P0 * (val(now, 'oxygenPermille') || 0) / 1000, sky = first.flux * SUN * Math.PI * R * R;
  const done = (verdict, more) => ({ verdict, why, needs: null, states: [], start, end, first, ...more });
  const okC = t => t > Math.max(B.coldC, 0) && t < B.hotC, okAir = (p, o2) => p > .97 * B.leastPa && p < B.mostPa && o2 > .97 * B.leastO2Pa && o2 < B.mostO2Pa;
  if (now.verdict.surface === 'envelope') { why.push('giant'); return done('never'); }
  if (okC(first.surfaceC) && first.liquid && okAir(P0, o2Now)) { why.push('suits'); return done('alive'); }

  // ---- can it hold what it is given? ----
  // The height in which air thins e times, against the radius: under some ten of them even still air streams away. Else the star strips it by its far ultraviolet, at most as fast as that light can lift it.
  const goalC = clamp(B.bestC, 4, 40), scale = 8.314 * (goalC + 273.15) / (.029 * g), deep = R / scale, goalO2 = Math.max(B.leastO2Pa, Math.min(B.bestO2Pa, 1.1 * B.leastO2Pa)), goalP = Math.max(B.leastPa, 1.4 * goalO2), leak = .15 * .0046 * first.flux * (4.57 / Math.max(q0.ageGyr || 4.57, .1)) ** 1.23 * Math.PI * R * R / (g * R) * YEAR;      // kg a year
  const leakYears = goalP * heavy / leak; if (deep < 10) { why.push('light'); return done('roofs', { needs: { leakYears: null, airKg: goalP * heavy } }); }
  if (leakYears < 1e5) why.push('leaks'); if (g / G0 < B.leastG) why.push('weak'); if (g / G0 > B.mostG) { why.push('heavy'); return done('never'); }

  // ---- what the air should be, and the light that then gives the warmth of home ----
  const co2Goal = Math.min(1000, .01 * goalP), wet = Math.max(q0.waterOceans || 0, 0), k = 1.238 * q0.massEarth / q0.radiusEarth ** 4, least = .01 / k, water = Math.max(wet, least), covers = w => 1 - Math.exp(-k * w);      // the share under water as src/Exoplanet.h has it; least: lakes on a hundredth of the ground
  // The model asks what a body keeps for billions of years and leaves a small one dry; over the few thousand years here its water stays, so the share under water is told outright.
  // Under five thousandths of a bar or so open water boils away: no seas are told there.
  const { volatilesPermille, hydrogenPpm, methanePpm, acidClouds, bondAlbedo, hazeAbsorbedShare, temperatureC, waterVapourPpm, ...rest } = q0, sun = val(now, 'starLuminositySun'), locked = !!val(now, 'locked'), dries = !((val(now, 'waterHeldOceans') || 0) > water);
  const asked = s => { const p = Math.max(s.pressurePa, 0), of = x => p > 0 ? 1e6 * clamp(x / p, 0, 1) : 0; return { ...rest, pressurePa: p, carbonDioxidePpm: of(s.co2), oxygenPpm: of(s.o2), waterOceans: s.water, starLuminositySun: sun * s.light, locked, ...(dries && p > 5000 && s.water > 0 && { oceanPermille: 1000 * covers(s.water) }) }; };
  const last = { pressurePa: goalP, o2: goalO2, co2: co2Goal, water }; let light = 1, best = null;
  { const say = async l => { const t = told(await o.ask(asked({ ...last, light: l }))), miss = Math.abs(t.surfaceC - goalC) + (t.liquid ? 0 : 100); if (!best || miss < best.miss) best = { l, t, miss }; return t; };
    // Too much light and the seas boil: the way up ends below that edge, where the model turns to `runaway` or `dry`.
    const high = t => t.climate === 'runaway' || t.climate === 'dry' || t.surfaceC > goalC, here = await say(1);
    if (Math.abs(here.surfaceC - goalC) > 2 || !here.liquid) { const up = !high(here); let a = up ? 1 : .05, b = up ? 40 : 1; for (let i = 0; i < 12; i++) { const m = Math.sqrt(a * b), t = await say(m); if (t.liquid && Math.abs(t.surfaceC - goalC) < 1) break; if (high(t)) b = m; else a = m; } } light = best.l; }
  const mirrorM2 = Math.abs(light - 1) * Math.PI * R * R; if (light > 1.05) why.push('mirrors'); else if (light < .95) why.push('shade');

  // ---- the bill ----
  const over = Math.max(0, P0 - goalP), own = P0 < goalP ? Math.min(A.groundCO2, goalP - P0) : 0, oxygenKg = Math.max(0, goalO2 - o2Now) * heavy, inert = Math.max(0, goalP - goalO2 - (P0 - co2Now - o2Now)) * heavy, oceanKg = 1.4e21;
  const waterKg = Math.max(0, water - wet) * oceanKg, importKg = inert + waterKg, removeKg = over * heavy, bill = { mirrors: mirrorM2 * A.mirrorJ, air: inert * A.importJ + removeKg * A.bindJ, water: waterKg * A.importJ, oxygen: oxygenKg * A.splitJ }, joules = Object.values(bill).reduce((a, b) => a + b, 0);
  if (inert > 0) why.push('imports'); if (waterKg > 0) why.push('water'); if (removeKg > 0) why.push('thick'); if (leakYears > 1e6) why.push('holds'); if ((q0.magneticPermille ?? val(now, 'magneticPermille') ?? 0) < 100) why.push('field');
  // ---- year by year ----
  const paid = { mirrors: 0, air: 0, water: 0, oxygen: 0 }, fleet0 = 1e6, part = k => bill[k] > 0 ? clamp(paid[k] / bill[k], 0, 1) : 1, iceKg = wet * oceanKg / area, states = [], life0 = STAGES.indexOf(first.stage) > 0; let melted = first.liquid ? 1 : 0, green = 0, native = 1, bloom = 0;
  for (let y = start; y <= end; y += STEP) {
    let work = 0; if (y > start) { work = (o.spare(y) + A.mirrorPower * Math.max(0, light - 1) * part('mirrors') * sky) * YEAR * STEP;
      // Light first, then air and water side by side; oxygen all the while once there is light to split water by.
      const order = [['mirrors', 1], ['water', .2], ['air', .4], ['oxygen', 1], ['water', 1], ['air', 1]]; for (const [k, most] of order) { const pay = Math.min(work * most, bill[k] - paid[k], k === 'mirrors' ? fleet0 * 2 ** ((y - start) / A.fleet) * A.mirrorJ - paid[k] : Infinity); if (pay > 0) { paid[k] += pay; work -= pay; } } }
    const m = part('mirrors'), air = part('air'), o2 = o2Now + (goalO2 - o2Now) * Math.min(1, part('oxygen') + bloom / Math.max(goalO2, 1)), warmGround = own * smooth(.2, .9, m), lit = 1 + (light - 1) * m;
    const others = P0 - co2Now - o2Now, co2 = Math.max(co2Goal, over ? co2Now + (co2Goal - co2Now) * air : (co2Now + warmGround) * (1 - .97 * part('oxygen'))) , inertNow = over ? others * (1 - air * clamp((others - (goalP - goalO2)) / Math.max(others, 1), 0, 1)) : others + inert / heavy * air;
    const s = { year: y, pressurePa: Math.max(0, co2 + o2 + inertNow), co2, o2: Math.max(0, o2), light: lit, water: wet + (water - wet) * part('water'), melted, green, native, share: { mirrors: m, air, water: part('water'), oxygen: part('oxygen') } }; if (y === start) { s.pressurePa = P0; s.co2 = co2Now; s.o2 = o2Now; }
    states.push(s);
    const at = clamp(m, 0, 1), mild = light >= 1 ? smooth(.75, 1, at) : smooth(.8, 1, at) * smooth(.8, 1, air); if (!first.liquid) melted = clamp(melted + mild * A.meltW * YEAR * STEP / (3.34e5 * Math.max(iceKg, 1000)), 0, 1);
    // Plants of home, sown as soon as there is water and a tenth of a bar.
    if (mild > .9 && melted > .03 && s.pressurePa > 1e4 && s.co2 > 5) { green = green || .002; green += green * (1 - green) * STEP / A.spread; } bloom += green * A.buried * STEP * g; if (s.o2 > 1000 && life0) native = Math.max(.1, native * Math.exp(-STEP / 220));
  }
  // ---- what the model says of the years where something changes ----
  const key = [0]; for (let i = 1; i < states.length; i++) { const a = states[key[key.length - 1]], b = states[i], move = Math.max(Math.abs(b.light - a.light) / Math.max(.02, Math.abs(light - 1)), Math.abs(b.pressurePa - a.pressurePa) / Math.max(goalP, P0), Math.abs(b.o2 - a.o2) / Math.max(goalO2, 1), Math.abs(b.melted - a.melted), Math.abs(b.green - a.green)); if (move > .125 || i === states.length - 1) key.push(i); }
  if (life0) why.push(STAGES.indexOf(first.stage) > 1 ? 'neighbours' : 'deep');
  await Promise.all(key.map(async i => { const s = states[i]; s.request = i ? asked(s) : q0; Object.assign(s, i ? told(await o.ask(s.request)) : first); s.key = true; s.iced = 1 - s.melted; }));
  const e = states[states.length - 1], open = okAir(e.pressurePa, e.o2) && okC(e.surfaceC) && e.liquid, breath = states.find(s => okAir(s.pressurePa, s.o2) && s.share.mirrors > .95 && s.melted > .05);
  if (!open) { const s = e.share; if (s.air < 1 || s.oxygen < 1 || s.water < 1 || s.mirrors < 1) why.push('time'); if (!okC(e.surfaceC)) why.push(e.surfaceC < goalC ? 'cold' : 'hot'); }
  const keys = key.map(i => states[i]), mix = (a, b, k) => a + (b - a) * k;
  return { verdict: open ? 'whole' : 'partly', why, first, start, end, goal: { ...last, surfaceC: best.t.surfaceC, light }, breath: open && breath ? breath.year : null, needs: { airKg: goalP * heavy, oxygenKg, importKg, removeKg, mirrorM2, joules, leakYears }, states, keys,
    at(year) { const i = clamp((year - start) / STEP, 0, states.length - 1), a = states[Math.floor(i)], b = states[Math.min(Math.floor(i) + 1, states.length - 1)], f = i - Math.floor(i), s = { ...a, year }; for (const k of ['pressurePa', 'co2', 'o2', 'light', 'water', 'melted', 'green', 'native']) s[k] = mix(a[k], b[k], f); let n = 0; while (n < keys.length - 2 && keys[n + 1].year <= year) n++; const p = keys[n], r = keys[n + 1] || p, h = clamp((year - p.year) / Math.max(r.year - p.year, 1), 0, 1); s.surfaceC = mix(p.surfaceC, r.surfaceC, h); const near = h < .5 ? p : r; s.climate = near.climate; s.stage = near.stage; s.liquid = near.liquid; s.ocean = mix(p.ocean, r.ocean, h); return s; } };
}
const out = { plan, power, body, ASSUMED, STEP }; root.GenesisTerra = out; if (typeof module === 'object') module.exports = out;
})(typeof self !== 'undefined' ? self : globalThis);
