// The way down to the rings of the giants by the wheel, as a hand does it, and the pictures a second on the way, on a Mac in Safari's engine.
//   node tools/bench/world_rings.mjs URL OUT.jsonl [saturn,uranus,neptune,jupiter] [--fix 1]
// One window of its own behind the others (world_webkit.swift, see world_pace.mjs). A line of JSON a planet and a height: fps, the longest
// standstill while the camera looks around there for 2.5 s, and `way`: the same for the wheel's way to it. --fix: share of the pixels drawn.
import fs from 'node:fs'; import os from 'node:os'; import path from 'node:path'; import { spawn, execFileSync } from 'node:child_process'; import { fileURLToPath } from 'node:url';
const args = process.argv.slice(2), at = args.indexOf('--fix'), fix = at < 0 ? null : args.splice(at, 2)[1], [url, out, list = 'saturn,uranus,neptune,jupiter'] = args;
const src = path.join(path.dirname(fileURLToPath(import.meta.url)), 'world_webkit.swift'), bin = path.join(os.tmpdir(), 'genesis-world-webkit');
if (!fs.existsSync(bin) || fs.statSync(bin).mtimeMs < fs.statSync(src).mtimeMs) execFileSync('swiftc', ['-O', src, '-o', bin]);
const kid = spawn(bin, [url, '2200', '1250'], { stdio: ['pipe', 'pipe', 'ignore'] }), wait = []; let rest = '';
kid.stdout.on('data', d => { rest += d; for (let i; (i = rest.indexOf('\n')) >= 0; rest = rest.slice(i + 1)) { const m = JSON.parse(rest.slice(0, i)), k = wait.shift(); if (!k) console.log('!', m.error); else if (m.error) k[1](new Error(m.error)); else k[0](JSON.parse(m.ok)); } });
kid.on('exit', () => { for (const k of wait.splice(0)) k[1](new Error('the window has closed')); }); process.on('SIGTERM', () => kid.kill());
const ev = x => new Promise((ok, no) => { wait.push([ok, no]); kid.stdin.write(JSON.stringify(x) + '\n'); }), sleep = ms => new Promise(r => setTimeout(r, ms));
// Where on the page the rings are in the overview of a planet.
const POINT = { saturn: [.72, .5], uranus: [.7, .5], neptune: [.72, .5], jupiter: [.92, .52] };
const page = `(() => { const V = () => (window.GenesisWorld && GenesisWorld.view) || window.view, t = [], wait = ms => new Promise(r => setTimeout(r, ms)); let n0 = 0, last = 0;
  const tick = now => { const v = V(); if (v && v.state) { const n = v.state().frames; if (n !== n0) { t.push([now, last ? now - last : 0]); last = now; n0 = n; } } requestAnimationFrame(tick); }; requestAnimationFrame(tick);
  const sum = (a, z) => { const g = t.filter(x => x[0] > a && x[0] <= z).map(x => x[1]).sort((x, y) => x - y); return { fps: +(g.length / (z - a) * 1000).toFixed(1), p95: Math.round(g[g.length * .95 | 0] || 0), max: Math.round(g.at(-1) || 0) }; };
  window.__show = async body => { const v = V(); v.show(body, false); const a = performance.now(); let s; do { await wait(200); s = v.state(); } while ((s.share < .98 || s.flying) && performance.now() - a < 12000); return s.distance; };
  window.__down = async (x, y, to) => { const v = V(), a = performance.now(); let k = 0; while (k++ < 400) { const r = v.ring; if (r && r.distance <= to) break; v.wheel(-.12, x, y); await wait(25); }
    await wait(500); const b = performance.now(), way = sum(a, b), it = setInterval(() => v.turn(performance.now() - b < 1250 ? 1.5 : -1.5, 0), 16); await wait(2500); clearInterval(it); const c = performance.now(), r = v.ring; return { ...sum(b, c), way, seconds: +((b - a) / 1000).toFixed(1), distance: r && +r.distance.toFixed(2), ring: r && r.name, sharp: v.sharpness }; }; return 1; })()`;
try {
  const t0 = Date.now(); while (!await ev('!!((window.GenesisWorld&&GenesisWorld.view||window.view||{}).state)').catch(() => false)) { if (Date.now() - t0 > 60000) throw new Error('the scene does not start'); await sleep(200); }
  await ev(page); if (fix) await ev(`(()=>{const v=window.GenesisWorld&&GenesisWorld.view||view;v.sharp&&v.sharp(${+fix});return 1})()`);
  const say = o => { const l = JSON.stringify(o); console.log(l); fs.appendFileSync(out, l + '\n'); };
  for (const body of list.split(',')) { await ev(`__show('${body}')`); for (const to of [3e7, 1e6, 2e4, 150, 5, .06]) say({ at: `${body} ${to} m`, ...await ev(`__down(${POINT[body]},${to})`) }); }
} catch (e) { console.log('stopped:', e.message); } finally { kid.stdin.end(); await sleep(300); kid.kill(); } process.exit(0);
