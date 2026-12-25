// The peoples of the page: who lives on the planet at hand, what they have done to it, and what they make of its neighbours. The scale of years under the picture is epochs.js.
//
//   genesis:nation {world}          sent once the history of a people is known: world.nation (alien/nations.json, nationTold() of world/NationLand.h) is there, and every solid body round the same star has world.years = its home
//   GenesisWorks.home(world)        whose years count for this world: itself, or the home of those who can come here; null: nobody's
//   GenesisWorks.line(world, year)  {title, text, more} in the language of the page: what is going on here in that year; null: nothing to tell
//
// The histories come ready made; systems put together on the page (forge/) have none. The plan of a neighbour (forge/terra.js) takes some two seconds in a worker. Maps of other
// years are painted when somebody goes there. One body at a time stands at another year.
(() => {
'use strict';
const V = window.GENESIS_V || '', T = window.T, lean = matchMedia('(pointer:coarse)').matches, few = lean || (navigator.hardwareConcurrency || 4) < 6, once = {};
const need = u => once[u] = once[u] || new Promise((ok, no) => { const s = document.createElement('script'); s.src = u + V; s.onload = ok; s.onerror = () => { delete once[u]; no(new Error(u)); }; document.head.append(s); });
const clamp = (x, a, b) => Math.max(a, Math.min(b, x)), smooth = (a, b, x) => { x = clamp((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }, wait = ms => new Promise(ok => setTimeout(ok, ms)), send = (n, detail) => dispatchEvent(new CustomEvent(n, { detail }));
const scene = () => { const s = window.GENESIS_EXPLORE && window.GENESIS_EXPLORE.flight; return s && s.view; }, worlds = () => window.GENESIS_EXPLORE.worlds;

// ---- one system: its star, its worlds and their numbers ----
const root = w => { const up = id => worlds().find(q => q.id === id); let r = w; for (let i = 0; i < 4 && r && r.parent; i++) r = up(r.parent); return r && r.kind === 'star' ? r : null; };
const around = w => { const r = root(w); return r ? worlds().filter(q => q !== r && q.kind !== 'star' && q.set === w.set && root(q) === r) : []; };
/// The body as the lists of the scene have it: {star, planet, body}.
const rows = w => { const r = root(w), q = r && r.system && r.system(); if (!q) return null; for (const p of q.planets) for (const b of [p, ...p.moons || []]) if (b.id === w.id) return { star: q.star, planet: p, body: b }; return null; };
const home = w => !w ? null : w.nation ? w : w.years || null;

// ---- who lives here ----
/// {planet: its people with their whole history}, worked out ahead (tools/world/nations.py): some ten seconds of work for each, too much for a telephone.
let book = null; const peoples = () => book = book || fetch('alien/nations.json' + V).then(r => { if (!r.ok) throw new Error('nations: ' + r.status); return r.json(); }).catch(e => { book = null; throw e; });
async function look(w) {
  if (!w || w.set !== 'life' || w.kind === 'star') return; let all; try { all = await peoples(); } catch (e) { console.warn('works: ' + e.message); return; }
  for (const h of around(w)) {
    const nation = all[h.id]; if (!nation || h.nation) continue; h.nation = nation; if (nation.remakes != null) for (const q of around(h)) if (q !== h && !q.gassy && !q.nation) q.years = q.years || h; send('genesis:nation', { world: h });
  }
}
addEventListener('genesis:land', e => { look(e.detail.world); lights(); show(); });

// ---- the work on a neighbour ----
const plans = new Map(); let hands = null, idle = 0;
function crew() {
  clearTimeout(idle); idle = setTimeout(() => { if (hands && !hands.some(h => h.busy() || h.queued)) { for (const h of hands) h.end(); hands = null; } }, 60000);      // a worker holds a hundred megabytes
  return hands = hands || Array.from({ length: few ? 1 : 2 }, () => { const w = new Worker('forge/model.js' + V), q = new Map(); let n = 0; const all = e => { for (const j of q.values()) j[1](e); q.clear(); };
    w.onmessage = ({ data: d }) => { const j = q.get(d.id); q.delete(d.id); if (j) d.error ? j[1](new Error(d.error)) : j[0](d); }; w.onerror = e => all(new Error(e.message));
    return { ask: m => new Promise((ok, no) => { q.set(++n, [ok, no]); w.postMessage({ ...m, id: n }); }), busy: () => q.size, end: () => { w.terminate(); all(new Error('over')); } }; });
}
const ask = m => { const l = crew(); return l.reduce((a, b) => b.busy() < a.busy() ? b : a).ask(m); };
/// The question about an invented body as docs/exoplanet.md has it, from the numbers it is drawn by.
function request({ star: s, planet: p, body: b }) {
  const n = b.numbers, e = n.make.env, r = Math.max(.1, b.radiusEarth || b.radiusKm / 6371); return { name: 'world', starTemperatureK: s.kelvin, starRadiusSun: s.radiusSun, starMassSun: s.massSun, ageGyr: n.make.ageGyr, semiMajorAU: p.au, massEarth: Math.max(.001, n.gravityG * (b.radiusEarth || b.radiusKm / 6371) ** 2), radiusEarth: r,
    rotationHours: n.dayHours, tiltDeg: n.tiltDeg, evolve: false, biomes: false, future: false, inventoryNow: true, waterOceans: Math.min(1000, n.make.oceans), pressurePa: n.pressurePa, carbonDioxidePpm: e[8], oxygenPpm: e[2] * 1000 };
}
/// What they can give to one such work: a twelfth of all their power, two centuries after the first of them can (Remaking of src/Nation.h).
function spare(n) { const P = n.power; return y => { if (y < n.remakes) return 0; let i = P.findIndex(p => p[0] > y); if (i < 0) i = P.length - 1; const a = P[Math.max(0, i - 1)], b = P[i], k = b[0] > a[0] ? clamp((y - a[0]) / (b[0] - a[0]), 0, 1) : 1; return .08 * smooth(-1, 200, y - n.remakes) * (a[2] + (b[2] - a[2]) * k); }; }
function plan(w) {
  const h = home(w); if (!h || h === w) return null; if (!plans.has(w.id)) { const it = { plan: null, story: null, telling: null }; plans.set(w.id, it);
    it.done = (async () => { await need('forge/terra.js'); const r = rows(w); if (!r || !r.body.numbers) return null; const n = h.nation; it.request = request(r); it.plan = await window.GenesisTerra.plan({ ask: async q => (await ask({ ask: q })).reply, request: it.request, body: n.body, spare: spare(n), start: n.remakes, end: n.to }); send('genesis:nation', { world: h }); return it.plan; })().catch(e => { plans.delete(w.id); console.warn('works: ' + e.message); return null; }); }
  return plans.get(w.id);
}
/// Their own planet as terra.js tells a neighbour: from the untouched one on, a moment for every step whose mark can be seen.
function trace(h) {
  const n = h.nation, r = rows(h), q = request(r), d = r.body.numbers, at = y => { const m = mark(n, y); return { year: y, pressurePa: d.pressurePa + m.co2Pa, o2: d.pressurePa * d.make.env[2] / 1000, co2: d.pressurePa * d.make.env[8] / 1e6 + m.co2Pa, light: 1, water: d.make.oceans, melted: 1, green: m.woods, native: m.kinds, surfaceC: d.surfaceC + m.warmK, climate: d.climate, stage: d.stage, liquid: d.sea === 'water', ocean: 0, flux: 1, seaM: m.seaM, ice: m.ice,
    request: q }; };      // one ground for all years: what grows and what is frozen follows the mark, whose ice melts over centuries, and not a climate in balance
  let from = n.from; const seen = marked(n); while (from < n.to && !seen(from + 50)) from += 50; if (from >= n.to) return null;      // the last year without a mark that shows
  const keys = Array.from({ length: 13 }, (_, i) => at(Math.round(from + (n.to - from) * i / 12))); return { start: from, end: n.to, keys, breath: null, at };
}
const marked = n => y => { const m = mark(n, y); return !!m && (m.woods < .97 || Math.abs(m.warmK) > .5 || m.ice < .97); };
/// The body in other years, for view.age(). Its ground is that of the scene.
function story(w) {
  const mine = home(w) === w; if (mine && !plans.has(w.id)) { const p = trace(w); plans.set(w.id, { plan: p, done: Promise.resolve(p), request: request(rows(w)), story: null, telling: null }); }
  const it = mine ? plans.get(w.id) : plan(w); if (!it) return Promise.resolve(null); return it.telling = it.telling || (async () => {
    const p = await it.done; if (!p || !p.keys || p.keys.length < 2) return null; await Promise.all([need('atlas/time.js'), need('forge/remade.js')]); const view = scene(), g = await view.ground(w.id); if (!g) return null;
    const { body: b } = rows(w), folk = rows(home(w)).body.numbers, leaf = n => folk.plants && folk.plants[n] && folk.plants[n].leafColor || null, height = await (await fetch(g.files['height.bin'])).arrayBuffer(), high = await window.GenesisTime.heights(new Blob([height])), seed = Number(BigInt(Math.round(b.numbers.seed)) % 2147483647n);
    const size = b.radiusEarth ? null : { radiusKm: b.radiusKm, gravityG: b.numbers.gravityG };
    // A worker keeps the relief of one body: its maps are painted one after another, and the relief comes again when it has painted another body.
    const paint = m => { const l = crew(), one = l.reduce((a, c) => (c.queued || 0) < (a.queued || 0) ? c : a); one.queued = (one.queued || 0) + 1; const next = (one.last || Promise.resolve()).then(async () => { if (one.of !== w.id) { await one.ask({ height, width: high.w, seed, drift: null }); one.of = w.id; } return one.ask(m); }).finally(() => { one.queued--; }); one.last = next.catch(() => {}); return next; };
    return it.story = window.GenesisRemade({ home: mine, id: w.id, key: 'works', plan: p, request: it.request, info: g.info, files: g.files, high, seed, radiusKm: b.radiusKm || b.radiusEarth * 6371, gravityG: b.numbers.gravityG, hands: few ? 1 : 2, leaf: { canopy: leaf('canopy'), ground: leaf('ground') }, folk, paint: ({ t, level, request, cover }) => paint({ paint: { t, level, cover }, ground: request, size, seed, ...(mine && { info: g.info, maps: g.maps }) }) });
  })().catch(e => { it.telling = null; console.warn('works: ' + e.message); return null; });
}

// ---- the picture ----
let year = null, shown = null, busy = false, again = false;
async function show() {
  if (busy) { again = true; return; } busy = true;
  try { do { again = false; const view = scene(), E = window.GenesisEpochs, w = E && E.world; if (!view) break;
    const want = w && year != null && home(w) && (home(w) === w ? marked(w.nation)(year) : year > home(w).nation.remakes) ? w : null;
    if (shown && shown !== want) { if (view.state().flying) { await wait(300); again = true; continue; } await view.age(null, null, '', shown.id); if (E && E.world === shown) send('genesis:world'); shown = null; }
    if (!want) continue; const s = await story(want), y = year; if (again || !s || y == null || E.world !== want) continue; const t = s.when(y); if (view.state().body !== want.id) continue; shown = want; await view.age(s, t, s.made.base, want.id); tell(want, y);
    if (!s.busy) { s.busy = true; s.made.onpaint(() => { if (shown === want) show(); }); if (!few) s.made.ahead(); } } while (again); }
  catch (e) { console.warn('works: ' + e.message); } finally { busy = false; }
}
/// The gauges beside the picture take the numbers of the year.
function tell(w, y) {
  const it = plans.get(w.id), s = it && it.plan && (!it.plan.states || it.plan.states.length) && it.plan.at(y); if (!s) return; const p = Math.max(s.pressurePa, 1), rest = Math.max(0, 1 - (s.co2 + s.o2) / p);
  send('genesis:world', { then: true, was: null, meanC: Math.round(s.surfaceC), minC: null, maxC: null, pressurePa: s.pressurePa, gases: [['N₂', rest], ['O₂', s.o2 / p], ['CO₂', s.co2 / p]].filter(g => g[1] > 1e-3) });
}
/// Their city round the planet (world/CityShell.h), of today too: from orbit it is lights at night long before it covers the land.
let lit = null; const lights = () => { const v = scene(), w = window.GenesisEpochs && GenesisEpochs.world, n = w && w.nation; if (!v || !v.shell) return; if (n && n.shell) { v.shell(w.id, n.shell, year); lit = w.id; } else if (lit) { v.shell(null); lit = null; } };
addEventListener('genesis:year', e => { year = e.detail.year; lights(); show(); }); addEventListener('genesis:nation', lights);

// ---- words ----
const WHY = { light: () => T('Тяжесть здесь слишком мала: атмосфера улетучилась бы. Жить можно только под крышей.'), heavy: () => T('Тяжесть здесь слишком велика для их тела. Селиться они сюда не станут.'), giant: () => T('Твёрдой земли здесь нет.'), suits: () => T('Здесь им и так хорошо, переделывать нечего.') };
const num = (x, d = 0) => T.num(x, d), over = (a, b, k) => a + (b - a) * k;
/// The mark on their own planet in a year: each step has that of its last years.
function mark(n, y) { const i = n.steps.reduce((k, s, j) => s.year <= y ? j : k, 0), a = i ? n.steps[i - 1].mark : null, b = n.steps[i].mark, from = n.steps[i].year, to = i + 1 < n.steps.length ? n.steps[i + 1].year : n.to, k = to > from ? clamp((y - from) / (to - from), 0, 1) : 1, o = {}; if (!b) return null; for (const q in b) o[q] = over(a ? a[q] : /^(woods|soil|kinds|ice)$/.test(q) ? 1 : 0, b[q], k); return o; }
function line(w, y) {
  const h = home(w); if (!h) return null; const n = h.nation;
  if (h === w) { const m = mark(n, y || 0); if (!m) return null; const l = []; if (m.woods < .985) l.push(T('лесов и трав меньше на {n} %', { n: num(100 * (1 - m.woods)) })); if (Math.abs(m.warmK) >= .1) l.push(T('теплее на {n} °C', { n: num(m.warmK, 1) })); if (m.seaM >= .3) l.push(T('море выше на {n} м', { n: num(m.seaM, 1) })); if (m.kinds < .97) l.push(T('диких видов осталось {n} %', { n: num(100 * m.kinds) }));
    return { title: '', text: l.length ? T('След на планете: {list}.', { list: l.join(', ') }) : T('Планета почти такая, какой была до них.'), more: T('Земля на одного жителя, износ почвы и забота о природе приняты нами, остальное посчитано. Где именно расчищена земля, показано условно, снег по временам года в другие годы не показан.') }; }
  if ((y || 0) < n.remakes) return { title: T('Сюда ещё никто не добрался'), text: T('Народ с планеты «{name}» сможет взяться за этот мир: {when}.', { name: h.title, when: T('Через {n} лет', { n: num(Math.round(n.remakes / 10) * 10) }) }) };
  const it = plan(w), p = it && it.plan; if (!p) return { title: T('Считаю, что здесь можно сделать…'), text: '' };
  if (!p.keys) { const k = p.why.find(q => WHY[q]); return { title: p.verdict === 'alive' ? T('Этот мир им подходит') : T('Переделать этот мир нельзя'), text: k ? WHY[k]() : '' }; }
  const s = p.at(y), up = p.goal.light, done = y >= p.end - 5, title = p.breath && y >= p.breath ? T('Здесь можно дышать') : s.green > .02 ? T('Приживаются растения с их родины') : s.melted > .02 && s.melted < .98 ? T('Лёд тает, вода заполняет низины') : s.share.mirrors < .98 ? up > 1 ? T('На орбите строят зеркала') : T('На орбите строят заслон от звезды') : done ? T('Работа не закончена') : T('Сюда везут газ и воду');
  const l = []; if (Math.abs(s.light - 1) > .02) l.push(s.light > 1 ? T('света в {n} раза больше', { n: num(s.light, 1) }) : T('света меньше на {n} %', { n: num(100 * (1 - s.light)) })); if (s.ocean * s.melted > .005) l.push(T('под водой {n} % поверхности', { n: num(100 * s.ocean * s.melted) })); if (s.green > .02) l.push(T('растения заняли {n} % пригодной земли', { n: num(100 * s.green) }));
  const own = s.native < .9 ? ' ' + T('Местной жизни кислород не подходит, она осталась в глубине.') : '';
  return { title, text: (l.length ? l.join(', ').replace(/^./, c => c.toUpperCase()) + '.' : '') + own, more: T('Климат каждого года посчитала модель. Принято нами: на этот мир уходит 8 % энергии народа, зеркал каждые 10 лет строят вдвое больше, растения занимают землю за века.') };
}
window.GenesisWorks = { home, line, plan, get year() { return year; } };
})();
