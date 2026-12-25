// Is the next scene slower than the one on the site? Twelve places people stop at, both scenes side by side in one run; to be asked before a release.
//   node tools/bench/world_release.mjs NOW NEXT OUT.json [--card] [--phone] [--only forest,snow] [--rounds 6] [--size 320x200] [--shots DIR]
//   node tools/bench/world_release.mjs --table OUT.json [...]
// NOW and NEXT may carry an address: 'DIR?packs=1' opens the page with it, so one build is compared with itself under a switch.
// NOW: a checkout of gh-pages. NEXT: another one (the branch site-check), or what examples/world/build.sh made; what it lacks is taken from NOW. Needs playwright.
// Ends with 0: may go out, 1: stop and look (the limits are below), 2: the measurement failed.
// Without --card SwiftShader draws, a video card made of the processor: only the difference of the two scenes means something there, never the milliseconds.
// --card: the installed Chrome on the real card, 1600x1000; there a place that no longer keeps 30 pictures a second stops the release too. --phone: the light settings of a phone.
// How it is made fair: the clock of both pages stands at the same day and chance gives them the same numbers; a page draws only when it is asked to; both make the same small turns there
// and back, in turns (now, next, next, now), so whoever else uses the machine disturbs both. A picture is over when a pixel of it has been read back: `ms` is all of it, `work` what
// the page itself did, the rest the card. `spread`: how far the rounds of one place disagree, percent; a difference inside it says nothing.
import fs from 'node:fs'; import http from 'node:http'; import path from 'node:path'; import { createRequire } from 'node:module'; import { execFileSync } from 'node:child_process';
// Percent the next scene may lose, and what must be lost at the same time in plain units, so that a tiny place does not stop a release.
const LIMIT = { place: 10, all: 5, memory: 10, memoryMB: 60, load: 25, loadS: 3, card: 1000 / 30 };
const args = process.argv.slice(2), opt = (k, d) => { const i = args.indexOf(k); return i < 0 ? d : args.splice(i, 2)[1]; }, flag = k => { const i = args.indexOf(k); if (i >= 0) args.splice(i, 1); return i >= 0; };
const mean = a => a.reduce((s, x) => s + x, 0) / a.length, mid = a => { const s = [...a].sort((x, y) => x - y), n = s.length; return n ? (s[n - 1 >> 1] + s[n >> 1]) / 2 : NaN; }, percent = (a, b) => (b / a - 1) * 100, sign = x => `${x > 0 ? '+' : x < 0 ? '−' : ''}${Math.abs(x).toFixed(0)} %`;

