// The history of the Universe: ages and temperatures against published ones, the film goes forward, every word is translated.
//   node tests/cosmos.js
'use strict';
const fs = require('fs'), path = require('path'), root = path.join(__dirname, '..'), read = p => fs.readFileSync(path.join(root, p), 'utf8'), fail = [];
const C = require('../examples/world/cosmos.js'), near = (name, v, want, part) => { if (!(Math.abs(v / want - 1) <= part)) fail.push(`${name}: ${v}, wanted ${want}`); };
near('age today', C.NOW, 13.797e9, .003); near('temperature today', C.space(C.NOW).kelvin, 2.7255, 1e-3);      // Planck 2018 VI
near('redshift at 380 thousand years', C.space(3.8e5).z, 1075, .02); near('redshift at a billion years', C.space(1e9).z, 5.7, .03);
near('temperature at one second', C.space(1 / 3.15576e7).kelvin, 1.5e10, .5);      // the heat of vanished electrons is left out
let was = null; for (let s = 0; s <= C.END; s += .1) {
  const y = C.at(s), m = C.moment(s); if (was && !(y > was.years && m.a > was.a && m.kelvin < was.kelvin && m.growth >= was.growth)) fail.push(`the film stands or goes back at ${s.toFixed(1)}`); was = m;
  if (Math.abs(C.second(y) - s) > 1e-3) fail.push(`second(at(${s.toFixed(1)})) is ${C.second(y)}`); for (const k in m) if (k !== 'system' && !Number.isFinite(m[k])) fail.push(`${k} at ${s.toFixed(1)}: ${m[k]}`);
  for (const k of ['relic', 'web', 'galaxy', 'cloud', 'early', 'slide', 'stars', 'sky', 'lead', 'solar']) if (m[k] < 0 || m[k] > 1) fail.push(`${k} at ${s.toFixed(1)}: ${m[k]}`);
}
// The flight through the Solar System: numbers without a hole, nothing jumps, the bodies gather in the order of era.js and end whole.
let was2 = -99, last = null; for (let s = -26; s <= C.END - C.SUN; s += .05) { const y = C.system(s); if (y.length !== C.SIZE || y.some(v => !Number.isFinite(v))) fail.push(`the system at ${s.toFixed(2)} has a hole`);
  if (last) { const by = y[3] < 12 && Math.hypot(y[0], y[1]) > 5.9 && s > 150 ? 41 : 9, eye = q => [0, 1, 2].map(i => q[i] - q[by + i] + q[3] * [Math.cos(q[5]) * Math.cos(q[4]), Math.cos(q[5]) * Math.sin(q[4]), Math.sin(q[5])][i]), a = eye(last), b = eye(y); if (Math.hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]) > .35 * (y[3] + .4) || 1 - Math.cos(y[4] - last[4]) > .01) fail.push(`the camera jumps at ${s.toFixed(2)}`); } last = y; }
for (let i = 1; i < 20; i++) if (i !== 10 && i !== 17 && last[9 + 80 + 4 * i] !== 1) fail.push(`body ${i} is not whole today`);      // but Theia and the mate of Triton
// What an eye sees from beside a planet, turned to any side by hand: the Sun as wide as in truth, other planets points, the Moon where the tides had driven her.
{ const names = ['sun', 'jupiter', 'saturn', 'uranus', 'neptune', 'mars', 'mercury', 'venus', 'earth', 'moon'], sky = (film, turn) => { const y = C.moment(film).system, cp = Math.cos(y[5]), e = [cp * Math.cos(y[4] + turn), cp * Math.sin(y[4] + turn), Math.sin(y[5])].map((v, k) => y[k] + v * y[3]); return Object.fromEntries(names.map((n, i) => { const p = y.slice(9 + 4 * i, 13 + 4 * i); return [n, 2 * Math.asin(Math.min(1, p[3] / Math.hypot(p[0] - e[0], p[1] - e[1], p[2] - e[2]))) * 180 / Math.PI]; })); };
  const by = (film, planet, sun, part) => { for (let turn = 0; turn < 6.28; turn += .4) { const v = sky(film, turn); if (!(Math.abs(v.sun / sun - 1) <= part)) fail.push(`the Sun is ${v.sun.toFixed(2)} degrees wide from ${planet} at ${film.toFixed(0)}, wanted ${sun}`); for (const n of names) if (n !== 'sun' && n !== 'moon' && n !== planet && v[n] > .1) fail.push(`${n} is ${v[n].toFixed(2)} degrees wide from ${planet} at ${film.toFixed(0)}`); if (planet === 'earth' && v.moon > 1.2) fail.push(`the Moon is ${v.moon.toFixed(2)} degrees wide at ${film.toFixed(0)}`); } };
  ['jupiter', 'saturn', 'uranus', 'neptune', 'mars', 'mercury', 'venus'].forEach((n, i) => by(C.SUN + C.WHOLE[i], n, [.102, .056, .05, .05, .35, 1.38, .737][i], .6));      // by the planets while the places are drawn; a point is .05 wide
  for (const film of [370, 376, 382, 388, 394, C.LEAVE - 6]) by(film, 'earth', .533, .03); near('the Moon today, degrees', sky(C.LEAVE - 6, 0).moon, .52, .15); }
