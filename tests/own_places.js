// The places of a planet of «Собрать свою систему»: which kinds its nature has and where (forge/places.js), their buttons (examples/site/grottos.js) and words: node tests/own_places.js
'use strict';
const assert = require('assert'), fs = require('fs'), path = require('path'), vm = require('vm'), site = path.join(__dirname, '../examples/site/'), G = require(site + 'forge/places.js');
// A ball of two continents with mountains and a sea between them.
const w = 256, h = 128, z = new Float64Array(w * h), land = (lat, lon) => 900 * Math.cos(2 * lon) + 700 * Math.sin(9 * lon + 3 * lat) * Math.cos(5 * lat) - 200; for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) z[y * w + x] = land((.5 - (y + .5) / h) * Math.PI, ((x + .5) / w * 2 - 1) * Math.PI);
const info = q => ({ rocky: true, seed: 5, stage: 'animals', sea: 'water', surfaceC: 15, rainMm: 800, gravityG: 1, plants: { canopy: null, ground: null, aquatic: null }, ground: { kind: 'rock', soil: [.2, .1, .05], rock: [.1, .1, .1] }, ...q }), kinds = (q, ice) => G.of(info(q), z, w, ice).map(g => g.kind).join(), polar = lat => Math.abs(lat) > 65 ? 1 : 0;
assert.equal(kinds({}, polar), 'glow,deep,ice,crystal'); assert.equal(kinds({ stage: 'none', sea: 'none', surfaceC: 110, rainMm: 0 }), 'crystal'); assert.equal(kinds({ stage: 'none', sea: 'ice', surfaceC: -70 }), 'ice,crystal'); assert.equal(kinds({ stage: 'none' }, polar), 'deep,ice,crystal', 'nothing shines without life'); assert.equal(kinds({}, () => 0), 'glow,deep,crystal', 'no ice, no grotto in it'); assert.equal(kinds({ rocky: false }), '');
const many = new Set();
for (let seed = 1; seed <= 40; seed++) {
  const list = G.of(info({ seed }), z, w, polar); assert.deepEqual(list, G.of(info({ seed }), z, w, polar), 'the same planet, the same places'); many.add(list.map(g => g.lat).join());
  for (const g of list) { const here = z[Math.floor((90 - g.lat) / 180 * h) * w + Math.floor((g.lon + 180) / 360 * w)]; assert.equal(here <= 0, g.kind === 'deep', `${g.kind} stands where it can`); assert(g.kind !== 'ice' || polar(g.lat)); assert(Number.isInteger(g.seed) && g.seed >= 0 && g.seed < 2 ** 24 && Number.isFinite(g.turn)); }
}
assert(many.size > 36, 'planets differ');

class Elem {
  constructor(tag) { Object.assign(this, { tag, dataset: {}, attr: {}, kids: [], on: {}, textContent: '', hidden: false, style: {} }); this.classList = { remove() {} }; }
  append(...l) { for (const e of l) { e.parent = this; this.kids.push(e); } } prepend(...l) { for (const e of l) e.parent = this; this.kids.unshift(...l); } remove() { this.parent.kids = this.parent.kids.filter(e => e !== this); }
  setAttribute(k, v) { this.attr[k] = String(v); } getAttribute(k) { return this.attr[k] ?? null; } addEventListener(n, f) { this.on[n] = f; }
  is(q) { return q.split(',').some(p => p === 'p' ? this.tag === 'p' : p.startsWith('div') ? this.tag === 'div' : p === '[data-den]' ? 'den' in this.dataset : p === '[data-den-out]' && 'denOut' in this.dataset); }
  querySelectorAll(q) { return this.kids.flatMap(e => [...e.is(q) ? [e] : [], ...e.querySelectorAll(q)]); } querySelector(q) { return this.querySelectorAll(q)[0] || null; }
}
const on = {}, late = [], T = Object.assign(s => s, { code: 'ru' }), box = { T, document: { createElement: t => new Elem(t) }, addEventListener: (n, f) => { on[n] = f; }, setTimeout: f => late.push(f), clearTimeout() {} }; box.window = box; vm.runInNewContext(fs.readFileSync(site + 'grottos.js', 'utf8'), box);
const again = () => { for (const f of late.splice(0)) f(); }, asked = [], suns = [], view = { grottos: [], grotting: null, state: () => ({ body: 'my-p1' }), grotto: (...q) => asked.push(q), sunOver: (...q) => suns.push(q) }, spots = new Elem('div'), said = new Elem('p'), row = () => spots.querySelectorAll('[data-den]'); spots.append(said);
on['genesis:land']({ detail: { world: { id: 'my-p1', set: 'mine' }, view: { view }, spots } }); assert.equal(row().length, 0); view.grottos = [{ kind: 'glow', lat: 40, lon: 10 }, { kind: 'deep', lat: 1, lon: 2 }]; again(); assert.equal(row().map(b => b.textContent).join(), 'Светящаяся пещера,Подводный зал'); const out = spots.querySelector('[data-den-out]'); assert(out.hidden);
row()[1].on.click(); assert.deepEqual([...asked[0]], [1, 'hall']); assert.deepEqual([...suns[0]], [1, -28]); assert(said.textContent.startsWith('Затопленный зал')); view.grotting = { which: 1, stop: 'hall' }; again(); assert(!out.hidden); assert.equal(row()[1].attr['aria-pressed'], 'true'); row()[1].on.click(); assert.equal(asked[1][1], undefined, 'on through the same place'); assert.equal(suns.length, 1); out.on.click(); assert.equal(asked[2][1], 'out');
view.grotting = null; spots.kids = [said]; again(); assert.equal(row().length, 2, 'the page wrote its places over them'); view.grottos = []; again(); assert.equal(row().length, 0, 'another age has none'); on['genesis:leave'](); assert.equal(suns.at(-1)[0], null); assert.equal(said.textContent, '');
const words = [...fs.readFileSync(site + 'grottos.js', 'utf8').matchAll(/'([^'\n]*[А-Яа-я][^'\n]*)'/g)].map(m => m[1]); assert(words.length > 9); for (const f of fs.readdirSync(site + '../atlas/lang')) { const l = {}; vm.runInNewContext(fs.readFileSync(site + '../atlas/lang/' + f, 'utf8'), { GENESIS_LANG: q => Object.assign(l, q), window: {} }); for (const s of words) assert(l[s], f + ': ' + s); }
console.log('own places: where nature lets them, a button for each, words in every language');
