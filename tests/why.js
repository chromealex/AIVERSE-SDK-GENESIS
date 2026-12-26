// Why an animal is so (examples/site/why.js) and the camera that goes along with it (follow.js): node tests/why.js
'use strict';
const assert = require('assert'), fs = require('fs'), path = require('path'), vm = require('vm'), site = path.join(__dirname, '../examples/site/'), read = f => fs.readFileSync(site + f, 'utf8');
const said = new Set(), T = Object.assign((s, o = {}) => { said.add(s); return s.replace(/\{(\w+)\}/g, (_, k) => o[k]); }, { num: (x, d = 0) => String(+(+x).toFixed(d)), onchange: () => {} });
const box = { T, console }; box.window = box; vm.runInNewContext(read('why.js'), box); const W = box.GenesisWhy, topics = w => w.why.map(q => q.topic).join();
const made = (body, q) => ({ file: 'gen:x:1', name: 'Степняк', line: 'Пасётся стадами там, где больше корма.', made: true, massKg: 320, length: 2, tall: 1.6, body: { plan: 'walker', cover: 'fur', g: 1, air: 1.2, star: 5772, o2: .21, legs: 2, eyes: 2, ...body }, ...q });

// Real ones of today: all of them, all known from observation.
const table = JSON.parse(read('../world/fauna.json')), earth = table.planets.earth.kinds; for (const k of earth) { const w = W.of(k.file, earth); assert(w.why.length >= 2, k.file); assert(w.why.every(q => q.from === 'known' && q.text)); assert.equal(w.latin, k.latin); }
// Those of the past: what was found and what is guessed stay apart.
for (const k of JSON.parse(read('../world/bygone.json')).kinds) { const w = W.of(k); assert.equal(w.why[0].from, 'found', k.file); assert(!k.guess || w.why[1].from === 'guess'); assert(/^[^а-я].*[.!?]$/.test(w.why[0].text), w.why[0].text); }
// Made by the model: only what its numbers did, and with the right sign.
let w = W.of(made({})); assert.equal(topics(w), 'Главное,Вес,Цвет', 'an Earth like ours bends nothing'); assert(w.why.every(q => q.from === 'model'));
w = W.of(made({ g: 2.2, legs: 4, horns: .3, marks: 1 }, { line: 'Тяжесть велика, поэтому тело низкое, а ноги толстые.' })); assert.equal(topics(w), 'Ноги,Тело,Опора,Вес,Цвет,Случай', 'numbers take the place of the general line'); assert(/на 28 % короче и на 22 % толще/.test(w.why[0].text), w.why[0].text); assert.equal(w.why.at(-1).from, 'made'); assert(/узор, рога и гребни\./.test(w.why.at(-1).text));
w = W.of(made({ g: .5, legs: 3 })); assert(/на 34 % длиннее и на 16 % тоньше/.test(w.why[1].text), w.why[1].text); assert(/число ног/.test(w.why.at(-1).text), 'there the number of legs was drawn by lot'); assert(!/Опора/.test(topics(w)));
assert(/Холод/.test(topics(W.of(made({ cold: 1 }))))); assert(!/Холод/.test(topics(W.of(made({ cold: 1 }, { line: 'Живёт в холоде: короткие уши, шея и хвост берегут тепло.' })))), 'not said twice');
assert(/Поэтому шкура тёмная\./.test(JSON.stringify(W.of(made({ star: 3200 }))))); assert(/светлая/.test(JSON.stringify(W.of(made({ star: 6800 }))))); assert(!/Свет/.test(topics(W.of(made({ star: 5000 })))));
w = W.of(made({ plan: 'flyer', span: 3.4 }, { line: 'Летает стаей. Размер крыльев посчитан по весу тела и плотности атмосферы.', massKg: 4 })); assert.equal(w.why[0].topic, 'Крылья'); assert(/размах 3.4 м/.test(w.why[0].text)); assert(!/Ноги/.test(topics(w)));
assert(!/Ноги|Опора/.test(topics(W.of(made({ kin: 1, g: 1.5 })))), 'those like the dinosaurs have legs by rules of their own');
// What it notices the world with is told in numbers of two figures, and only of an organ it has.
w = W.of(made({ sees: 143.4, sharp: 36.2, echo: 2.13, eyes: 2 })); assert(/за 2.1 м даже в полной темноте/.test(JSON.stringify(w))); assert(/врага или корм за 140 м, в темноте за 36 м/.test(JSON.stringify(w)), JSON.stringify(w)); assert(!/Уши|Хобот|Голос/.test(topics(w)));
assert(/ниже того, что слышит человек/.test(JSON.stringify(W.of(made({ call: 13, called: 1289 }))))); assert(/около 440 Гц/.test(JSON.stringify(W.of(made({ call: 441, called: 236 }))))); assert(!/число глаз/.test(JSON.stringify(W.of(made({ sees: 40, sharp: 8, eyes: 4 }))))); assert(/Хобот/.test(topics(W.of(made({ trunk: 1 })))));
// Drawn by us, and those of a film: never called measured or worked out.
box.GENESIS_LIFE = { a: { beasts: [['nox.tripod', 'Тренога', 2, 'Ни переда, ни зада.']] } }; w = W.of({ file: 'nox.tripod', name: 'Тренога', length: 1, tall: 2 }); assert.equal(w.why.length, 1); assert.equal(w.why[0].from, 'made');
assert(W.of({ file: 'gen:film:0', name: 'Лютоконь', line: 'Шесть ног.', film: true, length: 4, tall: 4 }).why.every(q => q.from === 'film')); assert.equal(W.of('nobody', earth), null); for (const f of Object.keys(W.LABEL)) assert(W.label(f));

