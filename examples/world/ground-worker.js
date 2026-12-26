// One worker of the ground: keeps the maps of the bodies it was given and answers with sheets.
'use strict';
importScripts('ground.js' + self.location.search);      // the mark of the build, as in world.js
let ground = null; const bodies = {}, deeps = {}, colds = {}, dug = {};      // dug: pits and heaps of a people, by body; deeps: depths that came before the maps they belong to
// The page compiles the module once for all workers and sends it; null: this one fetches its own.
let boot; const ready = new Promise(ok => { boot = ok; }).then(wasm => GenesisGround(wasm ? { instantiateWasm: (info, done) => { WebAssembly.instantiate(wasm, info).then(i => done(i, wasm)); return {}; } } : { locateFile: (f, at) => at + f + self.location.search })).then(m => { ground = m; });
const lighter = new Set(); let halt = false, light = 0, prints = 0;      // light: zooms of the heights up to this one come packed; lighter: bodies that stand on the maps of the first picture
async function pixels(blob, most = Infinity) {
  const image = await createImageBitmap(blob, { premultiplyAlpha: 'none', colorSpaceConversion: 'none' }), k = Math.min(1, most / image.width), c = new OffscreenCanvas(image.width * k, image.height * k), g = c.getContext('2d', { willReadFrequently: true });
  g.drawImage(image, 0, 0, c.width, c.height); const out = g.getImageData(0, 0, c.width, c.height); image.close(); c.width = c.height = 1; return out;      // a worker collects its litter late
}

