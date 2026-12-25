// Where the common scene stumbles while somebody moves through it: every picture that came late, with what the page did meanwhile.
//   node tools/bench/world_glide.mjs URL OUT.jsonl [ways] [--chrome] [--pace .02] [--late 34] [--size 2200x1250]
//   --cold: every shader gets a number of its own, so that the driver has never seen it, as on the first visit; macOS keeps what it has built between runs
//   --rest 8: seconds the start stands before a flight from world to world, what a visitor spends looking at it; `there` and `whole` tell when the other one is reached and when it is all there, ms after the click
//   node tools/bench/world_glide.mjs --table OUT.jsonl [...]
//   ... --chrome --profile: which functions of the module stood in the way; needs a build with their names (PROFILE=1 examples/world/build.sh)
// The other bench (world_pace.mjs) stands at a place and turns; this one goes the way a visitor does: the wheel from orbit to the ground and back,
// a flight from world to world, a walk along the ground. Safari's engine by default (macOS), --chrome: Chrome through playwright.
// A late picture is told apart by what filled the time since the last one: `work` of the page in the picture itself, `mail` in messages of the workers,
// `free` when the page had nothing to do and the card was behind, and the calls and programs that took longest. Jumps of the camera are looked for too:
// a step of the height that is far from those beside it, though the hand moved evenly.
import fs from 'node:fs'; import os from 'node:os'; import path from 'node:path'; import { spawn, execFileSync } from 'node:child_process'; import { createRequire } from 'node:module'; import { fileURLToPath } from 'node:url';
const args = process.argv.slice(2), opt = (k, d) => { const i = args.indexOf(k); return i < 0 ? d : args.splice(i, 2)[1]; }, flag = k => { const i = args.indexOf(k); if (i >= 0) args.splice(i, 1); return i >= 0; };
if (flag('--table')) {
  const files = args.map(f => new Map(fs.readFileSync(f, 'utf8').split('\n').filter(l => l.startsWith('{')).map(l => JSON.parse(l)).filter(r => r.way).map(r => [r.way, r]))), keys = [...new Set(files.flatMap(f => [...f.keys()]))];
  console.log(`| Путь | ${args.map(f => path.basename(f, '.jsonl')).join(' | ')} |\n|---|${args.map(() => '---').join('|')}|`);
  for (const k of keys) console.log(`| ${k} | ${files.map(f => { const r = f.get(k); return !r ? '' : r.error || `${r.fps} к/с; дольше 50 мс: ${r.over50}, 100 мс: ${r.over100}; худший ${r.max} мс; скачков ${r.jumps.length}${r.knock === undefined ? '' : `, толчков ${r.knock}`}`; }).join(' | ')} |`);
  process.exit(0);
}
const cold = flag('--cold') ? 1e6 + Math.random() * 1e6 | 0 : 0, profile = flag('--profile'), chrome = flag('--chrome') || profile, pace = +opt('--pace', .02), rest = 1000 * opt('--rest', 1.5), late = +opt('--late', 34), [W, H] = opt('--size', '2200x1250').split('x').map(Number), [url, out, only] = args;

