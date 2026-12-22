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
      const info = JSON.parse(m.json), pictures = await Promise.all(m.pictures.map(b => b ? pixels(b) : null)), text = put(new TextEncoder().encode(m.json)), relief = put(new Uint8Array(m.relief)), table = g._malloc(48);
      const row = []; for (const p of pictures) row.push(p ? p.width : 0, p ? p.height : 0, p ? put(p.data) : 0);
      g.HEAP32.set(row, table >> 2);
      bodies[m.open] = g._world_open(text, new TextEncoder().encode(m.json).length, info.width, info.width / 2, relief, table);
      for (const p of [text, relief, table, row[2], row[5], row[8], row[11]]) if (p) g._free(p);
      postMessage({ opened: m.open });
    } catch (x) { postMessage({ failed: m.open, why: String(x) }); }
    return;
  }
  const t = performance.now(), p = g._world_sheet(bodies[m.body], m.face, m.level, m.x, m.y), s = g.HEAPU8.slice(p, p + g._world_sheet_size());
  postMessage({ ...m, sheet: s.buffer, ms: performance.now() - t }, [s.buffer]);
};
