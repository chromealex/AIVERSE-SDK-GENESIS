// Is the main screen of the site smooth, and does every world open? Runs the built site in the installed Chrome on
// the real GPU: opens each world, waits until it is alive, prints the time between frames at rest, while the
// camera flies to the next world and while the planet is brought closer.
//
//   node tools/bench/site_home.mjs --site DIR [--over] [--size 2180x1230] [--dpr 2] [--worlds earth,saturn] [--shots DIR] [--software]
//        [--walk] [--url https://…/]
//
// DIR is a built site (examples/site.py --out, or a checkout of gh-pages). --over lays this repository's
// examples/site, examples/atlas and examples/solar over it: the next version is measured before it is published.
// --walk measures the walk beside the animals further down the page instead of the worlds; --url takes a published site.
import http from "node:http"; import fs from "node:fs"; import path from "node:path"; import os from "node:os"; import { spawn } from "node:child_process";
const here = path.dirname(new URL(import.meta.url).pathname), ex = path.join(here, "../../examples"), arg = (n, d) => { const i = process.argv.indexOf("--" + n); return i < 0 ? d : process.argv[i + 1]; }, has = n => process.argv.includes("--" + n);
const site = path.resolve(arg("site", ".")), over = has("over"), [W, H] = arg("size", "2180x1230").split("x").map(Number), dpr = +arg("dpr", 2), shots = arg("shots", "");
const chrome = arg("chrome", ["/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "/opt/pw-browsers/chromium", "/usr/bin/google-chrome"].find(f => fs.existsSync(f)));
const TYPES = { html: "text/html", js: "text/javascript", mjs: "text/javascript", css: "text/css", json: "application/json", svg: "image/svg+xml", png: "image/png", jpg: "image/jpeg", webp: "image/webp", wasm: "application/wasm" };
const file = u => { if (u.endsWith("/")) u += "index.html"; const f = path.normalize(u).replace(/^\/+/, "");
  if (over) { const o = /^(solar|craft)\//.test(f) ? path.join(ex, f) : /^atlas\/(\w+\.js|lang\/|plants\/)/.test(f) && f !== "atlas/planets.js" ? path.join(ex, f) : !f.includes("/") ? path.join(ex, "site", f) : ""; if (o && fs.existsSync(o)) return o; }
  return path.join(site, f); };
const server = http.createServer((q, r) => { const u = decodeURIComponent(q.url.split("?")[0]), f = file(u); fs.readFile(f, (e, d) => { if (e) { r.statusCode = 404; return r.end(); } r.setHeader("content-type", TYPES[f.split(".").pop()] || "application/octet-stream"); if (over && u === "/site.js") d = d.toString().replace(/"solar": ?false/, '"solar": true').replace(/^window\.SITE=\{/, m => m + (fs.existsSync(path.join(ex, "craft/craft.js")) ? '"craft":true,' : "")); r.end(d); }); });
await new Promise(ok => server.listen(0, "127.0.0.1", ok));
const home = fs.mkdtempSync(path.join(os.tmpdir(), "site-")), soft = has("software");
const run = spawn(chrome, ["--headless=new", "--remote-debugging-port=0", "--user-data-dir=" + home, "--no-first-run", "--mute-audio", `--window-size=${W},${H}`, `--force-device-scale-factor=${dpr}`, ...(soft ? ["--no-sandbox", "--use-angle=swiftshader", "--enable-unsafe-swiftshader"] : []), "about:blank"]);
const url = await new Promise((ok, no) => { let s = ""; run.stderr.on("data", d => { s += d; const m = s.match(/ws:\/\/\S+/); if (m) ok(m[0]); }); run.on("exit", () => no(new Error("Chrome ended: " + s))); });
const ws = new WebSocket(url); await new Promise(ok => ws.onopen = ok); let id = 0, sid; const wait = new Map(), errors = [];
ws.onmessage = e => { const m = JSON.parse(e.data); if (m.id && wait.has(m.id)) { const [ok, no] = wait.get(m.id); wait.delete(m.id); m.error ? no(new Error(m.error.message)) : ok(m.result); }
  else if (m.method === "Runtime.exceptionThrown") errors.push(m.params.exceptionDetails.exception?.description || m.params.exceptionDetails.text); else if (m.method === "Network.responseReceived" && m.params.response.status >= 400) errors.push(m.params.response.status + " " + m.params.response.url); };
const send = (method, params = {}) => new Promise((ok, no) => { wait.set(++id, [ok, no]); ws.send(JSON.stringify({ id, method, params, sessionId: sid })); }), sleep = ms => new Promise(ok => setTimeout(ok, ms));
const { targetId } = await send("Target.createTarget", { url: "about:blank" }); sid = (await send("Target.attachToTarget", { targetId, flatten: true })).sessionId;
await send("Runtime.enable"); await send("Page.enable"); await send("Network.enable"); await send("Emulation.setDeviceMetricsOverride", { width: W, height: H, deviceScaleFactor: dpr, mobile: false });
const js = async code => { const r = await send("Runtime.evaluate", { expression: code, awaitPromise: true, returnByValue: true }); if (r.exceptionDetails) throw new Error(r.exceptionDetails.exception?.description || r.exceptionDetails.text); return r.result.value; };
await send("Page.addScriptToEvaluateOnNewDocument", { source: "window.L=[];{let p=0;const f=t=>{if(p)L.push(t-p);p=t;requestAnimationFrame(f);};requestAnimationFrame(f);}" });
await send("Page.navigate", { url: arg("url", `http://127.0.0.1:${server.address().port}/`) + "?lang=en" });
const live = async () => { const t = Date.now(); while (Date.now() - t < 40000) { if (await js("!!(window.GENESIS_EXPLORE&&document.querySelector('#sky.on')&&!(GENESIS_EXPLORE.flight&&GENESIS_EXPLORE.flight.flying))").catch(() => false)) return Date.now() - t; await sleep(60); } return -1; };
const frames = async () => { const l = (await js("(()=>{const l=L;L=[];return l})()")).sort((a, b) => a - b), q = p => l.length ? l[Math.min(l.length - 1, Math.floor(p * l.length))].toFixed(0) : "-"; return `${q(.5).padStart(4)} ${q(.95).padStart(4)} ${q(1).padStart(5)}`; };
const shot = async n => { if (shots) { fs.mkdirSync(shots, { recursive: true }); fs.writeFileSync(path.join(shots, n + ".jpg"), Buffer.from((await send("Page.captureScreenshot", { format: "jpeg", quality: 85 })).data, "base64")); } };
console.log(await js(`(()=>{const g=document.createElement("canvas").getContext("webgl2"),e=g.getExtension("WEBGL_debug_renderer_info");return g.getParameter(e?e.UNMASKED_RENDERER_WEBGL:g.RENDERER)})()`), `${W}x${H} @${dpr}`);
if (has("walk")) {
  while (!await js("!!document.querySelector('#steps button')").catch(() => false)) await sleep(100);
  const n = await js("document.querySelectorAll('#steps button').length"); let dead = 0; errors.length = 0; console.log("ms between frames: median, 95 %, worst".padEnd(44), "opens, ms".padEnd(11), "standing".padEnd(17), "walking along");
  for (let i = 0; i < n; i++) {
    const at = u => js(`(()=>{const w=document.querySelector('#world');document.documentElement.style.scrollBehavior='auto';scrollTo(0,w.offsetTop+(w.offsetHeight-innerHeight)*${(i + u) / n});})(),0`), t = Date.now(); await at(.2);
    await sleep(500); while (Date.now() - t < 60000 && !await js("getComputedStyle(document.querySelector('#veil')).opacity==='0'")) await sleep(60);
    const ms = Date.now() - t, bad = errors.length || ms >= 60000; await sleep(1200); await frames(); await sleep(3000); const rest = await frames(); await shot("walk-" + i);
    for (let k = 0; k <= 60; k++) { await at(.2 + .7 * k / 60); await sleep(30); } if (bad) dead++; console.log(String(await js(`document.querySelectorAll('#steps button')[${i}].textContent`)).padEnd(44), String(ms).padEnd(11), rest.padEnd(17), await frames(), bad ? " ERROR " + String(errors[0]).slice(0, 200) : "");
  }
  run.kill(); server.close(); ws.close(); process.exit(dead ? 1 : 0);
}
console.log("first world alive, ms:", await live()); const all = await js("GENESIS_EXPLORE.worlds.map(w=>w.id)"), list = arg("worlds", "") ? arg("worlds", "").split(",") : all; let dead = 0;
console.log("ms between frames: median, 95 %, worst".padEnd(44), "opens, ms".padEnd(11), "on the way".padEnd(17), "at rest".padEnd(17), "coming closer");
for (const w of list) {
  const n = errors.length; await js(`L=[],GENESIS_EXPLORE.at===${JSON.stringify(w)}||(document.querySelector('#sky').classList.remove('on'),GENESIS_EXPLORE.go(${JSON.stringify(w)})),0`); const ms = await live(), way = await frames(); await sleep(1500); await frames(); await sleep(2500); const rest = await frames(); await shot(w);
  for (let i = 0; i < 25; i++) { await send("Input.dispatchMouseEvent", { type: "mouseWheel", x: W * .5, y: H * .5, deltaX: 0, deltaY: -100 }); await sleep(60); } await sleep(600); const near = await frames(), e = errors.slice(n);
  if (ms < 0 || e.length) dead++; console.log(w.padEnd(44), String(ms).padEnd(11), way.padEnd(17), rest.padEnd(17), near, e.length ? " ERROR " + e[0].slice(0, 200) : ""); await shot(w + "-near"); await js("document.querySelector('#home').click(),0");
}
console.log(dead ? dead + " worlds failed" : "every world opens"); run.kill(); server.close(); ws.close(); setTimeout(() => { fs.rmSync(home, { recursive: true, force: true }); process.exit(dead ? 1 : 0); }, 500);
