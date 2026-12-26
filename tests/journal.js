// The journal of finds (examples/site/journal.js) and the mark of a planet of one's own (GenesisSystem.key): who is found and who is not, what is written
// down, a browser without room. The page is a few elements, the store a list in memory: node tests/journal.js
'use strict';
const assert = require('assert'), fs = require('fs'), path = require('path'), vm = require('vm'), site = path.join(__dirname, '../examples/site/'), S = require(site + 'forge/system.js');

// ---- the mark: of the numbers of the planet, not of its name, its number in the list or where it is on its orbit --------------------------------------
async function marks() {
  const moon = (id, q) => ({ id, n: 'Мира', r: 1500, a: 4e5, f: 1, water: 0, air: 0, seed: 5, ...q }), make = q => S.clean({ v: 1, name: 'A', star: { m: 1, age: 4.5 }, planets: [{ id: 'p1', n: 'Арра', m: 1, r: 1, a: .7, seed: 3 }, { id: 'p2', n: 'Велора', m: 1.2, r: 1.05, a: 1.1, e: .02, f: 2, seed: 7, water: 1, air: 1000, moons: [moon('m1')], ...q }] }), one = make(), key = S.key(one, 'p2');
  assert(/^[a-z0-9]{6,}$/.test(key)); assert.equal(S.key(make({ n: 'Vega', f: 5 }), 'p2'), key, 'another name, further on its orbit'); assert.equal(S.key(one, 'p9'), null);
  for (const q of [{ m: 1.3 }, { water: .5 }, { seed: 8 }, { a: 1.2 }, { core: .6 }]) assert.notEqual(S.key(make(q), 'p2'), key, JSON.stringify(q));
  assert.notEqual(S.key(one, 'p1'), key); assert.notEqual(S.key(one, 'm1'), key); assert.notEqual(S.key(make({ moons: [moon('m1', { r: 1600 })] }), 'm1'), S.key(one, 'm1'));
  const far = await S.decode(await S.encode(make({ m: 1.23456, core: .512345 }))); assert.equal(S.key(far, far.planets[1].id), S.key(make({ m: 1.23456, core: .512345 }), 'p2'), "the same planet at a friend's");
}

