// Houses that stand on the invented planets until those of the visitor's own people are found: looked for beforehand, for a visitor who does not exist, by the same search as in the page (homes-pool.js).
//   node tools/world/ready.mjs FOLDER PLANETS.json [life-vihor,life-aera]
// FOLDER: where build.sh put the viewer, or only homes.js, homes.wasm. PLANETS: a systems.json with their numbers; without names all whose animals include somebody who builds. Out: examples/world/ready/ID.houses.gz.
import { createRequire } from 'node:module'; import fs from 'node:fs'; import http from 'node:http'; import path from 'node:path'; import { fileURLToPath } from 'node:url'; import { gzipSync } from 'node:zlib';
const [folder, planets, names] = process.argv.slice(2), src = path.join(path.dirname(fileURLToPath(import.meta.url)), '../../examples/world'), out = path.join(src, 'ready'), YEAR = 0, WHO = 'ready';
if (!folder || !planets) { console.error('node tools/world/ready.mjs FOLDER PLANETS.json [life-vihor,life-aera]'); process.exit(2); }
const asked = JSON.parse(fs.readFileSync(planets, 'utf8')).systems.flatMap(s => s.planets).filter(p => p.numbers && (names ? names.split(',').includes(p.id) : p.numbers.stage === 'animals' && !p.numbers.hive && !p.numbers.small));
const kinds = { '.js': 'text/javascript', '.wasm': 'application/wasm' }, page = '<!doctype html><title>ready</title><script src="homes-pool.js"></script>';
const server = http.createServer((q, a) => { const f = path.basename(q.url.split('?')[0]), at = [src, folder].map(d => path.join(d, f)).find(p => f && fs.existsSync(p) && fs.statSync(p).isFile()); if (!f) return a.writeHead(200, { 'content-type': 'text/html' }).end(page); if (!at) return a.writeHead(404).end(); a.writeHead(200, { 'content-type': kinds[path.extname(f)] || 'application/octet-stream' }).end(fs.readFileSync(at)); });
await new Promise(ok => server.listen(0, '127.0.0.1', ok));
const { chromium } = createRequire(import.meta.url)('playwright'), browser = await chromium.launch(), tab = await browser.newPage(); await tab.goto(`http://127.0.0.1:${server.address().port}/`); fs.mkdirSync(out, { recursive: true });
for (const p of asked) {
  const o = await tab.evaluate(([numbers, who, year]) => new Promise(ok => { window.pool ||= GenesisHomesPool({ wasm: WebAssembly.compileStreaming(fetch('homes.wasm')) }); pool.ask({ numbers, who, year }, m => { if (m.stage === 'nobody' || m.stage === 'none') ok(null); if (m.stage !== 'done') return; let s = ''; for (let i = 0; i < m.houses.length; i += 8192) s += String.fromCharCode(...m.houses.subarray(i, i + 8192)); ok(btoa(s)); }); }), [JSON.stringify(p.numbers.folk || p.numbers.homes || p.numbers.cast ? p.numbers : { ...p.numbers, who: WHO, upright: true, strange: true, lives: true }), WHO, YEAR]      // as own.js has it
  );
  if (!o) { console.log(p.id + ': no houses'); continue; } const b = Buffer.from(o, 'base64'), z = gzipSync(b, { level: 9 }); fs.writeFileSync(path.join(out, p.id + '.houses.gz'), z); console.log(`${p.id}: ${b.length} bytes, packed ${z.length}`);
}
await browser.close(); server.close();
