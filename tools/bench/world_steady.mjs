// Do shadows on animals stay still from one picture to the next? A map of the sun that waits for its turn (examples/world/Shade.h) must not lay an old shadow of an animal on the animal itself.
//   node tools/bench/world_steady.mjs URL OUT [--file triceratops] [--at 53.703037,-66.66825] [--past .067] [--distance 24] [--pictures 12] [--most 400]        needs playwright; URL: tools/bench/site_serve.mjs with ?scene=new
// A herd walks past a camera that goes along with it, by a clock that is stopped and stepped, so a slow machine sees the same as a fast one: a twentieth of a second a picture, with all points, with half of them
// (then one map a picture is drawn), and at a run. OUT/<scene>/000.png and so on. Told for every pair of neighbours: points about the middle of the picture that went from light to dark and back to light. Fails above --most.
import fs from 'node:fs'; import { createRequire } from 'node:module';
const { chromium } = createRequire(process.cwd() + '/')('playwright'), args = process.argv.slice(2), opt = (k, d) => { const i = args.indexOf('--' + k); return i < 0 ? d : args.splice(i, 2)[1]; };
const file = opt('file', 'triceratops'), [lat, lon] = opt('at', '53.703037,-66.66825').split(',').map(Number), past = +opt('past', .067), distance = +opt('distance', 24), pictures = +opt('pictures', 12), most = +opt('most', 400), [url, out] = args, FPS = 20;
const SCENES = { full: [1, 1, 1.077], half: [.5, 1, 1.077], run: [.5, 6, 6] };      // share of the points, what they do, metres a second
const clock = () => {
  const real = performance.now.bind(performance), day = Date.now.bind(Date), raf = requestAnimationFrame.bind(window), line = new Map(); let at = 0, id = 1e7, stopped = false; const now = () => stopped ? at : real(), born = day() - real();
  performance.now = now; Date.now = () => Math.floor(born + now()); window.cancelAnimationFrame = n => { line.delete(n); };
  window.requestAnimationFrame = f => { const n = ++id; line.set(n, f); if (!stopped) raf(() => { if (!stopped && line.delete(n)) f(now()); }); return n; };
  window.STEADY = { stop() { at = now(); stopped = true; }, step(ms) { at += ms; const all = [...line.values()]; line.clear(); for (const f of all) f(at); } };
};
const page = ({ file, lat, lon, distance }) => {
  const HERD = [[0, 0, 1, 1], [-6.2, 2.2, .52, 1], [-14, 6, .96, 1], [13, 15, 1.03, 2], [1, 27, .97, 2], [-19, 21, 1.05, 2], [27, 30, 1, 1]], a = 345 * Math.PI / 180, R = 6.371e6 * Math.PI / 180, k = distance / 24, v = GENESIS_EXPLORE.flight.view; STEADY.view = v; STEADY.does = 1; STEADY.pace = 1.077;
  STEADY.serene = () => { v.sunOver(-10, lon + 40, true, 'earth'); v.fair({ body: 'earth', lat, lon, km: 1500 }); };
  STEADY.place = t => {
    const all = HERD.map(([x, left, size, act], i) => { const does = act === 1 ? STEADY.does : act, go = act === 1 ? STEADY.pace * t : 0, l = x * k + go, s = left * k; return { lat: lat + (l * Math.cos(a) + s * Math.sin(a)) / R, lon: lon + (l * Math.sin(a) - s * Math.cos(a)) / R / Math.cos(lat * Math.PI / 180), heading: 345 + (act === 2 ? [140, -70, 35][i % 3] : 3 * Math.sin(i * 2)), size, gone: 60 + i * 1.3 + go, was: does, act: does, blend: 1 }; });
    v.drove(file, all); v.ride({ body: 'earth', lat: all[0].lat, lon: all[0].lon, distance, tilt: 86.6, heading: 270 });
  };
  const from = () => [...document.querySelectorAll('canvas')].sort((a, b) => b.width * b.height - a.width * a.height)[0], pen = Object.assign(document.createElement('canvas'), { width: 0 }).getContext('2d', { willReadFrequently: true }); let before = null, last = null;
  /// One picture, and how many points of the middle fell from light to dark since the last one, and rose from dark to light.
  STEADY.take = (t, ms) => {
    STEADY.place(t); const was = v.state().frames; STEADY.step(ms); for (let n = 0; n < 20 && v.state().frames === was; n++) STEADY.step(.2);
    const c = from(), w = c.width, h = c.height; if (pen.canvas.width !== w || pen.canvas.height !== h) { pen.canvas.width = w; pen.canvas.height = h; last = null; } pen.drawImage(c, 0, 0);
    const x0 = Math.round(w * .36), y0 = Math.round(h * .385), W = Math.round(w * .29), H = Math.round(h * .105), d = pen.getImageData(x0, y0, W, H).data, now = new Uint8Array(W * H); for (let i = 0; i < now.length; i++) now[i] = (d[i * 4] * 299 + d[i * 4 + 1] * 587 + d[i * 4 + 2] * 114) / 1000;
    let dark = 0, light = 0; if (last && last.length === now.length) for (let i = 0; i < now.length; i++) { dark += last[i] > 95 && now[i] < 45; light += last[i] < 45 && now[i] > 95; } last = now; return { dark, light, png: pen.canvas.toDataURL('image/png').split(',')[1] };
  };
};
const b = await chromium.launch({ args: ['--ignore-gpu-blocklist', '--enable-unsafe-swiftshader', '--mute-audio'] }), p = await b.newPage({ viewport: { width: 900, height: 480 }, deviceScaleFactor: 1 }); let bad = 0;
p.on('pageerror', e => console.log('error: ' + e.message)); await p.addInitScript(clock); await p.goto(url);
await p.waitForFunction(() => window.GENESIS_EXPLORE && GENESIS_EXPLORE.flight && GENESIS_EXPLORE.flight.view && window.GenesisEra && window.GenesisEpochs, null, { timeout: 240000 });
await p.evaluate(page, { file, lat, lon, distance }); await p.evaluate(({ lat, lon, distance }) => { STEADY.view.sharp(.5); STEADY.view.go({ body: 'earth', lat, lon, distance, tilt: 86, heading: 270, fly: false }); }, { lat, lon, distance }); await p.waitForTimeout(3000);
for (let i = 0; i < 60; i++) { if (await p.evaluate(past => { if (past && STEADY.view.aged !== 'earth') GenesisEpochs.set(GenesisEra.NOW - past); return (!past || STEADY.view.aged === 'earth') && !!STEADY.view.living; }, past)) break; await p.waitForTimeout(1500); }
if (!await p.evaluate(f => STEADY.view.drove(f), file)) throw new Error(file + ' is not there');
await p.evaluate(() => { STEADY.timer = setInterval(() => STEADY.place(0), 200); }); await p.waitForTimeout(6000); await p.evaluate(() => STEADY.serene());
for (let i = 0, still = 0; i < 100 && still < 4; i++) { await p.waitForTimeout(3000); still = await p.evaluate(() => STEADY.view.state().share) >= .97 ? still + 1 : 0; }
await p.evaluate(() => STEADY.serene()); await p.waitForTimeout(8000); await p.evaluate(() => { clearInterval(STEADY.timer); STEADY.stop(); });
for (const [name, [share, does, pace]] of Object.entries(SCENES)) {
  fs.mkdirSync(`${out}/${name}`, { recursive: true }); await p.evaluate(([share, does, pace]) => { STEADY.view.sharp(share); STEADY.does = does; STEADY.pace = pace; }, [share, does, pace]); const seen = [];
  for (let i = -8; i < pictures; i++) { const q = await p.evaluate(([t, ms]) => STEADY.take(t, ms), [i / FPS, 1000 / FPS]); if (i < 0) continue; fs.writeFileSync(`${out}/${name}/${String(i).padStart(3, '0')}.png`, Buffer.from(q.png, 'base64')); if (i) seen.push([q.dark, q.light]); }
  const worst = Math.max(...seen.flat()); if (does === 1 && worst > most) bad++; console.log(`${name}: points that went dark / light, picture by picture: ${seen.map(q => q.join('/')).join(' ')}; worst ${worst}`);
}
await b.close(); process.exit(bad ? 1 : 0);
