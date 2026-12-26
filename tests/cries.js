// The calls of animals as the page sings them (examples/site/cries.js), of voices as src/Call.h gives them: no holes, loud enough, as long as told, at the pitch told, the same every time.
'use strict';
const C = require('../examples/site/cries.js'); let faults = 0; const fail = s => { faults++; console.log('FAULT ' + s); };
const VOICES = require('./cries.json');
/// The pitch of a stretch of sound: where it is most like itself, moved by one turn.
const pitch = (x, rate, near) => { const from = x.length * .4 | 0, n = Math.min(x.length - from, Math.ceil(rate / near * 8)); let best = -1, at = 0;
  for (let lag = Math.floor(rate / near / 1.5); lag <= rate / near * 1.5; lag++) { let a = 0, b = 0, c = 0; for (let i = from; i + lag < from + n; i++) { a += x[i] * x[i + lag]; b += x[i] * x[i]; c += x[i + lag] * x[i + lag]; } const r = a / Math.sqrt(b * c + 1e-12); if (r > best) { best = r; at = lag; } }
  return rate / at; };
for (const [name, v] of Object.entries(VOICES)) for (let why = 0; why < 4; why++) {
  const q = v[7][why], { x, rate } = C.render(v, why), again = C.render(v, why).x, id = name + ' ' + why; let most = 0; for (const z of x) { if (!isFinite(z)) { fail(id + ': a hole in the sound'); break; } most = Math.max(most, Math.abs(z)); }
  if (most < .3 || most > 1) fail(id + ': as loud as ' + most); if (x.some((z, i) => z !== again[i])) fail(id + ': not the same twice');
  const told = (q[12] - 1) * q[4] + q[3], s = x.length / rate; if (s < told * .9 || s > told * 1.3 + .6) fail(`${id}: ${s.toFixed(2)} s, told ${told.toFixed(2)}`);
  if (name === 'grazer' && why === 0) { const hz = pitch(x, rate, q[1]); if (Math.abs(Math.log2(hz / q[1])) > .25) fail(`${id}: sings at ${hz.toFixed(0)} Hz, told ${q[1]}`); }
}
// Those of the models drawn by hand (tools/world/voices.cpp, its program is the argument): as the model gives them now, and every one can be sung.
const DRAWN = require('../examples/site/voices.json'); for (const [name, v] of Object.entries(DRAWN)) if (v) { const { x } = C.render(v, 0); if (x.some(z => !isFinite(z)) || !x.some(z => Math.abs(z) > .2)) fail(name + ': cannot be sung'); }
if (process.argv[2]) { const now = JSON.parse(require('child_process').execFileSync(process.argv[2], { encoding: 'utf8' })), flat = v => v ? v.flat(3) : []; for (const k of new Set([...Object.keys(now), ...Object.keys(DRAWN)])) { const a = flat(now[k]), b = flat(DRAWN[k]); if (a.length !== b.length || a.some((z, i) => Math.abs(z - b[i]) > .02 * Math.max(Math.abs(z), .01))) fail(k + ': voices.json is old, see tools/world/voices.cpp'); } }
console.log('cries: ' + faults + ' faults'); process.exit(faults ? 1 : 0);
