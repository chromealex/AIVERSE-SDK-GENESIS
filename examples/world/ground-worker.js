// One worker of the ground: keeps the maps of the bodies it was given and answers with sheets.
'use strict';
importScripts('ground.js');
let ground = null; const bodies = {};
const ready = GenesisGround().then(m => { ground = m; });
async function pixels(blob) {
  const image = await createImageBitmap(blob, { premultiplyAlpha: 'none', colorSpaceConversion: 'none' }), c = new OffscreenCanvas(image.width, image.height), g = c.getContext('2d', { willReadFrequently: true });
  g.drawImage(image, 0, 0); return g.getImageData(0, 0, image.width, image.height);
}
onmessage = async e => {
  await ready; const m = e.data, g = ground;
  if (m.open !== undefined) {
    const put = a => { const p = g._malloc(a.byteLength); g.HEAPU8.set(new Uint8Array(a.buffer || a, a.byteOffset || 0, a.byteLength), p); return p; };
    try {
      const failed = n => { if (n < 0) throw new Error('the files do not open'); return n; };
      if (m.mesh) {
        const picture = m.picture ? await pixels(m.picture) : null, bytes = new TextEncoder().encode(m.json), t = put(bytes), mesh = put(new Uint8Array(m.mesh)), color = picture ? put(picture.data) : 0;
        try { bodies[m.open] = failed(g._world_open_rock(t, bytes.length, mesh, m.mesh.byteLength, picture ? picture.width : 0, picture ? picture.height : 0, color)); } finally { for (const p of [t, mesh, color]) if (p) g._free(p); }
        postMessage({ opened: m.open }); return;
      }
      const info = JSON.parse(m.json), pictures = await Promise.all(m.pictures.map(b => b ? pixels(b) : null)), text = put(new TextEncoder().encode(m.json)), relief = put(new Uint8Array(m.relief)), table = g._malloc(48);
      const row = []; for (const p of pictures) row.push(p ? p.width : 0, p ? p.height : 0, p ? put(p.data) : 0);
      g.HEAP32.set(row, table >> 2);
      bodies[m.open] = failed(g._world_open(text, new TextEncoder().encode(m.json).length, info.width, info.width / 2, relief, table));
      for (const p of [text, relief, table, row[2], row[5], row[8], row[11]]) if (p) g._free(p);
      postMessage({ opened: m.open });
    } catch (x) { postMessage({ failed: m.open, why: String(x) }); }
    return;
  }
  if (m.grow) {
    const name = new TextEncoder().encode(m.grow + '\0'), at = g._malloc(name.length); g.HEAPU8.set(name, at);
    const n = g._world_grow(at, bodies[m.body], m.face, m.level, m.x, m.y), from = g._world_grown(), bytes = g.HEAPU8.slice(from, from + n); g._free(at);
    postMessage({ ...m, bytes: bytes.buffer }, [bytes.buffer]); return;
  }
  const t = performance.now(), p = g._world_sheet(bodies[m.body], m.face, m.level, m.x, m.y), s = g.HEAPU8.slice(p, p + g._world_sheet_size());
  postMessage({ ...m, sheet: s.buffer, ms: performance.now() - t }, [s.buffer]);
};
