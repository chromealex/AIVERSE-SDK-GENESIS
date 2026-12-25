// How smooth is the way into a giant planet? Runs examples/solar (solar.js, dive.js) in the installed Chrome on the
// real GPU, starts view.dive() and prints the time between frames for every part of the way.
//
//   node tools/bench/dive_descent.mjs [--body saturn] [--size 2560x1300] [--dpr 2] [--shots DIR] [--chrome PATH] [--software]
//
// Needs Node 22 and nothing else.
import http from "node:http"; import fs from "node:fs"; import path from "node:path"; import os from "node:os"; import { spawn } from "node:child_process";
const here = path.dirname(new URL(import.meta.url).pathname), arg = (n, d) => { const i = process.argv.indexOf("--" + n); return i < 0 ? d : process.argv[i + 1]; };
const root = path.join(here, "../../examples"), [W, H] = arg("size", "2560x1300").split("x").map(Number), dpr = +arg("dpr", 2), shots = arg("shots", ""), body = arg("body", "saturn");
const chrome = arg("chrome", ["/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "/opt/pw-browsers/chromium", "/usr/bin/google-chrome"].find(f => fs.existsSync(f)));
const page = `<!doctype html><meta charset="utf-8"><body style="margin:0;background:#000;overflow:hidden;font-family:system-ui"><div id=v style="width:100vw;height:100vh"></div><script src="/solar/solar.js"></script>`;
const server = http.createServer((q, r) => { const u = decodeURIComponent(q.url.split("?")[0]); if (u === "/") { r.setHeader("content-type", "text/html"); return r.end(page); }
  const f = path.join(root, path.normalize(u)); fs.readFile(f, (e, d) => { if (e) { r.statusCode = 404; return r.end(); } r.setHeader("content-type", f.endsWith(".js") ? "text/javascript" : f.endsWith(".json") ? "application/json" : "application/octet-stream"); r.end(d); }); });
await new Promise(ok => server.listen(0, ok));
const home = fs.mkdtempSync(path.join(os.tmpdir(), "dive-")), soft = process.argv.includes("--software");
const run = spawn(chrome, ["--headless=new", "--remote-debugging-port=0", "--user-data-dir=" + home, "--no-first-run", "--mute-audio", `--window-size=${W},${H}`, `--force-device-scale-factor=${dpr}`, ...(soft ? ["--no-sandbox", "--use-angle=swiftshader", "--enable-unsafe-swiftshader"] : process.platform === "darwin" ? ["--use-angle=metal"] : []), "--ignore-gpu-blocklist", "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
const url = await new Promise((ok, no) => { let s = ""; run.stderr.on("data", d => { s += d; const m = s.match(/ws:\/\/\S+/); if (m) ok(m[0]); }); run.on("exit", () => no(new Error("Chrome ended: " + s))); });
const ws = new WebSocket(url); await new Promise(ok => ws.onopen = ok); let id = 0; const wait = new Map();
ws.onmessage = e => { const m = JSON.parse(e.data); if (m.id && wait.has(m.id)) { const [ok, no] = wait.get(m.id); wait.delete(m.id); m.error ? no(new Error(m.error.message)) : ok(m.result); } else if (m.method === "Runtime.exceptionThrown") console.log("page error:", m.params.exceptionDetails.exception?.description); else if (m.method === "Runtime.consoleAPICalled" && m.params.type === "error") console.log("page:", ...m.params.args.map(a => a.value ?? a.description)); };
let sid; const send = (method, params = {}) => new Promise((ok, no) => { wait.set(++id, [ok, no]); ws.send(JSON.stringify({ id, method, params, sessionId: sid })); });
const { targetId } = await send("Target.createTarget", { url: "about:blank" }); sid = (await send("Target.attachToTarget", { targetId, flatten: true })).sessionId;
await send("Runtime.enable"); await send("Page.enable"); await send("Emulation.setDeviceMetricsOverride", { width: W, height: H, deviceScaleFactor: dpr, mobile: false }); await send("Page.navigate", { url: `http://127.0.0.1:${server.address().port}/` });
const js = async code => { const r = await send("Runtime.evaluate", { expression: code, awaitPromise: true, returnByValue: true }); if (r.exceptionDetails) throw new Error(r.exceptionDetails.exception?.description || r.exceptionDetails.text); return r.result.value; };
await new Promise(ok => setTimeout(ok, 800));
console.log(await js(`(()=>{const g=document.createElement("canvas").getContext("webgl2"),e=g.getExtension("WEBGL_debug_renderer_info");return g.getParameter(e?e.UNMASKED_RENDERER_WEBGL:g.RENDERER)})()`));
// The page records every frame: interval, part of the way, height, resolution of the picture.
console.log("first picture, ms:", await js(`(async()=>{const t=performance.now();window.L=[];window.V=await GenesisSolar.mount(document.getElementById("v"),{body:"${body}",onFrame:v=>{const n=performance.now(),d=V?V.space:v.space;if(!d||!d.axes)return;L.push([n-(window.P||n),d.mode,d.mode==="dive"?d.eyeAlt:d.mode==="rings"?d.ringCam.dist:d.cam.dist*d.R,d.w*d.h/1e6,d.scale]);window.P=n;}});return Math.round(performance.now()-t)})()`.replace("d=V?V.space", "d=window.V?V.space")));
const sleep = ms => new Promise(ok => setTimeout(ok, ms)), shot = async n => { if (!shots) return; fs.mkdirSync(shots, { recursive: true }); fs.writeFileSync(path.join(shots, n + ".jpg"), Buffer.from((await send("Page.captureScreenshot", { format: "jpeg", quality: 88 })).data, "base64")); };
await sleep(3000); await shot(body + "-00"); console.log("shaders ready:", await js("!!(V.space.view&&V.space.view.ready)")); await js("window.L=[],V.dive(),0");
let n = 0; const end = Date.now() + 170000; while (Date.now() < end && await js("!!V.space.flight")) { await sleep(shots ? 2500 : 1000); await shot(body + "-" + String(++n).padStart(2, "0")); }
const all = await js("L"), part = r => r[1] === "far" ? "far" : r[1] === "rings" ? (r[2] > 1e6 ? "rings, far" : r[2] > 2000 ? "rings, near" : "rings, bodies") : r[2] > 1.5e5 ? "clouds from above" : r[2] > 2e4 ? "haze" : r[2] > -3e5 ? "cloud layers" : "deep";
for (const name of [...new Set(all.map(part))]) { const l = all.filter(r => part(r) === name), s = l.map(r => r[0]).sort((a, b) => a - b), q = p => s[Math.min(s.length - 1, Math.floor(p * s.length))].toFixed(0); console.log(name.padEnd(20), "frames", String(l.length).padStart(5), " ms median", q(.5), "p95", q(.95), "worst", q(1), " Mpx", l.at(-1)[3].toFixed(2), "scale", Math.min(...l.map(r => r[4])).toFixed(2)); }
console.log("gl error", await js("V.space.gl.getError()")); run.kill(); server.close(); ws.close(); setTimeout(() => { fs.rmSync(home, { recursive: true, force: true }); process.exit(0); }, 500);
