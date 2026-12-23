// node tools/world/alien_places.js SITE > examples/site/alien/places.json: where the creatures of «Неземная жизнь» stand (docs/alien-systems.md).
// SITE is a finished site (examples/site.py). The scene itself is asked for the nearest herd of every kind from six places of each planet, so run it again
// after a change of the ground, the seeds or fauna.json. Rows [lat, lon, distance, tilt]; the first three are a third of the planet apart.
const { chromium } = require('playwright'), http = require('http'), fs = require('fs'), path = require('path'), root = path.resolve(process.argv[2]);
const TYPE = { '.js': 'text/javascript', '.wasm': 'application/wasm', '.html': 'text/html', '.json': 'application/json', '.css': 'text/css', '.svg': 'image/svg+xml', '.webp': 'image/webp' };
const server = http.createServer((q, r) => { let f = path.join(root, decodeURIComponent(q.url.split('?')[0])); if (f.endsWith('/')) f += 'index.html'; fs.readFile(f, (e, d) => { r.writeHead(e ? 404 : 200, { 'content-type': TYPE[path.extname(f)] || 'application/octet-stream' }); r.end(d); }); });
server.listen(0, '127.0.0.1', async () => {
  const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }), out = {};
  const { planets } = JSON.parse(fs.readFileSync(path.join(root, 'world/animals/fauna.json'))), { systems } = JSON.parse(fs.readFileSync(path.join(root, 'alien/systems.json')));
  for (const id of (process.argv[3] || Object.keys(planets).filter(k => k.startsWith('life-')).join()).split(',')) {
    const p = await b.newPage({ viewport: { width: 840, height: 520 } }), body = systems.flatMap(s => s.planets).find(q => q.id === id), locked = body.numbers.locked;
    await p.addInitScript(() => addEventListener('genesis:land', e => { window.seen = e.detail; }));
    await p.goto(`http://127.0.0.1:${server.address().port}/#${id}`); await p.waitForFunction(k => window.seen && window.seen.world.id === k && window.seen.view.fauna, id, { timeout: 240000 });
    const from = locked ? [[8, -38], [30, 14], [-32, 30], [-12, 40], [34, -28], [-34, -20]] : [[12, 0], [-14, 120], [20, -120], [-30, 60], [34, 180], [-24, -60]];
    for (const k of planets[id].kinds) {
      const rows = out[k.file] = [];
      for (const [lat, lon] of from) {
        const h = await p.evaluate(([f, a]) => window.seen.view.fauna.find(f, a), [k.file, { lat, lon }]); if (!h) { console.error('nobody', k.file, lat, lon); continue; }
        const row = [+h.lat.toFixed(6), +h.lon.toFixed(6), +h.distance.toFixed(1), h.tilt]; if (!rows.some(r => r[0] === row[0] && r[1] === row[1])) rows.push(row);
      }
      console.error(k.file, rows.length, JSON.stringify(rows[0]));
    }
    await p.close();
  }
  console.log('{\n' + Object.entries(out).map(([k, v]) => `"${k}": ${JSON.stringify(v)}`).join(',\n') + '\n}'); await b.close(); process.exit(0);
});