// The camera: a press starts it, Esc lets it go before the page hears the key, one that is gone leaves the panel, a step of one's own closes it.
(async () => {
  const on = {}, heard = [], calls = []; let now = null; class El { constructor() { this.dataset = {}; this.hidden = false; const c = new Set(); this.classList = { add: n => c.add(n), remove: n => c.delete(n), contains: n => c.has(n) }; } setAttribute() {} append() {} querySelectorAll() { return []; } remove() {} }
  const stage = new El(), panel = new El(), view = { beastAt: () => null, follow: id => { calls.push(id); if (id === 9) return false; now = id ? { id, body: 'earth', act: 'walk', count: 5, file: 'zebra', name: 'x' } : null; return true; }, get following() { return now; }, state: () => ({ body: 'earth', flying: false }) };
  const clock = { t: 0 }; Object.assign(box, { GenesisSheet: { esc: s => s, head: o => o.title + '|', acts: l => l.map(q => q.name).join() + '|', tiles: l => l.map(q => q.value).join() + '|', put: (p, html) => { p.html = html; p.hidden = false; } }, document: { createElement: () => panel, querySelector: q => /link/.test(q) ? {} : null, querySelectorAll: () => [] }, addEventListener: (n, f, first) => { on[n] = f; on.first = first; }, removeEventListener: () => {}, dispatchEvent: e => heard.push(e.detail), CustomEvent: class { constructor(n, o) { this.type = n; this.detail = o.detail; } }, matchMedia: () => ({ matches: false }), innerWidth: 1400, performance: { now: () => clock.t += 1000 }, setTimeout });
  vm.runInNewContext(read('beside.js'), box); vm.runInNewContext(read('follow.js'), box); const f = box.GenesisFollow({ closest: () => stage }, { view, kinds: () => earth, say: () => {} }), zebra = { id: 5, file: 'zebra', name: 'Бурчеллова зебра', body: 'earth', act: 'graze', count: 5 };
  assert.equal(await f.open({ ...zebra, id: 9 }), false); assert.equal(heard.length, 0, 'nobody to go along with');
  const soon = f.open(zebra); f.tick(); await soon;      // a picture may come before the words do
  assert(/Бурчеллова зебра\|/.test(panel.html) && /Слепни/.test(panel.html) && /Отпустить камеру/.test(panel.html)); assert(stage.classList.contains('crafts')); assert.deepEqual({ ...heard[0] }, { body: 'earth', file: 'zebra', id: 5, name: 'Бурчеллова зебра' });
  f.tick(); assert(f.shown); let kept = 0; const key = { key: 'Escape', target: {}, preventDefault() {}, stopImmediatePropagation() { kept++; } }; assert.equal(on.first, true); on.keydown(key); assert.equal(kept, 1); assert.equal(calls.at(-1), 0); assert(!f.shown && panel.hidden && heard.at(-1) === null); on.keydown(key); assert.equal(kept, 1, 'the next Esc is the page’s');
  await f.open(zebra); now = { id: 5, gone: true }; f.tick(); assert(/камера остановилась/.test(panel.html) && !panel.hidden && f.shown); assert.equal(heard.at(-1), null); now = null; f.tick(); assert(f.shown, 'the words stay'); on.keydown(key); assert(panel.hidden);
  // By how it gets about: without feet nobody walks or stands.
  for (const [q, word] of [[{ act: 'walk', gait: 'belly' }, 'ползёт'], [{ act: 'stand', gait: 'belly' }, 'лежит'], [{ act: 'walk', gait: 'feet' }, 'идёт'], [{ act: 'run', gait: 'wheel' }, 'быстро катится'], [{ act: 'glide', gait: 'gas' }, 'плывёт по воздуху'], [{ act: 'swim', gait: 'water', sea: true, line: 'Живой остров', long: 40, count: 1 }, 'плывёт']]) { await f.open({ ...zebra, ...q }); assert(panel.html.split(/[|,>]/).includes(word), word + ': ' + panel.html); if (q.sea) assert(/Живой остров\./.test(panel.html) && !/стад/.test(panel.html)); f.close(); }
  await f.open(zebra); const n = calls.length; now = null; f.tick(); assert(panel.hidden); assert.equal(calls.length, n, 'the camera has gone its own way, nothing is asked of it');
  // Every word has its place in every language.
  const words = [...(read('why.js') + read('follow.js')).replace(/(^|\s)\/\/.*$|^const SAID.*$|\/\^.*?\/\.test/gm, '').matchAll(/'([^'\\\n]*[А-Яа-яё][^'\\\n]*)'/g)].map(m => m[1]); assert(words.length > 100);
  for (const l of fs.readdirSync(site + '../atlas/lang')) { const d = {}; vm.runInNewContext(read('../atlas/lang/' + l), { GENESIS_LANG: q => Object.assign(d, q), window: {} }); for (const s of words) assert(d[s], l + ': ' + s); }
  console.log('why: reasons only where there are some, and Esc lets the camera go');
})().catch(e => { console.error(e); process.exit(1); });
