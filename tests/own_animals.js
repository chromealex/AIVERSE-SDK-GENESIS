// The animals of a planet of «Собрать свою систему» by name (examples/site/wildlife.js): a button for every kind under the picture, a press leads the
// camera to its herd. The page is a few elements that only remember what they are told: node tests/own_animals.js
'use strict';
const assert = require('assert'), fs = require('fs'), path = require('path'), vm = require('vm'), site = path.join(__dirname, '../examples/site/');
class Elem {
  constructor(tag) { Object.assign(this, { tag, dataset: {}, attr: {}, kids: [], on: {}, parentNode: null, textContent: '', hidden: false, disabled: false, style: {} }); const c = new Set(); this.classList = { toggle: (n, on) => on ? c.add(n) : c.delete(n), remove: n => c.delete(n), contains: n => c.has(n) }; }
  put(l, first) { for (const e of l) { e.remove(); e.parentNode = this; } first ? this.kids.unshift(...l) : this.kids.push(...l); } append(...l) { this.put(l); } prepend(...l) { this.put(l, true); }
  remove() { if (this.parentNode) this.parentNode.kids = this.parentNode.kids.filter(e => e !== this); this.parentNode = null; } after(e) { e.remove(); e.parentNode = this.parentNode; const k = this.parentNode.kids; k.splice(k.indexOf(this) + 1, 0, e); }
  get firstChild() { return this.kids[0]; } get lastChild() { return this.kids.at(-1); } setAttribute(k, v) { this.attr[k] = String(v); } addEventListener(n, f) { this.on[n] = f; }
  is(q) { return q.split(',').some(p => p === 'p' ? this.tag === 'p' : p === 'p.past' ? this.tag === 'p' && this.classList.contains('past') : p.startsWith('div') ? this.tag === 'div' : p === '[aria-pressed]' ? 'aria-pressed' in this.attr : this.dataset[p.slice(6, -1).replace(/-(\w)/g, (_, c) => c.toUpperCase())] !== undefined); }
  querySelectorAll(q) { return this.kids.flatMap(e => [...e.is(q) ? [e] : [], ...e.querySelectorAll(q)]); } querySelector(q) { return this.querySelectorAll(q)[0] || null; }
}
const T = Object.assign((s, o = {}) => s.replace(/\{(\w+)\}/g, (_, k) => o[k]), { code: 'ru' }), on = {}, late = [];
const box = { T, console, document: { createElement: t => new Elem(t), hidden: false }, addEventListener: (n, f) => { on[n] = f; }, setTimeout: f => { late.push(f); return 1; }, requestAnimationFrame: f => { late.push(f); return 1; } };
box.window = box; vm.runInNewContext(fs.readFileSync(site + 'wildlife.js', 'utf8'), box);
const again = () => { for (const f of late.splice(0)) f(); }, kind = (n, q) => ({ file: 'gen:my-p1:' + n, body: 'gen:my-p1:' + n, name: 'Вид ' + n, line: 'Строка', made: true, ...q });
(async () => {
  const flown = [], asked = [], fauna = { kinds: [], has() { return this.kinds.length > 0; }, near: () => [], read: async () => {}, find: f => new Promise(ok => asked.push({ f, ok })) }, view = { fauna, orbit: true, altitude: 1e6, go: q => flown.push(q) };
  const spots = new Elem('div'), sky = new Elem('div'), said = new Elem('p'), land = world => on['genesis:land']({ detail: { world, view, spots, sky } }), row = () => spots.querySelectorAll('[data-folk],[data-folks-more],[data-shoal],[data-herds]'), names = () => row().map(b => b.textContent).join('|'); spots.append(said);
  land({ id: 'my-p1', set: 'mine' }); assert.equal(names(), '', 'nobody lives there');
  fauna.kinds = [kind(0), kind(1), kind(2), kind(3, { grove: true })]; again(); assert.equal(names(), 'Вид 0|Вид 1|Вид 2', 'they come with the ground, a grove is no animal'); assert(!spots.hidden);
  fauna.kinds = Array.from({ length: 9 }, (_, i) => kind(i)); fauna.sea = { kinds: [{ name: 'Кит' }] }; again(); assert.equal(names(), 'Вид 0|Вид 1|Вид 2|Вид 3|Вид 4|Вид 5|Ещё 3|К морским животным', 'the planet was changed');
  row()[6].on.click(); assert.equal(row().length, 11); assert.equal(row()[9].textContent, 'Свернуть'); row()[9].on.click(); assert.equal(row().length, 8);
  const old = row()[0]; again(); assert.equal(row()[0], old, 'the same kinds: the same buttons, a finger may be on one');
  spots.kids = [said]; again(); assert.equal(row().length, 8, 'the page wrote its places over them');
  // Two presses one after another: only the newer one leads the camera, and the older says nothing.
  const press = i => row()[i].on.click({ currentTarget: row()[i] }), a = press(1), b = press(2); assert.equal(said.textContent, 'Ищу животных…'); asked[0].ok(null); await a; assert.equal(said.textContent, 'Ищу животных…'); assert.equal(flown.length, 0);
  asked[1].ok({ file: 'gen:my-p1:2', lat: 1, lon: 2, distance: 30, tilt: 80, heading: 0 }); await b; assert.equal(asked[1].f, 'gen:my-p1:2'); assert.equal(flown[0].lat, 1); assert(said.textContent.startsWith('Вид 2.')); assert.deepEqual(row().slice(0, 7).map(x => x.attr['aria-pressed'] === 'true'), [0, 0, 1, 0, 0, 0, 0].map(Boolean)); assert(!row()[2].disabled);
  const c = press(0); asked[2].ok(null); await c; assert(said.textContent.startsWith('Никого не нашлось')); assert.equal(flown.length, 1);
  const d = press(0); on['genesis:leave'](); asked[3].ok({ file: 'gen:my-p1:0', lat: 5, lon: 5, distance: 9, tilt: 80, heading: 0 }); await d; assert.equal(flown.length, 1, 'the planet was left meanwhile');
  fauna.kinds = []; delete fauna.sea; land({ id: 'my-p1', set: 'mine' }); assert.equal(names(), '', 'nobody any more');
  // Another world keeps its one button.
  spots.kids = [said]; fauna.kinds = [kind(0)]; land({ id: 'far', set: 'far' }); assert.equal(names(), 'К животным');
  for (const f of fs.readdirSync(site + '../atlas/lang')) { const w = {}; vm.runInNewContext(fs.readFileSync(site + '../atlas/lang/' + f, 'utf8'), { GENESIS_LANG: q => Object.assign(w, q), window: {} }); for (const s of ['Ищу животных…', 'Ещё {n}', 'Свернуть', 'К морским животным']) assert(w[s], f + ': ' + s); }
  console.log('own animals: a button for every kind, the newest press leads the camera');
})().catch(e => { console.error(e); process.exit(1); });
