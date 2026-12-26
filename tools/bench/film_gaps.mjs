// Does the film about the Universe stand anywhere? It plays by itself as for a visitor, and every pause between two pictures is written down with the second of the film. To be asked before a release:
// the places of world_release.mjs stand still, and what the film makes ready behind the picture is felt only while it plays.
//   node tools/bench/film_gaps.mjs OUT.json NOW NEXT [--rest DIR] [--safari] [--card] [--size 2200x1300] [--density 1] [--from 0] [--to 0] [--query lean=1]
//   node tools/bench/film_gaps.mjs --table OUT.json
// NOW, NEXT: folders laid over --rest, a checkout of the site (gh-pages); a whole site needs no --rest. --from, --to: seconds of the film, --to 0: to its end. NEXT may be left out: then only the limits count.
// --safari: the engine of Safari on this Mac (webkit_host.swift). --card: the installed Chrome on the real card. Without both SwiftShader draws, and only the difference of the two means something.
// Ends with 0: may go out, 1: it stands or stands longer, 2: it was not measured.
import fs from 'node:fs'; import http from 'node:http'; import path from 'node:path'; import readline from 'node:readline'; import { spawn } from 'node:child_process'; import { createRequire } from 'node:module';
// ms. long: a pause anybody sees; still: one that looks like a crash. over: what a pause is longer than a picture at 30 a second, summed: percent it may grow, and by how much a minute.
const LIMIT = { long: 100, still: 250, picture: 1000 / 30, over: 10, minute: 300 }, PART = 10;
const args = process.argv.slice(2), opt = (k, d) => { const i = args.indexOf(k); return i < 0 ? d : args.splice(i, 2)[1]; }, flag = k => { const i = args.indexOf(k); if (i >= 0) args.splice(i, 1); return i >= 0; }, wait = ms => new Promise(ok => setTimeout(ok, ms));
const rank = (a, p) => { const s = [...a].sort((x, y) => x - y); return s.length ? s[Math.min(s.length - 1, Math.floor(s.length * p))] : 0; };

export function sum(run) {
  const parts = new Map(); for (const [s, gap] of run.gaps) { const k = Math.floor(s / PART) * PART; if (!parts.has(k)) parts.set(k, []); parts.get(k).push(gap); }
  const rows = [...parts].sort((a, b) => a[0] - b[0]).map(([at, g]) => ({ at, pictures: g.length, usual: rank(g, .5), slow: rank(g, .95), longest: Math.max(...g), long: g.filter(x => x > LIMIT.long).length }));
  const all = run.gaps.map(g => g[1]), time = all.reduce((a, b) => a + b, 0); return { rows, over: all.reduce((a, x) => a + Math.max(0, x - LIMIT.picture), 0) / Math.max(time / 60000, .01), still: run.gaps.filter(g => g[1] > LIMIT.still), long: all.filter(x => x > LIMIT.long).length, minutes: time / 60000 };
}
export function judge(r) {
  const now = r.next && sum(r.now), next = sum(r.next || r.now), stops = []; if (r.real) for (const [s, gap, what] of next.still) stops.push(`${s.toFixed(1)} с: картинка стоит ${Math.round(gap)} мс${what ? ` (${what})` : ''}`);
  if (now && next.over > now.over * (1 + LIMIT.over / 100) && next.over - now.over > LIMIT.minute) stops.push(`задержек больше: ${Math.round(now.over)} → ${Math.round(next.over)} мс на минуту фильма`); return { now, next, stops };
}
/// The longest pauses, and what drew for the first time in them.
const worst = run => ['Самые долгие паузы:', ...run.gaps.map((g, i) => [...g.slice(0, 3), (run.firsts || []).filter(f => f[0] >= i - 2 && f[0] <= i + 1).map(f => f[1]).join(' / ')]).slice(1).filter(g => g[1] > LIMIT.long).sort((a, b) => b[1] - a[1]).slice(0, 15).map(([s, gap, what, first]) => `- ${s.toFixed(1)} с: ${Math.round(gap)} мс${what ? `, ${what}` : ''}${first ? `, впервые рисует ${first}` : ''}`)];
export function table(r) {
  const { now, next, stops } = judge(r), pair = (f, a, b) => a ? `${f(a)} → ${b ? f(b) : '?'}` : b ? f(b) : '', n = k => q => Math.round(q[k]), by = q => new Map((q ? q.rows : []).map(x => [x.at, x])), a = by(now), b = by(next), out = [`${r.renderer}, ${r.size}${r.safari ? ', движок Safari' : ''}. ${r.next ? `Было: ${r.now.name}. Стало: ${r.next.name}.` : r.now.name}`, '', '| Секунды фильма | Обычно, мс | Один из двадцати, мс | Самый долгий, мс | Дольше 100 мс |', '|---|---|---|---|---|'];
  for (const at of [...new Set([...a.keys(), ...b.keys()])].sort((x, y) => x - y)) out.push(`| ${at}–${at + PART} | ${pair(n('usual'), a.get(at), b.get(at))} | ${pair(n('slow'), a.get(at), b.get(at))} | ${pair(n('longest'), a.get(at), b.get(at))} | ${pair(n('long'), a.get(at), b.get(at))} |`);
  out.push('', `Задержек на минуту фильма, мс: ${pair(q => Math.round(q.over), now, next)}. Пауз дольше ${LIMIT.long} мс: ${pair(q => q.long, now, next)}, дольше ${LIMIT.still} мс: ${pair(q => q.still.length, now, next)}.`, '', ...worst(r.next || r.now), '', stops.length ? 'Выпуск остановить: ' + stops.slice(0, 12).join('; ') + (stops.length > 12 ? ` и ещё ${stops.length - 12}` : '') + '.' : r.real ? 'Можно выпускать.' : 'Отставания от прошлой сборки нет. Сами паузы здесь ничего не говорят о настоящей видеокарте.'); return out.join('\n');
}
if (flag('--table')) { for (const f of args) console.log(table(JSON.parse(fs.readFileSync(f, 'utf8'))) + '\n'); process.exit(0); }

