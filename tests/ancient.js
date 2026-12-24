// The buttons of the Earth's past animals (examples/site/ancient/ancient.js): one for every kind, with a portrait, and a moment at which that kind
// really lives somewhere. No browser: node tests/ancient.js
'use strict';
const assert = require('assert'), fs = require('fs'), path = require('path'), vm = require('vm'), site = path.join(__dirname, '../examples/site/'), list = JSON.parse(fs.readFileSync(path.join(__dirname, '../examples/world/bygone.json'), 'utf8'));
const T = Object.assign((s, o = {}) => s.replace(/\{(\w+)\}/g, (_, k) => o[k]), { num: x => String(x), code: 'ru' }), box = { GENESIS_SCENE: 'new', T, console, setTimeout: f => f(), document: { addEventListener() {} }, addEventListener() {}, dispatchEvent: () => box.told = true, CustomEvent: class {}, fetch: async () => ({ ok: true, json: async () => JSON.parse(JSON.stringify(list)) }) };
box.window = box; vm.runInNewContext(fs.readFileSync(site + 'ancient/ancient.js', 'utf8'), box);
(async () => {
  assert.equal(box.GENESIS_ANCIENT.card(), '', 'nothing before the list is here'); for (let i = 0; i < 9 && !box.told; i++) await new Promise(r => setImmediate(r)); const A = box.GENESIS_ANCIENT, html = A.card(); assert(A.ready);
  assert.equal(html.match(/<button/g).length, list.kinds.length);
  for (const k of list.kinds) {
    const id = k.id || k.file, file = site + `ancient/pictures/${k.file}.webp`; assert(html.includes(`data-ancient="${id}"`) && html.includes(k.name), id); assert(fs.statSync(file).size < 20000, k.file + ': portrait');
    const at = A.when(k, 0), lives = ma => k.sites.some(([, , , a = k.ma[0], b = k.ma[1]]) => ma <= a && ma >= b); assert(at <= k.ma[0] && at >= k.ma[1] && lives(at), id + ' at ' + at); assert.equal(A.when(k, at), at, id + ': the moment shown is kept');
  }
  assert.equal(A.when(list.kinds.find(k => k.file === 'tyrannosaurus'), 152), 67, 'from another age');
  for (const f of fs.readdirSync(site + '../atlas/lang')) { const d = {}; vm.runInNewContext(fs.readFileSync(site + '../atlas/lang/' + f, 'utf8'), { GENESIS_LANG: q => Object.assign(d, q), window: {} });
    for (const w of ['Динозавры', 'Динозавры и другие древние животные', '{a}–{b} млн лет назад', '{name}: возвращаем Землю на {n} млн лет назад…', 'Не удалось найти это место. Попробуйте ещё раз.', 'Ещё {n}', 'Свернуть', '{x} м', ...list.kinds.map(k => k.name)]) assert(d[w], f + ': ' + w); }
  console.log('ancient: ' + list.kinds.length + ' buttons');
})().catch(e => { console.error(e); process.exit(1); });
