// What falls from the air of the overcast dry planets of the catalogue: node tools/world/showers.mjs [--check]
// Writes `precipitation` (docs/weather.md) into examples/world/worlds.json; worlds.py calls it at the end. --check: says whether the file holds what the rule gives.
//
// Nobody has measured what these airs hold. The model gives them carbon dioxide under a closed sheet of clouds, so they get the sulphur and the water of Venus:
// an assumption, and the only one here. Heights, and whether the acid comes down, follow from their own warmth, pressure and gravity (examples/site/forge/air.js).
import fs from 'node:fs'; import { createRequire } from 'node:module'; import { fileURLToPath } from 'node:url';
const at = p => fileURLToPath(new URL('../../' + p, import.meta.url)), A = createRequire(import.meta.url)(at('examples/site/forge/air.js')), file = at('examples/world/worlds.json');
const like = g => g.rocky && g.overcast && g.sea === 'none' && g.climate === 'runaway' && g.air.molarMg > 42000;
export function showers(g) {
  if (!like(g)) return null; const flux = g.star.fluxEarth, { times, ...mix } = A.LIKE.venus;
  const p = A.rain({ pa: g.pressurePa, k: g.surfaceC + 273.15, g: g.gravityG, mix, sea: false, flux, teq: 278.6 * (flux * .4) ** .25 }).precipitation;      // the clouds of such a world send most of the light back
  return p && { ...p, endM: p.endM < 100 ? 0 : p.endM };                                 // the last steps to the ground are no gap to look at
}
const TAIL = /,"precipitation":\{[^{}]*\}(?=\},?$)/, old = fs.readFileSync(file, 'utf8'); let n = 0, down = 0;
const made = old.split('\n').map(line => {
  if (!/^"[^"]+":\{.*\},?$/.test(line)) return line; const bare = line.replace(TAIL, ''), g = JSON.parse(bare.match(/^"[^"]+":(\{.*\}),?$/)[1]), p = showers(g); if (!p) return bare;
  n++; down += !p.endM; return bare.replace(/\}(,?)$/, `,"precipitation":${JSON.stringify(p)}}$1`);
}).join('\n');
JSON.parse(made); if (n < 50) throw new Error(`only ${n} planets with rain: the lines of worlds.json have changed`);
if (process.argv.includes('--check')) { if (made !== old) { console.error('worlds.json is not what the rule gives: node tools/world/showers.mjs'); process.exit(1); } }
else fs.writeFileSync(file, made);
console.log(`${n} planets with acid rain, on ${down} of them it reaches the ground`);
