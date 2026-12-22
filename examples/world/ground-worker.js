// One worker of the ground: keeps the maps of the bodies it was given and answers with sheets.
'use strict';
importScripts('ground.js');
let ground = null; const bodies = {};
const ready = GenesisGround().then(m => { ground = m; });
async function pixels(blob, most) {
  const image = await createImageBitmap(blob, { premultiplyAlpha: 'none', colorSpaceConversion: 'none' }), k = Math.min(1, most / image.width), c = new OffscreenCanvas(image.width * k, image.height * k), g = c.getContext('2d', { willReadFrequently: true });
  g.drawImage(image, 0, 0, c.width, c.height); const out = g.getImageData(0, 0, c.width, c.height); image.close(); c.width = c.height = 1; return out;      // a worker collects its litter late
}

// Measured heights: planet/Heights.h names what a tile lacks, here it is downloaded and unpacked.
const SERVERS = ['https://s3.amazonaws.com/elevation-tiles-prod/', 'https://elevation-tiles-prod-eu.s3.eu-central-1.amazonaws.com/'];
const measured = {}, loading = new Map(); let server = 0, quiet = 0, bad = 0;
const inflate = async b => new Uint8Array(await new Response(new Blob([b]).stream().pipeThrough(new DecompressionStream('deflate'))).arrayBuffer());
const put = a => { const p = ground._malloc(a.byteLength); ground.HEAPU8.set(a, p); return p; }, text = s => put(new TextEncoder().encode(s + '\0'));
const held = (list, call) => { const p = list.map(a => typeof a === 'string' ? text(a) : put(a)); try { return call(...p); } finally { p.forEach(q => ground._free(q)); } };
async function load(url) { const stop = new AbortController(), t = setTimeout(() => stop.abort(), 15000); try { const r = await fetch(url, { signal: stop.signal, cache: 'force-cache' }); if (!r.ok) throw new Error(url + ': ' + r.status); return [new Uint8Array(await r.arrayBuffer()), r.headers.get('x-amz-meta-x-imagery-sources') || '']; } finally { clearTimeout(t); } }
// PNG by hand: a canvas may round, and every unit here is metres.
async function png(b) {
  const d = new DataView(b.buffer), parts = []; let p = 8, ch = 3;
  while (p < b.length) { const n = d.getUint32(p), k = d.getUint32(p + 4); if (k === 0x49484452) { const type = d.getUint8(p + 17); if (d.getUint32(p + 8) !== 256 || d.getUint32(p + 12) !== 256 || d.getUint8(p + 16) !== 8 || (type !== 2 && type !== 6) || d.getUint8(p + 20)) throw new Error('PNG kind'); ch = type === 6 ? 4 : 3; } else if (k === 0x49444154) parts.push(b.subarray(p + 8, p + 8 + n)); else if (k === 0x49454e44) break; p += n + 12; }
  const raw = await inflate(new Blob(parts)), row = 256 * ch, out = new Uint8Array(row * 256); let up = new Uint8Array(row), at = 0; if (raw.length < 256 * (row + 1)) throw new Error('PNG size');
  for (let y = 0; y < 256; y++) {
    const f = raw[at++], line = raw.subarray(at, at + row); at += row;
    if (f === 1) for (let x = ch; x < row; x++) line[x] += line[x - ch];
    else if (f === 2) for (let x = 0; x < row; x++) line[x] += up[x];
    else if (f === 3) for (let x = 0; x < row; x++) line[x] += ((x < ch ? 0 : line[x - ch]) + up[x]) >> 1;
    else if (f === 4) for (let x = 0; x < row; x++) { const a = x < ch ? 0 : line[x - ch], b = up[x], c = x < ch ? 0 : up[x - ch], q = a + b - c, pa = Math.abs(q - a), pb = Math.abs(q - b), pc = Math.abs(q - c); line[x] += pa <= pb && pa <= pc ? a : pb <= pc ? b : c; }
    up = line; out.set(line, y * row);
  }
  return out;
}
/// A piece of a file; from a server that knows no ranges the whole of it, once.
const wholes = {};
async function part(url, from, size) {
  if (!wholes[url]) { const r = await fetch(url, { headers: { Range: `bytes=${from}-${from + size - 1}` } }); if (r.status === 206) return new Uint8Array(await r.arrayBuffer()); if (!r.ok) throw new Error(url + ': ' + r.status); wholes[url] = r.arrayBuffer(); }
  return new Uint8Array(await wholes[url], from, size);
}
function bring(body, name) {
  const key = body + ' ' + name; let t = loading.get(key); if (t) return t;
  t = (async () => {
    if (name.startsWith('lola/')) { const [, id, from, size] = name.split('/').map(Number), raw = await inflate(await part(measured[body] + 'heights.bin', from, size)); held([raw], p => ground._world_moon_piece(bodies[body], id, p, raw.length)); return; }
    if (name.startsWith('ice/')) { const raw = await inflate((await load(measured[body] + name + '.bin'))[0]); held([name.slice(4), raw], (n, p) => ground._world_ice(bodies[body], n, p, raw.length)); return; }
    let got; try { got = await load(SERVERS[server] + name + '.png'); } catch (e) { server = 1 - server; got = await load(SERVERS[server] + name + '.png'); }
    const raw = await png(got[0]), [, z, x, y] = name.split('/').map(Number); held([raw, got[1]], (p, n) => ground._world_terrain(bodies[body], z, x, y, p, raw.length, n));
  })().finally(() => loading.delete(key));
  loading.set(key, t); return t;
}
/// Everything the tile needs is at hand, or the net is silent and the map alone has to do.
async function at(body, face, level, x, y) {
  if (!measured[body]) return;
  for (let i = 0; i < 6 && performance.now() > quiet; i++) {
    const list = ground.UTF8ToString(ground._world_lacks(bodies[body], face, level, x, y)).split('\n').filter(Boolean); if (!list.length) return;
    const lost = (await Promise.allSettled(list.map(n => bring(body, n)))).filter(r => r.status === 'rejected').length; if (lost && ++bad > 3) { bad = 0; quiet = performance.now() + 15000; }
  }
}
onmessage = async e => {
  await ready; const m = e.data, g = ground;
  if (m.open !== undefined) {
    const put = a => { const p = g._malloc(a.byteLength); g.HEAPU8.set(new Uint8Array(a.buffer || a, a.byteOffset || 0, a.byteLength), p); return p; };
    try {
      const failed = n => { if (n < 0) throw new Error('the files do not open'); return n; };
      if (m.mesh) {
        const picture = m.picture ? await pixels(m.picture, m.most) : null, bytes = new TextEncoder().encode(m.json), t = put(bytes), mesh = put(new Uint8Array(m.mesh)), color = picture ? put(picture.data) : 0;
        try { bodies[m.open] = failed(g._world_open_rock(t, bytes.length, mesh, m.mesh.byteLength, picture ? picture.width : 0, picture ? picture.height : 0, color)); } finally { for (const p of [t, mesh, color]) if (p) g._free(p); }
        postMessage({ opened: m.open }); return;
      }
      const info = JSON.parse(m.json), pictures = await Promise.all(m.pictures.map(b => b ? pixels(b, m.most) : null)), text = put(new TextEncoder().encode(m.json)), relief = put(new Uint8Array(m.relief)), table = g._malloc(48);
      const row = []; for (const p of pictures) row.push(p ? p.width : 0, p ? p.height : 0, p ? put(p.data) : 0);
      g.HEAP32.set(row, table >> 2);
      bodies[m.open] = failed(g._world_open(text, new TextEncoder().encode(m.json).length, info.width, info.width / 2, relief, table));
      for (const p of [text, relief, table, row[2], row[5], row[8], row[11]]) if (p) g._free(p);
      if (m.lola) try { const [j] = await load(m.lola + 'heights.json'); if (held([j], p => g._world_moon(bodies[m.open], p, j.length))) measured[m.open] = m.lola; } catch (x) { console.warn('heights: ' + x.message); }
      if (m.heights) try {
        const [j, d, geo] = await Promise.all(['heights.json', 'dry.bin', 'geoid.bin'].map(n => load(m.heights + n).then(r => r[0]))), n = new DataView(d.buffer).getUint32(0, true), blocks = await inflate(d.subarray(4 + n * 2)), round = await inflate(geo);
        if (held([j, d.subarray(4, 4 + n * 2), blocks, round], (a, b, c, q) => g._world_heights(bodies[m.open], a, j.length, b, n * 2, c, blocks.length, q, round.length))) measured[m.open] = m.heights;
      } catch (x) { console.warn('heights: ' + x.message); }
      if (m.tracks) try { const [b] = await load(m.tracks); held([b], p => g._world_tracks(bodies[m.open], p, b.length)); } catch (x) { console.warn('tracks: ' + x.message); }
      postMessage({ opened: m.open });
    } catch (x) { postMessage({ failed: m.open, why: String(x) }); }
    return;
  }
  if (m.close !== undefined) { if (bodies[m.close] !== undefined) g._world_close(bodies[m.close]); delete bodies[m.close]; delete measured[m.close]; return; }
  if (m.tread !== undefined) { if (bodies[m.tread] !== undefined) g._world_tread(bodies[m.tread], m.lat, m.lon, m.begins); return; }
  await at(m.body, m.face, m.level, m.x, m.y);
  if (m.grow) {
    const name = new TextEncoder().encode(m.grow + '\0'), at = g._malloc(name.length); g.HEAPU8.set(name, at);
    const n = g._world_grow(at, bodies[m.body], m.face, m.level, m.x, m.y), from = g._world_grown(), bytes = g.HEAPU8.slice(from, from + n); g._free(at);
    postMessage({ ...m, bytes: bytes.buffer }, [bytes.buffer]); return;
  }
  const t = performance.now(), p = g._world_sheet(bodies[m.body], m.face, m.level, m.x, m.y), s = g.HEAPU8.slice(p, p + g._world_sheet_size());
  postMessage({ ...m, sheet: s.buffer, ms: performance.now() - t, heap: g.HEAPU8.length }, [s.buffer]);
};
