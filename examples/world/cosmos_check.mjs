// Numbers for cosmos_check: seconds of the film, then :yaw:pitch:zoom.
import { createRequire } from 'node:module';
const C = createRequire(import.meta.url)('./cosmos.js');
for (const q of process.argv.slice(2)) {
  const [s, yaw = 0, pitch = 0, zoom = 1] = q.split(':'), m = C.moment(parseFloat(s));
  console.log(q.replace(/:/g, '_'), m.years / 1e9, ...['drawn', 'kelvin', 'growth', 'fog', 'relic', 'web', 'galaxy', 'cloud', 'early', 'far', 'farGalaxy'].map(k => m[k]), yaw, pitch, zoom, m.bang, m.slide, m.near, m.stars, m.sky, m.lead, m.solar, ...(m.system || new Float64Array(C.SIZE)));
}
