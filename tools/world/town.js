// Pictures of a settlement of a thinking people in the real scene, without a window or a video card (docs/town-life.md): slow, but the same shaders.
//   SITE=dir OUT=dir [W=1280 H=720 LEAN=0 LAYER=name,..off] node tools/world/town.js PLANET YEAR NAME "HOUR EAST NORTH DISTANCE TILT HEADING" [NAME "..."]...
// SITE: what examples/world/build.sh made; the solar system is taken from examples/solar. EAST, NORTH: metres from the middle of the town to where the camera looks; DISTANCE to it, TILT from straight
// down, HEADING where it looks, degrees. HOUR 0..24 by the star. WAY: houses in the manner of another people, 0..6. INDEX: which of the towns of that year. FOUND: a file of houses they came to by themselves (examples/world/Found.h). WHO: a visitor whose people build houses of their own (homes-worker.js); UNTIL: plot, some or done, what is waited for before the pictures. OWN=1: those who came from elsewhere are left out, so the planet's own people show. WAIT: seconds a picture may take.
const { chromium } = require('playwright'), http = require('http'), fs = require('fs'), path = require('path');
const size = [+(process.env.W || 1280), +(process.env.H || 720)], root = process.env.SITE, repo = path.join(__dirname, '../..'), T = { '.js': 'text/javascript', '.wasm': 'application/wasm', '.html': 'text/html', '.json': 'application/json', '.jpg': 'image/jpeg', '.png': 'image/png', '.webp': 'image/webp' };
const server = http.createServer((q, r) => { const u = decodeURIComponent(q.url.split('?')[0]), f = u.startsWith('/solar/') ? path.join(repo, 'examples', u) : path.join(root, u); fs.readFile(f, (e, d) => { r.writeHead(e ? 404 : 200, { 'content-type': T[path.extname(f)] || 'application/octet-stream' }); r.end(d); }); }).listen(0, async () => {
  const [id, year, ...shots] = process.argv.slice(2), { systems } = JSON.parse(fs.readFileSync(path.join(repo, 'examples/site/alien/systems.json'))), system = systems.find(s => s.planets.some(p => p.id === id)), wait = 1000 * (+process.env.WAIT || 240); if (!system) { console.error('no such planet'); process.exit(2); }
  if (process.env.OWN) for (const k of ['folk', 'homes', 'small']) delete system.planets.find(p => p.id === id).numbers[k];
  const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }), p = await b.newPage({ viewport: { width: size[0] / 4 | 0, height: size[1] / 4 | 0 } }), t0 = Date.now(), at = () => ((Date.now() - t0) / 1000).toFixed(0) + ' s';
  p.on('console', m => { const t = m.text(); if (!/404/.test(t)) console.log('>', t.slice(0, 500)); }); p.on('pageerror', e => console.log('!', e.message));
  await p.goto(`http://localhost:${server.address().port}/index.html?body=moon&lean=${process.env.LEAN || 0}`); await p.waitForFunction('window.view', null, { timeout: 60000 }); await p.addStyleTag({ content: 'body>*:not(canvas),body>*:not(canvas) *{visibility:hidden!important}' });
  await p.evaluate(async s => { await view.system(s); }, system); await p.evaluate(i => { view.show(i, false); }, id); await p.waitForFunction(i => view.state().body === i, id, { timeout: wait }); console.log(at(), 'there');
  await p.evaluate('view.sharp(1)');
  const town = await p.evaluate(([i, year, index, way, found, who]) => view.folktown(i, { year, index, way, who, homes: h => { window.homes = h.stage; console.log('homes: ' + h.stage + ' ' + (performance.now() / 1000).toFixed(1) + ' s'); }, found: found && Uint8Array.from(atob(found), c => c.charCodeAt(0)) }), [id, +year, +(process.env.INDEX || 0), +(process.env.WAY ?? -1), process.env.FOUND ? fs.readFileSync(process.env.FOUND, 'base64') : null, process.env.WHO ?? null]); console.log(at(), JSON.stringify(town)); if (!town) process.exit(1);
  if (process.env.UNTIL) await p.waitForFunction(u => window.homes === u || window.homes === 'done', process.env.UNTIL, { timeout: 1200000, polling: 1000 });
  for (const l of (process.env.LAYER || '').split(',').filter(Boolean)) await p.evaluate(l => view.layer(l, false), l);
  for (let i = 0; i + 1 < shots.length; i += 2) {
    const [hour, east, north, distance, tilt, heading] = shots[i + 1].split(' ').map(Number), k = 180 / Math.PI / (system.planets.find(p => p.id === id).numbers.radiusKm * 1000), lat = town.lat + north * k, lon = town.lon + east * k / Math.cos(town.lat / 180 * Math.PI);
    await p.evaluate(([body, lat, lon, distance, tilt, heading, sun]) => { view.go({ body, lat, lon, distance, tilt, heading }); view.sunOver(0, sun); }, [id, lat, lon, distance, tilt, heading, ((lon - (hour - 12) * 15 + 540) % 360) - 180]);
    const tick = setInterval(() => p.evaluate('({ ...view.townState(), share: view.state().share, altitude: view.state().altitude, tiles: view.state().tiles, waits: view.waits(), lost: view.lost })').then(q => console.log(at(), JSON.stringify(q)), () => {}), 30000);
    // At a quarter of the size first: a frame drawn without a video card takes seconds, and the bodies come frame by frame. Then what the whole picture still wants.
    for (const part of [4, 1]) { await p.setViewportSize({ width: size[0] / part | 0, height: size[1] / part | 0 }); await p.waitForTimeout(3000);
      try { await p.waitForFunction('(() => { const s = view.state(), t = view.townState(); return !s.flying && s.share >= .97 && t && t.ready >= .99 && (t.bodies === undefined || t.bodies >= 5); })()', null, { timeout: wait, polling: 1000 }); } catch (e) { console.log('not settled'); } }
    clearInterval(tick);
    await p.waitForTimeout(1000 * (+process.env.STAY || 20)); console.log(at(), shots[i], JSON.stringify(await p.evaluate('({ ...view.townState(), share: view.state().share, altitude: view.state().altitude, ms: view.ms, lost: view.lost, beasts: view.beasts_(), waits: view.waits() })')));
    await p.screenshot({ path: path.join(process.env.OUT || '.', shots[i] + '.jpg'), type: 'jpeg', quality: 90, timeout: 180000 });
  }
  await b.close(); process.exit(0);
});