// ---- the ways: a start, then what the hand does in every picture until the end is reached
const down = (body, lat, lon, to = 2, tilt = 0) => ({ body, lat, lon, to, tilt });
const WAYS = {
  'alps down': down('earth', 46.55, 7.98, 3), 'paris down': down('earth', 48.8566, 2.3535, 60), 'amazon down': down('earth', -3, -62, 20), 'reef down': down('earth', -16.6, 145.9, 6), 'antarctic down': down('earth', -66.23, -176.22, 12),
  // The same with a real wheel, click by click under the pointer, as a hand on a mouse does it.
  'zoom alps': { ...down('earth', 46.55, 7.98, 3), click: 100 }, 'zoom paris': { ...down('earth', 48.8566, 2.3535, 60), click: 100 }, 'zoom mars': { ...down('mars', -14, -170), click: 100 }, 'zoom moon': { ...down('moon', 26.13, 3.63), click: 100 },
  'mars down': down('mars', -14, -170), 'moon down': down('moon', 26.13, 3.63), 'europa down': down('europa', 12.08, 14.1), 'saturn down': down('saturn', 15, 110, 4e4),
  'alps along': { body: 'earth', lat: 46.55, lon: 7.98, distance: 1500, tilt: 65, along: 20 }, 'paris along': { body: 'earth', lat: 48.8566, lon: 2.3535, distance: 400, tilt: 65, along: 20 }, 'coast along': { body: 'earth', lat: 43.55, lon: 7.02, distance: 900, tilt: 65, along: 20 }, 'moon along': { body: 'moon', lat: 26.13, lon: 3.63, distance: 300, tilt: 65, along: 20 }, 'mars along': { body: 'mars', lat: -14, lon: -170, distance: 300, tilt: 65, along: 20 },
  'to mars': { from: 'earth', fly: 'mars' }, 'to moon': { from: 'mars', fly: 'moon' }, 'to saturn': { from: 'moon', fly: 'saturn' }, 'to earth': { from: 'saturn', fly: 'earth' }, 'to proxima-b': { from: 'earth', fly: 'proxima-b' }, 'back to earth': { from: 'proxima-b', fly: 'earth' },
};

// ---- before the page's own scripts: a clock on every drawing call, on every message of a worker and on every picture
const probe = `(() => { const now = () => performance.now(), G = WebGL2RenderingContext.prototype, L = window.__glide = { on: false, rows: [], ev: [], work: 0, mail: 0, gl: 0, bytes: 0, free: 0, longest: 0 };
  const note = (k, ms, d) => { if (L.ev.length < 60) L.ev.push([k, +ms.toFixed(1), d]); }, heads = new WeakMap(), of = new WeakMap(), drawn = new WeakSet(); let cur = null;
  const size = a => { const i = a.findIndex(x => x && x.byteLength), x = a[i]; if (!x) return 0; if (i === 1 && a.length >= 5) return a[4] * (x.BYTES_PER_ELEMENT || 1); return typeof a[i + 2] === 'number' ? a[i + 2] * (x.BYTES_PER_ELEMENT || 1) : a.length >= 9 && typeof a[i - 2] === 'number' ? a[a.length > 9 && i > 9 ? 5 : 4] * a[a.length > 9 && i > 9 ? 6 : 5] * 4 : x.byteLength - (x.BYTES_PER_ELEMENT || 1) * (a[i + 1] || 0); };
  for (const k of Object.getOwnPropertyNames(G)) { const d = Object.getOwnPropertyDescriptor(G, k); if (typeof d.value !== 'function') continue; const f = d.value;
    G[k] = function (...a) { if (${cold} && k === 'shaderSource') a[1] = a[1].replace(/void\\s+main\\s*\\(\\s*(void)?\\s*\\)\\s*\\{/, m => m + (/gl_Position/.test(a[1]) ? ' if(gl_VertexID<-${cold}) return;' : ' if(gl_FragCoord.x<-${cold}.) return;')); const t = now(), r = f.apply(this, a), e = now() - t; L.gl += e;
      if (k === 'shaderSource') heads.set(a[0], a[1].slice(a[1].lastIndexOf('void main')).replace(/\\s+/g, ' ').slice(0, 90) + ' #' + a[1].length); else if (k === 'attachShader') of.set(a[0], (of.get(a[0]) || '') + ' | ' + heads.get(a[1])); else if (k === 'useProgram') cur = a[0];
      if (cur && k.startsWith('draw') && k !== 'drawBuffers' && !drawn.has(cur)) { drawn.add(cur); if (L.on) L.firsts.push([+(t - L.t0).toFixed(1), of.get(cur) || '']); else (L.early ||= []).push([Math.round(t), (of.get(cur) || '').match(/#\\d+/g)?.join('+') || '']); }
      if (k === 'linkProgram') note(k, e, of.get(a[0])); else if (e > 3) note(k, e, k === 'getProgramParameter' ? of.get(a[0]) : k.startsWith('draw') ? (cur && of.get(cur) || '') + ' n=' + a[1] : k.startsWith('tex') || k.startsWith('buffer') ? a.filter(x => typeof x === 'number').join() + ' b=' + size(a) : '');
      else if (k === 'texStorage2D' || k === 'texStorage3D') { if (a[3] * a[4] > 3e5) note(k, e, a.slice(1).join()); } if (/^(tex(Sub)?Image|buffer(Sub)?Data)/.test(k)) L.bytes += size(a); return r; }; }
  const raf = window.requestAnimationFrame.bind(window); let tick = 0;
  window.requestAnimationFrame = f => raf(t => { const a = now(); f(t); const e = now() - a; L.work += e; if (e > 12) note('page', e, (f.name || '') + ''); });
  const D = Object.getOwnPropertyDescriptor(Worker.prototype, 'onmessage'); Object.defineProperty(Worker.prototype, 'onmessage', { configurable: true, get() { return D.get.call(this); }, set(f) { D.set.call(this, f && function (e) { const a = now(); const r = f.call(this, e), ms = now() - a; L.mail += ms; L.letters = (L.letters || 0) + 1; if (ms > 6) note('mail', ms, e.data && Object.keys(e.data).slice(0, 6).join()); return r; }); } });
  let beat = now(); setInterval(() => { const n = now(), g = n - beat; beat = n; if (g < 12) L.free += g; else L.longest = Math.max(L.longest, g); }, 4); })();`;

