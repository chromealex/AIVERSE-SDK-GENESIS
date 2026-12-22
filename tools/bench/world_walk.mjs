// The walk among animals on AIVERSE, on a real video card: how long until it stands, the time between frames, a picture.
//   node tools/bench/world_walk.mjs --site DIR [--size 1920x1080] [--dpr 2] [--walk amboseli] [--without clouds,sea] [--seconds 10] [--shots DIR] [--name x]
// DIR: what examples/world/build.sh made, with solar/ and atlas/earth/ beside the page. The installed Chrome, headless.
import http from "node:http"; import fs from "node:fs"; import path from "node:path"; import os from "node:os"; import { spawn } from "node:child_process";
const arg = (n, d) => { const i = process.argv.indexOf("--" + n); return i < 0 ? d : process.argv[i + 1]; }, sleep = ms => new Promise(ok => setTimeout(ok, ms));
const site = path.resolve(arg("site", ".")), [W, H] = arg("size", "1920x1080").split("x").map(Number), dpr = +arg("dpr", 2), shots = arg("shots", ""), name = arg("name", "walk"), seconds = +arg("seconds", 10);
const chrome = arg("chrome", ["/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "/usr/bin/google-chrome"].find(f => fs.existsSync(f)));
const TYPES = { html: "text/html", js: "text/javascript", json: "application/json", png: "image/png", jpg: "image/jpeg", webp: "image/webp", wasm: "application/wasm" };
const server = http.createServer((q, r) => fs.readFile(path.join(site, path.normalize(decodeURIComponent(q.url.split("?")[0])).replace(/\/$/, "/index.html")), (e, d) => { if (e) { r.statusCode = 404; return r.end(); } r.setHeader("content-type", TYPES[q.url.split("?")[0].split(".").pop()] || (q.url.startsWith("/?") ? "text/html" : "application/octet-stream")); r.end(d); }));
await new Promise(ok => server.listen(0, "127.0.0.1", ok));
const home = fs.mkdtempSync(path.join(os.tmpdir(), "walk-")), run = spawn(chrome, ["--headless=new", "--remote-debugging-port=0", "--user-data-dir=" + home, "--no-first-run", "--mute-audio", `--window-size=${W},${H}`, "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
const end = code => { run.kill(); server.close(); setTimeout(() => { fs.rmSync(home, { recursive: true, force: true, maxRetries: 5, retryDelay: 200 }); process.exit(code); }, 300); };
const url = await new Promise((ok, no) => { let s = ""; run.stderr.on("data", d => { s += d; const m = s.match(/ws:\/\/\S+/); if (m) ok(m[0]); }); run.on("exit", () => no(new Error("Chrome ended: " + s))); });
const ws = new WebSocket(url); await new Promise(ok => ws.onopen = ok); let id = 0, sid; const wait = new Map();
ws.onmessage = e => { const m = JSON.parse(e.data); if (m.id && wait.has(m.id)) { const [ok, no] = wait.get(m.id); wait.delete(m.id); m.error ? no(new Error(m.error.message)) : ok(m.result); } else if (m.method === "Runtime.consoleAPICalled" && m.params.type !== "log") console.log("  page:", m.params.args.map(a => a.value).join(" ").slice(0, 300)); else if (m.method === "Runtime.exceptionThrown") console.log("  error:", JSON.stringify(m.params.exceptionDetails).slice(0, 400)); };
const send = (method, params = {}) => new Promise((ok, no) => { wait.set(++id, [ok, no]); ws.send(JSON.stringify({ id, method, params, sessionId: sid })); });
const ev = async x => { const r = await send("Runtime.evaluate", { expression: x, awaitPromise: true, returnByValue: true }); if (r.exceptionDetails) throw new Error(JSON.stringify(r.exceptionDetails).slice(0, 400)); return r.result.value; };
const { targetId } = await send("Target.createTarget", { url: "about:blank" }); sid = (await send("Target.attachToTarget", { targetId, flatten: true })).sessionId;
await send("Runtime.enable"); await send("Page.enable"); await send("Emulation.setDeviceMetricsOverride", { width: W, height: H, deviceScaleFactor: dpr, mobile: false });
const t0 = Date.now(); await send("Page.navigate", { url: `http://127.0.0.1:${server.address().port}/index.html?walk=${arg("walk", "amboseli")}` });
const until = async (x, s) => { const t = Date.now(); while (Date.now() - t < s * 1000) { if (await ev(x).catch(() => false)) return true; await sleep(100); } return false; };
if (!await until("!!window.view", 30)) { console.log("the page did not open"); end(1); }
console.log("page", Date.now() - t0, "ms;", await ev("(()=>{const g=document.createElement('canvas').getContext('webgl2'),x=g.getExtension('WEBGL_debug_renderer_info');return g.getParameter(x.UNMASKED_RENDERER_WEBGL)})()"));
for (const l of arg("without", "").split(",").filter(Boolean)) await ev(`view.layer('${l}',0),1`);
await ev("document.querySelector('nav').style.display=document.querySelector('output').style.display='none';document.querySelectorAll('input[type=checkbox]').forEach(e=>(e.closest('label')||e).style.display='none');1");
// What the time goes to: where the camera is, how much of the picture is there, frames so far, ms of one tile.
const log = setInterval(() => ev("(()=>{const s=view.state();return [s.altitude|0,s.share.toFixed(2),s.tiles,s.frames,(view.ms||0).toFixed(0)].join(' ')})()").then(l => console.log("  " + ((Date.now() - t0) / 1000).toFixed(0) + " s: height share tiles frames ms/tile " + l)).catch(() => {}), 3000);
const full = await until("(()=>{const s=view.state();return s.altitude<50&&s.share>=.98})()", 60); clearInterval(log); console.log("whole", full, Date.now() - t0, "ms", JSON.stringify(await ev("({...view.state(),ms:view.ms,lost:view.lost})")));
await sleep(1500);
const r = await ev(`new Promise(ok=>{const a=[],f0=view.state().frames;let l=performance.now();const end=l+${seconds * 1000};const f=t=>{const n=performance.now();a.push(n-l);l=n;if(n<end)requestAnimationFrame(f);else{a.sort((x,y)=>x-y);ok({median:a[a.length>>1],p95:a[a.length*.95|0],worst:a[a.length-1],frames:a.length,drawn:view.state().frames-f0});}};requestAnimationFrame(f);})`);
console.log(name, `${W}x${H}@${dpr}`, "ms between frames:", Object.entries(r).map(([k, v]) => k + " " + (+v).toFixed(1)).join(", "), "=> drawn per second", (r.drawn / seconds).toFixed(1));
if (shots) for (let i = 0; i < 3; i++) { fs.mkdirSync(shots, { recursive: true }); const p = await send("Page.captureScreenshot", { format: "jpeg", quality: 92 }); fs.writeFileSync(path.join(shots, `${name}-${i}.jpg`), Buffer.from(p.data, "base64")); await sleep(1200); }
end(0);