// ---- the page -----------------------------------------------------------------------------------------------------------------------------------------
class Elem {
  constructor(tag) { Object.assign(this, { tag, dataset: {}, attr: {}, kids: [], on: {}, textContent: '', innerHTML: '', hidden: false, style: {}, className: '', parts: {} }); this.classList = { add() {}, remove() {}, toggle() {} }; }
  append(...l) { this.kids.push(...l); } insertBefore(e) { this.kids.push(e); } contains(e) { return e === this; } closest() { return null; } focus() {} setAttribute(k, v) { this.attr[k] = v; } addEventListener(n, f) { this.on[n] = f; }
  part(k) { return this.parts[k] = this.parts[k] || new Elem(k); } querySelector(q) { return this.part(q); } querySelectorAll() { return []; } get children() { return [this.part(0), this.part(1), this.part(2)]; } get lastChild() { return this.part('last'); }
  getContext() { return { drawImage() {}, getImageData: (x, y, w, h) => ({ data: Elem.light == null ? new Uint8Array(w * h * 4).map((_, i) => (i >> 2) % 48 < 6 ? 90 : 20) : new Uint8Array(w * h * 4).fill(Elem.light) }), putImageData() {} }; } toDataURL() { return 'data:image/jpeg;base64,AAAA'; }
}
/// store: 'ok', 'small' (no room for pictures), 'full' (no room at all), 'none' (the browser gives no store).
function page(store, disk = [], lands = [], given = {}) {
  const T = Object.assign((s, o = {}) => s.replace(/\{(\w+)\}/g, (_, k) => o[k]), { code: 'ru', onchange() {} }), on = {}, clock = { t: 0, tick: null }, made = [], top = new Elem('top'), sky = new Elem('sky'), bar = new Elem('bar'); Elem.light = 120;
  const later = (q, name) => { setImmediate(() => q[name] && q[name]()); return q; }, db = { transaction: () => { const t = { objectStore: name => ({ getAll: () => later({ result: (name === 'worlds' ? lands : disk).slice() }, 'onsuccess'), put: r => { if (name === 'worlds') { if (store === 'ok') { const i = lands.findIndex(o => o.key === r.key); lands.splice(i < 0 ? lands.length : i, 1, r); } return later(t, 'oncomplete'); } const no = store === 'full' || store === 'small' && r.pic; if (!no) disk.push(r); later(t, no ? 'onabort' : 'oncomplete'); } }) }; return t; } };
  const state = { frames: 0, flying: false, orbit: false, height: 5 }, fauna = { kinds: [{ file: 'gen:0', name: 'Рогач', line: 'Причина', tall: 2, length: 3, made: true }, { file: 'gen:1', name: 'Плавун', tall: 6, length: 3 }, { file: 'g', name: 'Сад', grove: [1, 2] }], list: [], near() { return this.list; } };
  const view = { state: () => ({ frames: state.frames++ }), under: null, near: () => [] }, scene = { view, canvas: { width: 960, height: 600 }, get flying() { return state.flying; }, state: () => state }, at = { world: { id: 'life-aera', set: 'life', kind: 'planet', title: 'Аэра' } };
  T.num = (x, d = 0) => String(+x.toFixed(d)).replace('.', ','); const all = [], box = { T, console, fetch: async () => ({ ok: true, json: async () => given }), performance: { now: () => clock.t }, setImmediate, document: { hidden: false, activeElement: null, createElement: t => { const e = new Elem(t); made.push(e); return e; }, querySelector: q => q === '#top' ? top : q === '#sky' ? sky : bar }, addEventListener: (n, f) => { (on[n] = on[n] || []).push(f); }, dispatchEvent() {}, CustomEvent: class {}, setInterval: f => { all.push(f); clock.tick = () => all.forEach(f => f()); }, setTimeout: () => 0, clearTimeout() {}, requestAnimationFrame: f => setImmediate(f),
    indexedDB: { open: () => { if (store === 'none') throw new Error('no'); return later({ result: db }, 'onsuccess'); } }, GENESIS_SCENE: 'new', GENESIS_HERDS: { at, herds: fauna }, GENESIS_EXPLORE: { flight: scene, worlds: [at.world], reading: false, go: async w => { box.went = w; } }, GenesisAddress: { look: () => ({}), write: id => id + '@1,2,3' } };
  box.window = box; vm.runInNewContext(fs.readFileSync(site + 'journal.js', 'utf8'), box); const rest = async () => { for (let i = 0; i < 60; i++) await new Promise(ok => setImmediate(ok)); };
  return { box, lands, state, fauna, view, at, sky, on, disk, made, rest, J: box.GENESIS_JOURNAL, sheet: () => made.find(e => e.className.startsWith('journal glass')), hand: () => on.pointerdown.forEach(f => f({ target: sky })), async wait(ms) { for (let i = 0; i < ms; i += 250) { clock.t += 250; clock.tick(); } await rest(); } };
}
const herd = (n, q) => ({ file: 'gen:' + n, name: n ? 'Плавун' : 'Рогач', distance: 12, x: .5, y: .4, ...q });

