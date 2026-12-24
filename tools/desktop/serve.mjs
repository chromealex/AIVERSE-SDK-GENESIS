// The desktop application without its window: the same files and the same answers as GENESIS.swift gives, for checks in the cloud and on other systems.
//
//   node tools/desktop/serve.mjs DATA [port] [--net] [--late MS]      --late: a net that answers later by so much
//
// far/heights/terrarium/z/x/y.png   the tile and its sources in x-amz-meta-x-imagery-sources: from a quick net as the archive has it, else unpacked from
//                                   relief.bin, 196608 bytes of red, green, blue; SHELF names the program for it (shelf.cpp with PIPE)
// far/town/theme/z/x/y              houses, ways and ground out of towns.bin, x-kind says `whole` or `light` (Shelf.h)
// far/map/...                       Overture Maps by ranges; without a net 404
// far/aircraft.bin                  the newest snapshot, without a net the one of the build
import http from 'node:http'; import fs from 'node:fs'; import path from 'node:path'; import zlib from 'node:zlib'; import { spawn } from 'node:child_process';
const args = process.argv.slice(2), late = args.indexOf('--late'), wait = late < 0 ? 0 : +args.splice(late, 2)[1], net = args.includes('--net'), [root, port = 47151] = args.filter(a => a !== '--net');
const TYPES = { html: 'text/html; charset=utf-8', js: 'text/javascript; charset=utf-8', css: 'text/css; charset=utf-8', json: 'application/json', wasm: 'application/wasm', svg: 'image/svg+xml', webp: 'image/webp', jpg: 'image/jpeg', png: 'image/png', mp3: 'audio/mpeg', woff2: 'font/woff2', txt: 'text/plain; charset=utf-8' };
const shelf = spawn(process.env.SHELF || '/tmp/rl/shelf', [path.join(root, 'far/relief.bin'), path.join(root, 'far/towns.bin')], { stdio: ['pipe', 'pipe', 'inherit'] }), asks = []; let had = [], much = 0;
shelf.stdout.on('data', b => { had.push(b); much += b.length; while (asks.length) { const all = had.length > 1 ? Buffer.concat(had) : had[0], n = all.indexOf(10); had = [all]; if (n < 0) return; const [size, ...by] = all.subarray(0, n).toString().split(' '), to = n + 1 + +size; if (all.length < to) return; had = [all.subarray(to)]; much = had[0].length; asks.shift()([by.join(' '), all.subarray(n + 1, to)]); } });
const kept = (...q) => new Promise(f => { asks.push(f); shelf.stdin.write(q.join(' ') + '\n'); });
const FAR = { heights: 'https://s3.amazonaws.com/elevation-tiles-prod/', map: 'https://overturemaps-extras-us-west-2.s3.us-west-2.amazonaws.com/', 'aircraft.bin': 'https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/aircraft/aircraft.bin' };
// The disk answers until the net has shown that it is quick (class Net in GENESIS.swift).
let trust = 0, quick = false, trying = false, tried = 0, asked = 0; const PROMPT = 400, PATIENCE = 1500;
const judge = ms => { trust = ms < PROMPT ? Math.min(4, trust + 1) : Math.max(0, trust - 1); if (!trust && quick) { quick = false; console.log('the net is slow'); } };
const bring = async (url, range, most) => { const t = Date.now(); try { await new Promise(f => setTimeout(f, Math.min(wait, most))); const r = await fetch(url, { headers: range ? { Range: range } : {}, signal: AbortSignal.timeout(Math.max(1, most - wait)) }), body = Buffer.from(await r.arrayBuffer()); judge(Date.now() - t); return r.ok ? { status: r.status, by: r.headers.get('x-amz-meta-x-imagery-sources') || '', body } : null; } catch { judge(1e5); return null; } };
if (net) (async () => { for (let n = 4; n > 0; n--) await bring(`${FAR.heights}terrarium/${n}/1/1.png`, undefined, 20000); })();
const ask = async (url, range) => {
  if (!net) return null; const now = Date.now(); if (!quick && trust === 4 && now - asked > 5000) { quick = true; console.log('the net is quick'); } asked = now; if (quick) return bring(url, range, PATIENCE);
  if (!trying && Date.now() - tried > 3000) { trying = true; tried = Date.now(); bring(url, range, 20000).finally(() => { trying = false; }); } return null;
};
const send = (a, code, head, body) => { a.writeHead(code, { 'cache-control': 'no-store', ...head }); a.end(body); };
http.createServer(async (q, a) => {
  const u = new URL(q.url, 'http://x'); let p = decodeURIComponent(u.pathname); if (p.endsWith('/')) p += p.startsWith('/far/') ? '' : 'index.html';
  const f = path.join(root, path.normalize(p)), [, first, kind, ...rest] = p.split('/');
  if (first === 'far' && kind === 'heights') {
    const t = /^terrarium\/(\d+)\/(\d+)\/(\d+)\.png$/.exec(rest.join('/')); if (!t) return send(a, 404, {}); 
    const r = await ask(FAR.heights + rest.join('/')); if (r) return send(a, 200, { 'content-type': 'image/png', 'x-amz-meta-x-imagery-sources': r.by }, r.body);
    const [by, raw] = await kept('h', ...t.slice(1).map(Number)); return send(a, 200, { 'x-amz-meta-x-imagery-sources': by }, raw);
  }
  if (first === 'far' && kind === 'town') {
    const t = ['buildings', 'transportation', 'base'].indexOf(rest[0]), n = rest.slice(1).map(Number); if (t < 0 || n.length !== 3 || !n.every(Number.isInteger)) return send(a, 404, {});
    const [by, raw] = await kept('t', t, ...n); return send(a, 200, { 'x-kind': ['', 'whole', 'light'][+by] }, raw);
  }
  if (first === 'far' && kind === 'map') { const r = await ask(FAR.map + rest.join('/') + u.search, q.headers.range); return r ? send(a, r.status, {}, r.body) : send(a, 404, {}); }
  if (first === 'far' && kind === 'aircraft.bin') { const r = await ask(FAR[kind]); if (r) return send(a, 200, {}, r.body); }
  fs.stat(f, (e, s) => {
    const head = { 'content-type': TYPES[path.extname(f).slice(1)] || 'application/octet-stream', 'accept-ranges': 'bytes' }, r = /^bytes=(\d+)-(\d*)$/.exec(q.headers.range || '');
    if (e && fs.existsSync(f + '.pressed')) {      // packed by bundle.py
      const d = zlib.inflateRawSync(fs.readFileSync(f + '.pressed')); if (!r) return send(a, 200, head, d); const from = +r[1], to = Math.min(r[2] ? +r[2] : d.length - 1, d.length - 1);
      return from > to ? send(a, 416, { 'content-range': `bytes */${d.length}` }) : send(a, 206, { ...head, 'content-range': `bytes ${from}-${to}/${d.length}` }, d.subarray(from, to + 1));
    }
    if (e || !s.isFile()) { console.log('404 ' + p); return send(a, 404, {}); }
    if (!r) { a.writeHead(200, { 'cache-control': 'no-store', ...head, 'content-length': s.size }); return fs.createReadStream(f).pipe(a); }
    const from = +r[1], to = Math.min(r[2] ? +r[2] : s.size - 1, s.size - 1); if (from > to) return send(a, 416, { 'content-range': `bytes */${s.size}` });
    a.writeHead(206, { 'cache-control': 'no-store', ...head, 'content-length': to - from + 1, 'content-range': `bytes ${from}-${to}/${s.size}` }); fs.createReadStream(f, { start: from, end: to }).pipe(a);
  });
}).listen(+port, '127.0.0.1', () => console.log(`http://127.0.0.1:${port}/` + (net ? '' : ' without a net')));
