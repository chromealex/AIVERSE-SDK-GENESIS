// examples/atlas/heights.js without the network: made-up tiles in, heights out.  node tests/heights.mjs
import assert from "node:assert"; import fs from "node:fs"; import path from "node:path"; import zlib from "node:zlib"; import { createRequire } from "node:module"; import { fileURLToPath } from "node:url";
const folder = path.join(path.dirname(fileURLToPath(import.meta.url)), "../examples/atlas/"), TAU = Math.PI * 2;
// The made-up Earth: a slope over the land, sea west of 20 degrees; the finest tiles leave the sea at zero, as the real ones do.
const land = (lat, lon) => 1000 + 40 * lat + 10 * (lon - 30), sea = lat => -3000 - 10 * lat, geoid = zlib.inflateSync(fs.readFileSync(folder + "heights/geoid.bin"));
const over = (lat, lon) => { let a = 0; const row = Math.round(90 - lat) * 360, n = 360 * 41; for (let i = row; i <= row + Math.round(lon + 180); i++) { const q = geoid[i] | geoid[n + i] << 8; a += (q >> 1) ^ -(q & 1); } return a / 10; };
let down = false, asked = [];
function png(z, x, y, arctic) {
  const S = 256 * 2 ** z, raw = Buffer.alloc(256 * 769); let up = Buffer.alloc(768);
  for (let j = 0; j < 256; j++) { const lat = Math.atan(Math.sinh(Math.PI * (1 - 2 * (y * 256 + j + .5) / S))) * 360 / TAU, line = Buffer.alloc(768), f = j % 5; raw[j * 769] = f;
    for (let i = 0; i < 256; i++) { const lon = (x * 256 + i + .5) / S * 360 - 180; let h = lon > 20 ? land(lat, lon) : z > 10 ? 0 : sea(lat); if (arctic && z > 9) h = (lon > 20 ? h : 0) + over(66, 25); const v = Math.round((h + 32768) * 256); line[i * 3] = v >> 16; line[i * 3 + 1] = v >> 8 & 255; line[i * 3 + 2] = v & 255; }
    for (let i = 0; i < 768; i++) { const a = i < 3 ? 0 : line[i - 3], b = up[i], c = i < 3 ? 0 : up[i - 3], q = a + b - c, pa = Math.abs(q - a), pb = Math.abs(q - b), pc = Math.abs(q - c); raw[j * 769 + 1 + i] = line[i] - [0, a, b, (a + b) >> 1, pa <= pb && pa <= pc ? a : pb <= pc ? b : c][f]; } up = line; }
  const chunk = (k, d) => { const b = Buffer.alloc(12 + d.length); b.writeUInt32BE(d.length); b.write(k, 4); d.copy(b, 8); return b; }, head = Buffer.alloc(13); head.writeUInt32BE(256); head.writeUInt32BE(256, 4); head[8] = 8; head[9] = 2;
  return Buffer.concat([Buffer.from("89504e470d0a1a0a", "hex"), chunk("IHDR", head), chunk("IDAT", zlib.deflateSync(raw)), chunk("IEND", Buffer.alloc(0))]);
}
globalThis.fetch = async url => {
  const m = String(url).match(/terrarium\/(\d+)\/(\d+)\/(\d+)\.png$/); if (!m) return new Response(fs.readFileSync(folder + "heights/" + String(url).split("/heights/")[1]));
  if (down) throw new Error("no network"); asked.push(m.slice(1).join("/")); const [z, x, y] = m.slice(1).map(Number), top = Math.atan(Math.sinh(Math.PI * (1 - 2 * y / 2 ** z))) * 360 / TAU, arctic = top > 62;
  return new Response(png(z, x, y, arctic), { headers: { "x-amz-meta-x-imagery-sources": arctic && z > 9 ? "pgdc_5m/1.tif" : z > 9 ? "srtm/N.tif, gmted/a_mea075.tif" : "gmted/a_mea075.tif, etopo1/E.tif" } });
};
const { open, SIDE } = createRequire(import.meta.url)(folder + "heights.js"), earth = open({ base: "http://test/heights/" }), near = (a, b, e, what) => assert(Math.abs(a - b) <= e, `${what}: ${a}, expected ${b}`);
let p = await earth.at(10.3, 30.7); near(p.height, land(10.3, 30.7), .1, "land"); assert.equal(p.water, null); assert.equal(p.step, 30);
p = await earth.at(10.3, 10.7); near(p.height, sea(10.3), 1, "sea floor under a fine tile"); assert.equal(p.water, 0);
p = await earth.at(66, 25); near(p.height, land(66, 25), .5, "ArcticDEM brought to the sea level"); p = await earth.at(66, 15); near(p.height, sea(66), 2, "Arctic sea");
p = await earth.at(-80.37, 77.35); near(p.height, 4090, 25, "Dome A"); p = await earth.at(-60.5, 10); near(p.height, sea(-60.5), 2, "southern ocean");
p = await earth.at(27.98806, 86.92528); assert.equal(p.survey.name, "Everest"); assert.equal(p.survey.height, 8849);
// Neighbouring tiles of the cube agree along their common edge, and heights stand where they belong.
const F = [[1, 0, 0], [0, 0, -1], [0, 1, 0]], tile = (level, x, y) => { const span = 2 / 2 ** level, u = -1 + x * span, v = -1 + y * span; return { q0: F[0].map((c, i) => c + F[1][i] * u + F[2][i] * v), U: F[1], V: F[2], span }; };
const step = 6371000 * 2 / 2 ** 10 / 128 * .8, [a, b] = await Promise.all([earth.patch(tile(10, 812, 600), step), earth.patch(tile(10, 813, 600), step)]); assert.equal(a.data.length, SIDE * SIDE * 2);
for (let j = 0; j < SIDE; j++) for (let k = 0; k < 5; k++) near(a.data[(j * SIDE + 128 + k) * 2], b.data[(j * SIDE + k) * 2], .02, "common edge");
{ const t = tile(10, 812, 600), q = t.q0.map((c, i) => c + (t.U[i] + t.V[i]) * t.span / 2), lat = Math.atan2(q[1], Math.hypot(q[0], q[2])) * 360 / TAU, lon = Math.atan2(-q[2], q[0]) * 360 / TAU; near(a.data[(66 * SIDE + 66) * 2], land(lat, lon), .1, "middle of a tile"); }
// Dead Sea: water at its own level, dry shore below the sea level (real masks, made-up heights: only the level counts).
assert.equal((await earth.patch({ ...tile(12, 0, 0), q0: [Math.cos(31.5 * TAU / 360) * Math.cos(35.48 * TAU / 360), Math.sin(31.5 * TAU / 360), -Math.cos(31.5 * TAU / 360) * Math.sin(35.48 * TAU / 360)], span: 1e-6 }, 30)).data[1], -411);
down = true; await assert.rejects(earth.at(-20, 60), "no network is an error, not a flat plain");
console.log("heights: ok,", asked.length, "tiles"); process.exit(0);
