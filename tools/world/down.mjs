// node tools/world/down.mjs PORT [webkit|chromium] [OUT]: with a real wheel down to the ground of solid bodies, the pointer in several places of the picture.
// end: metres over the ground where the wheel stops, focus: the least metres to the point it held (the ground or a stone, a centimetre or two); the rest of the variables as in hills.mjs. ONLY=callisto,moon
import { createRequire } from 'module'; import fs from 'fs'; const require = createRequire(process.cwd() + '/'), [, , port, name = 'webkit', out] = process.argv, W = +process.env.W || 900, H = +process.env.H || 600;
const b = await require('playwright')[name].launch({ headless: !process.env.WINDOW, args: name === 'chromium' ? ['--use-angle=' + (process.env.ANGLE || 'metal')] : [] }), p = await b.newPage({ viewport: { width: W, height: H } });
p.on('pageerror', e => console.log('!', e.message)); await p.goto(`http://127.0.0.1:${port}/${process.env.PAGE || 'index.html'}${process.env.QUERY || ''}`); await p.waitForFunction('window.view||window.GenesisWorld&&GenesisWorld.view', null, { timeout: 120000 });
await p.evaluate("window.view=window.view||GenesisWorld.view;document.querySelector('nav')?.remove();document.querySelector('.box')?.remove()");
const st = () => p.evaluate('(({body,distance,altitude,share,flying,tilt,mode})=>({body,distance,altitude,share,flying,tilt,mode}))(view.state())'), wait = ms => p.waitForTimeout(ms), most = +process.env.LOAD || 40000, only = process.env.ONLY && process.env.ONLY.split(',');
if (out) fs.mkdirSync(out, { recursive: true });
for (const [body, lat, lon] of [['callisto', 14.700064, -56.000065], ['moon', 26.1, 3.7], ['mars', 14.505423, -130.513846], ['mercury', 30, 60], ['venus', 10, 20], ['earth', 23.4, 5.7], ['europa', 10, 40], ['ganymede', 20, 100], ['titan', 10, 190], ['enceladus', 30, 40], ['vesta', 20, 30], ['deimos', 10, 20], ['eros', 10, 20], ['bennu', 10, 20]]) {
  if (only && !only.includes(body)) continue;
  for (const [x, y, tilt] of [[.5, .5, 30], [.3, .7, 60], [.6, .45, 72]]) try {
    await p.evaluate(q => view.go({ fly: false, distance: 3, heading: 0, ...q }), { body, lat, lon, tilt }); const t = Date.now(); let s; do { await wait(500); s = await st(); } while ((s.share < .97 || s.flying) && Date.now() - t < most);
    await p.mouse.move(W * x, H * y); let low = 1e9, focus = 1e9; for (let i = 0; i < 90; i++) { await p.mouse.wheel(0, -90); await wait(process.env.SLOW ? 400 : 60); if (i % 5 === 0) { const n = await st(); low = Math.min(low, n.altitude); focus = Math.min(focus, n.distance); } } await wait(2500); const e = await st(); low = Math.min(low, e.altitude); focus = Math.min(focus, e.distance);
    console.log(JSON.stringify({ body, x, y, tilt, end: +e.altitude.toFixed(4), focus: +focus.toFixed(4), low: +low.toFixed(4), share: +e.share.toFixed(2), mode: e.mode })); if (out) await p.screenshot({ path: `${out}/${body}-${tilt}.jpg`, type: 'jpeg', timeout: 200000 });
  } catch (e) { console.log(body, e.message.slice(0, 200)); }
}
await b.close();
