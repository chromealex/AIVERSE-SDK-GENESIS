// The desktop application without its window: the same files and the same answers as GENESIS.swift gives, for checks in the cloud and on other systems.
//
//   node tools/desktop/serve.mjs DATA [port] [--net]
//
// far/heights/terrarium/z/x/y.png   the tile and its sources in x-amz-meta-x-imagery-sources; one that is not at hand comes from the net, and without
//                                   a net the answer is empty with "up:Z" there: the nearest wider tile at hand has the zoom Z
// far/map/...                       Overture Maps by ranges; without a net 404
// far/aircraft.bin                  the newest snapshot, without a net the one of the build
import http from 'node:http'; import fs from 'node:fs'; import path from 'node:path';
const args = process.argv.slice(2), net = args.includes('--net'), [root, port = 47151] = args.filter(a => a !== '--net');
const TYPES = { html: 'text/html; charset=utf-8', js: 'text/javascript; charset=utf-8', css: 'text/css; charset=utf-8', json: 'application/json', wasm: 'application/wasm', svg: 'image/svg+xml', webp: 'image/webp', jpg: 'image/jpeg', png: 'image/png', mp3: 'audio/mpeg', woff2: 'font/woff2', txt: 'text/plain; charset=utf-8' };
const far = path.join(root, 'far'), sources = new Map(); for (const [by, list] of Object.entries(JSON.parse(fs.readFileSync(path.join(far, 'heights/sources.json'))))) for (const t of list) sources.set(t, by);
const FAR = { heights: 'https://s3.amazonaws.com/elevation-tiles-prod/', map: 'https://overturemaps-extras-us-west-2.s3.us-west-2.amazonaws.com/', 'aircraft.bin': 'https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/aircraft/aircraft.bin' };
const ask = async (url, range) => { if (!net) return null; try { const r = await fetch(url, { headers: range ? { Range: range } : {}, signal: AbortSignal.timeout(6000) }); return r.ok ? r : null; } catch { return null; } };
const send = (a, code, head, body) => { a.writeHead(code, { 'cache-control': 'no-store', ...head }); a.end(body); };
http.createServer(async (q, a) => {
  const u = new URL(q.url, 'http://x'); let p = decodeURIComponent(u.pathname); if (p.endsWith('/')) p += p.startsWith('/far/') ? '' : 'index.html';
  const f = path.join(root, path.normalize(p)), [, first, kind, ...rest] = p.split('/');
  if (first === 'far' && kind === 'heights') {
    const t = /^terrarium\/(\d+)\/(\d+)\/(\d+)\.png$/.exec(rest.join('/')); if (!t) return send(a, 404, {}); let [z, x, y] = t.slice(1).map(Number), by = sources.get(`${z}/${x}/${y}`);
    if (by !== undefined) return send(a, 200, { 'content-type': 'image/png', 'x-amz-meta-x-imagery-sources': by }, fs.readFileSync(f));
    const r = await ask(FAR.heights + rest.join('/')); if (r) return send(a, 200, { 'content-type': 'image/png', 'x-amz-meta-x-imagery-sources': r.headers.get('x-amz-meta-x-imagery-sources') || '' }, Buffer.from(await r.arrayBuffer()));
    while (z > 0 && !sources.has(`${z}/${x}/${y}`)) { z--; x >>= 1; y >>= 1; } return send(a, 200, { 'x-amz-meta-x-imagery-sources': 'up:' + z }, '');
  }
  if (first === 'far' && kind === 'map') { const r = await ask(FAR.map + rest.join('/') + u.search, q.headers.range); return r ? send(a, r.status, {}, Buffer.from(await r.arrayBuffer())) : send(a, 404, {}); }
  if (first === 'far' && kind === 'aircraft.bin') { const r = await ask(FAR[kind]); if (r) return send(a, 200, {}, Buffer.from(await r.arrayBuffer())); }
  fs.stat(f, (e, s) => {
    if (e || !s.isFile()) { console.log('404 ' + p); return send(a, 404, {}); }
    const head = { 'content-type': TYPES[path.extname(f).slice(1)] || 'application/octet-stream', 'accept-ranges': 'bytes' }, r = /^bytes=(\d+)-(\d*)$/.exec(q.headers.range || '');
    if (!r) { a.writeHead(200, { 'cache-control': 'no-store', ...head, 'content-length': s.size }); return fs.createReadStream(f).pipe(a); }
    const from = +r[1], to = Math.min(r[2] ? +r[2] : s.size - 1, s.size - 1); if (from > to) return send(a, 416, { 'content-range': `bytes */${s.size}` });
    a.writeHead(206, { 'cache-control': 'no-store', ...head, 'content-length': to - from + 1, 'content-range': `bytes ${from}-${to}/${s.size}` }); fs.createReadStream(f, { start: from, end: to }).pipe(a);
  });
}).listen(+port, '127.0.0.1', () => console.log(`http://127.0.0.1:${port}/` + (net ? '' : ' without a net')));
