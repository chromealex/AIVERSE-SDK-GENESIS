// The ground of another age, close up. age.js paints a body as from orbit; when the camera goes down, a globe of that moment is made here on the
// page, in the shape of the files of genesis_globe, and takes the place of the body: the viewer walks on it as on any other.
//
//   const w = new Worker('then.js'); w.postMessage({ parts, width }); w.onmessage: { info, relief, pictures, clouds } or { why }       // parts: parts() of age.js
//
// Continents, their heights, cover, ice and clouds come from the maps of that age (docs/planet-time.md). Hills smaller than a cell of those maps
// (0.7 degrees) are drawn: nobody knows them.
(function () {
'use strict';
const lerp = (a, b, k) => a + (b - a) * k, clamp = (x, a, b) => Math.min(b, Math.max(a, x)), smooth = (a, b, x) => { x = clamp((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); };
const decode = b => { const a = b * 2 / 255 - 1.00392; return Math.sign(a) * a * a * 7000; };      // code() of Epoch.h
const hash = (x, y, z) => { let h = Math.imul(x, 374761393) ^ Math.imul(y, 668265263) ^ Math.imul(z, 2147483647 ^ 0x5bd1e995); h = Math.imul(h ^ h >>> 13, 1274126177); return ((h ^ h >>> 16) >>> 0) / 4294967296; };
function noise(x, y, z) {
  const X = Math.floor(x), Y = Math.floor(y), Z = Math.floor(z), s = v => v * v * (3 - 2 * v), u = s(x - X), v = s(y - Y), w = s(z - Z);
  const row = (j, k) => lerp(hash(X, Y + j, Z + k), hash(X + 1, Y + j, Z + k), u); return lerp(lerp(row(0, 0), row(1, 0), v), lerp(row(0, 1), row(1, 1), v), w);
}
const ridge = (x, y, z, n) => { let s = 0, a = .5, w = 0; for (let i = 0; i < n; i++) { s += a * (1 - Math.abs(2 * noise(x, y, z) - 1)); w += a; a *= .5; x = x * 2.07 + 5.3; y = y * 2.07 + 11.7; z = z * 2.07 + 2.9; } return s / w; };

/// Rows of whole metres as packRelief() of src/GlobeFiles.h writes them.
function packed(z, w, h) {
  const n = w * h, raw = new Uint8Array(2 * n);
  for (let y = 0, i = 0; y < h; y++) { let last = 0; for (let x = 0; x < w; x++, i++) {
    const v = clamp(Math.round(z[i] > 0 ? Math.max(z[i] / 2, 1) : z[i] / 8), -32768, 32767), d = (v - last) << 16 >> 16, q = (d << 1 ^ d >> 15) & 65535; last = v; raw[i] = q & 255; raw[n + i] = q >> 8; } }
  return raw;
}

/// parts: {id, state: the moment by GenesisTime, globe: today's globe.json, cell: [w, h], now: eight channels of a cell (age.js), z: today's heights
/// {v, w, h}, tone {w, h, at}: lightness of the ground, air: the seven numbers of the air as drawn, drift: null or {plates, id: {w, h, at}, turns, fine: small relief, share},
/// finds: [latitude, longitude, degrees around] of the places where animals of that moment are found: what fed them grew there, though the climate of
/// so coarse a map may call the place a desert (docs/bygone.md)}.
function globe(q, width = 2048) {
  const { state: s, now, drift, z, tone } = q, [cw, ch] = q.cell, W = width, H = W / 2, high = new Float32Array(W * H), hw = W / 2, hh = H / 2;
  const life = new Uint8Array(hw * hh * 3), soil = new Uint8Array(hw * hh * 3), cloud = new Uint8Array(cw * ch * 3), wet = s.wet > .5, frozen = wet && s.firn > .5, level = drift && s.t <= q.nowGyr || !wet ? 0 : s.level;
  // u, v: shares of the map. Between the middles of cells, round the back, still at the poles.
  const mix = (get, w, h, u, v) => { const x = u * w - .5, y = clamp(v * h - .5, 0, h - 1), x0 = Math.floor(x), y0 = Math.floor(y), y1 = Math.min(y0 + 1, h - 1), a = (x0 + w) % w, b = (x0 + 1 + w) % w, fx = x - x0, fy = y - y0;
    return lerp(lerp(get(y0 * w + a), get(y0 * w + b), fx), lerp(get(y1 * w + a), get(y1 * w + b), fx), fy); };
  const channel = c => i => now[i * 8 + c], T = channel(0), G = channel(1), I = channel(2), C = channel(3), S = channel(6), F = channel(7), bare = i => z.v[i], small = drift && (i => drift.fine[i]), shade = i => tone.at[i];
  // Which plates may lie over a place: by a coarse net of it, a few candidates each, the later one on top as in Epoch.h.
  // Hills and valleys of today may not turn land into sea or sea into land: where a shallow sea stood over a plain they tore it into thousands of islands. The nearer the moment is to today, the freer they are (metres).
  const free = drift ? 2 + 8998 * smooth(.6, 1, drift.share) : 0; const firm = drift ? 170 * (1 - smooth(.6, 1, drift.share)) : 0; let find = null;
  if (drift) {
    const P = drift.plates, turn = drift.turns, id = drift.id, B = 3, bw = 360 / B, bh = 180 / B, net = Array.from({ length: bw * bh }, () => new Set());
    const spin = (p, x, y, z, back) => { const o = p * 4, k = back ? -1 : 1, a = turn[o] * k, b = turn[o + 1] * k, c = turn[o + 2] * k, w = turn[o + 3], tx = b * z - c * y + w * x, ty = c * x - a * z + w * y, tz = a * y - b * x + w * z; return [x + 2 * (b * tz - c * ty), y + 2 * (c * tx - a * tz), z + 2 * (a * ty - b * tx)]; };
    const step = Math.max(1, Math.floor(id.w / 720));
    for (let y = 0; y < id.h; y += step) { const la = Math.PI * (.5 - (y + .5) / id.h), c = Math.cos(la), sy = Math.sin(la); for (let x = 0; x < id.w; x += step) { const p = id.at[y * id.w + x]; if (p >= P) continue; const lo = ((x + .5) / id.w - .5) * 2 * Math.PI, n = spin(p, c * Math.cos(lo), sy, -c * Math.sin(lo));
      net[Math.min(bh - 1, Math.floor(Math.acos(clamp(n[1], -1, 1)) / Math.PI * bh)) * bw + Math.min(bw - 1, Math.floor((Math.atan2(-n[2], n[0]) / (2 * Math.PI) + .5) * bw))].add(p); } }
    const near = net.map((_, i) => { const y = Math.floor(i / bw), x = i % bw, all = new Set(), wide = y < 4 || y >= bh - 4 ? bw >> 1 : Math.ceil(1.2 / Math.sin(Math.PI * (y + .5) / bh)); for (let j = Math.max(0, y - 1); j <= Math.min(bh - 1, y + 1); j++) for (let k = -wide; k <= wide; k++) for (const p of net[j * bw + (x + k + bw) % bw]) all.add(p); return [...all].sort((a, b) => b - a); });
    find = (n, u, v) => { let first = null; for (const p of near[Math.min(bh - 1, Math.floor(v * bh)) * bw + Math.min(bw - 1, Math.floor(u * bw))]) {
      const m = spin(p, n[0], n[1], n[2], true), a = Math.atan2(-m[2], m[0]) / (2 * Math.PI) + .5, b = Math.acos(clamp(m[1], -1, 1)) / Math.PI;
      if (id.at[Math.min(id.h - 1, Math.floor(b * id.h)) * id.w + Math.min(id.w - 1, Math.floor(a * id.w))] !== p) continue;
      const wide = decode(mix(C, cw, ch, a, b)), most = .8 * Math.abs(wide) + free, h = wide + clamp(mix(small, z.w, z.h, a, b) * drift.share, -most, most); if (h < -2600) continue;
      // Where two plates overlap, the cover of the lower one stands in for the upper one's when that has none.
      if (!first) { first = [h, a, b, m, a, b]; if (h < 0 || mix(T, cw, ch, a, b) + mix(G, cw, ch, a, b) > 8) return first; } else if (h > 0 && mix(T, cw, ch, a, b) + mix(G, cw, ch, a, b) > 8) { first[4] = a; first[5] = b; return first; } } return first; };
  }
  // The edges of plates and coasts are known to a cell, steps of a staircase from near: they are torn by about one, and nowhere as far as the next bay: that would leave a lace of islands.
  const torn = n => { const f = k => .026 * (noise(n[0] * 24 + k, n[1] * 24, n[2] * 24) - .5) + .0045 * (noise(n[0] * 80, n[1] * 80 + k, n[2] * 80) - .5) + .0012 * (noise(n[0] * 210, n[1] * 210, n[2] * 210 + k) - .5), a = [n[0] + f(3), n[1] + f(31), n[2] + f(77)], l = Math.hypot(...a); return [a[0] / l, a[1] / l, a[2] / l]; };
  const fed = (q.finds || []).map(([la, lo, r]) => { const a = la * Math.PI / 180, o = lo * Math.PI / 180; return [Math.cos(a) * Math.cos(o), Math.sin(a), -Math.cos(a) * Math.sin(o), r * Math.PI / 180]; });
  const feeds = n => { let k = 0; for (const [x, y, z, r] of fed) { const d = Math.hypot(n[0] - x, n[1] - y, n[2] - z); if (d < r * 1.3) k = Math.max(k, smooth(1.1, .7, d / r + .5 * (noise(n[0] * 40, n[1] * 40, n[2] * 40) - .5))); } return k; };
  let low = 1e9, top = -1e9, sea = 0, all = 0, trees = 0, ice = 0; const cold = s.warm ? s.warm[0] : (s.surfaceC ?? 15) - 30, hot = Math.max(cold + 1, s.warm ? s.warm[1] : (s.surfaceC ?? 15) + 15);
  for (let y = 0; y < H; y++) {
    const v = (y + .5) / H, la = Math.PI * (.5 - v), c = Math.cos(la), sy = Math.sin(la), half = !(y & 1);
    for (let x = 0; x < W; x++) {
      const u = (x + .5) / W, lo = (u - .5) * 2 * Math.PI, n = [c * Math.cos(lo), sy, -c * Math.sin(lo)], at = find && find(torn(n), u, v), a = at ? at[1] : u, b = at ? at[2] : v; let h;
      if (at) { h = at[0]; if (drift.share < 1) { const m = at[3], r = ridge(m[0] * 26, m[1] * 26, m[2] * 26, 4) - .55; h += r * (1 - drift.share) * Math.min(h > 0 ? 160 + .9 * h : 120, 1.7 * Math.abs(h)); } }
      else h = find ? -4300 + 900 * (ridge(n[0] * 3.1, n[1] * 3.1, n[2] * 3.1, 4) - .5) : mix(bare, z.w, z.h, u, v);
      h -= level; if (find && at) h += firm * (h < 0 ? 2.5 : 1) * h / (Math.abs(h) + 1);      // the viewer draws hills of its own, a hundred metres and more: a plain two metres over the sea would drown between them, and a sea as shallow would be full of islands
      const under = wet && h < 0, i = y * W + x; all += c; if (under) sea += c;
      if (frozen && under) h = 4 + 14 * ridge(n[0] * 40, n[1] * 40, n[2] * 40, 2);      // ice over the whole sea: one walks on it
      high[i] = h; if (h < low) low = h; if (h > top) top = h;
      if (half && !(x & 1)) {
        const j = ((y >> 1) * hw + (x >> 1)) * 3, land = !find || at, white = frozen && under ? 255 : find && under ? mix(F, cw, ch, u, v) : land ? mix(I, cw, ch, a, b) : 0, ga = at ? at[4] : u, gb = at ? at[5] : v; let t = land && !under ? mix(T, cw, ch, ga, gb) : 0;
        life[j] = t; life[j + 1] = land && !under ? mix(G, cw, ch, ga, gb) : 0; life[j + 2] = white;
        const k = fed.length && land && !under && white < 128 ? feeds(n) : 0; if (k > 0) { const m = noise(n[0] * 170, n[1] * 170, n[2] * 170); t = lerp(t, 255 * (.05 + .55 * smooth(.45, .72, m)), k); life[j] = t; life[j + 1] = Math.max(life[j + 1] * (1 - .3 * k), 255 * k * (.62 - .16 * m)); }      // ferns and horsetails in clumps with bare soil between them, not a lawn: grasses came later
        trees += t / 255 * c; ice += white / 255 * c;
        soil[j] = mix(S, cw, ch, u, v) * (1 - .85 * k); soil[j + 1] = 255 * clamp((.25 + .75 * c * c) - Math.max(0, h) * .0065 / (hot - cold), 0, 1); soil[j + 2] = land ? mix(shade, tone.w, tone.h, a, b) : 128;
      }
    }
  }
  let cover = 0, over = 0; for (let y = 0, i = 0; y < ch; y++) { const c = Math.sin(Math.PI * (y + .5) / ch); for (let x = 0; x < cw; x++, i++) { const k = now[i * 8 + 4]; cloud[i * 3] = k; cloud[i * 3 + 1] = now[i * 8 + 5]; cloud[i * 3 + 2] = 70 + .5 * k; cover += k / 255 * c; over += c; } }
  cover /= over; const g = q.globe, { clouds, plants, photo, ...rest } = g, green = trees * 4 / all > .002 || s.leaf || s.herb, air = q.air, press = s.pressurePa ?? g.pressurePa, thin = press / Math.max(g.pressurePa, 1), old = g.air || {};
  const info = { ...rest, name: g.name + ' then', width: W, heightM: [low, top], warmC: [cold, hot], relief: 'drawn', color: 'model', cover: 'model', photo: false, stage: s.stage, climate: s.climate, surfaceC: s.surfaceC ?? g.surfaceC, pressurePa: press, sea: frozen ? 'ice' : wet ? 'water' : 'none',
    overcast: false, cratered: !!s.cratered, rainMm: wet ? g.rainMm || 500 : 0, shares: { ocean: sea / all, ice: ice * 4 / all, cloud: cover, trees: trees * 4 / all }, ground: { ...g.ground, soil: s.soil, rock: s.rock, sand: s.sand },
    air: { ...old, starK: s.starK, densityPermille: Math.round((old.densityPermille || 1000) * thin), columnPermille: Math.round((old.columnPermille || 1000) * thin), hazeMicroPerM: Math.round((old.hazeMicroPerM || 119) * Math.min(thin, 8)), dustPermille: wet ? 0 : old.dustPermille || 0, deckPermille: 0,
      rayleighPermille: air[0], rayleighHeightM: air[1], miePermille: air[2], mieHeightM: air[3], mieTint: air.slice(4, 7) } };
  const ago = q.id === 'earth' ? (q.nowGyr - s.t) * 1000 : 0;      // trees are known since 385 million years ago (Stein et al. 2020, doi:10.1016/j.cub.2019.11.067); Wood.h takes the kinds by the age
  if (green && plants) info.plants = Object.fromEntries(Object.entries(plants).filter(e => e[1]).map(([k, p]) => [k, { ...p, leafColor: k === 'canopy' ? s.leafC : k === 'ground' ? s.herbC : p.leafColor, ...(ago > 0 ? { agoMa: +ago.toFixed(1) } : {}) }]).filter(([k]) => k !== 'canopy' || !(ago > 385)));
  if (ago > 66 && ago < 69) info.vale = [53.703037, -66.66825];      // the field of the triceratops, planet/Vale.h: latitude, longitude
  if (cover > .02 && press > 100) { const k = (air[1] || 8000) / 8000; info.clouds = clouds || { baseM: 1000 * k, topM: 12000 * k, windMS: 10, cells: g.locked ? 0 : 3 }; }
  // The mean of the year at every place, coarse, for the thermometer: the same share the ground is drawn by.
  const wn = 4, ww = hw / wn, wh = hh / wn, warm = { w: ww, h: wh, t: new Float32Array(ww * wh) }; for (let y = 0; y < wh; y++) for (let x = 0; x < ww; x++) { let sum = 0; for (let j = 0; j < wn; j++) for (let i = 0; i < wn; i++) sum += soil[((y * wn + j) * hw + x * wn + i) * 3 + 1]; warm.t[y * ww + x] = cold + (hot - cold) * sum / (255 * wn * wn); }
  const picture = d => ({ width: hw, height: hh, blob: new Blob([d]), hue: null });
  return { info, warm, relief: new Blob([packed(high, W, H)]), pictures: [picture(life), picture(soil), null], clouds: info.clouds ? { width: cw, height: ch, data: cloud } : null };
}
// ---- the clouds over the triceratops -----------------------------------------------------------------------------------
// The film about the Universe comes to this Earth and draws its clouds itself (sky() of Cosmos.h); the coarse climate map would show others, and one Earth would turn into another before the eye. So this age gets the film's
// clouds: its picture of the weather (the eighth of cosmos/worlds.webp) broken up by the same noise, as they stand while the film waits over the place.
let grain = null; const ns = (x, y, z) => {
  if (!grain) { grain = new Uint8Array(64 ** 3); let s = 20261223; for (let i = 0; i < grain.length; i++) { s ^= s << 13; s >>>= 0; s ^= s >>> 17; s ^= s << 5; s >>>= 0; grain[i] = s >>> 24; } }      // the noise of Cosmos.h, to the bit
  const i = Math.floor(x), j = Math.floor(y), k = Math.floor(z), e = f => f * f * (3 - 2 * f), a = e(x - i), b = e(y - j), c = e(z - k), g = (p, q, r) => grain[((r & 63) * 64 + (q & 63)) * 64 + (p & 63)], l = (q, r) => g(i, q, r) + (g(i + 1, q, r) - g(i, q, r)) * a, m = r => { const u = l(j, r); return u + (l(j + 1, r) - u) * b; }, u = m(k);
  return (u + (m(k + 1) - u) * c) / 255; }, fbm = (x, y, z) => ns(x, y, z) * .5 + ns(x * 2.1 + 7, y * 2.1 + 7, z * 2.1 + 7) * .27 + ns(x * 4.3 + 3, y * 4.3 + 3, z * 4.3 + 3) * .15 + ns(x * 8.7 + 11, y * 8.7 + 11, z * 8.7 + 11) * .08;
/// weather: {w, h, at} the picture, a byte a point. Gives {width, height, data: RGB} as globe() does, and how much of the sky is covered.
function filmed(weather) {
  const { w, h, at } = weather, data = new Uint8Array(w * h * 3), DRIFT = 1.66; let cover = 0, all = 0;
  for (let y = 0, i = 0; y < h; y++) { const v = Math.PI * (y + .5) / h, r = Math.sin(v), z = Math.cos(v), row = Math.min(h - 1, Math.max(0, Math.round((.01 + .98 * (y + .5) / h) * h - .5))) * w; for (let x = 0; x < w; x++, i++) {
    const a = ((x + .5) / w - .5) * 2 * Math.PI, X = Math.cos(a) * r, Y = Math.sin(a) * r, c = at[row + x] / 255, n = fbm(X * 5 + DRIFT, Y * 5 + DRIFT, z * 5 + DRIFT), f = fbm(X * 23 + c * 2, Y * 23 + c * 2, z * 23 + c * 2), t = Math.min(1, Math.max(0, (c * 1.15 + n * .62 + f * .28 - .67) / .475)), k = t * t * (3 - 2 * t);
    data[i * 3] = 255 * k; data[i * 3 + 1] = 90 * k; data[i * 3 + 2] = 70 + 127 * k; cover += k * r; all += r; } }
  return { width: w, height: h, data, cover: cover / all };
}
async function weathered(made, width) {
  if (!made.info.vale || !made.clouds || typeof createImageBitmap !== 'function' || typeof OffscreenCanvas === 'undefined') return made;
  try {
    const r = await fetch('cosmos/worlds.webp'); if (!r.ok) return made; const im = await createImageBitmap(await r.blob()), n = im.width, w = Math.min(n, width / 2), h = w / 2, c = new OffscreenCanvas(w, h), q = c.getContext('2d', { willReadFrequently: true });
    q.drawImage(im, 0, 7 * n / 2, n, n / 2, 0, 0, w, h); im.close(); const d = q.getImageData(0, 0, w, h).data, at = new Uint8Array(w * h); for (let i = 0; i < at.length; i++) at[i] = d[i * 4]; c.width = c.height = 1; const { cover, ...sky } = filmed({ w, h, at }); made.clouds = sky; made.info.shares.cloud = cover;
  } catch (e) {} return made;
}
globalThis.onmessage = async e => { try { postMessage(await weathered(globe(e.data.parts, e.data.width), e.data.width || 2048)); } catch (x) { postMessage({ why: String(x && x.stack || x) }); } };
globalThis.GenesisThen = { globe, packed, filmed };
})();
