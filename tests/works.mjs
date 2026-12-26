// Worlds a people remakes (docs/terraforming.md): the plan (forge/terra.js), the story of the years for the scene and the patches of its maps (forge/remade.js). The model here is of paper.
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { fileURLToPath } from 'node:url';
const at = p => fileURLToPath(new URL('../examples/' + p, import.meta.url)), need = createRequire(import.meta.url), T = need(at('site/forge/terra.js'));

// Light and air warm; ice under 0 C, a runaway from 45 on.
const asked = [], ask = async q => {
  asked.push(q); const P = q.pressurePa, S = q.starLuminositySun ?? 1, flux = S / q.semiMajorAU ** 2, C = 279 * flux ** .25 * (1 + .03 * Math.log10(1 + P / 1000)) - 273.15, wet = q.waterOceans > 0 && P > 700, hot = C > 45, liquid = wet && C > 0 && !hot, v = value => ({ value });
  return { derived: { surfaceK: v(C + 273.15), pressurePa: v(P), carbonDioxidePpm: v(q.carbonDioxidePpm || 0), oxygenPermille: v((q.oxygenPpm || 0) / 1000), oceanPermille: v(liquid ? 300 : 0), fluxEarth: v(flux), starLuminositySun: v(S), waterHeldOceans: v(9), magneticPermille: v(0) }, verdict: { climate: hot ? 'runaway' : liquid ? 'temperate' : 'frozen', stage: 'none', liquidWater: liquid, surface: 'rock' } };
};
const folk = { coldC: 0, bestC: 15, hotC: 35, leastG: .2, mostG: 1.5, leastPa: 3e4, bestPa: 8e4, mostPa: 2.4e5, leastO2Pa: 1e4, bestO2Pa: 1.6e4, mostO2Pa: 3e4 }, power = T.power({ radiusKm: 6000, fluxEarth: 1 }, 100);
const cold = { ageGyr: 5, semiMajorAU: 1.5, massEarth: .11, radiusEarth: .53, waterOceans: .05, pressurePa: 600, carbonDioxidePpm: 950000, oxygenPpm: 0, starLuminositySun: 1 }, plan = (q = {}, o = {}) => T.plan({ ask, request: { ...cold, ...q }, body: folk, start: 100, end: 3000, spare: power, ...o });

const p = await plan(), states = p.states, last = states[states.length - 1]; assert.equal(p.verdict, 'whole', p.why.join()); assert(asked.length < 60, asked.length + ' questions');
assert(p.why.includes('mirrors') && p.goal.light > 1.2 && p.goal.climate !== 'runaway' && Math.abs(p.goal.surfaceC - 15) < 3); assert(p.breath > 150 && p.breath < 3000);
assert(states.every((s, i) => !i || s.light >= states[i - 1].light - 1e-9 && s.melted >= states[i - 1].melted && s.green >= states[i - 1].green && s.o2 >= states[i - 1].o2 - 1e-6)); assert(states.every(s => s.co2 + s.o2 <= s.pressurePa * 1.001 + 1));
assert(last.o2 > .97 * folk.leastO2Pa && last.pressurePa > .97 * folk.leastPa && last.green > .95); assert(states.find(s => s.green > 0).melted > .02, 'plants before water');
// Work follows energy: with a hundredth of the power it takes longer, with none nothing happens.
const poor = await plan({}, { spare: y => power(y) / 100 }), none = await plan({}, { spare: () => 0 }); assert(!poor.breath || poor.breath > p.breath); assert.equal(none.verdict, 'partly'); assert(none.states.every(s => s.light === 1 && s.o2 === 0)); assert(none.why.includes('time'));
// What it needs is what it holds: air by the weight of the body.
{ const area = 4 * Math.PI * (.53 * 6.371e6) ** 2, g = .11 / .53 ** 2 * 9.80665; assert(Math.abs(p.needs.airKg * g / area / p.goal.pressurePa - 1) < 1e-6); }
const small = await plan({ massEarth: .0002, radiusEarth: .1 }); assert.equal(small.verdict, 'roofs'); assert.deepEqual(small.why, ['light']); assert(!small.keys);
assert.equal((await plan({ massEarth: 9, radiusEarth: 1.7 })).verdict, 'never'); assert.equal((await plan({ semiMajorAU: .95, massEarth: 1, radiusEarth: 1, waterOceans: 1, pressurePa: 8e4, carbonDioxidePpm: 400, oxygenPpm: 2e5 })).verdict, 'alive');
const mid = p.at(1234); assert(mid.year === 1234 && Number.isFinite(mid.surfaceC) && mid.pressurePa > 0); assert.equal(p.at(-50).pressurePa, states[0].pressurePa); assert.equal(p.at(9999).green, last.green);

