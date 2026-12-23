// The site from the sources, without building it: examples/site and its neighbours, the scene of examples/world/build.sh, and what only a build makes
// (site.js, the globes of the atlas) from a clone of gh-pages.
//   git clone --depth 1 --filter=blob:none --no-checkout -b gh-pages https://github.com/chromealex/aiverse-sdk-genesis GH
//   node tools/bench/site_serve.mjs WORLD GH [port]
import http from 'node:http'; import fs from 'node:fs'; import path from 'node:path'; import { execFileSync } from 'node:child_process'; import { fileURLToPath } from 'node:url';
const R = path.join(path.dirname(fileURLToPath(import.meta.url)), '../../examples/'), [W, G, port = 8099] = process.argv.slice(2), kept = {};
const TYPE = { html: 'text/html', js: 'text/javascript', css: 'text/css', json: 'application/json', wasm: 'application/wasm', svg: 'image/svg+xml', webp: 'image/webp', jpg: 'image/jpeg', png: 'image/png' };
http.createServer((q, a) => {
  const no = () => { a.writeHead(404); a.end(); }, u = decodeURIComponent(q.url.split('?')[0]).slice(1) || 'index.html'; if (u.includes('..')) return no();
  const m = /^(atlas|solar|catalog|craft|places|world)\/(.*)$/.exec(u), f = (m ? m[1] === 'world' ? [path.join(W, m[2])] : [R + u] : [R + 'site/' + u]).find(x => fs.existsSync(x) && fs.statSync(x).isFile()); let b;
  try { b = f ? fs.readFileSync(f) : kept[u] = kept[u] || execFileSync('git', ['-C', G, 'show', 'HEAD:' + u], { maxBuffer: 1e9, stdio: ['ignore', 'pipe', 'ignore'] }); } catch { return no(); }
  const h = { 'content-type': TYPE[u.split('.').pop()] || 'application/octet-stream', 'accept-ranges': 'bytes' }, r = /bytes=(\d+)-(\d*)/.exec(q.headers.range || ''); if (!r) { a.writeHead(200, h); a.end(b); return; }
  const s = +r[1], e = Math.min(b.length - 1, r[2] ? +r[2] : 1e12); h['content-range'] = `bytes ${s}-${e}/${b.length}`; a.writeHead(206, h); a.end(b.subarray(s, e + 1));
}).listen(+port, '127.0.0.1', () => console.log(`http://127.0.0.1:${port}/`));