const page = `(() => { if (window.__ride) return; const L = window.__glide, V = () => (window.GenesisWorld && GenesisWorld.view) || window.view, wait = ms => new Promise(r => setTimeout(r, ms)); let n0 = -1, last = 0, hand = null;
  const tick = t => { requestAnimationFrame(tick); const v = V(); if (!v || !v.state) return; if (hand) hand(t); const s = v.state(); if (s.frames === n0) return; n0 = s.frames; const n = performance.now(); if (!L.on && last && n - last > 250) (L.before ||= []).push([Math.round(n - last), Math.round(s.altitude), Math.round(n), Math.round(L.work), Math.round(L.gl), Math.round(L.mail), Math.round(L.free), L.ev.sort((a, b) => b[1] - a[1]).slice(0, 4)]);
    if (L.on) L.rows.push([+(n - L.t0).toFixed(1), +(n - last).toFixed(1), +L.work.toFixed(1), +L.mail.toFixed(1), +L.gl.toFixed(1), +L.free.toFixed(1), L.letters || 0, Math.round(L.bytes / 1e3), +s.altitude.toPrecision(6), +s.distance.toPrecision(6), v.sharp ? +v.sharp().toFixed(3) : 1, +s.share.toFixed(2), s.tiles, L.ev, s.eye ? [s.eye.lat, s.eye.lon, s.radius + s.ground + s.altitude] : null]);
    last = n; L.work = L.mail = L.gl = L.free = L.bytes = L.letters = 0; L.ev = []; }; requestAnimationFrame(tick);
  const settle = async ms => { const a = performance.now(); let q = 0; while (performance.now() - a < ms && q < 6) { await wait(150); const s = V().state(); q = !s.flying && s.share >= .98 ? q + 1 : 0; } };
  const begin = () => { L.rows = []; L.firsts = []; L.t0 = performance.now(); last = L.t0; L.on = true; }, end = () => { L.on = false; hand = null; return L.rows; };
  window.__ride = async (w, pace) => { const v = V();
    if (w.fly) { if (v.state().body !== w.from) { v.show(w.from, false); if (v.coming) await v.coming; } await settle(30000); await wait(${rest}); L.there = L.whole = null; begin(); const open = performance.now(); v.show(w.fly, true); if (v.coming) await v.coming; const a = performance.now(); let q = 0; while (performance.now() - a < 60000 && q < 8) { await wait(100); const s = v.state(), there = !s.flying && s.body === w.fly, t = Math.round(performance.now() - open); if (there) L.there ??= t; q = there && s.share >= .98 ? q + 1 : 0; if (q === 1) L.whole = t; } if (!q) L.whole = null; return end(); }
    v.sunOver && v.sunOver(w.lat > 0 ? 10 : -10, w.lon - 25);
    if (w.along) { v.go({ body: w.body, lat: w.lat, lon: w.lon, distance: w.distance, tilt: w.tilt, heading: 30, fly: false }); await settle(30000); await wait(1500); begin(); let t0 = 0; hand = t => { const d = t0 ? Math.min(50, t - t0) : 16; t0 = t; v.pan(0, d * .35); }; await wait(w.along * 1000); return end(); }
    v.show(w.body, false); await wait(300); const R = v.state().radius; v.go({ body: w.body, lat: w.lat, lon: w.lon, distance: R * 2.5, tilt: 0, heading: 0, fly: false }); await settle(30000); await wait(1500); begin();
    const ride = (sign, done) => new Promise(ok => { const a = performance.now(), c = document.querySelector('canvas'), r = c.getBoundingClientRect(); let t0 = 0, next = 0; hand = t => { const d = t0 ? Math.min(50, t - t0) : 16; t0 = t; if (w.click) { if (t >= next) { next = t + 90; c.dispatchEvent(new WheelEvent('wheel', { deltaY: sign * w.click, clientX: r.left + r.width * .55, clientY: r.top + r.height * .47, bubbles: true, cancelable: true })); } } else v.wheel(sign * pace * d / 16.7); if (done(v.state()) || performance.now() - a > 45000) { hand = null; ok(); } }; });
    await ride(-1, s => s.distance < w.to * 1.05 || s.altitude < w.to); await wait(2500); const low = L.rows.length; await ride(1, s => s.distance > R * 1.5); await wait(1000); const rows = end(); return rows.concat([[-1, low]]); }; })()`;