// Measured heights: planet/Heights.h names what a tile lacks, here it is downloaded and unpacked.
const measured = {}, loading = new Map(), users = new Map(), gone = new Set();      // users: the tasks that wait for a download
const OFF = 'nobody waits for it';
let quiet = 0, bad = 0;
const inflate = async b => new Uint8Array(await new Response(new Blob([b]).stream().pipeThrough(new DecompressionStream('deflate'))).arrayBuffer());
const put = a => { const p = ground._malloc(a.byteLength); ground.HEAPU8.set(a, p); return p; }, text = s => put(new TextEncoder().encode(s + '\0'));
const held = (list, call) => { const p = list.map(a => typeof a === 'string' ? text(a) : put(a)); try { return call(...p); } finally { p.forEach(q => ground._free(q)); } };
async function load(url, stop = new AbortController()) { const t = setTimeout(() => stop.abort(), 15000); try { const r = await fetch(url, { signal: stop.signal, cache: 'force-cache' }); if (!r.ok) throw new Error(url + ': ' + r.status); return [new Uint8Array(await r.arrayBuffer()), r.headers.get('x-amz-meta-x-imagery-sources') || '']; } finally { clearTimeout(t); } }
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
/// A tile of the archive, or `size` bytes of another file from `from` on (null: all of it), comes through the page, once for all workers (world.js, archive).
const asked = new Map(); let ask = 0;
const archive = (name, stop, turn, from, size, wait) => new Promise((f, g) => {
  if (stop.signal.aborted) return g(OFF); const id = ++ask; asked.set(id, m => { asked.delete(id); if (m.why) g(new Error(m.why)); else f([new Uint8Array(m.bytes), m.by]); }); postMessage({ fetch: id, name, turn, from, size, wait }); stop.id = id;
  stop.signal.addEventListener('abort', () => { if (asked.delete(id)) { postMessage({ unfetch: id }); g(OFF); } });
});
/// A piece of a file; from a server that knows no ranges the whole of it, once.
const wholes = {};
async function part(url, from, size) {
  if (!wholes[url]) { const r = await fetch(url, { headers: { Range: `bytes=${from}-${from + size - 1}` } }); if (r.status === 206) return new Uint8Array(await r.arrayBuffer()); if (!r.ok) throw new Error(url + ': ' + r.status); wholes[url] = r.blob(); }
  return new Uint8Array(await (await wholes[url]).slice(from, from + size).arrayBuffer());      // a blob lies with the browser, not in the heap of every worker
}
// The packed heights (Relief.cpp): one worker of the page does nothing else. What is asked for within a few milliseconds goes together, and what lies
// close together comes with one request.
const packed = { at: '', queue: [], timer: 0, coming: new Map() };
const missing = tile => ground.UTF8ToString(ground._relief_lacks(...tile)).split('\n').filter(Boolean).map(l => l.split(' ').map(Number));
const pull = lists => {
  const g = ground, pieces = new Map(); for (const list of lists) for (const p of list) if (!packed.coming.has(p[0])) pieces.set(p[0], p);
  const rows = [...pieces.values()].sort((a, b) => a[1] - b[1] || a[2] - b[2]);
  for (let i = 0; i < rows.length;) {
    let j = i + 1, end = rows[i][2] + rows[i][3]; while (j < rows.length && rows[j][1] === rows[i][1] && rows[j][2] - end < 40000 && rows[j][2] - rows[i][2] < 5e5) { end = rows[j][2] + rows[j][3]; j++; }
    const run = rows.slice(i, j), from = run[0][2]; i = j;
    const t = (async () => { for (let k = 0; ; k++) try { return await part(packed.at + run[0][1] + '.bin', from, end - from); } catch (e) { if (k > 1) throw e; await new Promise(ok => setTimeout(ok, 300 << k)); } })().then(b => { for (const [n, , at, size] of run) held([b.subarray(at - from, at - from + size)], p => g._relief_put(n, p, size)); }).finally(() => { for (const [n] of run) packed.coming.delete(n); });
    t.catch(() => {}); for (const [n] of run) packed.coming.set(n, t);
  }
};
/// The widest zooms, which every place on the land needs: 0.4 MB with one request, before anybody asks.
const early = () => { const all = []; for (let z = 0; z < 5; z++) for (let y = 0; y < 1 << z; y++) for (let x = 0; x < 1 << z; x++) all.push(missing([z, x, y])); pull(all); };
const unpack = () => {
  packed.timer = 0; const g = ground, all = packed.queue.splice(0).sort((a, b) => a.turn - b.turn || a.tile[0] - b.tile[0]);
  for (const q of all) q.list = missing(q.tile); pull(all.map(q => q.list));
  for (const q of all) (async () => {
    try {
      await Promise.all(q.list.map(p => packed.coming.get(p[0]))); if (g.HEAPU8[g._relief_lacks(...q.tile)]) throw new Error('relief: not all of it came');
      const p = g._relief_tile(...q.tile), b = g.HEAPU8.slice(p, p + 196608); postMessage({ relief: q.id, bytes: b.buffer, by: g.UTF8ToString(g._relief_names()) }, [b.buffer]);
    } catch (e) { postMessage({ relief: q.id, why: String(e && e.message || e) }); }
  })();
};
/// Whose downloads go first: the ground in the picture, then what stands on it, then what is only being got ready.
const plain = m => m.grow === 'cities' && m.face === 5 && m.level === 2;      // the houses without streets: thirty milliseconds, and the town stands
const turnOf = m => plain(m) ? 0 : m.grow ? 1 : m.rank >= 1000 ? 2 : 0;
function bring(body, name, task) {
  const key = body + ' ' + name; let t = loading.get(key); const all = users.get(key); if (t && !(all && all.stop.signal.aborted)) { if (all) { all.add(task); const turn = turnOf(task); if (turn < all.turn) { all.turn = turn; if (all.stop.id) postMessage({ hurry: all.stop.id, turn }); } } return t; }
  const own = new Set([task]), stop = own.stop = new AbortController(); own.turn = turnOf(task);
  t = (async () => {
    if (name.startsWith('built/')) {      // where towns stand the ground is level (Cities.h)
      const n = name.slice(6), [j, i] = n.split('-').map(Number), b = squares.has(n) ? await single('world/' + name + '.png', 1440, 1440, own.turn) : new Uint8Array(0); held([b], p => ground._world_built(bodies[body], j, i, p, b.length)); return;
    }
    if (name.startsWith('lola/')) { const [, id, from, size] = name.split('/').map(Number), url = measured[body] + (name.split('/')[4] || 'heights.bin'), whole = e => { if (!/: 200$/.test(e && e.message)) throw e; return part(url, from, size); };      // a server that knows no ranges
      const raw = await inflate(/^https:/.test(url) ? await archive(url, stop, own.turn, from, size, 45000).then(r => r[0], whole) : await part(url, from, size)); held([raw], p => ground._world_moon_piece(bodies[body], id, p, raw.length)); return; }
    if (name.startsWith('plot/')) {      // a piece of land as a satellite sees it (planet/Scars.h)
      const id = name.slice(5); let a = null, got; try { got = await load('plots/' + id + '.webp'); } catch (x) { if (!/: 4\d\d$/.test(x.message)) throw x; }      // a slow net is asked again, a missing file is not
      try { if (got) a = await pixels(new Blob([got[0]], { type: 'image/webp' })); } catch (x) { console.warn('plot ' + id + ': ' + x.message); }
      held([id, a ? new Uint8Array(a.data.buffer) : new Uint8Array(4)], (n, p) => ground._world_plot(bodies[body], n, p, a ? a.width : 0, a ? a.height : 0)); return;
    }
    if (name.startsWith('shore/')) {      // where the sea ends, by the map the towns come from (planet/Shore.h)
      const [, z, x, y] = name.split('/').map(Number), b = await mapTile('base', z, x, y, false, own.turn); held([b], p => ground._world_shore(bodies[body], z, x, y, p, b.length)); return;
    }
    if (name.startsWith('road/')) {      // the ground under a road is graded (planet/Graded.h)
      const [, x, y] = name.split('/').map(Number), b = await mapTile('transportation', 14, x, y, false, own.turn); held([b], p => ground._world_road(bodies[body], x, y, p, b.length)); return;
    }
    if (name.startsWith('ice/')) { const raw = await inflate((await load(measured[body] + name + '.bin'))[0]); held([name.slice(4), raw], (n, p) => ground._world_ice(bodies[body], n, p, raw.length)); return; }
    const got = await archive(name + '.png', stop, own.turn), raw = got[0].length === 196608 ? got[0] : await png(got[0]), [, z, x, y] = name.split('/').map(Number); held([raw, got[1]], (p, n) => ground._world_terrain(bodies[body], z, x, y, p, raw.length, n));
  })().finally(() => { if (loading.get(key) === t) { loading.delete(key); users.delete(key); } });
  loading.set(key, t); users.set(key, own); return t;
}
const drafting = (m, call) => { if (!m.draft) return call(); ground._world_draft(bodies[m.body], 1); try { return call(); } finally { ground._world_draft(bodies[m.body], 0); } };
/// A list every worker goes by is asked for until it is here: the one worker that did without the lakes, or without any heights, made other ground than the
/// rest for as long as the page stood open, and its tiles lay among theirs as plates. What the server does not have (404), it has for none of them.
const blind = new Set(), sure = async url => { for (let i = 0; ; i++) try { return await load(url); } catch (x) { if (i > 5 || / 4(?!08|29)\d\d$/.test(x && x.message)) throw x; await new Promise(ok => setTimeout(ok, 300 << i)); } };
/// Everything the tile needs is at hand (true), or the net is silent and the map alone has to do (false). What a server says it does not have is no loss.
async function at(body, face, level, x, y, task) {      // task.draft: few wide pieces of the heights will do
  if (!measured[body]) return !blind.has(body);      // blind: it should have them
  const lacks = () => drafting(task, () => ground.UTF8ToString(ground._world_lacks(bodies[body], face, level, x, y, task.grow ? 1 : 0))).split('\n').filter(n => n && !gone.has(body + ' ' + n));
  for (let i = 0; i < 6; i++) {      // the pictures of plots are the site's own: they come though the archives are silent
    const still = performance.now() <= quiet, all = lacks(), list = still ? all.filter(n => n.startsWith('plot/')) : all; if (!list.length) return !all.length;
    const lost = (await Promise.allSettled(list.map(n => bring(body, n, task)))).filter((r, k) => { if (r.status !== 'rejected' || r.reason === OFF) return false; if (/: 4(?!08|29)\d\d$/.test(r.reason && r.reason.message)) gone.add(body + ' ' + list[k]); return true; }).length; if (task.off) throw OFF; if (lost && ++bad > 3) { bad = 0; quiet = performance.now() + 15000; }
  }
  return !lacks().length;
}

