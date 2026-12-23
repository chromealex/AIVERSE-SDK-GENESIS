// Moons for invented planets (examples/site/forge/moons.js) with their names, for tools/world/moons.py.
//   node tools/world/moons.mjs < asks.json > moons.json
// asks: [{star: {m, age, k?, r?}, planet: {m, r, a, e, day, locked?}, seed: any text, most?}]; for each a list of moons, every one with name {ru, en}.
import { createRequire } from 'module'; import fs from 'fs';
const need = createRequire(import.meta.url), L = need('../../examples/site/forge/moons.js'), S = need('../../examples/site/forge/system.js'), said = new Set();
const called = seed => { for (let i = 0; ; i++) { const n = S.names(L.dice(seed + ' name ' + i)); if (n.ru.length > 3 && !said.has(n.ru)) { said.add(n.ru); return n; } } };
console.log(JSON.stringify(JSON.parse(fs.readFileSync(0, 'utf8')).map(({ seed, ...q }) => L.invent({ ...q, dice: L.dice(seed) }).map((o, i) => ({ ...o, name: called(seed + i) })))));
