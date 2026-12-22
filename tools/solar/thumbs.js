// The comets wear the picture of 67P (a copy): from far off they are lost among the orbits.
// Small pictures of the bodies on a transparent ground: examples/solar/<id>/thumb.webp, 512 x 512.
//   node tools/solar/thumbs.js [id ...]        needs Playwright with Chromium; draws in software, a few seconds a body
const { chromium } = require("playwright"), http = require("http"), fs = require("fs"), path = require("path");
const root = path.resolve(__dirname, "../../examples"), type = { ".js": "text/javascript; charset=utf-8", ".json": "application/json", ".png": "image/png", ".jpg": "image/jpeg", ".webp": "image/webp" };
const server = http.createServer((q, r) => { const u = decodeURIComponent(q.url.split("?")[0]); if (u === "/") { r.setHeader("content-type", "text/html"); r.end("<body><div id=c style='width:512px;height:512px'></div>"); return; }
  fs.readFile(path.join(root, path.normalize(u)), (e, b) => { if (e) { r.statusCode = 404; r.end(); return; } r.setHeader("content-type", type[path.extname(u)] || "application/octet-stream"); r.end(b); }); });
(async () => {
  await new Promise(k => server.listen(0, k)); const only = process.argv.slice(2), bodies = JSON.parse(fs.readFileSync(root + "/solar/bodies.json")).bodies.filter(b => b.id !== "comets" && (only.length ? only.includes(b.id) : fs.existsSync(`${root}/solar/${b.id}`) || b.view.as));
  const browser = await chromium.launch({ args: ["--use-gl=angle", "--use-angle=swiftshader", "--enable-unsafe-swiftshader", "--ignore-gpu-blocklist"] }), page = await browser.newPage({ viewport: { width: 512, height: 512 } }); page.on("pageerror", e => console.error(e.message));
  await page.goto(`http://localhost:${server.address().port}/`); await page.addScriptTag({ url: "/solar/solar.js" });
  for (const b of bodies) {
    const url = await page.evaluate(async b => {
      const el = document.getElementById("c"), size = 512; if (b.view.type === "craft") { el.replaceChildren(); return (await GenesisSolar.still(el, b, size)).toDataURL("image/webp", .9); } const one = async back => {
        el.replaceChildren(); const v = await GenesisSolar.mount(el, { body: b.id, manual: true, preserve: true, mobile: false, size: [size, size], anchor: { x: .5, y: .5, radius: b.view.type === "globe" ? .47 : .47 / (b.id === "saturn" ? 1.5 : b.view.type === "star" && !b.view.as ? 1.45 : 1) }, ...(back === undefined ? {} : { back }) });
        await new Promise(k => setTimeout(k, b.view.as === "sun" ? 9000 : b.view.as ? 700 : 50)); v.live.capture(); if (b.view.as) v.trace(0); const c = document.createElement("canvas"); c.width = c.height = size; const g = c.getContext("2d"); g.drawImage(v.live.canvas, 0, 0); if (b.view.as) g.drawImage(v.over.canvas, 0, 0); const d = g.getImageData(0, 0, size, size); v.dispose(); return [c, g, d]; };
      const [c, g, d] = await one(b.view.type === "globe" ? undefined : 0), p = d.data;
      if (b.view.type === "globe") { const air = b.id === "titan" ? 1.03 : 1, R = .47 * size * air; for (let y = 0; y < size; y++) for (let x = 0; x < size; x++) { const k = R - Math.hypot(x + .5 - size / 2, y + .5 - size / 2); p[(y * size + x) * 4 + 3] = 255 * Math.min(1, Math.max(0, k)); } }
      else if (b.view.type === "giant" || b.view.type === "rock") { const w = (await one(1))[2].data, white = Math.max(...w.slice(0, 3)); for (let i = 0; i < p.length; i += 4) { const far = Math.hypot(i / 4 % size / size - .5, (i / 4 / size | 0) / size - .5), a = Math.min(1, Math.max(0, 1 - (w[i + 1] - p[i + 1]) / white)) * (b.id === "saturn" || b.view.type === "rock" ? 1 : Math.min(1, Math.max(0, (.5 - far) * 14))); p[i + 3] = 255 * a; if (a > 0) for (let k = 0; k < 3; k++) p[i + k] = Math.min(255, p[i + k] / a); } }
      else for (let y = 0; y < size; y++) for (let x = 0; x < size; x++) { const i = (y * size + x) * 4, m = Math.max(p[i], p[i + 1], p[i + 2], 1), r = Math.hypot(x - size / 2, y - size / 2) / size * 2, a = Math.min(1, m / 200) * Math.min(1, Math.max(0, (1 - r) * 5)); for (let k = 0; k < 3; k++) p[i + k] = Math.min(255, p[i + k] / Math.min(1, m / 200)); p[i + 3] = 255 * a; }
      g.putImageData(d, 0, 0); return c.toDataURL("image/webp", .9);
    }, b).catch(e => (console.error(b.id, String(e).slice(0, 300)), null));
    if (url) { fs.mkdirSync(`${root}/solar/${b.id}`, { recursive: true }); fs.writeFileSync(`${root}/solar/${b.id}/thumb.webp`, Buffer.from(url.split(",")[1], "base64")); console.log(b.id); }
  }
  await browser.close(); server.close();
})();
