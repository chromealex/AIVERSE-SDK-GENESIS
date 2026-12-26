// What a thing of the scene is (examples/site/things.js) and its size beside a person (beside.js): node tests/things.js
'use strict';
const assert = require('assert'), fs = require('fs'), path = require('path'), vm = require('vm'), site = path.join(__dirname, '../examples/site/'), read = f => fs.readFileSync(site + f, 'utf8');
const T = Object.assign((s, o = {}) => s.replace(/\{(\w+)\}/g, (_, k) => { assert(k in o, `${k} of «${s}»`); return o[k]; }), { num: (x, d = 0) => String(+(+x).toFixed(d)), n: (n, w) => n + ' ' + w, onchange: () => {}, code: 'ru' });
const box = { T, console }; box.window = box; for (const f of ['why.js', 'things.js', 'beside.js']) vm.runInNewContext(read(f), box);
const { of, TREES, FORMS, BUILT, CARRY, MADE } = box.GenesisThings, words = c => JSON.stringify(c), sane = (c, name) => { assert(c && c.name, name); assert(!/NaN|undefined|null|\{\w+\}/.test(words({ ...c, side: 0 })), name + ' ' + words(c)); for (const w of c.why) { assert(box.GenesisWhy.LABEL[w.from], w.from); assert(/[.!?]$/.test(w.text), w.text); } return c; };
const numbers = { gravityG: .6, rainMm: 420, surfaceC: 12, pressurePa: 90000, star: { temperatureK: 3300 }, air: { densityPermille: 1400 } }, there = { id: 'x', numbers }, earth = { id: 'earth', numbers: { ...numbers, gravityG: 1, star: { temperatureK: 5770 } } };
const place = { sand: .1, soil: .2, rock: .1, snow: 0, grass: .5, trees: .1, warmth: 14, year: 8, cold: -4, wood: .2, mire: 0 };

// Plants: the trees of the Earth by what is known of them, those of a planet by what the model reckoned with.
for (const model of [...Object.keys(TREES), ...Object.keys(FORMS)]) sane(of({ kind: 'plant', model, high: 12, wide: 6, grown: .5, place }, there), model);
let c = sane(of({ kind: 'plant', model: Object.keys(TREES)[0], high: 18, wide: 9, grown: .8, share: .4, from: -10, to: 20, place }, earth)); assert(c.why.some(w => w.from === 'known') && c.why.some(w => w.from === 'model')); assert(c.why.some(w => w.from === 'made'), 'a single tree of the Earth stands where the program put it');
c = sane(of({ kind: 'plant', model: 'x', high: 3, wide: 1, species: { name: 'Крышевик', line: 'Стоит в воде: корни поднимаются над ней, чтобы дышать.' }, place }, there)); assert.equal(c.name, 'Крышевик'); assert(/корни поднимаются/.test(words(c)));

// Stones: no weight where nothing says what they weigh, the gravity only where it is another one.
c = sane(of({ kind: 'stone', wide: 1.4, high: .9, over: .6, sunk: .3, volume: .8, green: 0, place }, there)); assert.equal(c.name, 'Валун'); assert(/0.6 g/.test(words(c))); assert(!/ g он давит/.test(words(of({ kind: 'stone', wide: .2, high: .1, over: .1, sunk: 0, volume: .002, green: 0, place }, earth))));
assert(!/кубометр/.test(words(of({ kind: 'stone', wide: 1, high: 1, over: 1, sunk: 0, volume: 1, green: 0, place }, { id: 'y', numbers: { ...numbers, ground: { kind: 'ice' } } }))), 'ice is not weighed as rock');

// Buildings and what goes about: only what the plan of the town says.
for (const what of Object.keys(BUILT)) sane(of({ kind: 'building', form: 'mass', what, high: 6, wide: 8, width: 7, storeys: 2, jobs: 4, workers: 3, beds: 6, sleepers: 5, built: 900, year: 1000, least: 30, each: 90, people: 320, era: 2 }, there), what);
c = sane(of({ kind: 'building', form: 'mass', high: 3, wide: 4 }, there)); assert.equal(c.why.length, 0, 'nothing known, nothing said');
CARRY.forEach((_, carry) => sane(of({ kind: 'carrier', carry, load: .4, pace: 2, lift: 0, driven: carry > 2, led: true, from: 'store', to: 'market', people: 90 }, there), 'carrier ' + carry)); c = of({ kind: 'carrier', carry: 3, load: 0 }, { id: 'x' }); assert(!/undefined|NaN/.test(words(c)), 'numbers of the planet may be missing');
for (const layer of Object.keys(MADE)) sane(of({ kind: 'made', layer }, there), layer); assert.equal(of({ kind: 'made', layer: 'nothing we know' }, there), null); assert.equal(of(null, there), null); assert.equal(of({ kind: 'other' }, there), null);

