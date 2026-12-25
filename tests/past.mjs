// The history of a planet put together on the site (docs/own-system.md): its moving plates (forge/drift.js) and the story of its ages (forge/past.js).
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { fileURLToPath } from 'node:url';
const at = p => fileURLToPath(new URL('../examples/' + p, import.meta.url)), need = createRequire(import.meta.url);
const D = need(at('site/forge/drift.js')), W = 1024, H = 512, z = new Float32Array(W * H), N = D.W * D.H;
// Two round continents and an island in a deep sea.
const lands = [[10, -60, 38], [-25, 80, 30], [55, 160, 9]].map(([la, lo, r]) => [la, lo, r].map(v => v * Math.PI / 180));
for (let y = 0, i = 0; y < H; y++) for (let x = 0; x < W; x++, i++) { const la = Math.PI * (.5 - (y + .5) / H), lo = ((x + .5) / W - .5) * 2 * Math.PI; z[i] = Math.max(-4000, ...lands.map(([a, o, r]) => 5000 * (1 - Math.acos(Math.min(1, Math.sin(la) * Math.sin(a) + Math.cos(la) * Math.cos(a) * Math.cos(lo - o))) / r))); }
const area = i => Math.sin(((i / D.W | 0) + .5) / D.H * Math.PI), share = high => { let s = 0, all = 0; for (let i = 0; i < N; i++) { all += area(i); if (high[i] > 0) s += area(i); } return s / all; };

const make = seed => D.make({ z, w: W, h: H, seed, now: 4, from: .1, to: 7 }), d = make(5), same = make(5), other = make(6);
assert(d.n >= 5 && d.n <= 15 && d.id.at.every(p => p === 255 || p < d.n)); assert.deepEqual(d.turns, same.turns); assert.notDeepEqual(d.turns, other.turns);
assert(d.ages[0] <= .11 && d.ages[d.ages.length - 1] === 7 && d.ages.every((t, i) => !i || t > d.ages[i - 1]));
for (const q of d.turns) for (let p = 0; p < d.n; p++) assert(Math.abs(Math.hypot(...q.slice(p * 4, p * 4 + 4)) - 1) < 1e-6);
// No plate runs: under four centimetres a year on a planet like the Earth.
for (let i = 1; i < d.ages.length; i++) for (let p = 0; p < d.n; p++) { let c = 0; for (let k = 0; k < 4; k++) c += d.turns[i][p * 4 + k] * d.turns[i - 1][p * 4 + k]; const km = 2 * Math.acos(Math.min(1, Math.abs(c))) * 6371; assert(km < 40 * 1000 * (d.ages[i] - d.ages[i - 1]) + 5, `plate ${p} at ${d.ages[i]}: ${km} km`); }
const today = d.world(4); { let bad = 0; for (let i = 0; i < N; i++) if (today.there[i] !== d.today[i] || d.today[i] > 0 && Math.abs(today.high[i] - d.today[i]) > 900) bad++; assert(bad < N * .002, `today is not today: ${bad}`); }
const dry = [.3, 1, 2, 3, 4, 5.5, 7].map(t => share(d.world(t).high)); assert(dry[0] < .1 * dry[4] && dry[1] < dry[2] && dry[2] < dry[4], dry.join()); assert(dry.slice(3).every(s => s > .55 * dry[4] && s < 1.5 * dry[4]), dry.join());
// Where one plate has gone under another both sheets show the ground of the upper one.
for (const t of [2, 5.5]) { const a = d.world(t); let under = 0; for (let i = 0; i < N; i++) { const p = a.plate[a.at[i]], q = d.id.at[(i / D.W | 0) * 2 * d.id.w + i % D.W * 2]; if (q < 255 && p < 255 && p !== q) { under++; assert.equal(a.there[i], a.high[a.at[i]]); } } assert(under, `${t}: no plate over another`); }
let moved = 0; { const a = d.world(5.5); for (let i = 0; i < N; i++) if (a.high[i] > 0 !== today.high[i] > 0) moved += area(i) / N; } assert(moved > .05, 'the continents stand');
assert.equal(D.make({ z: z.map(() => -4000), w: W, h: H, now: 4, from: 0, to: 5 }), null); assert.equal(D.make({ z: z.map(() => 100), w: W, h: H, now: 4, from: 0, to: 5 }), null);
const flat = (w, h, c) => ({ w, h, data: Uint8ClampedArray.from({ length: w * h * 4 }, (_, i) => c[i % 4]) }), maps = { life: flat(256, 128, [40, 80, 200, 255]), clouds: flat(256, 128, [90, 30, 0, 255]), ground: flat(256, 128, [17, 0, 0, 255]) };
{ const c = D.cell(today, maps), px = (x, y) => [...c.data.slice((y * c.w + x) * 4, (y * c.w + x) * 4 + 3)]; assert.deepEqual([c.w, c.h, c.data.length], [1536, 256, 1536 * 256 * 4]); assert.deepEqual(px(512 + 40, 90), [90, 30, 17]); const mid = Math.round((-60 / 360 + .5) * 512); assert.deepEqual(px(mid, 114), [40, 80, 200]); assert.equal(px(1024 + mid, 114)[0], D.code(d.today[114 * 512 + mid])); }
assert.equal(D.cell({ high: d.today, at: null }, maps).w, 1024);

