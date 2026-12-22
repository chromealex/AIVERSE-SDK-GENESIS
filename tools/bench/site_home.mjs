// Is the main screen of the site smooth, and does every world open? Runs the built site in the installed Chrome on
// the real GPU: opens each world, waits until it is alive, prints the time between frames at rest, while the
// camera flies to the next world and while the planet is brought closer.
//
//   node tools/bench/site_home.mjs --site DIR [--over] [--moon] [--size 2180x1230] [--dpr 2] [--worlds earth,saturn] [--shots DIR] [--software]
//        [--walk]
//
// DIR is a built site (examples/site.py --out, or a checkout of gh-pages). --over lays this repository's
// examples/site, examples/atlas and examples/solar over it: the next version is measured before it is published.
// --moon instead checks the lunar demo inside the main screen: how long until it takes over, the frames on the way from
// orbit to the Apollo 11 site and at the ground, and the memory of Chrome before, there and after leaving for Mars.
// --trace adds what the demo did before every frame longer than 80 ms: pipelines, shaders, uploads, its own work in the frame.
// --walk measures the walk beside the animals (examples/site/walk.js) instead.
import http from "node:http"; import fs from "node:fs"; import path from "node:path"; import os from "node:os"; import { spawn, execSync } from "node:child_process";
const here = path.dirname(new URL(import.meta.url).pathname), ex = path.join(here, "../../examples"), arg = (n, d) => { const i = process.argv.indexOf("--" + n); return i < 0 ? d : process.argv[i + 1]; }, has = n => process.argv.includes("--" + n);
const site = path.resolve(arg("site", ".")), over = has("over"), [W, H] = arg("size", "2180x1230").split("x").map(Number), dpr = +arg("dpr", 2), shots = arg("shots", "");
const chrome = arg("chrome", ["/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "/opt/pw-browsers/chromium", "/usr/bin/google-chrome"].find(f => fs.existsSync(f)));
const TYPES = { html: "text/html", js: "text/javascript", mjs: "text/javascript", css: "text/css", json: "application/json", svg: "image/svg+xml", png: "image/png", jpg: "image/jpeg", webp: "image/webp", wasm: "application/wasm" };
const file = u => { if (u.endsWith("/")) u += "index.html"; const f = path.normalize(u).replace(/^\/+/, "");
  if (over) { const o = /^(solar|craft|places)\//.test(f) ? path.join(ex, f) : /^atlas\/(\w+\.js|lang\/|plants\/|sea\/|ground\/|macro\/|fauna\/)/.test(f) && f !== "atlas/planets.js" ? path.join(ex, f) : !f.includes("/") ? path.join(ex, "site", f) : ""; if (o && fs.existsSync(o)) return o; }
  return path.join(site, f); };
const ARTICLE = `<!DOCTYPE html><meta charset="utf-8"><link rel="icon" href="data:,"><script src="atlas/i18n.js"></script><script type="importmap">{"imports":{"three":"./three/build/three.module.js","three/addons/":"./three/examples/jsm/"}}</script>
<body style="margin:0"><div style="height:60vh"></div><div id="walkhere"></div><div style="height:100vh"></div><script type="module">window.WALK=await import("./walk.js")</script>`;
const server = http.createServer((q, r) => { const u = decodeURIComponent(q.url.split("?")[0]), f = file(u); if (u === "/walk-bench") { r.setHeader("content-type", "text/html"); return r.end(ARTICLE); } fs.readFile(f, (e, d) => { if (e) { r.statusCode = 404; return r.end(); } r.setHeader("content-type", TYPES[f.split(".").pop()] || "application/octet-stream"); if (over && u === "/site.js") d = d.toString().replace(/"solar": ?false/, '"solar": true').replace(/^window\.SITE=\{/, m => m + ["craft", "places"].filter(n => fs.existsSync(path.join(ex, n, n + ".js"))).map(n => `"${n}":true,`).join("")); r.end(d); }); });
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
if (has("trace")) await send("Page.addScriptToEvaluateOnNewDocument", { source: `if(/moon/.test(location.pathname)){
  const TR=window.TR=[];let c={},busy=0;const add=(k,v)=>{c[k]=(c[k]||0)+v;},wrap=(o,n,f)=>{const was=o&&o[n];if(was)o[n]=function(...a){const t=performance.now(),r=was.apply(this,a);f(performance.now()-t,a);return r;};};
  if(window.GPUDevice){for(const n of ['createRenderPipeline','createComputePipeline','createShaderModule','createTexture','createBuffer'])wrap(GPUDevice.prototype,n,ms=>{add(n,1);add(n+' ms',ms);});
    wrap(GPUQueue.prototype,'writeBuffer',(ms,a)=>add('buffer MB',(a[4]??a[2].byteLength)/1048576));wrap(GPUQueue.prototype,'writeTexture',(ms,a)=>add('texture MB',a[1].byteLength/1048576));wrap(GPUQueue.prototype,'submit',ms=>add('submit ms',ms));}
  const G=WebGL2RenderingContext.prototype;wrap(G,'linkProgram',()=>add('linkProgram',1));wrap(G,'getProgramParameter',ms=>add('getProgramParameter ms',ms));
  const raf=window.requestAnimationFrame.bind(window);window.requestAnimationFrame=f=>raf(t=>{const a=performance.now();f(t);busy+=performance.now()-a;});
  let last=0;(function tick(){const t=performance.now(),d=t-last;if(last&&d>80){const p=JSON.parse(document.querySelector('canvas')?.dataset.pose||'[0,0,0]')[2];TR.push(Math.round(t)+' gap '+Math.round(d)+' ms, own '+Math.round(busy)+' ms, at '+p.toPrecision(3)+' m '+Object.entries(c).filter(e=>e[1]>=.5).map(e=>e[0]+' '+(e[1]<10?e[1].toFixed(1):Math.round(e[1]))).join(', '));}last=t;c={};busy=0;raf(tick);})();
  let ready=0;setInterval(()=>{const m=window.Module;if(!m)return;if(!!m.surfaceReady!==!!ready){ready=!!m.surfaceReady;TR.push(Math.round(performance.now())+' ground '+(ready?'ready':'gone'));}if(m.consumeCraft&&!m.traced){m.traced=1;const was=m.consumeCraft;m.consumeCraft=k=>{TR.push(Math.round(performance.now())+' craft '+k);return was(k);};}},20);}` });
await send("Page.navigate", { url: `http://127.0.0.1:${server.address().port}/${has("walk") ? "walk-bench" : ""}?lang=en` });
const live = async () => { const t = Date.now(); while (Date.now() - t < 40000) { if (await js("!!(window.GENESIS_EXPLORE&&document.querySelector('#sky.on')&&!(GENESIS_EXPLORE.flight&&GENESIS_EXPLORE.flight.flying))").catch(() => false)) return Date.now() - t; await sleep(60); } return -1; };
const frames = async () => { const l = (await js("(()=>{const l=L;L=[];return l})()")).sort((a, b) => a - b), q = p => l.length ? l[Math.min(l.length - 1, Math.floor(p * l.length))].toFixed(0) : "-"; return `${q(.5).padStart(4)} ${q(.95).padStart(4)} ${q(1).padStart(5)}`; };
const shot = async n => { if (shots) { fs.mkdirSync(shots, { recursive: true }); fs.writeFileSync(path.join(shots, n + ".jpg"), Buffer.from((await send("Page.captureScreenshot", { format: "jpeg", quality: 85 })).data, "base64")); } };
console.log(await js(`(()=>{const g=document.createElement("canvas").getContext("webgl2"),e=g.getExtension("WEBGL_debug_renderer_info");return g.getParameter(e?e.UNMASKED_RENDERER_WEBGL:g.RENDERER)})()`), `${W}x${H} @${dpr}`);
const until0 = async code => { const t = Date.now(); while (Date.now() - t < 60000) { if (await js(code).catch(() => false)) return Date.now() - t; await sleep(60); } return -1; };
if (has("walk")) {
  // The block of examples/site/walk.js on an empty article: every planet that has a walk.
  await until0("!!window.WALK"); let dead = 0; console.log("ms between frames: median, 95 %, worst".padEnd(44), "opens, ms".padEnd(11), "standing".padEnd(17), "scrolling past");
  for (const slug of arg("worlds", "") ? arg("worlds", "").split(",") : await js("WALK.WALKS")) {
    const t = Date.now(); await js(`(async()=>{scrollTo(0,0);window.W=await WALK.walk(document.querySelector('#walkhere'),${JSON.stringify(slug)});scrollTo(0,innerHeight*.55);return 0})()`);
    const ms = await until0("!!document.querySelector('.gwalk .tag')&&getComputedStyle(document.querySelector('.gwalk .veil')).opacity==='0'") < 0 ? -1 : Date.now() - t; await sleep(1200); await frames(); await sleep(3000); const rest = await frames(); await shot("walk-" + slug);
    for (let k = 0; k <= 60; k++) { await js(`scrollTo(0,innerHeight*${.1 + .9 * k / 60}),0`); await sleep(30); } const bad = errors.length || ms < 0; if (bad) dead++;
    console.log(slug.padEnd(44), String(ms).padEnd(11), rest.padEnd(17), await frames(), bad ? " ERROR " + String(errors[0]).slice(0, 200) : ""); await js("W.close(),0");
  }
  run.kill(); server.close(); ws.close(); process.exit(dead ? 1 : 0);
}
const memory = () => { const row = execSync("ps -axo pid=,rss=,command=", { maxBuffer: 1 << 26 }).toString().split("\n").filter(l => l.includes(home)); let mb = row.reduce((k, l) => k + +l.trim().split(/\s+/)[1], 0) / 1024;
  let foot = ""; try { foot = execSync("footprint " + row.map(l => "-p " + l.trim().split(/\s+/)[0]).join(" ") + " 2>/dev/null").toString().split("\n").filter(l => /Footprint:/.test(l)).map(l => l.match(/Footprint: ([\d.]+ \w+)/)?.[1]).join(" + "); } catch { } return `${mb.toFixed(0)} MB resident${foot ? ", footprint " + foot : ""}`; };
if (has("moon")) {
  const until = async (code, ms) => { const t = Date.now(); while (Date.now() - t < ms) { if (await js(code).catch(() => false)) return Date.now() - t; await sleep(50); } return -1; }, state = () => js("(s=>`${s.lat.toFixed(3)}, ${s.lon.toFixed(3)}, ${s.altitude.toPrecision(3)} m`)(GENESIS_EXPLORE.view.state())"), row = async n => { console.log(n.padEnd(34), await frames(), " ", await state()); if (has("trace")) for (const l of await js("(()=>{const w=GENESIS_EXPLORE.view.win;return w&&w.TR?w.TR.splice(0):[]})()")) console.log("    " + l); };
  console.log("Earth alive, ms:", await live()); await sleep(3000); console.log("memory at the Earth:", memory()); let bad = 0; console.log("ms between frames".padEnd(34), "median, 95 %, worst");
  for (let round = 1; round < 4; round++) {
    await js("GENESIS_EXPLORE.go('moon'),L=[],0"); await until("GENESIS_EXPLORE.view.state().body==='moon'&&GENESIS_EXPLORE.view.state().orbit&&!!document.querySelector('.craft-tag')", 60000); await sleep(3000); await row("orbit at rest"); await shot("moon-orbit-" + round);
    const down = async () => { await js("GENESIS_EXPLORE.view.go({lat:.67416,lon:23.47314,distance:3e5}),0"); return until("!!document.querySelector('#sky.moon')", 60000); }, ms = await down(); if (ms < 0) { bad++; console.log("the lunar demo did not take over"); break; }
    console.log(`round ${round}: takes over after ${ms} ms, backend`, await js("GENESIS_EXPLORE.view.canvas.dataset.backend")); await sleep(1500); await row("the change itself"); await shot("moon-change-" + round);
    await js("GENESIS_EXPLORE.view.go({lat:.67416,lon:23.47314,distance:12}).then(()=>0)"); await row("from 300 km to Apollo 11"); await sleep(4000); await row("the ground settles"); await js("GENESIS_EXPLORE.view.rise(),0"); await until("GENESIS_EXPLORE.view.state().orbit", 15000); await sleep(1000); await row("back to orbit");
    for (let i = 0; i < 30; i++) { await send("Input.dispatchMouseEvent", { type: "mouseWheel", x: W * .5, y: H * .5, deltaX: 0, deltaY: -100 }); await sleep(60); } await sleep(1500); await row("wheel down"); await shot("moon-wheel-" + round); if (await down() < 0) { bad++; console.log("no second takeover"); break; }
    await js("GENESIS_EXPLORE.view.go({lat:.67416,lon:23.47314,distance:12}).then(()=>0)"); await row("low flight to Apollo 11"); await sleep(4000); await row("the ground settles"); await sleep(1500); await row("at Apollo 11"); await shot("moon-apollo-" + round); console.log("memory at the ground:", memory());
    await js("document.querySelector('#home').click(),0"); await sleep(4000); await row("home to orbit"); await shot("moon-home-" + round);
    await js("GENESIS_EXPLORE.go('mars'),0"); await sleep(8000); console.log("left for Mars, frames of the demo:", await js("document.querySelectorAll('iframe').length"), "memory:", memory());
  }
  for (const e of new Set(errors)) console.log("ERROR", e.slice(0, 200)); run.kill(); server.close(); ws.close(); await sleep(500); fs.rmSync(home, { recursive: true, force: true }); process.exit(bad || errors.length ? 1 : 0);
}
console.log("first world alive, ms:", await live()); const all = await js("GENESIS_EXPLORE.worlds.map(w=>w.id)"), list = arg("worlds", "") ? arg("worlds", "").split(",") : all; let dead = 0;
console.log("ms between frames: median, 95 %, worst".padEnd(44), "opens, ms".padEnd(11), "on the way".padEnd(17), "at rest".padEnd(17), "coming closer");
for (const w of list) {
  const n = errors.length; await js(`L=[],GENESIS_EXPLORE.at===${JSON.stringify(w)}||(document.querySelector('#sky').classList.remove('on'),GENESIS_EXPLORE.go(${JSON.stringify(w)})),0`); const ms = await live(), way = await frames(); await sleep(1500); await frames(); await sleep(2500); const rest = await frames(); await shot(w);
  for (let i = 0; i < 25; i++) { await send("Input.dispatchMouseEvent", { type: "mouseWheel", x: W * .5, y: H * .5, deltaX: 0, deltaY: -100 }); await sleep(60); } await sleep(600); const near = await frames(), e = errors.slice(n);
  if (ms < 0 || e.length) dead++; console.log(w.padEnd(44), String(ms).padEnd(11), way.padEnd(17), rest.padEnd(17), near, e.length ? " ERROR " + e[0].slice(0, 200) : ""); await shot(w + "-near"); await js("document.querySelector('#home').click(),0");
}
console.log(dead ? dead + " worlds failed" : "every world opens"); run.kill(); server.close(); ws.close(); setTimeout(() => { fs.rmSync(home, { recursive: true, force: true }); process.exit(dead ? 1 : 0); }, 500);