// ---- the story ----
globalThis.window = globalThis; globalThis.matchMedia = () => ({ matches: false }); globalThis.T = Object.assign((s, o = {}) => s.replace(/\{(\w+)\}/g, (_, k) => o[k]), { num: (x, n = 0) => (+x).toFixed(n), onchange() {}, lang: 'ru' }); (0, eval)(readFileSync(at('atlas/time.js'), 'utf8')); const R = need(at('site/forge/remade.js'));
const W = 1024, H = 512, z = Float32Array.from({ length: W * H }, (_, i) => 3000 * Math.sin((i % W) / W * 2 * Math.PI)), info = { name: 'x', stage: 'none', sea: 'none', surfaceC: -60, pressurePa: 600, warmC: [-90, -20], shares: { ocean: 0, ice: .1, trees: 0 }, star: { temperatureK: 5600, color: [1, 1, 1], radiusRad: .003 }, air: { rayleighPermille: 1, rayleighHeightM: 9e3, miePermille: 100, mieHeightM: 9e3, mieTint: [1000, 900, 800] }, ground: { soil: [.2, .1, .1], rock: [.1, .1, .1], sand: [.1, .1, .1] }, plants: {}, cratered: true };
const painted = [], tell = (more = {}) => R({ id: 'w', key: 'k', plan: p, request: cold, info, files: {}, high: { v: z, w: W, h: H }, seed: 7, radiusKm: 3390, gravityG: .39, leaf: { canopy: null, ground: [.2, .05, .03] }, folk: { seed: 1 }, paint: async q => { painted.push(q); return { info: { ...info, sea: 'water', shares: { ocean: .3, ice: .02, trees: .1 }, pressurePa: q.request.pressurePa, plants: { ground: { leafColor: [0, 1, 0] } } }, pixels: q }; }, ...more });
const s = tell(), f = s.data.frames; assert(f.length <= 8 && f.length > 3 && f.every((q, i) => !i || q.t > f[i - 1].t)); assert.equal(s.when(100), null); assert.equal(s.when(null), null); assert(s.when(1100) === 2 && s.when(99999) === s.when(3000));
s.made.ahead(); await Promise.all(s.made.cells.map((_, i) => s.made.map(i))); assert.equal(s.made.done, f.length); assert.equal(painted.length, f.length);
assert(f[0].sea === 'none' && f[f.length - 1].sea === 'water'); const seas = f.filter(q => q.sea === 'water'); assert(seas.every((q, i) => !i || q.level >= seas[i - 1].level), 'the sea falls while the ice melts'); assert.deepEqual(f[f.length - 1].herb, [.2, .05, .03]); assert.equal(f[f.length - 1].trees, 0);
for (let y = 100; y <= 3000; y += 50) { const t = s.when(y); if (t == null) continue; const q = s.at(t); assert(Number.isFinite(q.level) && q.air.every(Number.isFinite) && q.wet >= 0 && q.wet <= 1); } assert.equal(s.made.folk(s.when(150)), null); assert.equal(s.made.folk(s.when(3000)).e, 1); assert.equal(tell({ plan: { ...p, keys: undefined } }), null);