// ---- cities (Cities.h, docs/cities.md). What lies on the site: `cities/`; any other settlement comes straight from the vector
// tiles of Overture Maps, by ranges of bytes of its PMTiles files. A release stays there for two months: the newest is looked up.
let CITIES = 'cities/'; const STORE = 'https://overturemaps-extras-us-west-2.s3.us-west-2.amazonaws.com/', shelves = {}, onSite = new Set(), squares = new Set(), towns = new Map(); let release = null, site = null;
// A picture packed for the card of a phone (Etc.h, tools/world/etc.py), as it goes there.
const etc = async (name, side) => { const b = await unzip((await load(name + '.etc'))[0], 'deflate'); if (b[0] !== 69 || (b[4] | b[5] << 8) !== side) throw new Error(name + '.etc: size'); return b.slice(8); };
const unzip = async (b, kind) => new Uint8Array(await new Response(new Blob([b]).stream().pipeThrough(new DecompressionStream(kind))).arrayBuffer());
async function piece(url, from, size, turn = 1) {      // a server that keeps silent is asked anew, each time with more patience
  for (let i = 0; ; i++) try { return (await archive(url, new AbortController(), turn, from, size, [5000, 10000, 20000][i]))[0]; } catch (e) { if (i > 1 || /: 4\d\d$/.test(e.message)) throw e; }
}
const newest = () => release = release || (async () => {
  const names = [...new TextDecoder().decode(await piece(STORE + '?list-type=2&prefix=tiles/&delimiter=/', null, 0, 0)).matchAll(/<Prefix>tiles\/([\d.-]+)\/<\/Prefix>/g)].map(m => m[1]).sort(); if (!names.length) throw new Error('no release of Overture Maps'); return names.at(-1);
})().catch(e => { release = null; throw e; });
// A directory of PMTiles version 3: four columns of variable numbers. Numbers above 2^32 occur, so no bit operations on them.
function directory(b) {
  let p = 0; const next = () => { let v = 0, k = 1, c; do { c = b[p++]; v += (c & 127) * k; k *= 128; } while (c > 127); return v; };
  const n = next(), id = new Float64Array(n), run = new Float64Array(n), size = new Float64Array(n), at = new Float64Array(n); let last = 0;
  for (let i = 0; i < n; i++) id[i] = last += next(); for (let i = 0; i < n; i++) run[i] = next(); for (let i = 0; i < n; i++) size[i] = next();
  for (let i = 0; i < n; i++) { const v = next(); at[i] = v === 0 && i ? at[i - 1] + size[i - 1] : v - 1; } return { id, run, size, at };
}
function shelf(theme, turn) {
  return shelves[theme] = shelves[theme] || (async () => {
    const url = `${STORE}tiles/${await newest()}/${theme}.pmtiles`, b = await piece(url, 0, 16384, turn), d = new DataView(b.buffer), n = i => Number(d.getBigUint64(8 + 8 * i, true));
    if (String.fromCharCode(...b.subarray(0, 7)) !== 'PMTiles' || b[7] !== 3 || b[97] !== 2) throw new Error(theme + ': not the PMTiles we know');
    return { url, root: directory(await unzip(b.subarray(n(0), n(0) + n(1)), 'gzip')), leaves: n(4), data: n(6), zip: b[98], kept: new Map() };
  })().catch(e => { delete shelves[theme]; throw e; });
}
// The number of a tile along the Hilbert curve, all smaller zooms before it.
function along(z, x, y) { let n = (4 ** z - 1) / 3; for (let s = 2 ** (z - 1); s >= 1; s /= 2) { const a = x & s ? 1 : 0, b = y & s ? 1 : 0; n += s * s * ((3 * a) ^ b); if (!b) { if (a) { x = s - 1 - (x & (s - 1)); y = s - 1 - (y & (s - 1)); } else { x &= s - 1; y &= s - 1; } [x, y] = [y, x]; } else { x &= s - 1; y &= s - 1; } } return n; }
const EMPTY = new Uint8Array(0);
async function mapTile(theme, z, x, y, only, turn = 1) {      // only: the directories, no tile
  const s = await shelf(theme, turn), want = along(z, x, y); let d = s.root;
  for (let depth = 0; depth < 4; depth++) {
    let a = 0, b = d.id.length - 1; while (a <= b) { const m = (a + b) >> 1; if (d.id[m] <= want) a = m + 1; else b = m - 1; } if (b < 0) return EMPTY;
    if (d.run[b]) { if (only || want >= d.id[b] + d.run[b]) return EMPTY; const raw = await piece(s.url, s.data + d.at[b], d.size[b], turn); return s.zip === 2 ? unzip(raw, 'gzip') : raw; }
    const key = d.at[b]; let t = s.kept.get(key); if (!t) { const from = s.leaves + key, size = d.size[b]; t = piece(s.url, from, size, turn).then(q => unzip(q, 'gzip')).then(directory); s.kept.set(key, t); t.catch(() => s.kept.delete(key)); if (s.kept.size > 24) s.kept.delete(s.kept.keys().next().value); }
    d = await t;
  }
  return EMPTY;
}
/// A file of the towns comes through the page as the heights do: once for all workers, and after the ground of the place the camera flies to.
const siteFile = async (name, turn = 1) => (await archive(new URL(CITIES + name, location.href).href, new AbortController(), turn, null, 0, 45000))[0];
const sites = () => site = site || (async () => { const b = await siteFile('index.bin', 0), d = new DataView(b.buffer), n = d.getUint32(4, true); for (let i = 0; i < n; i++) onSite.add(d.getUint16(16 + 4 * i, true) + '-' + d.getUint16(18 + 4 * i, true));
  for (let i = 0, p = 16 + 4 * n + 2 * d.getUint32(8, true), m = d.getUint32(12, true); i < m; i++) squares.add(b[p + 2 * i] + '-' + b[p + 2 * i + 1]); })().catch(e => { site = null; throw e; });