// ---- a browser to ask
const sleep = ms => new Promise(r => setTimeout(r, ms)); let ev, close, cdp = null;
if (!chrome) {
  const src = path.join(path.dirname(fileURLToPath(import.meta.url)), 'world_webkit.swift'), bin = path.join(os.tmpdir(), 'genesis-world-webkit'); if (!fs.existsSync(bin) || fs.statSync(bin).mtimeMs < fs.statSync(src).mtimeMs) execFileSync('swiftc', ['-O', src, '-o', bin], { stdio: 'inherit' });
  const kid = spawn(bin, [url, String(W), String(H), probe], { stdio: ['pipe', 'pipe', 'ignore'] }), wait = []; let rest = '', gone = null;
  kid.stdout.on('data', d => { rest += d; for (let i; (i = rest.indexOf('\n')) >= 0; rest = rest.slice(i + 1)) { const m = JSON.parse(rest.slice(0, i)), k = wait.shift(); if (!k) console.log('!', m.error); else m.error ? k[1](new Error(m.error)) : k[0](JSON.parse(m.ok)); } });
  kid.on('exit', c => { gone = new Error('the window has closed ' + c); for (const k of wait.splice(0)) k[1](gone); }); kid.stdin.on('error', () => 0); process.on('SIGTERM', () => kid.kill());
  ev = x => new Promise((ok, no) => { if (gone) return no(gone); wait.push([ok, no]); kid.stdin.write(JSON.stringify(x) + '\n'); }); close = async () => { kid.stdin.end(); await sleep(300); kid.kill(); };
} else {
  const require = createRequire(process.cwd() + '/'); let chromium; for (const m of ['playwright', 'playwright-core']) try { chromium = require(m).chromium; if (chromium) break; } catch { }
  const b = await chromium.launch(process.env.HEADLESS ? { args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] } : { channel: 'chrome', headless: false, args: [`--window-size=${W + 20},${H + 140}`, '--disable-backgrounding-occluded-windows', '--disable-renderer-backgrounding'] }), p = await b.newPage({ viewport: { width: W, height: H }, deviceScaleFactor: 1 });
  p.on('pageerror', e => console.log('!', e.message)); if (profile) { cdp = await p.context().newCDPSession(p); await cdp.send('Profiler.enable'); await cdp.send('Profiler.setSamplingInterval', { interval: 500 }); } await p.addInitScript(probe); await p.goto(url); ev = x => p.evaluate(x); close = () => b.close(); process.on('SIGTERM', () => b.close());
}