// ---- the patches ----
const cw = 512, w = 1024, h = 256, high = Float32Array.from({ length: cw * h }, (_, i) => i % cw < 150 ? -100 : 100), map = () => new Uint8ClampedArray(w * h * 4).map((_, i) => [100, 200, 0, 255][i % 4]), land = d => { let n = 0, on = 0; for (let y = 0; y < h; y++) for (let x = 150; x < cw; x++) { n++; if (d[(y * w + x) * 4 + 1] > 100) on++; } return on / n; };
let was = null; for (const green of [0, .2, .5, .8, 1]) { const d = R.cover(map(), w, h, high, { green, iced: 0, seed: 7 }); assert(Math.abs(land(d) - green) < .08, `sown ${green}: ${land(d)}`); if (was) for (let i = 1; i < d.length; i += 400) assert(d[i] >= was[i] - 1, 'a patch goes back'); was = d; assert.equal(d[(10 * w + 600) * 4], 100, 'the other panel is touched'); }
for (const green of [1, .7, .3]) { const d = R.cover(map(), w, h, high, { green, iced: 0, ice: 1, seed: 7, cut: true }); assert(Math.abs(land(d) - green) < .08, `left ${green}: ${land(d)}`); let bare = 0; for (let y = 0; y < h; y++) for (let x = 150; x < cw; x++) if (d[(y * w + cw + x) * 4 + 2] > 100) bare++; assert(Math.abs(bare / h / (cw - 150) - (1 - green)) < .08, 'cleared ground is bare'); }
assert.deepEqual(R.cover(map(), w, h, high, { green: .4, iced: .3, seed: 7 }), R.cover(map(), w, h, high, { green: .4, iced: .3, seed: 7 }));
{ const ice = map().map((v, i) => i % 4 === 2 ? 255 : v), d = R.cover(ice, w, h, high, { green: 1, iced: 0, ice: .5, seed: 7, cut: true }), row = y => d[(y * w + 300) * 4 + 2]; assert(row(128) < 5 && row(2) > 200, 'the last ice is at the poles'); }
// ---- a people on a planet put together on the page (works.js) ----
{
  const bus = new EventTarget(), box = new Map(), calls = []; let sys, held = null; const tick = () => new Promise(ok => setTimeout(ok, 5));
  const info = (seed, stage = 'animals') => ({ seed, stage, radiusKm: 6371, gravityG: 1, dayHours: 24, tiltDeg: 0, pressurePa: 1e5, make: { ageGyr: 4.6, oceans: 1, env: Array(14).fill(1) } }), told = { from: -9000, to: 3000, remakes: 300, steps: [{ year: -9000, mark: { woods: 1, soil: 1, kinds: 1, ice: 1, warmK: 0 } }], power: [[0, 1, 1]] };
  const make = (a, b) => ({ star: { kelvin: 5772, radiusSun: 1, massSun: 1 }, planets: [a, b].map((n, i) => ({ id: 'my-p' + i, au: 1 + i, radiusEarth: 1, moons: [], globe: { info: n, files: {} }, ...(n.stage === 'animals' && { animals: true, numbers: n }) })) }); sys = make(info(1), info(2, 'none'));
  const worlds = [{ id: 'my-star', set: 'mine', kind: 'star', system: () => sys }, { id: 'my-p0', set: 'mine', kind: 'planet', parent: null }, { id: 'my-p1', set: 'mine', kind: 'planet', parent: null }], [, one, two] = worlds;
  const view = { nation: (n, moons, signal) => new Promise((ok, no) => { calls.push(n.seed); signal.addEventListener('abort', () => no(new Error('over'))); if (n.seed === 9) held = signal; else ok(n.seed === 5 ? { no: 'never' } : told); }) };
  const page = { T: globalThis.T, GENESIS_V: '?v=1', GENESIS_EXPLORE: { worlds, at: 'my-p0', flight: { view } } }, cache = { keys: async () => [...box.keys()].map(url => ({ url })), delete: async q => box.delete(q.url), put: async (k, r) => { box.set(k, await r.text()); }, match: async k => box.has(k) ? new Response(box.get(k)) : undefined };
  new Function('window', 'matchMedia', 'navigator', 'addEventListener', 'dispatchEvent', 'caches', 'location', 'setTimeout', readFileSync(at('site/works.js'), 'utf8'))(page, () => ({ matches: false }), { hardwareConcurrency: 8 }, (n, f) => bus.addEventListener(n, f), e => bus.dispatchEvent(e), { open: async () => cache }, { origin: 'https://x' }, (f, ms) => setTimeout(f, Math.min(ms || 0, 1)));
  const W = page.GenesisWorks, stands = async () => { bus.dispatchEvent(new CustomEvent('genesis:stands', { detail: { world: one } })); for (let i = 0; i < 6; i++) await tick(); };
  await stands(); assert.equal(one.nation.remakes, 300); assert.equal(two.years, one, 'the neighbour has the years of the people'); assert.equal(W.people('my-p1').nation, undefined); assert.deepEqual(calls, [1]); assert.equal(box.size, 1);
  await stands(); assert.deepEqual(calls, [1], 'nothing changed, nothing counted');
  sys = make({ ...info(1), precipitation: { of: 'water' }, heatMw: 90 }, info(2, 'none')); await stands(); assert.deepEqual(calls, [1], 'the weather of the scene came later: the same planet'); assert(one.nation);
  sys = make(info(5), info(2, 'none')); await stands(); assert.equal(one.nation, undefined); assert.equal(two.years, undefined); assert.equal(W.people('my-p0').no, 'never');
  sys = make(info(1), info(2, 'none')); await stands(); assert.equal(one.nation.remakes, 300); assert.deepEqual(calls, [1, 5], 'the history kept in the browser is taken');
  sys = make(info(9), info(2, 'none')); await stands(); assert.deepEqual(W.people('my-p0'), {}); sys = make(info(7), info(2, 'none')); await stands(); assert(held.aborted, 'the work on a planet that is no more is stopped'); assert.equal(one.nation.remakes, 300); assert.deepEqual(calls, [1, 5, 9, 7]);
}
// ---- the people of an invented planet: this visitor's own where own.js says so, else the ready one ----
{
  const bus = new EventTarget(), box = new Map(), calls = [], tick = () => new Promise(ok => setTimeout(ok, 5)), told = from => ({ from, to: 3000, remakes: null, steps: [{ year: from, name: 'wander' }] });
  const body = (id, seed, more) => ({ id, radiusEarth: 1, moons: [], numbers: { seed, stage: 'animals', make: {}, ...more } }), sys = { star: { kelvin: 5000, radiusSun: 1, massSun: 1 }, planets: [{ ...body('life-a', 1), au: 1 }, { ...body('life-b', 2, { cast: 'film' }), au: 2 }] };
  const worlds = [{ id: 'life-star', set: 'life', kind: 'star', system: () => sys }, ...['life-a', 'life-b'].map(id => ({ id, set: 'life', kind: 'planet', parent: 'life-star' }))], [, one, two] = worlds; let book = 0;
  const page = { T: globalThis.T, GENESIS_V: '', GENESIS_EXPLORE: { worlds, at: 'life-a', flight: { view: { nation: async n => { calls.push(n.who); return told(n.who === 'ann' ? -7000 : -8000); } } } }, GenesisOwn: { numbers: n => n.cast ? n : { ...n, who: page.who, upright: true, strange: true } }, who: 'ann' };
  const cache = { keys: async () => [...box.keys()].map(url => ({ url })), delete: async q => box.delete(q.url), put: async (k, r) => { box.set(k, await r.text()); }, match: async k => box.has(k) ? new Response(box.get(k)) : undefined };
  const begin = async () => { delete one.nation; delete two.nation; new Function('window', 'matchMedia', 'navigator', 'addEventListener', 'dispatchEvent', 'caches', 'location', 'setTimeout', 'fetch', readFileSync(at('site/works.js'), 'utf8'))(page, () => ({ matches: false }), { hardwareConcurrency: 8 }, (n, f) => n === 'genesis:stands' && bus.addEventListener(n, f), e => bus.dispatchEvent(e), { open: async () => cache }, { origin: 'http://x' }, f => setTimeout(f, 0), async () => { ++book; return new Response(JSON.stringify({ 'life-a': told(-1), 'life-b': told(-2) })); });
    bus.dispatchEvent(new CustomEvent('genesis:stands', { detail: { world: one } })); for (let i = 0; i < 8; i++) await tick(); };
  await begin(); assert.equal(one.nation.from, -7000, 'the history of the ones who are seen there'); assert.equal(two.nation.from, -2, 'a planet of a film has the same people for all'); assert.deepEqual(calls, ['ann']); assert.equal(book, 1);
  await begin(); assert.equal(one.nation.from, -7000); assert.deepEqual(calls, ['ann'], 'at the next visit it is taken from the browser');
  page.who = 'bob'; await begin(); assert.equal(one.nation.from, -8000, 'another visitor, another history'); assert.equal(calls.at(-1), 'bob');
}
// ---- ice and gas planets of the invented systems: who lives under the ice or in the clouds, and no moons ----
{
  const bus = new EventTarget(), calls = [], tick = () => new Promise(ok => setTimeout(ok, 5)), told = abode => ({ from: -9000, to: 3000, abode, remakes: abode === 'land' ? 300 : null, steps: [{ year: -9000, name: 'wander', mark: { woods: 1, soil: 1, kinds: 1, ice: 1, warmK: 0 }, life: { ru: 'Первые' } }, { year: 500, name: 'leap', largest: 5000, mark: { woods: 1, soil: 1, kinds: 1, ice: 1, warmK: 0 }, life: { ru: 'Потом' } }] });
  const page = { T: globalThis.T, GENESIS_V: '', GENESIS_LOAD: async () => { page.GenesisGas = need(at('world/gas.js')); } }, ice = { stage: 'subsurface', surfaceC: -80, radiusKm: 4000, make: { ageGyr: 5, oceans: .1, env: Array(14).fill(1) } };
  const gas = { massEarth: 60, gravityG: .811, fluxEarth: .0942, teqK: 154.3, locked: false, hours: 11 }, planet = (id, au, more) => ({ id, au, radiusEarth: 1, moons: [], ...more });
  const sys = { star: { kelvin: 5000, radiusSun: 1, massSun: 1 }, planets: [planet('life-a', 1, { numbers: { seed: 1, stage: 'animals', make: { ageGyr: 5 } } }), planet('life-c', 2, { numbers: { seed: 3, ...ice }, moons: [{ id: 'life-c-m1', radiusKm: 900, numbers: { seed: 4, ...ice } }] }), planet('life-y', 2.5, { numbers: { seed: 5, ...ice } }), planet('life-d', 3, { radiusEarth: 8.6, gas }), planet('life-h', .05, { gas: { ...gas, breath: { bar: 1, kelvin: 288 } } })] };
  const worlds = [{ id: 'life-star', set: 'life', kind: 'star', system: () => sys }, ...sys.planets.flatMap(p => [p, ...p.moons]).map(p => ({ id: p.id, set: 'life', kind: 'planet', gassy: !!p.gas, parent: 'life-star' }))], w = id => worlds.find(q => q.id === id);
  page.GENESIS_EXPLORE = { worlds, at: 'life-a', flight: { view: { nation: async n => { calls.push(n); assert(n.who && n.upright && n.strange); const k = n.make.world && n.make.world.kind; return n.seed === 5 ? { no: 'never' } : told(k === 'giant' ? 'clouds' : k === 'shell' ? 'springs' : 'land'); } } } };
  new Function('window', 'location', 'localStorage', readFileSync(at('site/own.js'), 'utf8'))(page, { search: '?who=ann' }, {});
  new Function('window', 'matchMedia', 'navigator', 'addEventListener', 'dispatchEvent', 'caches', 'location', 'setTimeout', 'fetch', readFileSync(at('site/works.js'), 'utf8'))(page, () => ({ matches: false }), { hardwareConcurrency: 8 }, (n, f) => bus.addEventListener(n, f), e => bus.dispatchEvent(e), { open: async () => null }, { origin: 'http://x' }, f => setTimeout(f, 0), async () => new Response('{}'));
  bus.dispatchEvent(new CustomEvent('genesis:stands', { detail: { world: w('life-a') } })); for (let i = 0; i < 20; i++) await tick();
  assert.equal(w('life-a').nation.abode, 'land'); assert.equal(w('life-c').nation.abode, 'springs'); assert.equal(w('life-d').nation.abode, 'clouds'); assert(!w('life-h').nation, 'a gas planet with a city of its own keeps it');
  assert(!w('life-c-m1').nation && w('life-c-m1').years === w('life-a'), 'a moon has no people, and the neighbours can come'); assert.equal(w('life-c').years, undefined, 'nobody remakes a planet where others live'); assert.equal(w('life-y').years, w('life-a'), 'nor waits for a people that never was'); assert.equal(calls.length, 4);
  const giant = calls.find(n => n.make.world && n.make.world.kind === 'giant'); assert(giant.make.world.barK > 154 && giant.make.world.barK < 300 && giant.make.ageGyr === 5 && giant.make.env[2] === 0, 'its gas holds no oxygen'); assert(Math.abs(calls.find(n => n.seed === 3).make.world.waterKm - .272) < .01);
  const l = page.GenesisWorks.line(w('life-d'), 0); assert.equal(l.text, 'Первые', 'no towns yet'); assert.match(page.GenesisWorks.line(w('life-d'), 900).text, /^Потом Их города плывут/);
}
console.log(`works: ${asked.length} questions, breath in ${p.breath}, ${f.length} maps`);
