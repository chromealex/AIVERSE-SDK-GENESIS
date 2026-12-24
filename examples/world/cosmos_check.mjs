// Numbers for cosmos_check: seconds of the film, a letter after one for the view (w: the web, g: the galaxy), then :yaw:pitch:zoom.
import { createRequire } from 'node:module';
const C = createRequire(import.meta.url)('./cosmos.js');
for (const q of process.argv.slice(2)) {
  const [s, yaw = 0, pitch = 0, zoom = 1] = q.split(':'), m = C.moment(parseFloat(s), /g$/.test(s) ? 'galaxy' : /w$/.test(s) ? 'web' : null);
  console.log(q.replace(/:/g, '_'), m.years / 1e9, ...['a', 'kelvin', 'growth', 'fog', 'relic', 'web', 'galaxy', 'cloud', 'measured', 'early', 'far', 'farGalaxy'].map(k => m[k]), yaw, pitch, zoom, m.bang, m.slide, m.near, m.stars, m.sky, m.lead, m.solar, ...(m.system || new Float64Array(C.SIZE)));
}