const rest = opt('--rest', null), safari = flag('--safari'), card = flag('--card'), size = opt('--size', '1600x1000'), density = +opt('--density', 1), from = +opt('--from', 0), to = +opt('--to', 0), query = opt('--query', ''), [out, ...sides] = args, here = path.dirname(new URL(import.meta.url).pathname), [W, H] = size.split('x').map(Number);
if (!out || !sides.length) { console.error('film_gaps.mjs OUT.json NOW [NEXT]'); process.exit(2); }
const TYPES = { '.js': 'text/javascript', '.wasm': 'application/wasm', '.html': 'text/html', '.css': 'text/css', '.json': 'application/json', '.jpg': 'image/jpeg', '.png': 'image/png', '.webp': 'image/webp', '.svg': 'image/svg+xml', '.mp3': 'audio/mpeg', '.mp4': 'video/mp4', '.woff2': 'font/woff2' };
const serve = side => new Promise(ok => { const srv = http.createServer((q, r) => {
  const u = decodeURIComponent(q.url.split('?')[0]).replace(/\.\./g, '').replace(/\/$/, '/index.html'), over = side + u, plain = u.replace(/\.br$/, ''), f = fs.existsSync(over) || !rest ? over : plain !== u && fs.existsSync(side + plain) ? '' : rest + u;
  fs.readFile(f, (e, d) => { if (e) { r.writeHead(404); return r.end(); } const h = { 'content-type': TYPES[path.extname(f)] || 'application/octet-stream', 'accept-ranges': 'bytes', 'cache-control': 'max-age=600' }, m = /bytes=(\d+)-(\d*)/.exec(q.headers.range || ''); if (m) { const a = +m[1], b = m[2] ? Math.min(+m[2], d.length - 1) : d.length - 1; r.writeHead(206, { ...h, 'content-range': `bytes ${a}-${b}/${d.length}` }); return r.end(d.subarray(a, b + 1)); } r.writeHead(200, h); r.end(d); }); });
  srv.listen(0, '127.0.0.1', () => ok({ url: `http://127.0.0.1:${srv.address().port}/${query ? '?' + query : ''}`, stop: () => srv.close() })); });
