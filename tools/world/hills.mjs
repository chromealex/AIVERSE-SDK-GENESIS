// node tools/world/hills.mjs PORT [webkit|chromium] [OUT]: the wheel, the trackpad and W over hills with a real mouse; how the eye went, frame by frame.
// knock: how much the way of the eye bends between frames against its height (1: a tenth of the height and more), turn: the same for the look, degrees;
// leaps: frames with a knock over 1; low: the least height over the ground, m. The page is a build of examples/world with solar/ and atlas/ beside it; QUERY as in turn.mjs, PAGE another file.
// SWEEP=1: only the wheel at the first place, low and flat over the ground, in all directions and with the pointer high and low: what shakes depends on the slope ahead.
import { createRequire } from 'module'; import fs from 'fs'; const require = createRequire(process.cwd() + '/'), [, , port, name = 'webkit', out] = process.argv, W = +process.env.W || 1200, H = +process.env.H || 800;
const b = await require('playwright')[name].launch({ headless: !process.env.WINDOW, args: name === 'chromium' ? ['--use-angle=' + (process.env.ANGLE || 'metal')] : [] }), p = await b.newPage({ viewport: { width: W, height: H } });
p.on('pageerror', e => console.log('!', e.message)); await p.goto(`http://127.0.0.1:${port}/${process.env.PAGE || 'index.html'}${process.env.QUERY || ''}`); await p.waitForFunction('window.view||window.GenesisWorld&&GenesisWorld.view', null, { timeout: 120000 });
await p.evaluate("window.view=window.view||GenesisWorld.view;document.querySelector('nav')?.remove();document.querySelector('.box')?.remove()");
const st = () => p.evaluate('(({body,lat,lon,distance,altitude,share,flying,tilt})=>({body,lat,lon,distance,altitude,share,flying,tilt}))(view.state())'), wait = ms => p.waitForTimeout(ms), most = +process.env.LOAD || 40000;
const ready = async () => { const t = Date.now(); let s; do { await wait(500); s = await st(); } while ((s.share < .97 || s.flying) && Date.now() - t < most); return s; };
const film = async (title, run) => {
  await p.evaluate(() => { window.S = []; const f = t => { const s = view.state(); if (!S.length || S.at(-1)[9] !== s.frames) S.push([t, s.eye.lat, s.eye.lon, s.radius + s.ground + s.altitude, s.altitude, s.tilt, s.heading, s.lat, s.lon, s.frames]); window.F = requestAnimationFrame(f); }; requestAnimationFrame(f); });
  await run(); await wait(process.env.SWEEP ? 700 : 1500); const S = await p.evaluate('cancelAnimationFrame(F),S'), R = Math.PI / 180, turn = a => (a + 540) % 360 - 180;
  const at = S.map(s => { const c = Math.cos(s[1] * R); return [s[3] * c * Math.cos(s[2] * R), s[3] * c * Math.sin(s[2] * R), s[3] * Math.sin(s[1] * R)]; }); let knock = 0, bend = 0, leaps = 0, low = 1e9;
  // The rate of the way, not its length: frames are not all equally long.
  for (let i = 2; i < S.length; i++) { const d = S[i][0] - S[i - 1][0], e = S[i - 1][0] - S[i - 2][0]; low = Math.min(low, S[i][4]); if (!(d > 4 && e > 4)) continue; const v = at[i].map((x, k) => ((x - at[i - 1][k]) / d - (at[i - 1][k] - at[i - 2][k]) / e) * 16.7), k = Math.hypot(...v) / Math.max(S[i][4], .3) * 2.5; if (k > knock) knock = k; if (k > 1) leaps++; bend = Math.max(bend, Math.abs((S[i][5] - S[i - 1][5]) / d - (S[i - 1][5] - S[i - 2][5]) / e) * 16.7); }
  const s = await st(); console.log(JSON.stringify({ title, frames: S.length, knock: +knock.toFixed(2), leaps, turn: +bend.toFixed(2), low: +low.toFixed(2), altitude: +s.altitude.toFixed(2), share: +s.share.toFixed(2) })); if (out) { fs.mkdirSync(out, { recursive: true }); fs.writeFileSync(`${out}/${title.replace(/\W+/g, '-')}.json`, JSON.stringify(S)); await p.screenshot({ path: `${out}/${title.replace(/\W+/g, '-')}.png` }); }
};
const places = [['Mars, the hills', { body: 'mars', lat: 14.505423, lon: -130.513846 }], ['Moon, Hadley', { body: 'moon', lat: 26.1, lon: 3.7 }], ['Earth, the Alps', { body: 'earth', lat: 46.55, lon: 7.98 }], ['Earth, Paris', { body: 'earth', lat: 48.8566, lon: 2.3522 }]].filter(q => !process.env.ONLY || q[0].includes(process.env.ONLY));
if (process.env.SWEEP) for (const distance of [8, 30]) for (const tilt of [66, 80]) for (const heading of [0, 60, 120, 180, 240, 300]) for (const y of [.35, .6]) try {
  await p.evaluate(q => view.go({ fly: false, ...q }), { ...places[0][1], distance, tilt, heading }); await ready(); await p.mouse.move(W * .55, H * y);
  await film(`${places[0][0]} ${distance} m, tilt ${tilt}, heading ${heading}, pointer ${y}`, async () => { for (const f of [-1, 1]) { for (let i = 0; i < 18; i++) { await p.mouse.wheel(0, f * 70); await wait(60); } await wait(300); } });
} catch (e) { console.log(e.message.slice(0, 200)); }
else for (const [title, at] of places) for (const distance of title.includes('Paris') ? [900] : [25, 600]) try {
  const go = async () => { await p.evaluate(q => view.go({ fly: false, tilt: 72, heading: 40, ...q }), { ...at, distance }); await ready(); }, name = `${title} ${distance} m`;
  await go(); await p.mouse.move(W * .6, H * .55); await film(name + ', wheel', async () => { for (const f of [-1, 1]) { for (let i = 0; i < 16; i++) { await p.mouse.wheel(0, f * 90); await wait(70); } await wait(500); } });
  await go(); await p.mouse.move(W * .42, H * .4); await film(name + ', trackpad', async () => { for (const f of [-1, 1]) { for (let i = 0; i < 90; i++) { await p.mouse.wheel(0, f * (i < 60 ? 14 : 14 * (90 - i) / 30)); if (i % 9 === 0) await p.mouse.move(W * .42 + i * f, H * .4 + i * .3); await wait(14); } await wait(400); } });
  await go(); await film(name + ', W', async () => { await p.keyboard.down('KeyW'); await wait(4000); await p.keyboard.up('KeyW'); });
} catch (e) { console.log(title, e.message.slice(0, 200)); }
await b.close();