// Who lives there: by what the town gave them to do, what they have on, and the reasons the model gave their body and their clothes.
const row = { file: 'gen:x:3', name: 'Житель', massKg: 40, line: 'Строка.', mind: [['Одна пара ног', 'на двух ногах руки свободны'], ['Сапоги', 'земля холодная большую часть года', 1]], wear: [[0, 0], [1, 1], [3, 4], [5, 3]] }, lives = { kind: 'person', kind_: row, age: 31, life: 70, grown: 16, tall: 1.5, mean: 1.7, act: 1, aim: 1, speech: 2, home: 'home', kin: 5, young: 2, people: 300, along: .5, up: 1.5, off: 8, lasts: 1, airC: 21, scars: 2, grey: .4 };
for (const does of Object.keys(box.GenesisThings.TRADES)) for (const work of [undefined, 'field', 'smithy', 'hall']) sane(of({ ...lives, does, work, hands: 6 }, there), does);
box.GenesisThings.CASTES.forEach((_, caste) => assert(/одно тело/.test(words(sane(of({ kind: 'person', caste, act: 5 }, there)))))); for (let aim = 0; aim < 8; aim++) for (let act = 0; act < 25; act++) sane(of({ ...lives, does: 'farm', aim, act }, there)); sane(of({ kind: 'person', does: 'driver', act: 1 }, there));
c = of({ ...lives, does: 'hunt' }, there); assert(/рубаха/i.test(words(c)) && !/накидка/i.test(words(c)), 'what is left at home is not on them'); assert(/земля холодная/i.test(words(c)) && /руки свободны/i.test(words(c)), 'clothes and body have their reasons'); assert(/21 °C/.test(words(c))); assert(!/Одежда сейчас/.test(words(of({ ...lives, does: 'hunt', off: undefined }, there))));
for (const talk of [0, 1, 2, 3, 4]) sane(of({ ...lives, does: 'elder', talks: true, speech: talk }, there)); sane(of({ kind: 'tame', kind_: row, led: true, act: 1 }, there)); sane(of({ kind: 'tame', carry: 2, load: .5 }, there)); sane(of({ kind: 'clinker' }, there));
for (const load of Object.keys(box.GenesisThings.LOAD)) for (let i = 0; i < 40; i++) sane(of({ kind: 'held', load, full: !!(i & 1), by: i >> 2 & 7, in: i % 5, kg: 7 }, there));

// What the places of a town are there for, and what it is short of.
c = sane(of({ kind: 'building', form: 'mass', what: 'well', high: 2, wide: 2, width: 2, alike: 1, before: 0, off: 60, lack: .4 }, there)); assert(/нехватка 40/.test(words(c)) && /единственное/.test(words(c))); assert(/хватает/.test(words(of({ kind: 'building', form: 'mass', what: 'store', high: 2, wide: 2, lack: 0, alike: 3, before: 0 }, there))));
for (let figure = 0; figure < 4; figure++) for (const more of [{}, { relay: true }, { rounds: 3 }]) assert(/сход/i.test(words(sane(of({ kind: 'building', form: 'heart', what: 'hearth', high: 1, wide: 3, figure, speech: figure, alike: 1, ...more }, there)))));

// Ground, water and the sky.
for (const town of [undefined, 'road', 'yard', 'field', 'pit', 'hard', 'lawn', 'park']) sane(of({ kind: 'ground', height: 120, slope: 4, town, grade: 1, bears: .7, place }, there), String(town));
for (const top of ['sand', 'soil', 'rock', 'snow', 'grass', 'trees', 'ice', 'lava']) sane(of({ kind: 'ground', height: -3, slope: 30, place: { ...Object.fromEntries(Object.keys(place).map(k => [k, 0])), warmth: -5, [top]: .9 } }, there), top);
sane(of({ kind: 'water', deep: 4, sight: 6, silt: .4, algae: .1, murk: .3, place }, there)); assert(/метан/.test(words(sane(of({ kind: 'water', deep: 4 }, { id: 'titan' })))));
c = sane(of({ kind: 'sky', star: 30, weather: { cover: .1, speed: 3 } }, there)); assert(/не такое синее/.test(words(c))); assert(/ночь|тёмное/.test(words(of({ kind: 'sky', star: -20 }, earth)))); assert(/чёрное/.test(words(of({ kind: 'sky', star: 30 }, { id: 'moon', numbers: { ...numbers, pressurePa: 0 } }))));

// The size: a person beside what is large, a hand beside a stone, a finger beside a pebble; both at one scale, both inside of the picture.
const D = box.GenesisBeside; for (const [along, up, mate] of [[7, 3, 'человек'], [2000, 900, 'человек'], [.5, .5, 'человек'], [.2, .15, 'ладонь'], [.01, .01, 'палец']]) {
  const html = D.draw({ outline: 'f'.repeat(2304), along, up }, 'x'); assert(html.includes(mate.replace('палец', 'пальца')), `${along}: ${html}`); assert(!/NaN|Infinity/.test(html));
  const [, tx, ty, sx, sy] = html.match(/beside-thing" transform="translate\(([-\d.]+) ([-\d.]+)\) scale\(([-\d.]+) ([-\d.]+)\)/).map(Number), size = html.match(/viewBox="0 0 (\d+) (\d+)"/).slice(1).map(Number);
  assert(tx >= 0 && ty >= 0 && tx + 96 * sx <= size[0] && ty + 96 * sy <= size[1], `${along} by ${up} is outside`); assert(Math.abs(sx / sy / (along / up) - 1) < .02, 'its shape is kept');
}
assert.equal(D.draw(null, 'x'), '');
const got = [...read('things.js').matchAll(/'([^'\\\n]*[А-Яа-яё][^'\\\n]*)'/g), ...read('beside.js').matchAll(/'([^'\\\n]*[А-Яа-яё][^'\\\n]*)'/g)].map(m => m[1]), plants = [...fs.readFileSync(path.join(__dirname, '../src/Herbarium.h'), 'utf8').matchAll(/"([^"]*[А-Яа-яё][^"]*)"/g)].map(m => m[1]); assert(got.length > 200 && plants.length > 100);
for (const l of fs.readdirSync(site + '../atlas/lang')) { const d = {}; vm.runInNewContext(read('../atlas/lang/' + l), { GENESIS_LANG: q => Object.assign(d, q), window: {} }); for (const s of [...got, ...plants]) assert(d[s], `${l}: «${s}»`); }
console.log('things: every kind says only what is known of it, and stands beside a person');
