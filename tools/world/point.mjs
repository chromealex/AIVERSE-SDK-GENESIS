// node tools/world/point.mjs PORT [webkit|chromium] OUT: the wheel goes where the mouse points, in every kind of place: over a world, beside it, in the sky over the ground,
// on foot, in the rooms of the Death Star, in the ice of Enceladus, in the film about the Universe. A picture before and after; a cross marks the pointer, what is under it must be under it again, larger.
// The page is a build of examples/world with solar/ beside it. QUERY, WINDOW, ANGLE, W, H, ONLY as in hills.mjs.
import { createRequire } from 'module'; import fs from 'fs'; const require = createRequire(process.cwd() + '/'), [, , port, name = 'webkit', out = 'point'] = process.argv, W = +process.env.W || 960, H = +process.env.H || 600, only = process.env.ONLY;
const b = await require('playwright')[name].launch({ headless: !process.env.WINDOW, args: name === 'chromium' ? ['--use-angle=' + (process.env.ANGLE || 'metal')] : [] }), p = await b.newPage({ viewport: { width: W, height: H } }); p.setDefaultTimeout(200000);
p.on('pageerror', e => console.log('!', e.message)); await p.goto(`http://127.0.0.1:${port}/index.html${process.env.QUERY || ''}`); await p.waitForFunction('window.view', null, { timeout: 120000 }); fs.mkdirSync(out, { recursive: true });
await p.evaluate("document.querySelector('nav')?.remove();document.querySelector('.box')?.remove();document.body.insertAdjacentHTML('beforeend','<i id=cross style=\"position:fixed;width:18px;height:18px;margin:-9px;border:2px solid #f33;border-radius:50%;pointer-events:none;z-index:99\"></i>')");
const wait = ms => p.waitForTimeout(ms), st = () => p.evaluate('(({body,lat,lon,altitude,share,flying,mode})=>({body,lat:+lat.toFixed(4),lon:+lon.toFixed(4),altitude:+altitude.toPrecision(5),share,flying,mode}))(Object.assign(view.state(),{mode:view.mode}))');
const calm = async (most = +process.env.LOAD || 40000) => { const t = Date.now(); let s; do { await wait(700); s = await st(); } while ((s.share < .97 || s.flying) && Date.now() - t < most); };
const run = async (title, go, x, y, clicks, back = 0) => {
  if (only && !title.includes(only)) return; try { await go(); await p.evaluate(([x, y]) => { const c = document.getElementById('cross').style; c.left = x + 'px'; c.top = y + 'px'; }, [W * x, H * y]); await p.mouse.move(W * x, H * y); const a = await st(), f = title.replace(/[^a-z0-9]+/gi, '-'); await p.screenshot({ path: `${out}/${f}-0.jpg`, type: 'jpeg' });
    for (let i = 0; i < clicks; i++) { await p.mouse.wheel(0, -100); await wait(90); } await wait(2500); const c = await st(); await p.screenshot({ path: `${out}/${f}-1.jpg`, type: 'jpeg' }); console.log(title, JSON.stringify(a), JSON.stringify(c));
    if (back) { for (let i = 0; i < back; i++) { await p.mouse.wheel(0, 100); await wait(90); } await wait(2500); await p.screenshot({ path: `${out}/${f}-2.jpg`, type: 'jpeg' }); console.log('  back', JSON.stringify(await st())); } } catch (e) { console.log(title, e.message.slice(0, 200)); } };
const show = (id, at) => async () => { await p.evaluate(([id, at]) => { view.show(id, false); if (at) view.go({ body: id, fly: false, ...at }); }, [id, at || null]); await calm(); };
await run('Moon', show('moon'), .58, .36, 9, 9);
await run('beside the Moon', show('moon'), .86, .5, 22);
await run('Moon, 40 km', show('moon', { lat: 26.1, lon: 3.7, distance: 4e4, tilt: 50, heading: 20 }), .3, .62, 8);
await run('Moon, sky', show('moon', { lat: 26.1, lon: 3.7, distance: 200, tilt: 80, heading: 20 }), .8, .08, 8);
await run('Moon, on foot', async () => { await show('moon', { lat: 26.1, lon: 3.7, distance: 6, tilt: 60, heading: 20 })(); await p.keyboard.down('KeyW'); await wait(5000); await p.keyboard.up('KeyW'); await wait(1500); }, .3, .8, 6);
if (!only || 'film'.includes(only)) for (const at of [30, 60, 104]) {      // there is no mouse for the film on this page: what universe.js makes of the wheel
  await p.evaluate(async at => { if (!window.GenesisCosmos) await new Promise(ok => { const s = document.createElement('script'); s.src = 'cosmos.js'; s.onload = ok; document.head.append(s); }); await view.cosmos(); view.roam(); view.moment(GenesisCosmos.moment(at), 0); document.getElementById('cross').style.cssText += ';left:30%;top:35%'; }, at); await wait(6000); await p.screenshot({ path: `${out}/film-${at}-0.jpg`, type: 'jpeg' });
  await p.evaluate(() => { for (let i = 0; i < 6; i++) view.roam(0, 0, .85, .3, .35); }); await wait(5000); await p.screenshot({ path: `${out}/film-${at}-1.jpg`, type: 'jpeg' });
}
await p.evaluate(() => view.cosmos(false)).catch(() => {});
if (process.env.SYSTEM) { const [file, id] = process.env.SYSTEM.split('#'); const system = JSON.parse(fs.readFileSync(file, 'utf8')).systems.find(s => JSON.stringify(s).includes(`"${id}"`));
  if (!only || 'Death Star'.includes(only) || only.includes('Death')) { await p.evaluate(s => view.system(s), system); await p.evaluate(id => { view.show(id, false); }, id); await calm();
    for (const [stop, x, y] of [['hangar', .3, .4], ['prison', .6, .6]]) await run('Death Star ' + stop, async () => { await p.evaluate(s => view.deck(s), stop); for (let i = 0; i < 150; i++) { await wait(1000); const a = await p.evaluate(() => view.aboard); if (a && !a.coming && a.goal === null) break; } await wait(1000); }, x, y, 6, 6); } }
await run('Enceladus, water', async () => { await show('enceladus')(); await p.evaluate(() => view.inside('ice')); for (let i = 0; i < 200; i++) { await wait(1000); if (await p.evaluate(() => { const q = view.within; return !!q && !q.coming && !q.goal; })) break; } await wait(1000); }, .7, .4, 6, 6);
await b.close();