/// What the numbers mean: {rows, whole, stops: [why the release waits], broken: [places that did not measure]}.
export function judge(r) {
  const rows = r.places.filter(p => p.pairs?.length).map(p => {
    const each = p.pairs.map(([a, b]) => percent(a, b)), by = mid(each), spread = mid(each.map(x => Math.abs(x - by))) * 1.4826 / Math.sqrt(each.length) * 2, now = mid(p.pairs.map(q => q[0])), next = mid(p.pairs.map(q => q[1]));
    return { name: p.name, now, next, by, spread, work: percent(p.now.work, p.next.work), draws: [p.now.draws, p.next.draws], kTris: [p.now.kTris, p.next.kTris], load: [p.now.load, p.next.load], memory: [p.now.memory, p.next.memory], same: p.now.share >= .98 && p.next.share >= .98 };
  }), broken = r.places.filter(p => !p.pairs?.length).map(p => `${p.name}: ${p.error}`), stops = [];
  for (const q of rows) {
    if (q.by - q.spread > LIMIT.place) stops.push(`${q.name}: кадр дольше на ${q.by.toFixed(0)} %`);
    if (r.card && q.next > LIMIT.card && q.now <= LIMIT.card) stops.push(`${q.name}: меньше 30 кадров в секунду`);
  }
  const all = (Math.exp(rows.reduce((s, q) => s + Math.log1p(q.by / 100), 0) / rows.length) - 1) * 100, sum = (k, i) => rows.reduce((s, q) => s + q[k][i], 0), top = i => Math.max(...rows.map(q => q.memory[i])), start = [r.start.now, r.start.next];
  const doubt = Math.hypot(...rows.map(q => q.spread)) / rows.length, whole = { all, doubt, load: [sum('load', 0), sum('load', 1)], memory: [top(0), top(1)], start };
  if (all - doubt > LIMIT.all) stops.push(`все места в среднем: кадр дольше на ${all.toFixed(0)} %`);
  if (percent(...whole.memory) > LIMIT.memory && whole.memory[1] - whole.memory[0] > LIMIT.memoryMB) stops.push(`память: больше на ${percent(...whole.memory).toFixed(0)} %`);
  if (percent(...whole.load) > LIMIT.load && whole.load[1] - whole.load[0] > LIMIT.loadS) stops.push(`загрузка мест: дольше на ${percent(...whole.load).toFixed(0)} %`);
  return { rows, whole, stops, broken };
}
export function table(r) {
  const { rows, whole, stops, broken } = judge(r), out = [], word = q => q.by - q.spread > LIMIT.place ? '**СТОП**' : Math.abs(q.by) <= Math.max(q.spread, 3) ? 'так же' : q.by > 0 ? 'медленнее' : 'быстрее';
  out.push(`${r.card ? 'Настоящая видеокарта' : 'Программная видеокарта: миллисекунды годятся только для сравнения двух сборок'} (${r.renderer}), ${r.size}${r.phone ? ', настройки телефона' : ''}. Было: ${r.now}. Стало: ${r.next}.`, '');
  out.push('| Место | Кадр, мс | Разница | Итог | Работа процессора | Команд рисования | Тысяч треугольников | Загрузка, с | Память, МБ |', '|---|---|---|---|---|---|---|---|---|');
  for (const q of rows) out.push(`| ${q.name} | ${q.now.toFixed(1)} → ${q.next.toFixed(1)} | ${sign(q.by)} ± ${q.spread.toFixed(0)} | ${word(q)}${q.same ? '' : ', место не догрузилось'} | ${sign(q.work)} | ${q.draws.join(' → ')} | ${q.kTris.join(' → ')} | ${q.load.map(x => x.toFixed(1)).join(' → ')} | ${q.memory.join(' → ')} |`);
  out.push('', `Все места вместе: кадр ${sign(whole.all)} ± ${whole.doubt.toFixed(0)}, запуск ${whole.start.map(x => x.toFixed(1)).join(' → ')} с, загрузка мест ${whole.load.map(x => x.toFixed(0)).join(' → ')} с, память в пике ${whole.memory.join(' → ')} МБ.`);
  for (const b of broken) out.push(`Не измерено: ${b}`);
  out.push('', stops.length ? `Выпуск остановить: ${stops.join('; ')}.` : broken.length ? 'Решать рано: измерены не все места.' : 'Можно выпускать: ни один порог не превышен.'); return out.join('\n');
}
const main = import.meta.url === `file://${process.argv[1]}` || fs.realpathSync(process.argv[1]) === new URL(import.meta.url).pathname;
if (main && flag('--table')) { for (const f of args) console.log(table(JSON.parse(fs.readFileSync(f, 'utf8'))) + '\n'); process.exit(0); }

// The places. go: a place for view.go(), at: seconds of the film, born: seconds after its Sun is born, walk: a walk among animals, system: of examples/site/films/systems.json. sun: degrees west of the place where the Sun stands.
const PLACES = {
  'лес': { go: { body: 'earth', lat: -3, lon: -62, distance: 60, tilt: 75 } },
  'хвойный лес': { go: { body: 'earth', lat: 46.75, lon: -121.95, distance: 150, tilt: 78 }, season: 90 },
  'снег': { go: { body: 'earth', lat: 46.55, lon: 7.98, distance: 1500, tilt: 65 }, season: 280 },
  'облака у земли': { go: { body: 'earth', lat: 5, lon: -30, distance: 9000, tilt: 80 } },
  'облака с высоты': { go: { body: 'earth', lat: 5, lon: -30, distance: 1.5e5, tilt: 40 } },
  'море': { go: { body: 'earth', lat: -16.6, lon: 145.9, distance: 30, tilt: 78 } },
  'лава': { go: { body: 'earth', lat: 37.745, lon: 15.0, distance: 900, tilt: 65 } },
  'стадо': { walk: 'amboseli' },
  'Луна': { go: { body: 'moon', lat: 26.13, lon: 3.63, distance: 30, tilt: 70 } },
  'река': { system: 0, go: { body: 'film-edmunds', lat: -5.933537, lon: 179.960209, distance: 12, tilt: 75 } },
  'фильм: паутина галактик': { at: 100 }, 'фильм: рождение планет': { born: 9 },
  // Only when --only names them.
  'саванна': { extra: true, go: { body: 'earth', lat: -2.69, lon: 37.25, distance: 14, tilt: 83, heading: 168 } }, 'луг': { extra: true, go: { body: 'earth', lat: 47, lon: 8.5, distance: 3, tilt: 70 } }, 'Альпы': { extra: true, go: { body: 'earth', lat: 46.5, lon: 8, distance: 1500, tilt: 65 } },
};

