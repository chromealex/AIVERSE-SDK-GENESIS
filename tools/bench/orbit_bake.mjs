// What does one tile of examples/atlas/orbit.js cost the GPU? Bakes the same tiles again and again at given places, with
// and without the layers, and prints microseconds per tile for every level of zoom.
//
//   node tools/bench/orbit_bake.mjs --maps DIR [--at "-62.3614,0.07 80.0008,0.004"] [--levels 6,9,12,15,18,21] [--layers "none ice.js"] [--times 60] [--software]
//
// A layer may be a path to another version of a file of the same name: "none ice.js /tmp/old/ice.js". Needs Playwright and Chrome.
import { createRequire } from "node:module"; import http from "node:http"; import fs from "node:fs"; import path from "node:path";
const { chromium } = createRequire(import.meta.url)("playwright");
const arg = (n, d) => { const i = process.argv.indexOf("--" + n); return i < 0 ? d : process.argv[i + 1]; }, here = path.dirname(new URL(import.meta.url).pathname), atlas = path.join(here, "../../examples/atlas"), maps = path.resolve(arg("maps", "."));
const at = arg("at", "-62.3614,0.07 80.0008,0.004").split(" ").map(s => s.split(",").map(Number)), levels = arg("levels", "6,9,12,15,18,21").split(",").map(Number), layers = arg("layers", "none ice.js").split(" "), software = process.argv.includes("--software"), times = +arg("times", software ? 3 : 60);
let layer = "";
const server = http.createServer((q, r) => { const u = decodeURIComponent(q.url.split("?")[0]); if (u === "/") { r.setHeader("content-type", "text/html"); return r.end("<!doctype html><canvas width=64 height=64></canvas><script src=/orbit.js></script>"); }
  const f = u === "/" + path.basename(layer) && layer.includes("/") ? layer : /^\/[\w-]+\.js$/.test(u) ? path.join(atlas, u) : path.join(maps, path.normalize(u.replace(/^\/maps/, ""))); fs.readFile(f, (e, d) => { if (e) { r.statusCode = 404; return r.end(); } r.setHeader("content-type", f.endsWith(".js") ? "text/javascript" : f.endsWith(".json") ? "application/json" : "application/octet-stream"); r.setHeader("cache-control", "no-store"); r.end(d); }); });
await new Promise(ok => server.listen(0, ok));
const chrome = software ? undefined : ["/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "/usr/bin/google-chrome"].find(f => fs.existsSync(f));
const browser = await chromium.launch({ executablePath: chrome, args: ["--ignore-gpu-blocklist", ...(software ? ["--use-angle=swiftshader", "--enable-unsafe-swiftshader"] : process.platform === "darwin" ? ["--use-angle=metal"] : [])] });
for (layer of layers) {
  const page = await browser.newPage(); page.on("pageerror", e => console.log("page error:", e.message.slice(0, 900))); page.on("console", m => { if (m.type() === "error") console.log(m.text().slice(0, 300)); });
  await page.goto(`http://127.0.0.1:${server.address().port}/`);
  const rows = await page.evaluate(async ([files, at, levels, times]) => {
    const V = await GenesisOrbit.mount(document.querySelector("canvas"), { maps: "/maps/", manual: true, layers: files }), gl = V.gl, px = new Float32Array(4), dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], out = [];
    const done = () => { gl.bindFramebuffer(gl.FRAMEBUFFER, V.scratchF); gl.readBuffer(gl.COLOR_ATTACHMENT0); gl.readPixels(0, 0, 1, 1, gl.RGBA, gl.FLOAT, px); };
    for (const [la, lo] of at) {
      const a = la * Math.PI / 180, w = lo * Math.PI / 180, d = [Math.cos(a) * Math.cos(w), Math.sin(a), -Math.cos(a) * Math.sin(w)], q = V.probeTile(d), face = [0, 1, 2, 3, 4, 5].find(i => { const t = V.tile(i, 0, 0, 0, null); return dot(t.c, d) > 0 && dot(t.U, q.U) > .99 && dot(t.V, q.V) > .99; }), row = [];
      for (const L of levels) { const n = 2 ** L, X = Math.min(n - 1, Math.floor((dot(q.q0, q.U) + 1) / 2 * n)), Y = Math.min(n - 1, Math.floor((dot(q.q0, q.V) + 1) / 2 * n)); let best = 1e9;
        for (let k = 0; k < 4; k++) { done(); const t0 = performance.now(); for (let i = 0; i < times; i++) { const t = V.tile(face, L, X, Y, null); V.bake(t); V.release(t); } done(); best = Math.min(best, (performance.now() - t0) / times); } row.push((best * 1e3).toFixed(0).padStart(7)); }
      out.push(String(la + "," + lo).padEnd(18) + row.join("")); }
    V.dispose(); return out; }, [layer === "none" ? [] : [path.basename(layer)], at, levels, times]);
  console.log(layer, "  microseconds per tile, levels", levels.join(" ")); for (const r of rows) console.log("  " + r); await page.close();
}
await browser.close(); server.close();
