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
  if (Math.abs(C.second(y) - s) > 1e-3) fail.push(`second(at(${s.toFixed(1)})) is ${C.second(y)}`); for (const k in m) if (!Number.isFinite(m[k])) fail.push(`${k} at ${s.toFixed(1)}: ${m[k]}`);
  for (const k of ['relic', 'web', 'galaxy', 'cloud', 'measured', 'early']) if (m[k] < 0 || m[k] > 1) fail.push(`${k} at ${s.toFixed(1)}: ${m[k]}`);
}
near('the Sun is born', C.at(C.SUN), C.NOW - 4.567e9, .001);
const page = read('examples/site/universe.js'), years = [...page.matchAll(/^  \[([\d.e/ YEAR-]+), '(\w+)'/gm)].map(m => [Function('YEAR', 'return ' + m[1])(3.15576e7), m[2]]);
if (years.length < 12) fail.push('the chapters were not found'); years.forEach(([y, from], i) => { if (i && y <= years[i - 1][0]) fail.push(`chapter ${i} is out of order`); if (!['measured', 'model', 'drawn'].includes(from)) fail.push(`chapter ${i}: ${from}`); });
const words = new Set([...page.matchAll(/\bT\('([^']*[а-яё][^']*)'/gi)].map(m => m[1]).concat('Большой взрыв')); if (words.size < 50) fail.push('the words of universe.js were not found');
for (const l of ['en', 'es', 'pt', 'fr', 'de', 'zh', 'ja']) { const dict = {}; Function('GENESIS_LANG', read(`examples/atlas/lang/${l}.js`))(d => Object.assign(dict, d));
  for (const w of words) { if (!dict[w]) fail.push(`${l}: no word for «${w}»`); else if (/\{n\}/.test(w) && !/\{[nwe]\}/.test(dict[w])) fail.push(`${l}: no number in «${dict[w]}»`); } }
if (fail.length) { console.error(fail.slice(0, 20).join('\n')); process.exit(1); }
console.log(`${years.length} chapters, ${words.size} words, ${C.END} seconds`);