/// Before the page's own scripts: the same day, the same chance, and pictures only when they are asked for.
const before = () => {
  const day = Date.UTC(2026, 5, 21, 12), real = Date, t0 = performance.now(), now = () => Math.floor(day + performance.now() - t0);
  window.Date = class extends real { constructor(...a) { a.length ? super(...a) : super(now()); } static now() { return now(); } };
  let seed = 7; Math.random = () => { seed = seed + 0x6D2B79F5 | 0; let t = Math.imul(seed ^ seed >>> 15, 1 | seed); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
  const raf = window.requestAnimationFrame.bind(window), B = window.__bench = { free: true, draws: 0, corners: 0, get asked() { return queue.size; } }; let queue = new Map(), id = 0;
  window.requestAnimationFrame = f => { queue.set(++id, f); return id; }; window.cancelAnimationFrame = i => { queue.delete(i); };
  const run = t => { const q = queue; queue = new Map(); for (const f of q.values()) try { f(t); } catch (e) { setTimeout(() => { throw e; }); } };
  const loop = t => { if (B.free) run(t); raf(loop); }; raf(loop);
  const P = WebGL2RenderingContext.prototype; for (const [k, n, m] of [['drawArrays', 2], ['drawElements', 1], ['drawArraysInstanced', 2, 3], ['drawElementsInstanced', 1, 4], ['drawRangeElements', 3]]) { const f = P[k]; P[k] = function (...a) { if (B.skip && k !== 'drawArrays') return; B.draws++; B.corners += a[n] * (m ? a[m] : 1); return f.apply(this, a); }; }
  const wait = ms => new Promise(r => setTimeout(r, ms)), px = new Uint8Array(4);
  /// Waits until the card has drawn everything.
  const done = () => { const g = window.view.canvas.getContext('webgl2'), was = g.getParameter(g.READ_FRAMEBUFFER_BINDING), pack = g.getParameter(g.PIXEL_PACK_BUFFER_BINDING); g.bindFramebuffer(g.READ_FRAMEBUFFER, null); g.bindBuffer(g.PIXEL_PACK_BUFFER, null); g.readPixels(0, 0, 1, 1, g.RGBA, g.UNSIGNED_BYTE, px); g.bindFramebuffer(g.READ_FRAMEBUFFER, was); g.bindBuffer(g.PIXEL_PACK_BUFFER, pack); };
  /// `n` pictures, the camera a little further after each: [[all of it, the page's own part], ...], ms.
  B.frames = async (n, step) => {
    const v = window.view, out = []; B.draws = B.corners = 0; done();
    for (let i = 0, idle = 0; i < n && idle < 400;) { if (step) step(i); const f = v.state().frames, a = performance.now(); run(a); if (v.state().frames === f) { idle++; await wait(2); continue; } const b = performance.now(); done(); out.push([performance.now() - a, b - a]); if (B.look) { B.look = false; B.seen = v.canvas.toDataURL('image/jpeg', .9); } i++; idle = 0; await wait(0); }
    if (out.length < n) throw new Error('the scene does not draw'); return out;
  };
  /// Until everything a place needs is there: seconds. Things are made ready a piece a picture. Where the processor draws (B.soft), the meshes are left out meanwhile and only the
  /// passes that fill textures are drawn, or a forest would load for ten minutes: there this is the time of the page and its workers, not of the card.
  B.settle = async (limit, ready) => {
    const v = window.view, a = performance.now(); let calm = 0, last = a; B.free = !B.soft; B.skip = B.soft;
    const until = async () => { for (calm = 0; performance.now() - a < limit;) { v.turn(.01, 0); if (B.soft) { run(performance.now()); done(); await wait(v.memory().jobs.some(n => n > 0) ? 60 : 10); } else await wait(100); const s = v.state(); if (!s.flying && (!ready || ready()) && (v.cosmic || s.share >= .98) && !v.building) { if (!calm++) last = performance.now(); if (calm > 5) break; } else calm = 0; } };
    await until(); if (B.soft) { B.skip = false; await until(); }
    return { load: ((calm > 5 ? last : performance.now()) - a), share: v.cosmic ? 1 : v.state().share, waits: v.waits() };
  };
};
const PAGE = `<!doctype html><meta charset="utf-8"><base href="/"><style>html,body{margin:0;height:100%;background:#000;overflow:hidden}canvas{width:100%;height:100%;display:block}</style><canvas id="canvas"></canvas><script src="world/world.js"></script><script src="world/cosmos.js"></script><script>
GenesisWorld.mount(document.querySelector('canvas'), { solar: 'solar/', craft: 'craft/', live: null, aircraft: '', start: 'earth', jd: 2461213, workers: 2, lean: LEAN, globes: id => ['earth', 'mars', 'venus'].includes(id) ? 'atlas/' + id + '/globe/' : null }).then(v => { window.view = v; v.satellites(false); v.traffic({ planes: false, trains: false }); }, e => { window.failed = e.message; });</script>`;
const TYPES = { html: 'text/html', js: 'text/javascript', json: 'application/json', css: 'text/css', wasm: 'application/wasm', webp: 'image/webp', jpg: 'image/jpeg', png: 'image/png', svg: 'image/svg+xml' };
/// One folder over the others: the first that has the file gives it.
const serve = (dirs, page) => new Promise(ok => { const s = http.createServer((q, a) => {
  const u = path.normalize(decodeURIComponent(q.url.split('?')[0])).replace(/^\/+/, ''), type = { 'content-type': TYPES[u.split('.').pop()] || 'application/octet-stream', 'accept-ranges': 'bytes' }; if (u === 'bench.html') { a.writeHead(200, { 'content-type': 'text/html' }); return a.end(page); }
  const f = dirs.map(([d, under]) => under ? u.startsWith(under) ? path.join(d, u.slice(under.length)) : '' : path.join(d, u)).find(f => f && fs.existsSync(f) && fs.statSync(f).isFile()); if (!f) { a.writeHead(404); return a.end(); }
  const b = fs.readFileSync(f), r = /bytes=(\d+)-(\d*)/.exec(q.headers.range || ''); if (!r) { a.writeHead(200, type); return a.end(b); } const from = +r[1], to = Math.min(b.length - 1, r[2] ? +r[2] : 1e12); a.writeHead(206, { ...type, 'content-range': `bytes ${from}-${to}/${b.length}` }); a.end(b.subarray(from, to + 1));
}).listen(0, '127.0.0.1', () => ok(s)); });
const layers = (dir, under) => fs.existsSync(path.join(dir, 'world', 'world.js')) ? [[dir, '']] : [[dir, 'world/'], ...under];
const split = a => { const i = a.indexOf('?'); return i < 0 ? [a, ''] : [a.slice(0, i), a.slice(i)]; };
const about = dir => { const f = [path.join(dir, 'world', 'COMMIT.txt'), path.join(dir, 'COMMIT.txt')].find(f => fs.existsSync(f)); return f ? fs.readFileSync(f, 'utf8').slice(0, 9) : path.basename(path.resolve(dir)); };
/// Megabytes of the page and the card's process together, as the system counts them.
const weigh = pids => pids.reduce((sum, pid) => { try { if (process.platform === 'darwin') { const m = /Footprint:\s*([\d.]+)\s*(KB|MB|GB)/i.exec(execFileSync('footprint', ['-p', String(pid)], { encoding: 'utf8', maxBuffer: 1 << 26 })); return sum + m[1] * { KB: 1 / 1024, MB: 1, GB: 1024 }[m[2].toUpperCase()] * 1.048576; }
  return sum + [...fs.readFileSync(`/proc/${pid}/smaps_rollup`, 'utf8').matchAll(/Private_\w+:\s+(\d+)/g)].reduce((s, m) => s + +m[1], 0) * 1024 / 1e6; } catch { return sum; } }, 0);

async function open(chromium, dirs, o, query = '') {
  const server = await serve(dirs, PAGE.replace('LEAN', o.phone)), browser = await chromium.launch(o.card ? { channel: 'chrome', headless: false, args: [`--window-size=${o.W + 20},${o.H + 140}`, '--disable-backgrounding-occluded-windows', '--disable-renderer-backgrounding'] } : { args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist', '--disable-gpu-watchdog'] });
  const page = await browser.newPage({ viewport: { width: o.W, height: o.H }, deviceScaleFactor: 1 }), root = await browser.newBrowserCDPSession(), side = { errors: [] }; page.setDefaultTimeout(0);
  page.on('pageerror', e => side.errors.push(e.message)); page.on('crash', () => side.errors.push('the page has crashed')); await page.addInitScript(before); if (!o.card) await page.addInitScript(() => { __bench.soft = true; }); const t = Date.now(); await page.goto(`http://127.0.0.1:${server.address().port}/bench.html${query}`);
  await page.waitForFunction(() => window.view || window.failed, null, { timeout: 300000, polling: 200 }); const bad = await page.evaluate(() => window.failed); if (bad) throw new Error(bad); side.start = (Date.now() - t) / 1000;
  side.do = (f, x) => page.evaluate(f, x); side.shot = file => page.evaluate(() => { __bench.free = false; __bench.look = true; return __bench.frames(1, () => view.turn(.01, 0)).then(() => __bench.seen); }).then(d => fs.writeFileSync(file, Buffer.from(d.split(',')[1], 'base64')));
  side.weigh = async () => weigh((await root.send('SystemInfo.getProcessInfo')).processInfo.filter(p => p.type === 'renderer' || p.type === 'GPU').map(p => p.id)); side.close = async () => { await browser.close(); server.close(); }; return side;
}
const arrive = async (side, p, limit) => side.do(async ([p, system, limit]) => {
  const v = window.view, B = window.__bench, film = p.at !== undefined || p.born !== undefined; B.free = true; v.sharp(1);
  if (!film && v.cosmic) v.cosmos(false); if (!p.walk && v.walking) await v.walk(null);
  if (film) { if (!v.cosmic) { await v.cosmos(true); await v.webbed; } v.moment(GenesisCosmos.moment(p.at ?? GenesisCosmos.SUN + p.born), 0); return B.settle(limit); }
  if (system && !v.state().body.startsWith(system.star.id) && !window.joined) { await v.system(system); window.joined = true; }
  if (p.walk) { await v.walk(await (await fetch('world/walk/' + p.walk + '.json')).json()); return B.settle(limit); }
  const { body, lat, lon } = p.go; if (v.state().body !== body) { v.go({ body, lat, lon, distance: 6e6, tilt: 0, fly: false }); for (let i = 0; i < 600 && v.state().body !== body; i++) await new Promise(r => setTimeout(r, 100)); }
  if (p.season !== undefined) v.season(p.season); else v.sunOver(null); v.go({ heading: 0, ...p.go, fly: false }); await new Promise(r => setTimeout(r, 500)); v.sunOver(lat > 0 ? 10 : -10, lon - 25); return B.settle(limit, () => v.state().body === body);
}, [p, p.system === undefined ? null : JSON.parse(fs.readFileSync(new URL('../../examples/site/films/systems.json', import.meta.url), 'utf8')).systems[p.system], limit]);
const measure = (side, n) => side.do(async n => { const v = window.view, B = window.__bench; B.free = false; const f = await B.frames(n, i => v.turn(i < n / 2 ? 3 : -3, 0)); return { f, draws: Math.round(B.draws / n), kTris: Math.round(B.corners / n / 3000) }; }, n);

export { PLACES, open, arrive, measure, layers };
if (main) {
  const card = flag('--card'), phone = flag('--phone'), rounds = +opt('--rounds', 6), only = opt('--only'), shots = opt('--shots'), limit = +opt('--limit', 240) * 1000, [W, H] = opt('--size', card ? '1600x1000' : '320x200').split('x').map(Number), [a, b, out] = args, [now, askNow] = split(a || ''), [next, askNext] = split(b || '');
  if (!out) { console.error('NOW NEXT OUT.json'); process.exit(2); }
  const require = createRequire(process.cwd() + '/'), { chromium } = require('playwright'), result = { now: about(now) + askNow, next: about(next) + askNext, card, phone, size: `${W}x${H}`, limits: LIMIT, start: {}, places: [] }, sides = {}; if (shots) fs.mkdirSync(shots, { recursive: true });
  try {
    for (const [k, dirs] of [['now', layers(now, [])], ['next', layers(next, layers(now, []))]]) { sides[k] = await open(chromium, dirs, { card, phone, W, H }, k === 'now' ? askNow : askNext); result.start[k] = sides[k].start; await sides[k].do(() => __bench.settle(20000)); await sides[k].do(() => { __bench.free = false; }); }
    result.renderer = await sides.now.do(() => { const g = view.canvas.getContext('webgl2'), e = g.getExtension('WEBGL_debug_renderer_info'); return g.getParameter(e ? e.UNMASKED_RENDERER_WEBGL : g.RENDERER); });
    for (const [name, p] of Object.entries(PLACES)) {
      if (only ? !only.split(',').includes(name) : p.extra) continue; const row = { name, pairs: [] }, began = Date.now(), order = result.places.length % 2 ? ['next', 'now'] : ['now', 'next']; result.places.push(row);
      try {
        const come = async k => { const { load, share, waits } = await arrive(sides[k], p, limit); row[k] = { load: load / 1000, share, waits, works: [] }; }; if (card) for (const k of order) await come(k); else await Promise.all(order.map(come));      // without a card half the time goes on loading: both at once, two threads for each
        if (shots) for (const k of order) { await sides[k].shot(path.join(shots, `${name.replace(/[: ]+/g, '-')}-${k}.jpg`)); }
        // One round to warm up; then as many pictures in a round as go into a second and a half, at least four, an even number.
        const warm = {}; for (const k of order) warm[k] = await measure(sides[k], 4); const n = Math.min(40, Math.max(4, Math.round(1500 / mean(warm.now.f.map(x => x[0])) / 2) * 2));
        for (let i = 0; i < rounds; i++) { const got = {}; for (const k of i % 2 ? ['next', 'now'] : ['now', 'next']) { const m = await measure(sides[k], n); got[k] = mean(m.f.map(x => x[0]));      // shadows are drawn anew in some pictures only, the same ones on both sides
          row[k].works.push(...m.f.map(x => x[1])); row[k].draws = m.draws; row[k].kTris = m.kTris; } row.pairs.push([got.now, got.next]); }
        for (const k of order) { row[k].work = mid(row[k].works); delete row[k].works; row[k].memory = Math.round(await sides[k].weigh()); }
      } catch (e) { row.error = e.message.split('\n')[0].slice(0, 200); row.pairs = []; }
      row.took = Math.round((Date.now() - began) / 1000); console.error(name, row.error || row.pairs.map(q => sign(percent(...q))).join(' '), `${row.took} с`); fs.writeFileSync(out, JSON.stringify(result, null, 1));
    }
    result.errors = { now: sides.now.errors, next: sides.next.errors }; fs.writeFileSync(out, JSON.stringify(result, null, 1));
  } catch (e) { console.error('stopped: ' + e.message); process.exitCode = 2; } finally { for (const s of Object.values(sides)) await s.close().catch(() => {}); }
  if (!process.exitCode) { console.log(table(result)); const j = judge(result); process.exitCode = j.stops.length ? 1 : j.broken.length || !j.rows.length ? 2 : 0; } process.exit();
}
