// node tools/world/turn.mjs PORT [webkit|chromium]: the same stroke of the mouse over whole systems, a black hole and planets, near and far.
// Prints the angle, the largest step of a frame and what goes on after the hand. The page is a build of examples/world with solar/ beside it;
// run it where playwright is found. In the cloud QUERY='?heights=0&lean=1&globes=g/'.
import { createRequire } from 'module'; const require = createRequire(process.cwd() + '/'), [, , port, name = 'webkit'] = process.argv, W = 1200, H = 800;
const b = await require('playwright')[name].launch({ headless: !process.env.WINDOW, args: name === 'chromium' ? ['--use-angle=' + (process.env.ANGLE || 'metal')] : [] }), p = await b.newPage({ viewport: { width: W, height: H } });
p.on('pageerror', e => console.log('!', e.message)); await p.goto(`http://127.0.0.1:${port}/index.html${process.env.QUERY || ''}`); await p.waitForFunction('window.view', null, { timeout: 120000 });
await p.evaluate("document.querySelector('nav')?.remove();document.querySelector('.box')?.remove()");
const st = () => p.evaluate('(({body,lat,lon,distance,heading,tilt,flying})=>({body,lat,lon,distance,heading,tilt,flying}))(view.state())'), wait = ms => p.waitForTimeout(ms), R = Math.PI / 180;
const quiet = async () => { for (let i = 0, l = '', n = 0; i < 120 && n < 3; i++) { await wait(400); const s = await st(), t = JSON.stringify(s); n = t === l && !s.flying ? n + 1 : 0; l = t; } };
// Stars without their planets, whose maps belong to the site: only the size of the star and the distance matter here.
await p.evaluate(async () => { const all = (await (await fetch('systems.json')).json()).systems, add = async (id, from, radiusSun) => { const q = structuredClone(all.find(s => s.star.id === from)); Object.assign(q.star, { id, radiusSun }); q.planets = []; await view.system(q); };
  await add('proxima-alone', 'proxima-cen', .141); await add('kepler-90', 'kepler-452', 1.2); });
const AU = 1.495978707e11, places = [
  ['Proxima, the system', 'proxima-alone', { lat: 24, lon: 20, distance: 3.354e10 }], ['Proxima, the system from high above', 'proxima-alone', { lat: 55, lon: 20, distance: 3.354e10 }], ['Kepler-90, the system', 'kepler-90', { lat: 24, lon: 20, distance: 4.6 * AU }],
  ['the Solar System', 'sun', { lat: 28, lon: 0, distance: 1.1e13 }], ['the asteroid belt', 'sun', { lat: 28, lon: 0, distance: 1.5e12 }], ['GRS 1915+105', 'grs-1915-105', { lat: 12, lon: 20, distance: 1.3417e8 }],
  ['Earth, whole', 'earth', null], ['Earth from 500 km', 'earth', { lat: 20, lon: 30, distance: 5e5 }], ['Moon, whole', 'moon', null]];
for (const [title, id, at] of places) try {
  await p.evaluate(async ([id, at]) => { view.show(id, false); if (view.coming) await view.coming; if (at) view.go({ body: id, tilt: 0, heading: 0, fly: false, ...at }); }, [id, at]); await quiet();
  const a = await st(), x = W / 2 - 150, y = H * .83; await p.evaluate(() => { window.S = []; const f = () => { const s = view.state(); S.push([s.lat, s.lon]); window.F = requestAnimationFrame(f); }; f(); });
  await p.mouse.move(x, y); await p.mouse.down(); for (let i = 1; i <= 30; i++) { await p.mouse.move(x + i * 10, y); await wait(16); } await p.mouse.up(); await wait(100); const c = await st(); await wait(900); const d = await st();
  const steps = await p.evaluate('cancelAnimationFrame(F),S'), turn = (a, b) => (b - a + 540) % 360 - 180; let most = 0; for (let i = 1; i < steps.length; i++) most = Math.max(most, Math.abs(turn(steps[i - 1][1], steps[i][1])));
  console.log(JSON.stringify({ title, body: a.body, km: Math.round(a.distance / 1e3), lat: +a.lat.toFixed(1), degrees: +Math.abs(turn(a.lon, c.lon)).toFixed(1), step: +most.toFixed(2), after: +Math.abs(turn(c.lon, d.lon)).toFixed(3), heading: +d.heading.toFixed(2), frames: steps.length }));
} catch (e) { console.log(title, e.message.slice(0, 200)); }
await b.close();
