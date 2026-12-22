// Is the ground of examples/atlas/orbit.js whole? Looks for steps in the height function: walls and hairlines that no
// zoom would smooth. Bakes tiles at random places, follows the sharpest edge of each down to millimetres and reports
// the edges that stay a step.
//
//   node tools/bench/orbit_ground.mjs --maps DIR[,DIR...] [--places 40] [--orbit FILE] [--seed 1] [--at "81.87,180 ..."]
//
// A DIR is what genesis_globe wrote. Needs Playwright with Chromium; no GPU. Exit code 1 when a step is found.
import { createRequire } from "node:module";
import http from "node:http"; import fs from "node:fs"; import path from "node:path"; import { fileURLToPath } from "node:url";
const { chromium } = createRequire(import.meta.url)("playwright");
const here = path.dirname(fileURLToPath(import.meta.url)), arg = (n, d) => { const i = process.argv.indexOf("--" + n); return i < 0 ? d : process.argv[i + 1]; };
const maps = arg("maps", ".").split(","), orbit = path.resolve(arg("orbit", path.join(here, "../../examples/atlas/orbit.js"))), places = +arg("places", 40), at = arg("at", "").split(" ").filter(Boolean).map(s => s.split(",").map(Number)), seed = +arg("seed", 1);
const types = { ".js": "text/javascript", ".json": "application/json", ".jpg": "image/jpeg" };
const srv = http.createServer((q, r) => {
  const u = decodeURIComponent(q.url.split("?")[0]), m = u.match(/^\/m(\d+)\/([\w.-]+)$/), f = m ? path.join(maps[+m[1]], m[2]) : u === "/orbit.js" ? orbit : /^\/[\w-]+\.js$/.test(u) ? path.join(path.dirname(orbit), u) : /^\/(ground|macro)\//.test(u) ? path.join(path.dirname(orbit), path.normalize(u)) : null;
  if (!f) { r.setHeader("content-type", "text/html"); return r.end("<!doctype html><canvas id=c width=64 height=64></canvas><script src=/orbit.js></script>"); }
  fs.readFile(f, (e, d) => { if (e) { r.statusCode = 404; return r.end(); } r.setHeader("content-type", types[path.extname(f)] || "application/octet-stream"); r.end(d); });
});
await new Promise(r => srv.listen(0, "127.0.0.1", r));
const browser = await chromium.launch({ args: ["--use-gl=angle", "--use-angle=swiftshader", "--enable-unsafe-swiftshader", "--ignore-gpu-blocklist"] });
const page = await browser.newPage(); page.on("pageerror", e => { console.error(e.message); process.exitCode = 1; });
await page.goto(`http://127.0.0.1:${srv.address().port}/`); let bad = 0;
for (let i = 0; i < maps.length; i++) {
  const found = await page.evaluate(async ([i, places, seed, at]) => {
    const V = window.V = window.V || GenesisOrbit.mount(document.getElementById("c"), { manual: true, spin: false, mobile: false }); await V.show(`/m${i}/`); V.o.size = [64, 64]; V.setup();
    const gl = V.gl, N = 261, E = 2, out = []; let s = seed * 7919 + i; const rnd = () => { s = Math.imul(s ^ s >>> 15, 0x2c1b3c6d) + 0x9e3779b9 | 0; return ((s ^ s >>> 13) >>> 0) / 4294967296; };
    const heights = t => { V.bake(t); gl.bindFramebuffer(gl.FRAMEBUFFER, V.scratchF); gl.readBuffer(gl.COLOR_ATTACHMENT0); const a = new Float32Array(N * N * 4), h = new Float32Array(N * N); gl.readPixels(0, 0, N, N, gl.RGBA, gl.FLOAT, a); for (let k = 0; k < N * N; k++) h[k] = a[k * 4] + a[k * 4 + 1]; V.release(t); return h; };
    const ice = V.layers.some(l => l[0] === "ice"), gap = (a, b) => V.wet && Math.max(a, b) < 0 && Math.min(a, b) > -3 && ice ? 0 : V.wet && Math.max(a, b) >= 0 ? Math.abs(Math.max(a, 0) - Math.max(b, 0)) : Math.abs(a - b);   // the edge of a floe stands above the water, not above the bottom; its foot under water, down to 3 m, may break off
    const edges = (h, n) => { const all = []; for (let y = E; y < N - E - 1; y++) for (let x = E; x < N - E - 1; x++) { const k = y * N + x; for (const d of [1, N]) { const j = gap(h[k + d], h[k]), e = j - .5 * (gap(h[k], h[k - d]) + gap(h[k + 2 * d], h[k + d])); if (e > .004) all.push([e, x, y, j]); } } all.sort((a, b) => b[0] - a[0]); const top = []; for (const c of all) { if (top.every(q => Math.hypot(q[1] - c[1], q[2] - c[2]) > 24)) top.push(c); if (top.length === n) break; } return top; };
    const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], near = ([lat, lon], n, rnd) => {   // a tile within some kilometres of a place
      const a = (lat + (rnd() - .5) * .05) * Math.PI / 180, w = (lon + (rnd() - .5) * .05) * Math.PI / 180, d = [Math.cos(a) * Math.cos(w), Math.sin(a), -Math.cos(a) * Math.sin(w)], q = V.probeTile(d), f = [0, 1, 2, 3, 4, 5].find(f => { const t = V.tile(f, 0, 0, 0, null); return dot(t.c, d) > 0 && dot(t.U, q.U) > .99 && dot(t.V, q.V) > .99; }), at = v => Math.min(n - 1, Math.floor((v + 1) / 2 * n));
      return [f, Math.log2(n), at(dot(q.q0, q.U)), at(dot(q.q0, q.V))]; };
    for (let p = 0; p < places; p++) {
      const L = 13 + (p % 3), n = 2 ** L, t = V.tile(...(at.length ? near(at[p % at.length], n, rnd) : [Math.floor(rnd() * 6), L, Math.floor(rnd() * n), Math.floor(rnd() * n)]), null);
      for (const top of edges(heights(t), 4)) {
        let c = top, q = t, step = top[3], k = 0; for (; k < 3; k++) { const u = (c[1] + .5 - E) / 256, v = (c[2] + .5 - E) / 256, X = q.x * 16 + Math.floor(u * 16), Y = q.y * 16 + Math.floor(v * 16); q = V.tile(q.face, q.level + 4, X, Y, null); const e = edges(heights(q), 1)[0]; if (!e || e[3] < step * .3) break; c = e; step = e[3]; }
        if (k === 3) { const d = q.c, a = 180 / Math.PI; out.push({ lat: +(Math.asin(d[1]) * a).toFixed(6), lon: +(Math.atan2(-d[2], d[0]) * a).toFixed(6), step: +step.toFixed(3) }); }
      }
    }
    return { name: V.g.name, out };
  }, [i, places, seed, at]);
  bad += found.out.length; console.log(found.name.padEnd(16), places, "places,", found.out.length, "steps", found.out.slice(0, 5).map(o => `${o.step} m at ${o.lat}, ${o.lon}`).join("; "));
}
await browser.close(); srv.close(); if (bad) process.exitCode = 1;