// The longest unbroken stretches of work of a profile and what they were spent on: by the function itself and with all it called.
function stretches(p) {
  const by = new Map(p.nodes.map(n => [n.id, n])), up = new Map(); for (const n of p.nodes) for (const c of n.children || []) up.set(c, n.id); const name = n => by.get(n).callFrame.functionName || '?', idle = n => /^\((idle|program|root)\)$/.test(name(n)), runs = []; let run = null, t = p.startTime;
  p.samples.forEach((id, i) => { const d = p.timeDeltas[i + 1] || 0; t += p.timeDeltas[i]; if (idle(id)) { if (run && t - run.last > 1500) { runs.push(run); run = null; } return; } run = run || { from: t, ms: 0, own: {}, all: {} }; run.last = t + d; run.ms += d / 1000; run.own[name(id)] = (run.own[name(id)] || 0) + d / 1000; const seen = new Set(); for (let n = id; n; n = up.get(n)) { const k = name(n); if (!seen.has(k)) { seen.add(k); run.all[k] = (run.all[k] || 0) + d / 1000; } } });
  const top = (o, k) => Object.entries(o).sort((a, b) => b[1] - a[1]).slice(0, k).map(([n, ms]) => [n.slice(0, 110), Math.round(ms)]); if (run) runs.push(run); return runs.sort((a, b) => b.ms - a.ms).slice(0, 12).map(r => ({ s: +((r.from - p.startTime) / 1e6).toFixed(2), ms: Math.round(r.ms), own: top(r.own, 8), all: top(r.all, 22) }));
}