for (let s = -20; s < C.END; s += .1) { const t = C.told(s); if (t > s + 1e-9 || t < was2) fail.push(`the story of the planets goes back at ${s.toFixed(1)}`); was2 = t; }
const sound = require('../examples/site/universe-sound.js'); for (let s = 0; s <= C.END; s += .1) { const l = sound.layers(s); for (const k in l) if (!(l[k] >= 0 && l[k] <= 1)) fail.push(`sound ${k} at ${s.toFixed(1)}: ${l[k]}`); for (const v of [sound.bells(s), sound.stones(s)]) if (!(v >= 0 && v <= 1.3)) fail.push(`sound at ${s.toFixed(1)}: ${v}`); }
{ const web = require('zlib').gunzipSync(fs.readFileSync(path.join(root, 'examples/world/cosmos/web.bin'))); near('side of the web', C.BOX, web.readFloatLE(16), 1e-4); }
// The way from the web into the Galaxy goes on without a step; near the asteroid the eye neither jumps nor goes under the ground; no tone slides.
let far = 0; for (let s = 60; s < C.SUN - 14; s += .05) { const m = C.moment(s), k = Math.log(m.farGalaxy); if (far && Math.abs(k - far) > .06) fail.push(`the fall into the Galaxy jumps at ${s.toFixed(2)}`); far = k; }
{ const g = C.SIZE - 108, a = g + 84; let was = null; for (let s = C.STRIKE - 24; s < C.STRIKE + 17; s += .02) { const y = C.system(s), E = 9 + 32, R = y[E + 3], cp = Math.cos(y[5]), back = y[a + 6] ? [...y.slice(a, a + 3)] : [cp * Math.cos(y[4]), cp * Math.sin(y[4]), Math.sin(y[5])], eye = back.map((v, i) => (y[i] + v * y[3] - y[E + i]) / R), high = Math.hypot(...eye) - 1;
  if (high < .01) fail.push(`the camera is under the ground at ${s.toFixed(2)}`); if (was) { const step = Math.hypot(...eye.map((v, i) => v - was.eye[i])), turn = Math.acos(Math.min(1, back.reduce((q, v, i) => q + v * was.back[i], 0))); if (step > .09 * (was.high + .01) || turn > .05) fail.push(`the camera beside the asteroid jumps at ${s.toFixed(2)}: ${step.toFixed(4)}, ${turn.toFixed(3)}`); } was = { eye, back, high }; } }
{ const text = read('examples/site/universe-sound.js'), slides = [...text.matchAll(/(\w+)\.frequency\.(?:linearRamp|exponentialRamp|setTarget)\w*/g)].map(m => m[1]).filter(n => n !== 'lfo' && n !== 'low'); if (slides.length) fail.push(`a tone slides: ${slides}`); }
near('the Sun is born', C.at(C.SUN), C.NOW - 4.567e9, .001);
const page = read('examples/site/universe.js'), years = [...page.matchAll(/^  \[([^',]+), '(\w+)'/gm)].map(m => [Function('YEAR', 'C', 'return ' + m[1])(3.15576e7, C), m[2]]);
if (years.length < 40) fail.push('the chapters were not found'); years.forEach(([y, from], i) => { if (i && y <= years[i - 1][0]) fail.push(`chapter ${i} is out of order`); if (!['measured', 'model', 'drawn'].includes(from)) fail.push(`chapter ${i}: ${from}`); });
const first = (/textContent=film\('(Это рассказ[^']*)'/.exec(read('examples/site/explore.js')) || [])[1]; if (!first) fail.push('the first words are not in explore.js');
// The film speaks its own language, chosen on its first screen: none of its words may ask the page's.
for (const f of ['universe.js', 'universe-voice.js']) if (!read('examples/site/' + f).includes('T = window.GENESIS_FILM_TONGUE')) fail.push(f + ' speaks the language of the page');
const words = new Set([...page.matchAll(/\bT\('([^']*[а-яё][^']*)'/gi)].map(m => m[1]).concat('Большой взрыв', first)); if (words.size < 90) fail.push('the words of universe.js were not found');
for (const l of ['en', 'es', 'pt', 'fr', 'de', 'zh', 'ja']) { const dict = {}; Function('GENESIS_LANG', read(`examples/atlas/lang/${l}.js`))(d => Object.assign(dict, d));
  for (const w of words) { if (!dict[w]) fail.push(`${l}: no word for «${w}»`); else if (/\{n\}/.test(w) && !/\{[nwe]\}/.test(dict[w])) fail.push(`${l}: no number in «${dict[w]}»`); } }
// The teller: a line for each chapter in every language, and none runs into the next one.
{ const { cue, told } = require('../examples/site/universe-voice.js'), at = told(years.map(([y]) => y ? C.second(y) : 0)), index = JSON.parse(read('examples/site/universe-voice/index.json'));
  for (const l of ['ru', 'en', 'es', 'pt', 'fr', 'de', 'zh', 'ja']) { const said = JSON.parse(read(`tools/site/voice/${l}.json`)), long = index[l] || []; if (said.length !== at.length || long.length !== at.length) fail.push(`${l}: ${said.length} lines, ${long.length} recordings for ${at.length} chapters`);
    for (const k of [0, 1]) if (!fs.existsSync(path.join(root, `examples/site/universe-voice/${l}/t${k}.mp3`))) fail.push(`${l}: no recording of title ${k}`);
    long.forEach((d, i) => { const room = (i + 1 < at.length ? cue(at, i + 1) : C.END + 1.5) - cue(at, i); if (!(d > .5 && d <= room)) fail.push(`${l}: line ${i} lasts ${d} s, there is room for ${room.toFixed(1)}`); if (!fs.existsSync(path.join(root, `examples/site/universe-voice/${l}/${String(i).padStart(2, '0')}.mp3`))) fail.push(`${l}: no recording of line ${i}`); }); } }
if (fail.length) { console.error(fail.slice(0, 20).join('\n')); process.exit(1); }
console.log(`${years.length} chapters, ${words.size} words, ${C.END} seconds`);