// ---- the story, on a model of paper: seas to 6.2 billion years, oxygen from 3, animals from 3.8 ----
globalThis.window = globalThis; globalThis.matchMedia = () => ({ matches: false }); globalThis.T = Object.assign((s, o = {}) => s.replace(/\{(\w+)\}/g, (_, k) => o[k]), { num: (x, n = 0) => (+x).toFixed(n), onchange() {}, lang: 'ru' });
(0, eval)(readFileSync(at('atlas/time.js'), 'utf8')); const past = need(at('site/forge/past.js'));
const asked = [], reply = q => {
  asked.push(q); const t = q.atAgeGyr ?? q.ageGyr, hot = t > 6.2, stage = hot ? 'none' : t < .7 ? 'none' : t < 1.6 ? 'microbial' : t < 3.8 ? 'plants' : 'animals', v = value => ({ value });
  return { derived: { ageGyr: v(q.ageGyr), mainSequenceGyr: v(q.life), starMassSun: v(.9), semiMajorAU: v(.7), luminosityAtAgeSun: v(.4 + .03 * t), fluxEarth: v((.4 + .03 * t) / .49), surfaceK: v(hot ? 600 : 280 + 3 * t), pressurePa: v(1e5), carbonDioxidePpm: v(500), oxygenPermille: v(t < 3 ? .001 : 100), methanePpm: v(1), waterOceans: v(1), oceanPermille: v(hot ? 0 : 700), uvbEarthTop: v(.5), dayHours: v(24), locked: v(0) }, verdict: { surface: 'rocky', climate: hot ? 'runaway' : 'temperate', liquidWater: !hot, stage } };
};
const info = (t, wet = true) => ({ name: 'x', stage: t < 3.8 ? 'plants' : 'animals', plates: wet, sea: wet ? 'water' : 'none', surfaceC: 7 + 3 * t, pressurePa: 1e5, warmC: [-20, 30], overcast: !wet, cratered: false, shares: { ocean: wet ? .7 : 0, ice: .1, trees: t > 3 ? .1 : 0, cloud: .4 }, star: { temperatureK: 5400, radiusRad: .005, color: [1, 1, 1] }, air: { rayleighPermille: 1000, rayleighHeightM: 8000, miePermille: 900, mieHeightM: 1200, mieTint: [1000, 1000, 1000] }, ground: { soil: [.2, .2, .1], rock: [.2, .2, .2], sand: [.4, .3, .2] }, plants: { canopy: null, ground: null, aquatic: null }, make: { env: [1] } });
const tell = (more = {}, plates = true) => past({ id: 'my-p1', key: 'a', seed: 5, radiusKm: 6371, gravityG: 1, request: { ageGyr: 4, life: 11, oxygenPpm: 2e5, methanePpm: 2, ...more }, info: info(4), files: {}, high: { v: z, w: W, h: H }, ask: async q => reply(q), plates: async o => o && plates ? { n: d.n, id: d.id, ages: d.ages, turns: d.turns, asked: o } : null, paint: async o => ({ info: info(o.t, o.t < 6.2), pixels: o }) });
const s = await tell(), ev = Object.fromEntries(s.data.events.map(e => [e.id, e.t])); assert(asked.filter(q => q.atAgeGyr < 4).every(q => !('oxygenPpm' in q) && !('methanePpm' in q)) && asked.some(q => q.atAgeGyr > 4 && q.oxygenPpm));
assert(Math.abs(ev.microbes - .7) < .02 && Math.abs(ev.green - 3) < .02 && Math.abs(ev.beasts - 3.8) < .02 && Math.abs(ev.runaway - 6.2) < .02 && ev.giant === 11 && ev.rain > .05 && ev.rain < .2, JSON.stringify(ev)); assert(s.data.events.every(e => e.words === undefined && s.event(e.t).words[0]));
assert(s.data.frames.every((f, i, l) => !i || f.t > l[i - 1].t) && s.data.scale.every((r, i, l) => !i || r[0] > l[i - 1][0] && r[1] > l[i - 1][1])); for (let x = 0; x <= 1; x += .01) { const f = s.facts(s.t(x)); assert(f.title && Number.isFinite(s.at(s.t(x)).level) && Number.isFinite(s.x(s.t(x)))); }
{ const l = s.made.lives(), a = s.made.lives('animals'); assert(l.length === 1 && Math.abs(l[0][0] - .7) < .02 && Math.abs(l[0][1] - 6.2) < .02 && Math.abs(a[0][0] - 3.8) < .02, JSON.stringify([l, a])); }
assert(s.made.drift.asked.to > 6.1 && s.made.drift.asked.to < 6.3); assert(s.made.cells.filter(t => t < 6.2).every((t, i, l) => !i || t - l[i - 1] < .36)); assert(s.data.frames.filter(f => f.from === 'model').every(f => f.map >= 0 && s.made.cells[f.map] >= f.t - .5));
assert.equal(s.made.folk(2), null); assert.equal(s.made.folk(4), null); const now = s.made.cells.indexOf(4), late = s.made.cells.findIndex(t => t > 5.4); let painted = 0; s.made.onpaint(() => painted++); const [a, b] = await Promise.all([s.made.map(now), s.made.map(late)]);
assert(a.t === 4 && !('atAgeGyr' in a.request) && b.request.atAgeGyr === s.made.cells[late] && painted === 2 && await s.made.map(now) === a && s.made.done === 2); assert(s.made.folk(4).e === 0 && s.made.folk(4).numbers.seed === 5 && s.made.folk(5.5).e > 0 && s.made.folk(5.5).numbers.seed !== 5); assert.equal(s.made.folk(2), null);
s.made.ahead(); await new Promise(ok => setTimeout(ok, 50)); assert.equal(s.made.done, s.made.cells.length); assert.equal(s.at(6.6).wet, 0); assert(s.at(6.25).steam > .5 && s.at(8).steam === 0 && s.at(8).over === 1, 'the steam does not leave');
// A planet that is not set yet has no history to tell; a young one has a short one.
assert.equal(await tell({ temperatureC: 1250 }), null); const young = await tell({ ageGyr: .02 }); assert(young.nowGyr === .02 && young.data.bornGyr < .02 && young.data.frames.some(f => f.t === .02)); assert(young.data.scale.every((r, i, l) => !i || r[0] > l[i - 1][0]), JSON.stringify(young.data.scale));
console.log(`past: ${d.n} plates, ${s.data.frames.length} frames, ${s.made.cells.length} maps, land ${dry.map(v => (100 * v).toFixed(0)).join(' ')} %`);