/// Runs in the page. what: which place is made ready or seen at that picture; firsts: the programs that drew for the first time (diary() of world.js) and before which picture: a card stands for each, and the page feels it a picture or two later.
const WATCH = `(() => { const S = window.FILM_GAPS = { gaps: [], firsts: [], errors: [] }; addEventListener('error', e => S.errors.push(e.message)); let last = 0, was = 0; const known = new Set(), canvas = document.querySelector('#sky canvas, #canvas'), gl = canvas && canvas.getContext('webgl2'), first = () => (gl && gl.diary ? gl.diary().first : []).map(x => x.replace(/, [0-9.]+ s ago$/, '')).filter(x => !known.has(x) && known.add(x)); first(); const step = t => { requestAnimationFrame(step); const f = window.GenesisUniverse, s = f && f.on ? f.s : 0, now = performance.now(); if (last && s > 0 && s >= was && document.visibilityState === 'visible') S.gaps.push([+s.toFixed(2), +(now - last).toFixed(1), ((v) => v ? (v.kind || 'dinosaurs') + (v.seen ? ', seen' : v.ready ? ', ready' : ', being made ready') : '')(f.visit)]); if (s > 0) for (const x of first()) S.firsts.push([S.gaps.length, x]); last = now; was = s; }; requestAnimationFrame(step); })(); 1`;
async function page(url) {
  if (safari) {
    const none = out + '.before.js'; fs.writeFileSync(none, '');
    const host = spawn('swift', [here + '/webkit_host.swift', url, none, String(W), String(H)], { env: { SCALE: String(density), ...process.env }, stdio: ['pipe', 'pipe', 'inherit'] }), lines = readline.createInterface({ input: host.stdout }), queue = [], heard = []; let gone = null;
    lines.on('line', l => { let m; try { m = JSON.parse(l); } catch { return; } (queue.shift() || (x => heard.push(x)))(m); }); host.on('exit', c => { gone = c ?? -1; for (const q of queue.splice(0)) q({ crashed: true, error: 'the page is gone' }); });
    const next = () => heard.length ? Promise.resolve(heard.shift()) : gone !== null ? Promise.resolve({ crashed: true, error: 'the page is gone' }) : new Promise(ok => queue.push(ok)); await next();
    return { ask: async s => { host.stdin.write(s.replace(/\n/g, ' ') + '\n'); const m = await next(); if (m.crashed) throw new Error(m.error); return m.value; }, stop: () => host.kill() };
  }
  const { chromium } = createRequire(process.cwd() + '/')('playwright'), b = await chromium.launch(card ? { channel: 'chrome', headless: false } : {}), p = await b.newPage({ viewport: { width: W, height: H }, deviceScaleFactor: density }); p.on('pageerror', e => console.log('error: ' + e.message)); p.on('console', m => { if (/GL_INVALID|shader/i.test(m.text())) console.log(m.text().slice(0, 300)); }); await p.goto(url);
  return { ask: s => p.evaluate(s), stop: () => b.close() };
}
async function measure(side) {
  const srv = await serve(side), p = await page(srv.url); try {
    for (let i = 0; ; i++) { if (await p.ask('!!(window.GenesisWorld && GenesisWorld.view && window.GENESIS_UNIVERSE && window.GENESIS_EXPLORE && GENESIS_EXPLORE.at)')) break; if (i > 240) throw new Error('the scene did not start'); await wait(1000); }
    const renderer = await p.ask(`(g => { const e = g && g.getExtension('WEBGL_debug_renderer_info'); return String(e ? g.getParameter(e.UNMASKED_RENDERER_WEBGL) : '?'); })(document.querySelector('#sky canvas, #canvas').getContext('webgl2'))`); await wait(6000); await p.ask(WATCH); await p.ask(`(GENESIS_UNIVERSE(${from || ''}), 1)`);
    let s = 0, same = 0, end = to; for (let told = 0; ;) { await wait(2000); const q = await p.ask(`(f => ({ s: f ? f.s : 0, on: !!(f && f.on), n: FILM_GAPS.gaps.length }))(window.GenesisUniverse)`); if (q.s >= (end || 1e9)) break; if (!q.on && s > from + 5) break; same = q.s === s ? same + 1 : 0; s = q.s; if (same > 90) throw new Error(`the film stands at ${s.toFixed(1)} s`); if (s - told > 20) { told = s; console.log(`${path.basename(side)}: ${s.toFixed(0)} s, ${q.n} pictures`); } }
    const r = await p.ask('FILM_GAPS'); if (r.errors.length) throw new Error(`${side}: errors on the page: ${[...new Set(r.errors)].slice(0, 5).join('; ')}`); return { renderer, name: path.basename(side), gaps: r.gaps, firsts: r.firsts, errors: r.errors };
  } finally { await p.stop(); srv.stop(); }
}
try {
  for (const side of sides) for (const f of ['engine.js', 'engine.wasm', 'world.js', 'cosmos.js']) if (!fs.existsSync(`${side}/world/${f}`)) throw new Error(`${side}/world/${f} is not there: --rest would give the scene of another build`);
  const runs = []; for (const side of sides) { const m = await measure(side.replace(/\/$/, '')); if (m.gaps.length < 50) throw new Error('too few pictures'); runs.push(m); }
  const r = { real: safari || card, safari, size: `${size}${density !== 1 ? ` × ${density}` : ''}`, renderer: runs[0].renderer, now: runs[0], next: runs[1] || null }; fs.writeFileSync(out, JSON.stringify(r)); console.log(table(r)); process.exit(judge(r).stops.length ? 1 : 0);
} catch (e) { console.error('not measured: ' + (e.message || e)); process.exit(2); }