// ---- what a row means
const KEYS = ['t', 'gap', 'work', 'mail', 'gl', 'free', 'letters', 'kB', 'altitude', 'distance', 'sharp', 'share', 'tiles', 'ev', 'eye'];
function read(way, raw, firsts) {
  const low = raw.length && raw[raw.length - 1][0] === -1 ? raw.pop()[1] : null, rows = raw.slice(1).map(r => Object.fromEntries(KEYS.map((k, i) => [k, r[i]]))), g = rows.map(r => r.gap).sort((a, b) => a - b), q = k => g[Math.min(g.length - 1, g.length * k | 0)] || 0, all = g.reduce((a, b) => a + b, 0), jumps = [];
  // Steps of the height a second of time, against the middle of the ones around.
  const v = rows.map((r, i) => i ? Math.log(r.distance / rows[i - 1].distance) / Math.max(r.gap, 4) * 1000 : 0);
  if (!WAYS[way].fly) for (let i = 4; i < v.length - 4; i++) { const m = [...v.slice(i - 4, i), ...v.slice(i + 1, i + 5)].sort((a, b) => a - b)[4], step = (v[i] - m) * Math.max(rows[i].gap, 4) / 1000; if (Math.abs(step) > .04) jumps.push([rows[i].t, +step.toFixed(3), rows[i].altitude]); }
  // How even the way of the eye is: the change of its speed from picture to picture, in heights over the ground a second. A click of the wheel that is felt is 1 and more.
  const at = rows.map(r => { if (!r.eye) return null; const [a, b, l] = [r.eye[0] * Math.PI / 180, r.eye[1] * Math.PI / 180, r.eye[2]]; return [l * Math.cos(a) * Math.cos(b), l * Math.cos(a) * Math.sin(b), l * Math.sin(a)]; }), knocks = [];
  for (let i = 2; i < rows.length; i++) if (at[i] && at[i - 1] && at[i - 2] && rows[i].gap > 4 && rows[i - 1].gap > 4) knocks.push([+(Math.hypot(...at[i].map((x, k) => (x - at[i - 1][k]) / rows[i].gap - (at[i - 1][k] - at[i - 2][k]) / rows[i - 1].gap)) * 1000 / Math.max(rows[i].altitude, .3)).toFixed(2), rows[i].t, rows[i].altitude, i]);
  const sharps = []; rows.forEach((r, i) => { if (i && r.sharp !== rows[i - 1].sharp) sharps.push([r.t, r.sharp, r.altitude]); });
  return { way, fps: +(rows.length / all * 1000).toFixed(1), n: rows.length, seconds: +(all / 1000).toFixed(1), p50: q(.5), p95: q(.95), max: q(1), over34: g.filter(x => x > 34).length, over50: g.filter(x => x > 50).length, over100: g.filter(x => x > 100).length, low, knock: knocks.filter(k => k[0] > 1).length, knocks: knocks.sort((a, b) => b[0] - a[0]).slice(0, 12).map(([k, t, h, i]) => [k, t, h, rows.slice(Math.max(0, i - 4), i + 3).map(r => [r.t, r.gap, r.altitude, r.distance, r.tiles])]), sharps, jumps: jumps.sort((a, b) => Math.abs(b[1]) - Math.abs(a[1])).slice(0, 20),
    stands: rows.filter(r => r.gap > late).sort((a, b) => b.gap - a.gap).slice(0, 40).map(r => ({ ...r, first: firsts.filter(f => f[0] > r.t - r.gap - 60 && f[0] <= r.t).map(f => f[1]), ev: r.ev.sort((a, b) => b[1] - a[1]).slice(0, 12) })) };
}
try {
  const t0 = Date.now(); let up = false; while (!up && Date.now() - t0 < 60000) { up = await ev('!!((window.GenesisWorld&&GenesisWorld.view||window.view||{}).state)').catch(() => false); await sleep(200); } if (!up) throw new Error('the scene did not start');
  await ev(page); await sleep(8000); fs.appendFileSync(out, JSON.stringify({ start: new Date().toISOString(), url, chrome, pace, size: [W, H] }) + '\n');
  for (const way of only ? only.split(',') : Object.keys(WAYS)) try {
    if (cdp) await cdp.send('Profiler.start'); const r = read(way, await ev(`__ride(${JSON.stringify(WAYS[way])},${pace})`), await ev('__glide.firsts')); [r.before, r.early, r.there, r.whole] = await ev('(b => { __glide.before = []; __glide.early = []; return b; })([__glide.before || [], __glide.early || [], __glide.there, __glide.whole])'); if (cdp) r.profile = stretches((await cdp.send('Profiler.stop')).profile); fs.appendFileSync(out, JSON.stringify(r) + '\n');
    if (r.before.length) console.log(`   before ${way}, at rest: ` + r.before.map(b => `${b[0]} ms at ${b[1]} m, ${(b[2] / 1000).toFixed(1)} s, work ${b[3]} gl ${b[4]} mail ${b[5]} free ${b[6]}, ${b[7].map(e => e[0] + ' ' + e[1] + ' ' + String(e[2] || '').slice(-60)).join(' + ')}: ${r.early.filter(e => e[0] > b[2] - b[0] - 100 && e[0] <= b[2]).map(e => e[1]).join(' ')}`).join('; ') + '\n      first drawn at rest: ' + r.early.map(e => `${(e[0] / 1000).toFixed(1)} ${e[1]}`).join('; '));
    console.log(`${way}: ${r.fps} fps, p95 ${r.p95}, max ${r.max}, >50: ${r.over50}, >100: ${r.over100}, jumps ${r.jumps.length}, knocks ${r.knock} (${r.knocks[0] ? r.knocks[0][0] : 0}), sharp ${r.sharps.length}, ${r.seconds} s${r.there ? `, there after ${r.there} ms, whole after ${r.whole}` : ''}`); for (const s of r.stands.slice(0, 6)) console.log(`   ${(s.t / 1000).toFixed(1)} s ${s.gap} ms: work ${s.work} gl ${s.gl} mail ${s.mail}/${s.letters} free ${s.free} kB ${s.kB} alt ${s.altitude} sharp ${s.sharp} | ${s.ev.slice(0, 3).map(e => e[0] + ' ' + e[1] + ' ' + String(e[2] || '').slice(0, 70)).join(' ; ')}${s.first.length ? ' | drawn for the first time: ' + s.first.map(f => f.slice(-80)).join(' ; ') : ''}`);
    for (const q of r.profile || []) console.log(`   = ${q.s} s, ${q.ms} ms: ${q.own.map(x => x.join(' ')).join(' ; ')}\n     in: ${q.all.map(x => x.join(' ')).join(' ; ')}`);
  } catch (e) { console.log(way + ': ' + e.message); fs.appendFileSync(out, JSON.stringify({ way, error: e.message.slice(0, 200), jumps: [] }) + '\n'); if (/closed/.test(e.message)) throw e; }
} catch (e) { console.log('stopped:', e.message); } finally { await close(); } process.exit(0);
