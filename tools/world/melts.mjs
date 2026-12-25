// Seas of molten rock on planets of the catalogue: node tools/world/melts.mjs [--check]
// Lays them into examples/world/worlds.json as «Собрать свою систему» does (examples/site/forge/lava.js); worlds.py calls it after showers.mjs. --check: is it done.
// Only the planets named here: hundreds more are as hot by the model, but they keep the look they have until somebody has looked at each with its sea.
import fs from 'node:fs'; import { createRequire } from 'node:module'; import { fileURLToPath } from 'node:url';
const SEAS = ['55-cnc-e'];
const at = p => fileURLToPath(new URL('../../' + p, import.meta.url)), Lava = createRequire(import.meta.url)(at('examples/site/forge/lava.js')), file = at('examples/world/worlds.json');
const table = JSON.parse(fs.readFileSync(at('examples/catalog/planets.json'), 'utf8')).columns, slug = n => n.toLowerCase().replace(/'/g, '').replace(/[^a-z0-9]+/g, '-').replace(/^-|-$/g, ''), rows = new Map(table.name.map((n, i) => [slug(n), i]));
const melt = id => {
  const i = rows.get(id), c = k => table[k][i], derived = { surfaceK: c('ground'), warmestK: c('warm'), equilibriumK: c('teq') ?? c('model'), locked: c('locked'), magmaOcean: c('melt') };
  return Lava.of({ star: { m: c('mstar') } }, { m: c('mass'), r: c('radius'), a: c('au'), e: c('ecc') ?? 0, water: 0 }, null, { verdict: { surface: 'rocky' }, derived: Object.fromEntries(Object.entries(derived).map(([k, value]) => [k, { value }])) });
};
const old = fs.readFileSync(file, 'utf8'), left = new Set(SEAS);
const made = old.split('\n').map(line => {
  const [, id, body, comma] = line.match(/^"([^"]+)":(\{.*\})(,?)$/) || []; if (!left.delete(id)) return line; const info = JSON.parse(body.replace(/"seed":(\d+)/, '"seed":"$1"')), d = melt(id);      // a seed has more digits than a number of this language keeps
  if (!d.melt || info.sea !== 'none') throw new Error(`${id}: no molten rock by its numbers`); if (info.meltSea === d.sea) return line; if (info.meltSea !== undefined) throw new Error(`${id}: another shore than the rule gives, make its line anew with worlds.py`);
  return `"${id}":${JSON.stringify(Lava.lay(info, d, info.pressurePa)).replace(/"seed":"(\d+)"/, '"seed":$1')}${comma}`;
}).join('\n');
if (left.size) throw new Error('not in worlds.json: ' + [...left].join(', '));
if (process.argv.includes('--check')) { if (made !== old) { console.error('worlds.json has no sea where the rule gives one: node tools/world/melts.mjs'); process.exit(1); } }
else fs.writeFileSync(file, made);
console.log(`${SEAS.length} planets with a sea of molten rock`);
