// How smooth is the way from orbit to the ground? Runs examples/atlas/orbit.js in the installed Chrome on
// the real GPU, turns the wheel down to the grass and prints the time between frames for every height.
//
//   node tools/bench/orbit_descent.mjs --maps DIR [--orbit FILE] [--size 2560x1300] [--dpr 2] [--shots DIR] [--chrome PATH] [--at 46.5,9.5] [--herds]
//   node tools/bench/orbit_descent.mjs --maps DIR --dive -16.6,145.85 [--dive 9.83,-104.29 ...]     through the surface and down to the bed
//   node tools/bench/orbit_descent.mjs --maps DIR --wreck titanic [--wreck estonia ...]                    to a wreck of examples/places, its parts, round it, the real dark
//
// --herds then visits every animal of the planet and measures the same view with the herds and without them.
// DIR holds globe.json and the maps of genesis_globe. Needs Node 22 and nothing else.
import http from "node:http"; import fs from "node:fs"; import path from "node:path"; import os from "node:os"; import { spawn } from "node:child_process";
const here = path.dirname(new URL(import.meta.url).pathname), arg = (n, d) => { const i = process.argv.indexOf("--" + n); return i < 0 ? d : process.argv[i + 1]; };
const maps = path.resolve(arg("maps", ".")), orbit = path.resolve(arg("orbit", path.join(here, "../../examples/atlas/orbit.js"))), [W, H] = arg("size", "2560x1300").split("x").map(Number), dpr = +arg("dpr", 2), shots = arg("shots", ""), [lat, lon] = arg("at", "46.5,9.5").split(",").map(Number);
const chrome = arg("chrome", ["/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "/opt/pw-browsers/chromium", "/usr/bin/google-chrome"].find(f => fs.existsSync(f)));
const page = `<!doctype html><body style="margin:0;background:#000"><div class="explore" style="position:relative;width:100vw;height:100vh;overflow:hidden"><div class="sky on" style="position:absolute;inset:0"><canvas id=c style="width:100%;height:100%;display:block"></canvas></div></div><script src="/orbit.js"></script>`;
const server = http.createServer((q, r) => { const u = decodeURIComponent(q.url.split("?")[0]); if (u === "/") { r.setHeader("content-type", "text/html; charset=utf-8"); return r.end(page); }
  const f = u === "/orbit.js" ? orbit : /^\/(places|craft)\//.test(u) ? path.join(here, "../../examples", path.normalize(u)) : /^\/([\w-]+\.js|plants\/|sea\/|ground\/|heights\/|macro\/|fauna\/)/.test(u) ? path.join(here, "../../examples/atlas", path.normalize(u)) : path.join(maps, path.normalize(u.replace(/^\/maps/, ""))); fs.readFile(f, (e, d) => { if (e) { r.statusCode = 404; return r.end(); } r.setHeader("content-type", f.endsWith(".js") ? "text/javascript; charset=utf-8" : f.endsWith(".json") ? "application/json" : "application/octet-stream"); r.end(d); }); });
await new Promise(ok => server.listen(0, ok));
const home = fs.mkdtempSync(path.join(os.tmpdir(), "orbit-")), soft = process.argv.includes("--software");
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
// The page records every frame: interval, time in the viewer's own code, height, resolution, tiles still missing.
console.log("first picture, ms:", await js(`(async()=>{const t=performance.now();window.L=[];window.V=await GenesisOrbit.mount(document.getElementById("c"),{maps:"/maps/",wheel:"always",onFrame:(v,dt,ms)=>{const n=performance.now();L.push([n-(window.P||n),ms,v.altitude,v.w*v.h/1e6,v.pending||0,v.live]);window.P=n;}});await new Promise(r=>{const f=()=>V.frames>2?r():requestAnimationFrame(f);f();});return Math.round(performance.now()-t)})()`));
const shot = async n => { if (!shots) return; fs.mkdirSync(shots, { recursive: true }); fs.writeFileSync(path.join(shots, n + ".jpg"), Buffer.from((await send("Page.captureScreenshot", { format: "jpeg", quality: 88 })).data, "base64")); };
const sleep = ms => new Promise(ok => setTimeout(ok, ms)); await sleep(2500); await shot("0-orbit");
const table = async name => { const l = await js("(()=>{const l=L;L=[];return l})()"); if (!l.length) return console.log(name, "no frames"); const s = l.map(x => x[0]).sort((a, b) => a - b), q = p => s[Math.min(s.length - 1, Math.floor(p * s.length))].toFixed(0); console.log(name.padEnd(22), "frames", String(l.length).padStart(4), " ms median", q(.5), "p95", q(.95), "worst", q(1), " script median", l.map(x => x[1]).sort((a, b) => a - b)[l.length >> 1].toFixed(1), " Mpx", l.at(-1)[3].toFixed(2), " frames with missing tiles", l.filter(x => x[4]).length, " tiles", l.at(-1)[5]); };
await table("orbit");
const dives = process.argv.flatMap((a, i) => a === "--dive" ? [process.argv[i + 1].split(",").map(Number)] : []);
for (const [la, lo] of dives) {
  await js(`V.go({lat:${la},lon:${lo},distance:120,tilt:55,hour:11}),0`); await sleep(5000); await table(`over ${la},${lo}`);
  let next = 0; const marks = [.02, .5, .97], end = Date.now() + 60000;
  while (Date.now() < end && next < marks.length) { await send("Input.dispatchMouseEvent", { type: "mouseWheel", x: W / 2, y: H / 2, deltaX: 0, deltaY: -100 }); await sleep(60); const l = await js("V.state().level||0"); if (l >= marks[next]) { const z = (await js("V.state().dive.depthM")).toFixed(0); await table(`down to ${z} m`); await sleep(6000); await table("   standing"); await shot(`dive${la}_${z}`); console.log("   near:", (await js("V.state().dive.near.map(q=>q.name).join(', ')"))); next++; } }
  for (let i = 0; i < 90; i++) { await js("V.pan(5,0),0"); await sleep(16); } await table("   looking round");
  const back = Date.now() + 40000; while (Date.now() < back && await js("!!(V.sea&&V.sea.on)")) { await send("Input.dispatchMouseEvent", { type: "mouseWheel", x: W / 2, y: H / 2, deltaX: 0, deltaY: 100 }); await sleep(60); } await table("   back into the air");
}
const wrecks = process.argv.flatMap((a, i) => a === "--wreck" ? [process.argv[i + 1]] : []);
if (wrecks.length) await js(`(async()=>{for(const f of ["craft/craft.js","places/places.js"])await new Promise((ok,no)=>{const s=document.createElement("script");s.src="/"+f;s.onload=ok;s.onerror=no;document.head.append(s)});await GenesisPlaces.show({world:{id:"earth"},view:{live:V},sky:document.querySelector('.sky')});return 0})()`);
for (const id of wrecks) {
  const act = async (code, name, still = 3000) => { await js(`(${code}),0`); const end = Date.now() + 90000; await sleep(300); while (Date.now() < end && await js("!!GenesisPlaces.atlas.flight")) await sleep(100); await table(name); await sleep(still); await table("   standing"); await shot("wreck-" + name.replace(/\W+/g, "-")); };
  await act(`GenesisPlaces.open("${id}")`, id + " above"); const parts = await js("GenesisPlaces.atlas.shown.parts.length"); for (let i = 0; i < parts; i++) await act(`GenesisPlaces.dive("${id}",${i})`, `${id} part ${i}`); await act("GenesisPlaces.atlas.around()", id + " round", 8000); await act("GenesisPlaces.atlas.light()", id + " in the dark"); await act("GenesisPlaces.atlas.light()", id + " lit again", 500);
  console.log("   depth", await js("V.state().dive.depthM.toFixed(0)"), "bed", await js("V.sea.bed.toFixed(1)"), await js(`(()=>{const s=V.sea,p=GenesisPlaces.atlas.shown,q=s.dir;return JSON.stringify({on:s.on,away:Math.round(Math.hypot(...q.map((x,i)=>x-p.dir[i]))*V.R)+" m",deeps:s.deep&&s.deep.map(d=>d.depthM),asked:s.bedAt(p.dir).toFixed(1),round:!!GenesisPlaces.atlas.round})})()`));
}
if (!dives.length && !wrecks.length) {
await js(`V.cam.dir=[${Math.cos(lat * Math.PI / 180) * Math.cos(lon * Math.PI / 180)},${Math.sin(lat * Math.PI / 180)},${-Math.cos(lat * Math.PI / 180) * Math.sin(lon * Math.PI / 180)}],V.spinning=false,0`);
for (const goal of [5e6, 1.5e6, 4e5, 1e5, 2.5e4, 6e3, 1.5e3, 400, 100, 25]) {
  const end = Date.now() + 20000; while (Date.now() < end && await js("V.cam.dist") > goal) { await send("Input.dispatchMouseEvent", { type: "mouseWheel", x: W / 2, y: H / 2, deltaX: 0, deltaY: -100 }); await sleep(60); if (goal < 1e5) await js("V.cam.tilt=Math.min(1.25,V.cam.tilt+.02),0"); }
  await table("down to " + goal + " m"); await sleep(1200); await table("   standing"); await shot(String(goal));
}
for (let i = 0; i < 60; i++) { await js("V.pan(14,3),V.turn(3,0),0"); await sleep(16); } await table("walk and turn");
}
console.log("scale", await js("V.scale"), "gl error", await js("V.gl.getError()")); run.kill(); server.close(); ws.close(); setTimeout(() => { fs.rmSync(home, { recursive: true, force: true }); process.exit(0); }, 500);