(async () => {
  await marks();
  let p = page('ok'); p.fauna.list = [herd(0)]; await p.wait(4000); assert.equal(p.J.finds.length, 0, 'a button brought the camera, no hand');
  p.hand(); await p.wait(1000); assert.equal(p.J.finds.length, 0, 'only a glance'); await p.wait(1500); assert.equal(p.J.finds.length, 1);
  const r = p.J.finds[0]; assert.deepEqual([r.name, r.why, r.from, r.total, r.way, r.home], ['Рогач', 'Причина', 'model', 2, 'life-aera@1,2,3', 'life-aera'], 'a grove is no animal'); assert(r.pic); await p.wait(9000); assert.equal(p.J.finds.length, 1, 'once');
  p.fauna.list = [herd(1, { distance: 400 })]; await p.wait(4000); assert.equal(p.J.finds.length, 1, 'too far'); p.fauna.list = [herd(1, { x: .97 })]; await p.wait(4000); assert.equal(p.J.finds.length, 1, 'at the edge');
  p.fauna.list = [herd(1)]; p.state.flying = true; await p.wait(4000); p.state.flying = false; await p.wait(4000); assert.equal(p.J.finds.length, 1, 'after a flight a hand is needed anew');
  p.hand(); Elem.light = 2; await p.wait(4000); assert.equal(p.J.finds.length, 1, 'nothing is seen in the dark'); Elem.light = 120; await p.wait(9000); assert.equal(p.J.finds.length, 2); assert.equal(p.J.finds[1].from, 'made');
  await p.J.show(); const s = p.sheet().part('last').innerHTML; assert(s.includes('Аэра') && s.includes('Животные: 2 из 2') && s.includes('Открыто видов: 2 из 3') && s.includes('выведено моделью') && !s.includes('Животные: 2 из 2,'), s);
  // Opened again the journal is as it was; a name from a stranger's link is only text.
  const again = page('ok', p.disk); await again.rest(); assert.equal(again.J.finds.length, 2); again.J.finds[0].title = again.J.finds[0].name = '<img src=x>'; again.J.finds[0].home = null; await again.J.show(); assert(!again.sheet().part('last').innerHTML.includes('<img src=x>'));
  again.sheet().on.click({ target: { closest: q => q === '[data-find]' ? { dataset: { find: r.key } } : null } }); assert.equal(again.box.went, 'life-aera@1,2,3');
  // The camera goes after one animal the visitor chose: no hand is needed.
  p = page('ok'); p.fauna.list = [herd(0, { distance: 80 })]; p.on['genesis:follow'].forEach(f => f({ detail: { file: 'gen:0' } })); await p.wait(3000); assert.equal(p.J.finds.length, 1);
  // Where the scene tells one animal from another, the one in the middle counts, not its herd.
  p = page('ok'); p.fauna.list = [herd(0)]; p.view.beastAt = () => null; p.hand(); await p.wait(3000); assert.equal(p.J.finds.length, 0); p.view.beastAt = () => ({ file: 'gen:1', distance: 20 }); await p.wait(3000); assert.equal(p.J.finds[0].name, 'Плавун');
  // In murky water a name is not enough: an even picture shows nobody.
  p = page('ok'); p.view.under = {}; p.view.near = () => [{ name: 'Блёстка', distance: 4, x: .5, y: .5, line: 'Причина' }]; p.hand(); await p.wait(4000); assert.equal(p.J.finds.length, 0); Elem.light = null; await p.wait(9000); assert.equal(p.J.finds.length, 1); assert.equal(p.J.finds[0].sort, 'sea'); Elem.light = 120;
  // How much is explored: what the scene has, what is given for worlds nobody has been to, places and groves too.
  const lands = [], given = { 'life-aera': { beast: 2, plant: 1 }, 'life-nox': { beast: 5, sea: 40, plant: 2, place: 3 } }; p = page('ok', [], lands, given); p.box.GENESIS_EXPLORE.worlds.push({ id: 'life-nox', set: 'life', kind: 'planet', title: 'Нокс' }, { id: 'moon', set: 'solar', kind: 'moon', title: 'Луна', radiusKm: 1737, highlights: [{ title: 'Тихо', lat: -43, lon: -11, distanceKm: 300 }, { title: 'Пик', lat: 1, lon: 2, maybe: true }] }, { id: 'cat', set: 'far', kind: 'planet', cat: {}, title: 'Дальняя' });
  await p.J.show(); const said = () => p.sheet().part('last').innerHTML; assert(said().includes('Исследовано 0 %') && said().includes('Открыто видов: 0 из 50') && said().includes('Места: 0 из 4') && said().includes('в счёте: 3') && said().includes('data-go="life-nox"') && !said().includes('Дальняя'), said());
  assert.equal((await (async () => { const q = page('ok', [], [], { ...given, 'film-x': { beast: 3 } }); await q.J.show(); return q; })()).sheet().part('last').innerHTML.includes('0 из 53'), true, 'a tab nobody has opened yet counts');
  p.sheet().hidden = true; p.fauna.kinds[2].tall = 18; p.fauna.list = [{ file: 'g', name: 'Сад', distance: 60, x: -5, y: -4 }]; p.hand(); await p.wait(3000); assert.equal(p.J.finds.length, 0, 'behind the back'); p.fauna.list[0].distance = 30; p.hand(); await p.wait(3000); assert.equal(p.J.finds[0].sort, 'plant'); await p.J.show(); assert(said().includes('Открыто видов: 1 из 3') && said().includes('Исследовано 33 %') && said().includes('Исследовано 1,8 %'), said()); assert.equal(lands.length, 1);
  // The scene makes the animals of a planet some time after it stands; the young and the old of one kind are one.
  p.sheet().hidden = true; p.fauna.list = []; p.fauna.kinds.push({ file: 'gen:7', name: 'Старший', one: 2, made: true }, { file: 'gen:8', name: 'Дитя', one: 2, made: true }, { file: 'gen:9', name: 'Третий', made: true }); p.fauna.sea = { kinds: [{ name: 'Блёстка' }] }; p.on['genesis:kinds'].forEach(f => f({ detail: { body: 'life-aera' } })); await p.wait(500); assert.deepEqual({ ...lands[0].n }, { beast: 4, sea: 1, plant: 1, place: 0 });
  p.fauna.kinds.length = 3; p.on['genesis:leave'].forEach(f => f({})); await p.wait(500); assert.equal(lands[0].n.beast, 4, 'come again: they are not made yet'); p.on['genesis:kinds'].forEach(f => f({ detail: { body: 'life-aera' } })); await p.wait(500); assert.equal(lands[0].n.beast, 2, 'the numbers of today');
  // A place: by the hand, in the middle, no farther than its button shows it.
  p.at.world = p.box.GENESIS_EXPLORE.worlds.find(w => w.id === 'moon'); p.box.GENESIS_HERDS.herds = null; let from = { lat: -43, lon: -11, distance: 900e3, radius: 1737e3 }; p.box.GenesisAddress.look = () => from; await p.wait(3000); assert.equal(p.J.finds.length, 1, 'too far');
  from = { lat: -20, lon: -11, distance: 200e3, radius: 1737e3 }; p.hand(); await p.wait(3000); assert.equal(p.J.finds.length, 1, 'beside it'); from = { lat: -42, lon: -10, distance: 200e3, radius: 1737e3 }; await p.wait(3000); assert.equal(p.J.finds.length, 2); assert.deepEqual([p.J.finds[1].name, p.J.finds[1].sort, p.J.finds[1].from, p.J.finds[1].total], ['Тихо', 'place', 'real', 1]);
  // The reason is told by why.js where it is there, from what was written down.
  p = page('ok'); p.box.GenesisWhy = { of: k => ({ why: [{ text: 'Рост ' + k.tall }] }) }; p.fauna.list = [herd(0)]; p.hand(); await p.wait(3000); await p.J.show(); assert(p.sheet().part('last').innerHTML.includes('Рост 2'));
  // No room: first without the picture, then for this visit only, and never an error.
  for (const [store, kept, said] of [['small', 1, false], ['full', 0, true], ['none', 0, true]]) { p = page(store); p.fauna.list = [herd(0)]; p.hand(); await p.wait(3000); assert.equal(p.J.finds.length, 1, store); assert.equal(p.disk.length, kept, store); if (kept) assert.equal(p.disk[0].pic, null); await p.J.show(); assert.equal(p.sheet().part('last').innerHTML.includes('кончилось место'), said, store); }
  const text = fs.readFileSync(site + 'journal.js', 'utf8'), keys = new Set([...text.matchAll(/T\('((?:[^'\\]|\\.)*)'/g)].map(m => m[1]).concat([...text.matchAll(/(?:real|latin|known|model|made|film|beast|sea|plant|place):'([^']+)'/g)].map(m => m[1]), text.match(/T\(full\?'([^']+)':'([^']+)'/).slice(1))); assert(keys.size > 18, keys.size);
  for (const f of fs.readdirSync(site + '../atlas/lang')) { const w = {}; vm.runInNewContext(fs.readFileSync(site + '../atlas/lang/' + f, 'utf8'), { GENESIS_LANG: q => Object.assign(w, q), window: {} }); for (const k of keys) assert(w[k], f + ': ' + k); }
  console.log('journal: found by the hand and the eye, kept with and without room, the same planet by a link');
})().catch(e => { console.error(e); process.exit(1); });