// Large bridges as they are built (Great.h): a table, then a block for every square of zoom 6. Without them a bridge is a deck on plain piers.
const spans = new Map(); let table = null;
function bridges(x, y) {
  const all = new Set(); for (const i of [-4, 4]) for (const j of [-4, 4]) { const k = (y + j >> 8) * 64 + (x + i >> 8); if (k >= 0 && k < 4096) all.add(k); }
  table = table || part('town/bridges.bin', 0, 16392).then(b => new DataView(b.buffer, b.byteOffset, 16392)).catch(e => { table = null; throw e; });
  return Promise.race([new Promise(ok => setTimeout(ok, 4000)), Promise.allSettled([...all].map(k => { let t = spans.get(k); if (!t) { t = table.then(async d => { const at = d.getUint32(4 + 4 * k, true), n = d.getUint32(8 + 4 * k, true) - at; if (!n) return; const raw = await inflate(await part('town/bridges.bin', 16392 + at, n)); held([raw], p => ground._world_bridges(k, p, raw.length)); }); spans.set(k, t); t.catch(() => spans.delete(k)); } return t; }))]);      // a town does not wait for them longer than this
}
async function town(body, x, y, turn = 1) {
  const g = ground, name = x + '-' + y, over = bridges(x, y); await sites(); if (g._world_town_known(x, y)) return;
  const list = onSite.has(name) ? [await unzip(await siteFile(`cells/${name}.bin`, turn), 'deflate'), EMPTY, EMPTY, EMPTY] : [EMPTY, ...await Promise.all([mapTile('buildings', 14, x, y, false, turn), mapTile('transportation', 14, x, y, false, turn), mapTile('base', 13, x >> 1, y >> 1, false, turn)])];
  await over; if (!held(list, (a, b, c, d) => g._world_town(x, y, a, list[0].length, b, list[1].length, c, list[2].length, d, list[3].length))) throw new Error('town ' + name + ' does not open');
}
const single = async (name, w, h, turn) => { const p = await pixels(new Blob([await siteFile(name, turn)])); if (p.width !== w || p.height !== h) throw new Error(name + ': size'); const o = new Uint8Array(w * h); for (let i = 0; i < o.length; i++) o[i] = p.data[4 * i]; return o; };
// The order of `module()` in Cities.h, then the ground of streets.
const FRONTS = 'paris_a paris_b plaster_a plaster_b panel_a panel_b block_a block_b terrace_a terrace_b office_a tower_a south_a south_b east_a east_b church_a works_a works_b house_a shop_a shop_b ground_a ground_b entry_a closed_a asphalt slabs setts lawn earth paris_c plaster_c shop_c shop_d shop_e gate_a ground_c'.split(' ');
async function city(body, kind, detail, x, y, task) {
  const g = ground, take = n => { const p = g._world_grown(); return g.HEAPU8.slice(p, p + n); };
  if (kind === 0) return single(`world/light-${x}-${y}.jpg`, 2048, 2048); if (kind === 6) return single(`world/built-${x}.jpg`, 2048, 2048); if (kind === 1) return single(`world/built/${x}-${y}.png`, 1440, 1440);
  if (kind === 7) {      // one module of a front: three pictures one under another, look, form and what they keep in alpha
    if (detail) return etc('town/' + FRONTS[x], 256 * y);
    const a = await pixels(new Blob([(await load('town/' + FRONTS[x] + '.webp'))[0]], { type: 'image/webp' })), s = 256 * y, k = 512 / s, o = new Uint8Array(s * s * 8); if (a.width !== 512 || a.height !== 1536) throw new Error('front ' + x + ': size');
    for (let part = 0; part < 2; part++) for (let j = 0; j < s; j++) for (let i = 0; i < s; i++) for (let c = 0; c < 4; c++) { let sum = 0; for (let v = 0; v < k; v++) for (let u = 0; u < k; u++) sum += c < 3 ? a.data[4 * ((part * 512 + j * k + v) * 512 + i * k + u) + c] : a.data[4 * ((1024 + j * k + v) * 512 + i * k + u) + part]; o[4 * (s * (s * part + j) + i) + c] = sum / (k * k); }
    return o;
  }
  if (kind === 8) {      // what stands in the streets: the models, then pictures of look over form
    if (!x || x > 12) return unzip((await load(`town/street/${x ? 'people' : 'things'}.bin`))[0], 'deflate');
    if (detail) return etc(`town/street/${x - 1}`, 256 * y);
    const a = await pixels(new Blob([(await load(`town/street/${x - 1}.webp`))[0]], { type: 'image/webp' })), s = 256 * y, k = 1024 / s, o = new Uint8Array(s * s * 8); if (a.width !== 1024 || a.height !== 2048) throw new Error('street ' + x + ': size');
    if (k === 1) return new Uint8Array(a.data.buffer.slice(0));
    for (let j = 0; j < 2 * s; j++) for (let i = 0; i < s; i++) for (let c = 0; c < 4; c++) { let sum = 0; for (let v = 0; v < k; v++) for (let u = 0; u < k; u++) sum += a.data[4 * ((j * k + v) * 1024 + i * k + u) + c]; o[4 * (j * s + i) + c] = sum / (k * k); }
    return o;
  }
  if (kind === 2) return new Uint8Array((await pixels(new Blob([await siteFile(`over/${x}-${y}.jpg`)]))).data.buffer);
  if (kind === 3) { const b = await unzip(await siteFile(`net/${x}-${y}.bin`), 'deflate'); return held([b], p => take(g._world_town_grow(bodies[body], 3, 0, x, y, p, b.length))); }
  if (kind === 9 && !detail) { await Promise.allSettled([mapTile('buildings', 14, x, y, 1), mapTile('transportation', 14, x, y, 1), mapTile('base', 13, x >> 1, y >> 1, 1), bridges(x, y)]); return new Uint8Array(0); }      // the camera may come here (early() in Cities.h)
  const px = x, py = y; if (kind === 5 && !detail) { x >>= 2; y >>= 2; }      // the nearest houses go by sixteenths of a cell
  // Heights and map must both be here in the same moment: while one is waited for, another job may push the other out, and a deck on coarser
  // heights than the ground around it lies in the ground.
  // Plain houses wait two and a half seconds for their heights and no longer: on a phone one stood over bare ground for ten. Finer ones take their place.
  const late = kind === 5 && detail === 2 ? new Promise(ok => setTimeout(ok, 2500, true)) : null;
  for (let i = 0; i < 9; i++) {
    if (!g._world_town_known(x, y)) { const key = x + '-' + y; let t = towns.get(key); if (!t) { t = town(body, x, y, turnOf(task)).finally(() => towns.delete(key)); towns.set(key, t); } await t; if (task.off) throw OFF; }
    const list = measured[body] && performance.now() > quiet ? g.UTF8ToString(g._world_town_lacks(bodies[body], x, y, kind === 4 || kind === 9 || detail === 1 ? 1 : late ? 2 : 0)).split('\n').filter(Boolean) : [];
    if (list.length) { const all = Promise.allSettled(list.map(n => bring(body, n, task))), over = await (late ? Promise.race([all, late]) : all) === true; if (task.off) throw OFF; if (over && g._world_town_known(x, y)) break; } else if (g._world_town_known(x, y)) break;
  }
  if (kind === 9) return new Uint8Array(0);
  return take(g._world_town_grow(bodies[body], kind, detail, px, py, 0, 0));
}
// ---- famous buildings (Landmarks.h, docs/landmarks.md)
const STUFFS = 'brick plaster ashlar paint seam scales gold lead glass iron flowers rubble wood copper concrete cast lime panel incertum basalt tiles'.split(' ');
async function landmark(body, kind, detail, i, y, task) {
  const g = ground;
  if (kind === 1) {      // three pictures one under another: look, form, and what they keep in alpha (share of the paint, height)
    if (detail) return etc('landmarks/' + STUFFS[i], 256 * y);
    const a = await pixels(new Blob([(await load('landmarks/' + STUFFS[i] + '.webp'))[0]], { type: 'image/webp' })), S = a.width, s = 256 * y, k = S / s; if (a.height !== 3 * S || k < 1) throw new Error(STUFFS[i] + ': size');
    let all = 0; for (let n = s; n >= 1; n >>= 1) all += n * n * 4; const o = new Uint8Array(2 * all);
    for (let part = 0, at = 0; part < 2; part++) {
      for (let v = 0; v < s; v++) for (let u = 0; u < s; u++) for (let c = 0; c < 4; c++) { let sum = 0; for (let q = 0; q < k; q++) for (let p = 0; p < k; p++) { const f = 4 * (((c < 3 ? part : 2) * S + v * k + q) * S + u * k + p) + (c < 3 ? c : part); sum += a.data[f]; } o[at + 4 * (v * s + u) + c] = sum / (k * k) + .5; }
      for (let n = s; n > 1; n >>= 1) { const to = at + n * n * 4, h = n >> 1; for (let v = 0; v < h; v++) for (let u = 0; u < h; u++) for (let c = 0; c < 4; c++) { const f = at + 4 * (2 * v * n + 2 * u) + c; o[to + 4 * (v * h + u) + c] = (o[f] + o[f + 4] + o[f + 4 * n] + o[f + 4 * n + 4] + 2) >> 2; } at = to; }
      at += 4;
    }
    return o;
  }
  const cell = g._world_landmark_cell(i), name = g.UTF8ToString(g._world_landmark(i)), own = `landmarks/${name}-${detail}.bin`, file = /^https?:/.test(CITIES) ? load(CITIES + own).catch(() => load(own)) : load(own); file.catch(() => {});
  for (let n = 0; measured[body] && n < 6 && performance.now() > quiet; n++) { const list = g.UTF8ToString(g._world_town_lacks(bodies[body], cell & 65535, cell >> 16, 0)).split('\n').filter(Boolean); if (!list.length) break; await Promise.allSettled(list.map(w => bring(body, w, task))); if (task.off) throw OFF; }
  const b = await unzip((await file)[0], 'deflate'), o = new Uint8Array(8 + b.length); new DataView(o.buffer).setFloat64(0, g._world_landmark_high(bodies[body], i), true); o.set(b, 8); return o;
}
// The maps of a body are taken apart once, by one worker, for all of them: the picture, its canvas and its bytes are 33 megabytes each at
// 4096 x 2048, and a browser clears them away when it likes. They go to the others as blobs: one copy that lies with the browser.
async function strips(blob, most, tones) {
  const im = await createImageBitmap(blob, { premultiplyAlpha: 'none', colorSpaceConversion: 'none' }), k = Math.min(1, most / im.width), w = Math.floor(im.width * k), h = Math.floor(im.height * k), H = Math.min(h, 256), c = new OffscreenCanvas(w, H), g = c.getContext('2d', { willReadFrequently: true }), out = [], hues = [], apart = tones && !(w & 1) && !(h & 1);
  for (let y = 0; y < h; y += H) {
    const n = Math.min(H, h - y); g.clearRect(0, 0, w, H); g.drawImage(im, 0, -y, w, h); const p = g.getImageData(0, 0, w, n).data;
    if (apart) {      // planet::Tones: the tone of every pixel, the hue of every two by two
      const o = new Uint8Array(w * n), c = new Uint8Array(w * n / 2);
      for (let i = 0, j = 0; j < o.length; i += 4, j++) o[j] = .299 * p[i] + .587 * p[i + 1] + .114 * p[i + 2] + .5;
      for (let v = 0, k = 0; v < n; v += 2) for (let u = 0; u < w; u += 2, k += 2) {
        const a = 4 * (v * w + u), b = a + 4 * w, R = p[a] + p[a + 4] + p[b] + p[b + 4], G = p[a + 1] + p[a + 5] + p[b + 1] + p[b + 5], B = p[a + 2] + p[a + 6] + p[b + 2] + p[b + 6];
        c[k] = Math.min(255, (-.168736 * R - .331264 * G + .5 * B) / 4 + 128.5); c[k + 1] = Math.min(255, (.5 * R - .418688 * G - .081312 * B) / 4 + 128.5);
      }
      out.push(new Blob([o])); hues.push(new Blob([c])); continue;
    }
    const o = new Uint8Array(w * n * 3); for (let i = 0, j = 0; j < o.length; i += 4, j += 3) { o[j] = p[i]; o[j + 1] = p[i + 1]; o[j + 2] = p[i + 2]; } out.push(new Blob([o]));
  }
  im.close(); c.width = c.height = 1; return { width: w, height: h, blob: new Blob(out), hue: apart ? new Blob(hues) : null };
}
/// A blob straight into the heap at `to`, piece by piece.
async function pour(blob, to) { const r = blob.stream().getReader(); for (;;) { const { done, value } = await r.read(); if (done) return; ground.HEAPU8.set(value, to); to += value.length; } }
// Sheets of tiles go to the page and their memory comes back: hundreds of megabytes of litter would lie about before a browser clears it away.
const spare = [], sheet = (p, n) => { const s = new Uint8Array(spare.length ? spare.pop() : n); s.set(ground.HEAPU8.subarray(p, p + n)); return s; };
// Work stands in a line of its own, and between two pieces of it the worker hears what the page says: something nearer goes first, what has left the
// picture is taken out, and a download only it waited for is broken off. A few wait for the net at a time, the sums are done one by one.
const line = [], doing = new Set(), breath = new MessageChannel(), air = []; breath.port1.onmessage = () => { const f = air.shift(); if (f) f(); };
const breathe = () => new Promise(ok => { air.push(ok); breath.port2.postMessage(0); });
// Who came of the choosing of a planet (DescendedKept.h). For a planet of the site there is a file; for one of a visitor's own the choosing runs here, in pieces, so that trees and plants
// get their turn, and the browser keeps what came of it: at the next visit, or after the worker's rest, it is there at once.
const SHELF = 'genesis-lives', SHELVES = 24, lives = { turn: Promise.resolve() };
const slot = async numbers => {
  const g = ground, text = new TextEncoder().encode(JSON.stringify(numbers)), key = held([text], p => g.UTF8ToString(g._world_descended_key(p, text.length))), at = 'https://kept.invalid/' + key;      // no key: a planet whose people grow out of its tree, no file has them
  const shelf = !key || key[0] === '-' ? null : await caches.open(SHELF).catch(() => null); return { text, key, at, shelf, old: shelf && await shelf.match(at).catch(() => null) };
};
/// Puts what world_descended_file() holds on the shelf; the oldest goes when there are too many.
const shelve = async ({ shelf, at }) => {
  const g = ground, p = g._world_descended_file(), b = g.HEAPU8.slice(p, p + g._world_descended_size()); if (!shelf) return false;
  try { await shelf.put(at, new Response(b)); const all = await shelf.keys(); for (const q of all.slice(0, Math.max(0, all.length - SHELVES))) await shelf.delete(q); return true; } catch (x) { return false; /* a full or closed store: reckoned again next time */ }
};
async function chosen(numbers, file) {
  const g = ground, json = JSON.stringify(numbers); if (lives.json === json) return; const own = await slot(numbers), { text } = own, done = () => { lives.json = json; };
  const take = b => held([text, b], (p, q) => g._world_descended(p, text.length, q, b.length));
  if (own.old && take(new Uint8Array(await own.old.arrayBuffer()))) return done();
  if (own.key && file) try { if (take((await load(file))[0])) return done(); } catch (x) { /* none for this planet */ }
  while (!held([text], p => g._world_descended_try(p, text.length, 2000))) await breathe(); done();
  if (own.shelf) { g._world_descended_keep(); await shelve(own); }
}
function next() {
  while (!halt) {
    // Trees and stones wait for finer heights than the ground they stand on: they have places of their own, or they would hold all of them while the ground stands in the line.
    let stands = 0, b = -1; for (const m of doing) if (m.grow) stands++; const full = [doing.size - stands >= 6, stands >= 4];
    for (let i = 0; i < line.length; i++) if (!full[line[i].grow ? 1 : 0] && (b < 0 || (turnOf(line[i]) - turnOf(line[b]) || line[i].rank - line[b].rank) < 0)) b = i;
    if (b < 0) return; const m = line.splice(b, 1)[0]; doing.add(m);
    breathe().then(() => { if (m.off) throw OFF; return work(m); }).catch(x => { if (x !== OFF) console.warn('ground: ' + x); postMessage({ dropped: m.key, broken: x !== OFF }); }).finally(() => { doing.delete(m); next(); }); }
}
function drop(key) {
  const i = line.findIndex(m => m.key === key); if (i >= 0) { line.splice(i, 1); postMessage({ dropped: key }); return; }
  for (const m of doing) if (m.key === key) { m.off = true; for (const all of users.values()) if (all.delete(m) && !all.size) all.stop.abort(); }
}
onmessage = async e => {
  if ('wasm' in e.data) return boot(e.data.wasm);
  if (e.data.came) { const f = asked.get(e.data.came); if (f) f(e.data); return; }
  if (e.data.spare) { if (spare.length < 4) spare.push(e.data.spare); return; }
  if (e.data.drop) return drop(e.data.drop); if (e.data.keep) { for (const m of line) if (m.key === e.data.keep) m.rank = e.data.rank; return; }
  const m = e.data;
  // The files of a body are taken apart by the browser alone: that goes on while ground.wasm is still on its way.
  if (m.pack !== undefined) {
    try { const pictures = []; for (const [i, b] of m.pictures.entries()) pictures.push(b ? await strips(b, m.most, i === 2) : null); postMessage({ packed: m.pack, relief: m.zipped ? await new Response(m.relief.stream().pipeThrough(new DecompressionStream('deflate'))).blob() : m.relief, pictures }); }
    catch (x) { postMessage({ packed: m.pack, why: String(x) }); } return;
  }
  await ready; const g = ground;
  if (m.press) {
    packed.at = m.press; try { const raw = await inflate((await load(m.press + 'index.bin'))[0]), top = held([raw], p => g._relief_open(p, raw.length, m.stay)); if (top < 0) throw new Error('relief: the index does not open'); postMessage({ top }); setTimeout(early, 1500); }
    catch (x) { postMessage({ top: -1, why: String(x) }); } return;
  }
  if (m.tile) { packed.queue.push(m); if (!packed.timer) packed.timer = setTimeout(unpack, 3); return; }
  // A planet from its numbers (planet/Imagine.h): what `pack` gives for one with files, its globe.json and its clouds. The asker lets this worker go
  // afterwards, for a heap never gets smaller.
  if (m.imagine) {
    const text = new TextEncoder().encode(JSON.stringify(m.imagine)), width = m.width || 1024, o = held([text], p => g._world_imagine(p, text.length, width));
    if (!o) { postMessage({ why: 'not the numbers of a planet' }); return; }
    const part = k => { const at = g._world_imagined(o, k); return g.HEAPU8.slice(at, at + g._world_imagined_size(o, k)); }, picture = k => ({ width: width / 2, height: width / 4, blob: new Blob([part(k)]), hue: null });
    const clouds = part(4); postMessage({ info: JSON.parse(new TextDecoder().decode(part(0))), relief: new Blob([part(1)]), pictures: [picture(2), picture(3), null], clouds: clouds.length ? { width, height: width / 2, data: clouds } : null }); return;
  }
  // Animals of a visitor's own (world.js, `mine`): may they be shown at once? Yes when the browser has kept them or when there is no file (m.kept) to show in the meantime. Then the choosing for the next visit.
  if (m.ask) { let ready = !!(await slot(m.ask)).old; if (!ready) try { const [b] = await load(m.kept), text = new TextEncoder().encode(JSON.stringify(m.stock)); ready = !held([text, b], (p, q) => g._world_descended_fits(p, text.length, q, b.length)); } catch (x) { ready = true; } postMessage({ job: m.job, ready }); return; }
  if (m.ahead) { const own = await slot(m.ahead); let ready = !!own.old; if (own.shelf && !ready) { while (!held([own.text], p => g._world_descended_ahead(p, own.text.length, 2000))) await breathe(); ready = await shelve(own); } postMessage({ job: m.job, ready }); return; }
  // Animals that grew (Descended.h): who came of the choosing is brought first, one planet after another.
  if ((m.breed || m.waters || {}).grown) await (lives.turn = lives.turn.then(() => chosen(m.breed || m.waters, m.kept)).catch(x => console.warn('lives: ' + x)));
  // Animals by the numbers of a planet (Made.h): the list of kinds, or one of them whole.
  if (m.breed) {
    const text = new TextEncoder().encode(JSON.stringify(m.breed)); if (m.kind === undefined) { postMessage({ job: m.job, text: held([text, m.id], (p, id) => g.UTF8ToString(g._world_kinds(p, text.length, id))) }); return; }
    const o = held([text], p => g._world_creature(p, text.length, m.kind, m.size)); if (!o) { postMessage({ job: m.job, why: 'no such animal' }); return; }
    const [glb, ...pictures] = [0, 1, 2, 3].map(k => { const at = g._world_creature_part(o, k); return g.HEAPU8.slice(at, at + g._world_creature_size(o, k)); }); g._world_creature_drop(o); postMessage({ job: m.job, glb, pictures, size: m.size }, [glb, ...pictures].map(a => a.buffer)); return;
  }
  // The history of the people of a planet (NationLand.h) by its numbers, a text of JSON. In a worker of its own, which may be stopped at any moment.
  if (m.nation) { const n = new TextEncoder().encode(m.nation); postMessage({ told: held([n], p => g.UTF8ToString(g._world_nation(p, n.length, m.moons || 0))) }); return; }
  // A plant by the same numbers (Grown.h): its model and four pictures, colour and relief of the leaves and of the rind.
  if (m.plant) {
    const text = new TextEncoder().encode(m.plant), o = held([text], p => g._world_plant(p, text.length, m.kind, m.size, m.variants)); if (!o) { postMessage({ job: m.job, why: 'no such plant' }); return; }
    const parts = [0, 1, 2, 3, 4].map(k => { const at = g._world_plant_part(o, k); return g.HEAPU8.slice(at, at + g._world_plant_size(o, k)); }), sides = [1, 2, 3, 4].map(k => g._world_plant_side(o, k)); g._world_plant_drop(o);
    const [bin, ...pictures] = parts; postMessage({ job: m.job, bin, pictures, sides }, parts.map(a => a.buffer)); return;
  }
  // The same for those who live in its water (SeaMade.h).
  if (m.waters) {
    const text = new TextEncoder().encode(JSON.stringify(m.waters)); if (m.kind === undefined) { postMessage({ job: m.job, text: held([text, m.id], (p, id) => g.UTF8ToString(g._world_waters(p, text.length, id))) }); return; }
    const o = held([text], p => g._world_dweller(p, text.length, m.kind, m.lean ? 1 : 0)); if (!o) { postMessage({ job: m.job, why: 'no such animal' }); return; }
    const parts = [0, 1, 2].map(k => { const at = g._world_dweller_part(o, k); return g.HEAPU8.slice(at, at + g._world_dweller_size(o, k)); }), [width, height] = [3, 4].map(k => g._world_dweller_size(o, k)); g._world_dweller_drop(o); postMessage({ job: m.job, parts, width, height }, parts.map(a => a.buffer)); return;
  }
  const deepen = (body, d) => held([new Uint8Array(d.buffer, d.byteOffset, d.byteLength)], p => g._world_deeps(bodies[body], p, d.length / 4));
  if (m.sink !== undefined) { if (bodies[m.sink] !== undefined) deepen(m.sink, m.deeps); else deeps[m.sink] = m.deeps; return; }
  const freeze = (body, ice, wide) => held([ice], p => g._world_frozen(bodies[body], p, ice.length, wide));
  if (m.frozen !== undefined) { if (bodies[m.frozen] !== undefined) freeze(m.frozen, m.ice, m.wide); else colds[m.frozen] = m; return; }
  if (m.open !== undefined) {
    // Whole maps in place of the lighter ones: what is in hand is finished on the old ground, what waits is made on the new.
    const old = m.again ? bodies[m.open] : undefined; if (m.again) { if (old === undefined) return postMessage({ refined: m.open }); halt = true; while (doing.size) await new Promise(ok => setTimeout(ok, 4)); g._world_close(old); delete bodies[m.open]; }      // the old one goes first: a heap never gets smaller
    try {
      if (m.cities) CITIES = m.cities;
      // Lists of heights and of towns: asked for now, they are here by the time the maps lie in place.
      const lists = m.heights ? Promise.all(['heights.json', 'dry.bin', 'geoid.bin', 'lakes.bin'].map(n => sure(m.heights + n).then(r => r[0], x => { if (n !== 'lakes.bin' || !/ 4\d\d$/.test(x.message)) throw x; return null; })).concat(sure(new URL('silt/earth.bin', self.location).href).then(r => r[0], () => null))) : null, towns = lists && sites(); if (lists) { lists.catch(() => {}); towns.catch(() => {}); }
      const peaks = m.lola ? sure(m.lola + 'heights.json') : null; if (lists || peaks) blind.add(m.open); else blind.delete(m.open); if (peaks) peaks.catch(() => {});
      const size = m.pictures.flatMap(p => p ? [p.width, p.height] : [0, 0]), maps = g._world_maps(m.relief.size, ...size); let n;
      try { for (const [i, p] of [m.relief, ...m.pictures.map(p => p && p.blob), m.pictures[2] && m.pictures[2].hue].entries()) if (p) await pour(p, g._world_maps_at(maps, i)); } catch (x) { g._world_maps_drop(maps); throw x; }
      const text = new TextEncoder().encode(m.json); if (m.rock) n = held([text], t => g._world_open_rock(t, text.length, maps)); else { const w = JSON.parse(m.json).width; n = held([text], t => g._world_open(t, text.length, w, w / 2, maps)); }
      if (n < 0) throw new Error('the files do not open'); bodies[m.open] = n; if (m.rough) lighter.add(m.open); else lighter.delete(m.open); if (m.rock) { postMessage({ opened: m.open }); return; }
      if (m.lola) try { const [j] = await peaks; if (held([j], p => g._world_moon(bodies[m.open], p, j.length))) measured[m.open] = m.lola, blind.delete(m.open); } catch (x) { if (/ 4\d\d$/.test(x.message)) blind.delete(m.open); console.warn('heights: ' + x.message); }
      if (m.heights) try {
        const [j, d, geo, wet, silt] = await lists, n = new DataView(d.buffer).getUint32(0, true), blocks = await inflate(d.subarray(4 + n * 2)), round = await inflate(geo);
        if (held([j, d.subarray(4, 4 + n * 2), blocks, round], (a, b, c, q) => g._world_heights(bodies[m.open], a, j.length, b, n * 2, c, blocks.length, q, round.length))) {
          if (wet) { const k = new DataView(wet.buffer, wet.byteOffset).getUint32(0, true), ponds = await inflate(wet.subarray(4 + k * 2)); if (!held([wet.subarray(4, 4 + k * 2), ponds], (a, b) => g._world_lakes(bodies[m.open], a, k * 2, b, ponds.length))) console.warn('lakes do not open'); }
          if (silt) { const b = await inflate(silt); if (!held([b], p => g._world_murk(bodies[m.open], p, b.length))) console.warn('silt does not open'); }
          measured[m.open] = m.heights; blind.delete(m.open); g._world_packed(bodies[m.open], light); await towns.catch(() => sites()).then(() => g._world_built(bodies[m.open], 0, 0, 0, 0), () => {});
        }
      } catch (x) { if (/ 4\d\d$/.test(x.message)) blind.delete(m.open); console.warn('heights: ' + x.message); }
      const d = m.deeps || deeps[m.open]; delete deeps[m.open]; if (d) deepen(m.open, d);
      const cold = colds[m.open] || m.cold; delete colds[m.open]; if (cold) freeze(m.open, cold.ice, cold.wide);
      if (m.tracks) try { const [b] = await load(m.tracks); held([b], p => g._world_tracks(bodies[m.open], p, b.length)); } catch (x) { console.warn('tracks: ' + x.message); }
      if (dug[m.open] && dug[m.open].length) { const works = dug[m.open]; held([works], p => g._world_dig(bodies[m.open], p, works.length)); }
      postMessage(m.again ? { refined: m.open } : { opened: m.open });
    } catch (x) { postMessage(m.again ? { refined: m.open, why: String(x) } : { failed: m.open, why: String(x) }); }
    if (m.again) { halt = false; next(); }
    return;
  }
  if (m.close !== undefined) { for (const w of [...line, ...doing]) if (w.body === m.close) drop(w.key); if (bodies[m.close] !== undefined) g._world_close(bodies[m.close]); delete bodies[m.close]; delete measured[m.close]; return; }
  // Who finds a place on the maps of a planet (Census.h): a few parts at a time, tiles go first.
  if (m.census !== undefined) {
    let text = ''; try {
      const enc = new TextEncoder(), c = held([enc.encode(m.table + '\0'), enc.encode(m.sea + '\0')], (t, w) => g._world_census(t, w)), n = g._world_census_parts(); let i = 0;
      for (; i < n && bodies[m.census] !== undefined; i++) { g._world_census_part(c, bodies[m.census], i); if (i % 4 === 3) await breathe(); }
      text = g.UTF8ToString(g._world_census_end(c, i === n && bodies[m.census] !== undefined ? bodies[m.census] : -1)); } catch (x) { console.warn('census: ' + x.message); }
    postMessage({ census: m.census, text }); return; }
  // The finest places of an invented planet (planet/Vistas.h), and where to stand.
  if (m.shoal !== undefined) { let place = ''; try { if (bodies[m.shoal] !== undefined) place = g.UTF8ToString(g[m.deep ? '_world_deep' : '_world_shoal'](bodies[m.shoal], m.lat, m.lon)); } catch (x) { console.warn('shoal: ' + x.message); } postMessage({ shoal: m.shoal, place }); return; }
  if (m.marsh !== undefined) { let place = ''; try { if (bodies[m.marsh] !== undefined) place = g.UTF8ToString(g._world_marsh(bodies[m.marsh], m.lat, m.lon)); } catch (x) { console.warn('marsh: ' + x.message); } postMessage({ marsh: m.marsh, place }); return; }
  if (m.vistas !== undefined) { let list = []; try { if (bodies[m.vistas] !== undefined) list = JSON.parse(g.UTF8ToString(g._world_vistas(bodies[m.vistas], m.count))); } catch (x) { console.warn('vistas: ' + x.message); } postMessage({ vistas: m.vistas, list }); return; }
  const dig = (body, works) => held([works], p => g._world_dig(bodies[body], p, works.length));
  if (m.dig !== undefined) { dug[m.dig] = m.works; if (bodies[m.dig] !== undefined) dig(m.dig, m.works); return; }
  // A settlement of its people (TownshipOf.h): seconds the first time, for the whole of their history is told first.
  if (m.house !== undefined) {      // the form of a house from its matter (AbodeGrown.h)
    let form = null; try { const n = held([m.seed], p => g._world_form_grow(p, m.seed.length)); if (n) form = g.HEAPU8.slice(g._world_form(), g._world_form() + n); g._world_form_clear(); } catch (x) { console.warn('form of a house: ' + x.message); }
    postMessage({ housed: m.house, form, heap: g.HEAPU8.length }, form ? [form.buffer] : []); return;
  }
  if (m.village !== undefined) {      // the ground under a village, for who reckons it (Village.h)
    let land = null; try { if (bodies[m.village] !== undefined) { const text = new TextEncoder().encode(m.numbers), n = held([text], p => g._world_village(bodies[m.village], p, text.length, m.moons, m.index, m.year)); if (n) land = g.HEAPU8.slice(g._world_village_bytes(), g._world_village_bytes() + n); } } catch (x) { console.warn('village: ' + x.message); }
    postMessage({ village: m.village, land }); return;
  }
  if (m.township !== undefined) {
    let bytes = null, works = null, seeds = []; try { if (bodies[m.township] !== undefined) { const text = new TextEncoder().encode(m.numbers), found = m.found || new Uint8Array(0), n = held([text, found], (p, q) => g._world_township(bodies[m.township], p, text.length, m.moons, m.index, m.year, m.way ?? -1, q, found.length, m.lean ? 1 : 0)); if (n) bytes = g.HEAPU8.slice(g._world_township_bytes(), g._world_township_bytes() + n), works = g.HEAPU8.slice(g._world_township_works_bytes(), g._world_township_works_bytes() + g._world_township_works()), seeds = Array.from({ length: g._world_seeds() }, (_, i) => g.HEAPU8.slice(g._world_seed(i), g._world_seed(i) + g._world_seed_size(i))); g._world_seeds_clear(); } } catch (x) { console.warn('township: ' + x.message); }
    postMessage({ township: m.township, bytes, works, seeds, rules: g.UTF8ToString(g._world_form_rules()), heap: g.HEAPU8.length }, bytes ? [bytes.buffer, ...seeds.map(s => s.buffer)] : []); return;
  }
  if (m.verdure !== undefined) { if (bodies[m.verdure] !== undefined) g._world_verdure(bodies[m.verdure], m.years); postMessage({ verdant: m.verdure }); return; }
  if (m.tread !== undefined) { if (bodies[m.tread] !== undefined) g._world_tread(bodies[m.tread], m.lat, m.lon, m.begins); return; }
  if (m.paw !== undefined) { prints = m.count; if (bodies[m.paw] !== undefined) g._world_paw(bodies[m.paw], m.lat, m.lon, m.heading, m.hind, m.side, m.size); return; }
  if (m.light !== undefined) { light = m.light; for (const b in measured) if (bodies[b] !== undefined) g._world_packed(bodies[b], light); return; }
  if (m.draft && bodies[m.body] !== undefined && !g._world_drafty(bodies[m.body], m.level)) m.draft = 0;
  line.push(m); next();
};
async function work(m) {
  const g = ground;
  if (m.grow === 'cities') {
    let bytes = new Uint8Array(0); try { bytes = await city(m.body, m.face, m.level, m.x, m.y, m); } catch (x) { if (x === OFF) throw x; console.warn('cities: ' + x.message); }
    postMessage({ ...m, bytes: bytes.buffer, heap: g.HEAPU8.length }, [bytes.buffer]); return;
  }
  if (m.grow === 'landmarks') {
    let bytes = new Uint8Array(0); try { bytes = await landmark(m.body, m.face, m.level, m.x, m.y, m); } catch (x) { if (x === OFF) throw x; console.warn('landmarks: ' + x.message); }
    postMessage({ ...m, bytes: bytes.buffer, heap: g.HEAPU8.length }, [bytes.buffer]); return;
  }
  const whole = await at(m.body, m.face, m.level, m.x, m.y, m); if (bodies[m.body] === undefined) throw OFF;      // the body went while its heights were on their way
  // Ice, trees and stones laid on the map alone keep to its coast, forty kilometres a cell, and nobody would lay them anew.
  if (m.grow && !whole && !m.rough) { postMessage({ ...m, later: true, heap: g.HEAPU8.length }); return; }
  if (m.grow) {
    const name = new TextEncoder().encode(m.grow + '\0'), at = g._malloc(name.length); g.HEAPU8.set(name, at);
    const n = drafting(m, () => g._world_grow(at, bodies[m.body], m.face, m.level, m.x, m.y)), from = g._world_grown(), bytes = g.HEAPU8.slice(from, from + n); g._free(at);
    postMessage({ ...m, whole, bytes: bytes.buffer, heap: g.HEAPU8.length }, [bytes.buffer]); return;
  }
  // Beside tiles with measured heights one from the map alone stands metres higher or lower: a mosaic of land and water. The coarser one stays instead.
  if (!whole && m.hold) { postMessage({ ...m, later: true, heap: g.HEAPU8.length }); return; }
  const t = performance.now(), p = drafting(m, () => g._world_sheet(bodies[m.body], m.face, m.level, m.x, m.y)), s = sheet(p, g._world_sheet_size());
  postMessage({ ...m, prints, whole, rough: lighter.has(m.body), sheet: s.buffer, ms: performance.now() - t, heap: g.HEAPU8.length }, [s.buffer]);
};
