// node tools/world/alien_places.js SITE [life-nox,...] [nox.rotor,...] > examples/site/alien/places.json: where the creatures of «Неземная жизнь» stand (docs/alien-systems.md).
// SITE is a finished site (examples/site.py), or the address of tools/bench/site_serve.mjs. The scene itself is asked for the nearest herd of every kind from six places of each planet, so run it again
// after a change of the ground, the seeds or fauna.json. Rows [lat, lon, distance, tilt]; the first three are a third of the planet apart.
const { chromium } = require('playwright'), http = require('http'), fs = require('fs'), path = require('path'), live = /^http/.test(process.argv[2]), root = path.resolve(process.argv[2]);
const TYPE = { '.js': 'text/javascript', '.wasm': 'application/wasm', '.html': 'text/html', '.json': 'application/json', '.css': 'text/css', '.svg': 'image/svg+xml', '.webp': 'image/webp' };
const server = http.createServer((q, r) => { let f = path.join(root, decodeURIComponent(q.url.split('?')[0])); if (f.endsWith('/')) f += 'index.html'; fs.readFile(f, (e, d) => { r.writeHead(e ? 404 : 200, { 'content-type': TYPE[path.extname(f)] || 'application/octet-stream' }); r.end(d); }); });
server.listen(0, '127.0.0.1', async () => {
  const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }), out = {};
  const { systems } = JSON.parse(fs.readFileSync(live ? path.join(__dirname, '../../examples/site/alien/systems.json') : path.join(root, 'alien/systems.json'))), worlds = systems.flatMap(s => s.planets.flatMap(p => [p, ...p.moons || []])).filter(w => w.numbers && (w.numbers.stage === 'animals' || w.numbers.cast));
  for (const id of (process.argv[3] || worlds.map(w => w.id).join()).split(',')) {
    const p = await b.newPage({ viewport: { width: 320, height: 200 } }), body = worlds.find(q => q.id === id), locked = body.numbers.locked;
    await p.addInitScript(() => addEventListener('genesis:land', e => { window.seen = e.detail; }));
    await p.goto(`${live ? process.argv[2].replace(/\/$/, '') : 'http://127.0.0.1:' + server.address().port}/#${id}`); await p.waitForFunction(k => window.seen && window.seen.world.id === k && window.seen.view.fauna && window.seen.view.fauna.kinds.some(q => q.made), id, { timeout: 240000 });
    const from = locked ? [[8, -38], [30, 14], [-32, 30], [-12, 40], [34, -28], [-34, -20]] : [[12, 0], [-14, 120], [20, -120], [-30, 60], [34, 180], [-24, -60]];
    const kinds = await p.evaluate(() => window.seen.view.fauna.kinds.map(({ file, made }) => ({ file, made })));
    for (const k of kinds.filter(k => !process.argv[4] || process.argv[4].split(',').some(f => k.file.startsWith(f)))) {
      const rows = out[k.file] = [];
      for (const [lat, lon] of k.made ? from.slice(0, 3) : from) {      // three places are enough for each of the many that are made from the numbers
        // Asked again from what it found: the page does so on the way, and a flock that is good to see from afar may not be the one named from beside it.
        let h = null; for (let a = { lat, lon }, i = 0; i < 6; i++) { const g = await p.evaluate(([f, a]) => Promise.race([window.seen.view.fauna.find(f, a), new Promise(r => setTimeout(r, 90000, null))]), [k.file, a]); if (!g) break; const same = h && Math.hypot(g.lat - h.lat, g.lon - h.lon) < 1e-5; h = g; if (same) break; a = { lat: g.lat, lon: g.lon }; }
        if (!h) { console.error('nobody', k.file, lat, lon); continue; }
        const row = [+h.lat.toFixed(6), +h.lon.toFixed(6), +h.distance.toFixed(1), h.tilt]; if (!rows.some(r => r[0] === row[0] && r[1] === row[1])) rows.push(row);
      }
      console.error(k.file, rows.length, JSON.stringify(rows[0]));
    }
    await p.close();
  }
  console.log('{\n' + Object.entries(out).map(([k, v]) => `"${k}": ${JSON.stringify(v)}`).join(',\n') + '\n}'); await b.close(); process.exit(0);
});
