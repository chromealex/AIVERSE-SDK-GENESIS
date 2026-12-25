// node tools/site/journal_worlds.js URL [life-aera,...] > examples/site/journal.json: how much there is to be found on the finished worlds, for those who have not been there yet
// (docs/journal.md). URL is a running site: a built one, or tools/bench/site_serve.mjs. The page flies to every world and the journal itself says how many kinds and places it has
// there, so run it again when the animals, the plants or the places change. With names only these are asked, the others stay as the file has them. The solar system without animals
// needs no numbers: its places are known by the page.
const { chromium } = require('playwright'), fs = require('fs'), path = require('path'), file = path.join(__dirname, '../../examples/site/journal.json');
const alive = new Set(JSON.parse(fs.readFileSync(path.join(__dirname, '../../examples/site/alien/systems.json'))).systems.flatMap(s => s.planets.flatMap(p => [p, ...p.moons || []])).filter(p => p.numbers && (p.numbers.stage === 'animals' || p.numbers.cast)).map(p => p.id));      // whose animals the scene makes
const wait = ms => new Promise(ok => setTimeout(ok, ms)), LANES = 3;      // pages side by side
(async () => {
  const url = process.argv[2].replace(/[#/]*$/, '/'), old = fs.existsSync(file) ? JSON.parse(fs.readFileSync(file)) : {}, out = {}, b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const open = async id => { const c = await b.newContext({ viewport: { width: 480, height: 300 } }), p = await c.newPage(); p.setDefaultTimeout(240000); await p.addInitScript(() => { addEventListener('genesis:land', e => { window.seen = e.detail; }); addEventListener('genesis:kinds', e => { (window.bred = window.bred || {})[e.detail.body] = true; }); }); await p.goto(url + '#' + id); await p.waitForFunction(() => window.GENESIS_EXPLORE && window.GENESIS_JOURNAL); return p; };
  const first = await open('earth'); await first.waitForFunction(() => window.GenesisAlien && ['life', 'films'].every(s => GENESIS_EXPLORE.worlds.some(w => w.set === s)));      // those come after the page itself
  const all = process.argv[3] ? process.argv[3].split(',') : await first.evaluate(() => GENESIS_EXPLORE.worlds.filter(w => !w.like && !w.cat && /^(planet|moon)$/.test(w.kind) && (w.atlas || w.set === 'films' || w.set === 'life' && window.GenesisAlien.LIFE[w.id])).map(w => w.id));
  if (process.argv[3]) Object.assign(out, old); await first.context().close(); const todo = all.slice();
  await Promise.all(Array.from({ length: Math.min(LANES, todo.length) }, async () => {
    for (let id; id = todo.shift();) {
      let p = null; try {
        p = await open(id); await p.waitForFunction(k => window.seen && window.seen.world.id === k, id);
        // Until nothing has come for a while: the maps first, then the animals made from the numbers, those of the sea and the places.
        let n = null, still = 0; for (let k = 0; k < 130 && still < 8; k++) { await wait(2000); const q = await p.evaluate(([k, bred]) => { const w = GENESIS_JOURNAL.worlds.find(q => q.key === k), s = GENESIS_EXPLORE.at && GENESIS_EXPLORE.worlds.find(w => w.id === k), due = bred && !(window.bred || {})[k]; return JSON.stringify([w ? w.n : {}, !!due, !!(s && s.wonders)]); }, [id, alive.has(id)]); still = q === n && !JSON.parse(q)[1] ? still + 1 : 0; n = q; }
        const [q, due] = JSON.parse(n); if (due) throw new Error('its animals never came'); const kept = Object.fromEntries(Object.entries(q).filter(([, v]) => v)); if (Object.keys(kept).length) out[id] = kept; else delete out[id]; console.error(id, JSON.stringify(kept));
      } catch (e) { console.error(id, 'FAILED', e.message.split('\n')[0]); process.exitCode = 1; if (old[id]) out[id] = old[id]; }
      if (p) await p.context().close();
    }
  }));
  console.log('{\n' + Object.keys(out).sort().map(k => `"${k}": ${JSON.stringify(out[k])}`).join(',\n') + '\n}'); await b.close();
})();
