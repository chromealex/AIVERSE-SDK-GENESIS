// «Собрать свою систему»: the tab where one puts a system together. A star is chosen, planets and moons are hung round it, and all of it
// stands at once in the common scene, on true orbits. GENESIS answers for each world what its climate is, orbits.js whether the orbits hold.
// Everything here is computed, nothing is measured, and the panel says so.
//
//   const forge = await GenesisForge({box, before, scene, now, need, changed, stands, choose, calm, place, coded});      need(file): loads a script once
//   forge.worlds                    what stands on the wheel: the star, its planets and their moons, set 'mine'
//   forge.system()                  the same for the scene (view.system of docs/world-viewer.md)
//   forge.show(world), forge.hide() the tab is open and this world is chosen; the tab is closed
//   await forge.load(text)          a system out of a link; true: it is the one that stands here already
//   await forge.address(id, place)  the text after # that opens this world anywhere; place: of GenesisAddress.look, or null
//   forge.at(id, place)             the same at once, as the system was when it last came to rest; '' while there is none yet
//   await forge.ready(id, still)    the ground of the world is drawn and in the scene, or it will never have one; still() false: nobody waits any more
//   forge.speak()                   the words in another language
//
// box: the screen; before: the element the panels stand before; scene(): the 3D scene or null; now(): the chosen world; changed(id): the worlds are others, id is chosen;
// stands(): the scene has the system as it is now, with its new grounds;
// choose(id): somebody picked a world here; place(): where the camera stands, for a link; coded(): the link to the system is another. What a system is and how it is written down: system.js. What it obeys: orbits.js. The counting: model.js.
'use strict';
window.GenesisForge = async o => {
const O = GenesisOrbits, S = GenesisSystem, N = GenesisNature, I = GenesisInterior, A = GenesisAir, D = GenesisLava, J = GenesisTasks, W = GenesisUniverse, TAU = 2 * Math.PI, AU = O.AU, HERE = 'forge/', V = window.GENESIS_V || '';
const clamp = (x, a, b) => Math.max(a, Math.min(b, x)), esc = s => String(s ?? '').replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
const sig = (x, n = 2) => T.num(x, Math.max(0, n - 1 - Math.floor(Math.log10(Math.abs(x) || 1)))), el = (tag, cls, html = '') => { const e = document.createElement(tag); e.className = cls; e.innerHTML = html; return e; };
const STAR = 'my-star', KIND = { iron: 'Железная', rock: 'Каменная', water: 'Водная', gas: 'Газовая' }, STAGE = { animals: 'Условия допускают животных', plants: 'Условия допускают растения', microbial: 'Условия допускают микробов', subsurface: 'Микробы возможны под поверхностью', none: 'Условий для жизни нет' }, STAGES = Object.keys(STAGE).reverse();

// ---- the counting beside the page ----------------------------------------------------------------------------------------
function hand(onfuture) {
  const w = new Worker(HERE + 'model.js' + V), wait = new Map(); let n = 0;
  w.onmessage = ({ data: d }) => { if (d.future) { onfuture(d); return; } const p = wait.get(d.id); wait.delete(d.id); if (p) d.error ? p[1](new Error(d.error)) : p[0](d); };
  w.onerror = e => { console.warn('forge: ' + e.message); for (const [, no] of wait.values()) no(new Error(e.message)); wait.clear(); };
  return { ask: (m) => new Promise((ok, no) => { wait.set(++n, [ok, no]); w.postMessage({ ...m, id: n }); }), tell: m => w.postMessage(m), end: () => { w.terminate(); for (const [, no] of wait.values()) no(new Error('over')); wait.clear(); } };
}
let verdict = null; const thinker = hand(d => { verdict = d; judged(); stability(); }); let painter = null;
const answers = new Map(), grounds = new Map();      // by the request: the climate; by the request and the seed: the maps
const keep = (map, k, v, most) => { map.delete(k); map.set(k, v); while (map.size > most) { const [old, x] = map.entries().next().value; map.delete(old); if (x && x.files) for (const u of Object.values(x.files)) URL.revokeObjectURL(u); } };

// ---- the system itself, its past and its keeping -----------------------------------------------------------------------------
const STORE = 'genesis.system', SHELF = 'genesis.systems', read = k => { try { return JSON.parse(localStorage.getItem(k)); } catch (e) { return null; } };
let full = false; const write = (k, v) => { try { localStorage.setItem(k, JSON.stringify(v)); full = false; } catch (e) { full = true; } };
const localName = s => ({ ...s, name: T(s.name), planets: s.planets.map(p => ({ ...p, n: T(p.n), moons: p.moons && p.moons.map(m => ({ ...m, n: T(m.n) })) })) });
const proper = q => { q = S.clean(q); N.settle(q); return S.clean(q); };      // whatever comes from outside: within its limits, then as nature allows it
const start = k => k === 'random' ? S.random(Math.random, T.code === 'ru') : proper({ v: 1, ...localName(S.STARTS[k]), name: S.STARTS[k].name ? T(S.STARTS[k].name) : S.name(Math.random, T.code === 'ru') });
// The names of the ready systems speak the language of the page until somebody writes their own.
const given = new Map(), learn = () => { for (const q of [...Object.values(S.STARTS), ...J.LIST.map(t => ({ ...t.start, name: t.title }))]) for (const n of [q.name, ...q.planets.flatMap(p => [p.n, ...(p.moons || []).map(m => m.n)])]) if (n) given.set(T(n), n).set(n, n); }, own = n => given.has(n) ? T(given.get(n)) : n; learn();
const rename = q => { q.name = own(q.name); for (const p of q.planets) { p.n = own(p.n); for (const m of p.moons || []) m.n = own(m.n); } };
let sys, sid = null, dirty = false, past = [], ahead = [];
try { const k = read(STORE); sys = proper(k.sys); sid = k.sid || null; dirty = !!k.dirty; } catch (e) { sys = start('first'); }
const copy = q => JSON.parse(JSON.stringify(q)), body = id => { id = String(id || '').replace(/^my-/, ''); for (const p of sys.planets) { if (p.id === id) return { p }; const m = p.moons.find(m => m.id === id); if (m) return { p, m }; } return {}; };
const shelf = () => (read(SHELF) || []).filter(x => x && x.sys);
function shelve(quiet) {      // under its name into the list; the same one again takes its own place
  const l = shelf(), at = l.findIndex(x => x.sid === sid); if (at < 0) sid = Date.now().toString(36) + Math.floor(Math.random() * 1296).toString(36);
  const row = { sid, at: Date.now(), sys: copy(sys) }; if (at < 0) l.unshift(row); else { l.splice(at, 1); l.unshift(row); } write(SHELF, l); if (!full) dirty = false; store();
  if (!quiet) say(full ? T('Браузер не дал сохранить: не хватает места. Сохраните файл.') : T('Сохранено: {name}', { name: sys.name })); draw(); return !full;
}
const forget = () => { for (const m of [last, made, looked, paints]) m.clear(); refused = null; tries = rounds = 0; good = null; told = []; };      // numbers of another system went by the same ids
const store = () => write(STORE, { sid, dirty, sys });
// The system as a line for a link. It is packed beside the page, so the last one is kept for the address bar.
let coded = { key: '', text: '' }, coding = 0;
async function code(q = copy(sys)) { const key = JSON.stringify(S.pack(q)), me = ++coding; if (key === coded.key) return coded.text; const text = await S.encode(q); if (me === coding) coded = { key, text }; return text; }
const note = () => code().then(() => o.coded && o.coded()).catch(e => console.warn(e)), linked = (text, id, place) => 'mine=' + text + (id === STAR ? '' : '/' + (place ? GenesisAddress.write(id.slice(3), place) : id.slice(3)));
function replace(q, id = null) { if (dirty && sys.planets.length) shelve(true); leaveTask(); past.push(sys); ahead = []; sys = q; forget(); sid = id; dirty = false; epoch = date(); store(); settle(true); o.choose(STAR); panel(); }

// ---- short tasks (tasks.js): a goal over the same sliders, and the model says whether it is reached. Which ones somebody has solved stays in the browser -----
const JOBS = 'genesis.tasks'; let jobs = (q => ({ done: q && q.done && typeof q.done === 'object' ? q.done : {}, now: q && J.LIST.some(t => t.id === q.now) ? q.now : null }))(read(JOBS)), answer = null, judging = false;
const task = () => J.LIST.find(t => t.id === jobs.now), firstOf = t => proper({ v: 1, ...localName({ ...t.start, name: t.title }) }), leaveTask = () => { jobs.now = null; answer = null; judging = false; write(JOBS, jobs); };
/// What somebody was building goes to «Мои системы» first; without room for it there the task does not begin.
function begin(id) {
  const t = J.LIST.find(t => t.id === id); if (!t) return; if (dirty && sys.planets.length && !shelve(true)) { say(T('Браузер не дал сохранить: не хватает места. Сохраните файл.')); return; }
  mode = 'build'; replace(firstOf(t)); past = []; jobs.now = id; write(JOBS, jobs); judging = true; sheet.hidden = true; refresh(); o.choose('my-' + t.open); panel();
}
async function weigh(me) {
  const t = task(); if (!t || film || gesture) return; judging = true; taskCard(); const over = () => me !== turn || task() !== t, w = o.now(); let a = null;
  const ask = async q => { const k = JSON.stringify(q); if (!answers.has(k)) keep(answers, k, (await thinker.ask({ ask: q })).reply, 400); return answers.get(k); };
  try { a = await J.judge(t.id, { system: copy(sys), begun: firstOf(t), chosen: w ? w.id.replace(/^my-/, '') : null, ask, over }); } catch (e) { console.warn('forge: ' + e.message); } if (over()) return;
  judging = false; if (a) answer = a; if (a && a.done && !jobs.done[t.id]) { jobs.done[t.id] = Date.now(); write(JOBS, jobs); } taskCard();
}

// ---- time: the orbits run while the whole system is looked at ---------------------------------------------------------------------
// The view itself stands: the camera hangs on the star, so the star does not turn (`turns` in system()), and the plane of the orbits is the same whatever the name.
const real = () => Date.now() / 864e5 + 2440587.5; let day = real(), epoch = day, held = false; const date = () => day;
const pace = () => { const l = sys.planets.map(p => S.days(sys, p)).sort((a, b) => a - b); return l.length ? Math.min(l[l.length >> 1] / 40, l[0] / 8) : 0; };
const rebase = () => { S.advance(sys, day - epoch); epoch = day; };

// ---- what follows from the numbers -------------------------------------------------------------------------------------------
const solid = r => r && r.verdict.surface !== 'envelope', value = (r, k) => r && r.derived[k] ? r.derived[k].value : null, request = (p, m) => S.climate(sys, p, m), climate = (p, m) => answers.get(JSON.stringify(request(p, m))), mapKey = (p, m) => JSON.stringify([request(p, m), S.posed(m || p)]) + (m || p).seed;
const last = new Map(), known = (p, m) => { const id = (m || p).id, r = climate(p, m); if (r) last.set(id, r); return r || last.get(id); };      // while the answer is on its way the last one stands
// The climate of just this world for the laws (nature.js, air.js), never that of the world it was a moment ago.
const dry = r => { const v = k => (value(r, k) || 0) / 1e6, m = { co2: v('carbonDioxidePpm'), o2: (value(r, 'oxygenPermille') || 0) / 1e3, ch4: v('methanePpm') }; return { ...m, ar: Math.min(.0093, 1 - m.co2 - m.o2 - m.ch4), n2: Math.max(0, .9907 - m.co2 - m.o2 - m.ch4) }; };
const facts = (p, m, stale) => { const r = stale ? known(p, m) : climate(p, m); return solid(r) ? { k: value(r, 'surfaceK'), teq: value(r, 'equilibriumK'), sea: !!r.verdict.liquidWater, held: value(r, 'volatilesHeldPermille'), mix: N.posed(m || p) ? null : dry(r) } : null; };
const tarOf = w => { const h = A.haze(w.mix); return h > .05 && w.pa > 3e4 ? h : 0; };      // haze of tar, orange as on Titan (Tomasko et al. 2008)
const airOf = (p, m) => { const f = facts(p, m, true); if (!f || !((m || p).air > 0)) return null; const w = N.world(sys, p, m, () => f), r = known(p, m); w.pa = value(r, 'pressurePa') ?? w.pa; return { ...w, rain: A.rain(w) }; };
// What the body can hold of water and atmosphere (volatilesHeldPermille and waterHeldOceans of the model; a moon smaller than the model takes goes by its own mass).
const weight = (p, m) => m ? O.moonMass(m.r, m.rho) : p.m, holds = (p, m) => { const r = known(p, m), b = m || p, v = k => { const x = value(r, k); return x == null ? Infinity : x; }, w = v('waterHeldOceans'), one = A.pressure(weight(p, m) / 1e3, weight(p, m), m ? m.r / O.RE : p.r); return { water: w >= 1000 ? Infinity : w * (m ? S.shrunk(m) : 1), air: Math.min(v('volatilesHeldPermille') * (N.posed(b) ? 2 : 1), N.MOST_PA / one, N.posed(b) ? 2e5 : 1e5) }; };
/// Why there is less water or atmosphere than asked for, or why the water is no sea, and what to change.
function why(p, m) {
  const r = known(p, m), b = m || p, h = holds(p, m), l = [], c = r && r.verdict.climate, hot = value(r, 'fluxEarth') > 1.6, light = value(r, 'escapeKmS') < 4.5, more = T('Увеличьте размер или ядро'), away = T('Отодвиньте от звезды'); if (!solid(r)) return l;
  if (!h.air) l.push(light ? T('Тяжесть слишком слабая, атмосфера улетит.') + ' ' + more : T('Звезда сдувает атмосферу.') + ' ' + away); else if (b.air >= h.air * .97 && value(r, 'pressurePa') < 1.9e7) l.push(T('Больше атмосферы тело не удержит.') + ' ' + (light ? more : away));
  if (!h.water) l.push(T('Воды не останется, она испарится и улетит.') + ' ' + (hot && !light ? away : more)); else if (b.water >= h.water * .97) l.push(T('Больше воды тело не удержит.') + ' ' + more);
  if (Math.min(b.water, h.water) > 0) { if (c === 'runaway' || value(r, 'surfaceK') > 373) l.push(T('Слишком жарко, вся вода здесь пар.') + ' ' + away); else if (value(r, 'equilibriumK') < 200 || c === 'frozen') l.push(T('Здесь так холодно, что вода лежит льдом.') + ' ' + T('Придвиньте планету ближе к звезде или сделайте атмосферу плотнее')); else if (c === 'airless') l.push(T('Без атмосферы моря не будет.') + (h.air ? ' ' + T('Добавьте атмосферы') : '')); }
  return l;
}
const plainly = t => { const l = t.replace(/([.。]) /g, '$1\n').split('\n').map(x => x.replace(/\.$/, '')); return l.filter((x, i) => l.lastIndexOf(x) === i).join('. ').replace(/。\. /g, '。'); };      // one advice for two reasons is given once, after both
let faults = [], zone = null;
const fault = (i, k) => faults.find(f => f.at === i && f.moon === k && (k !== undefined ? /ring|lost/ : /burnt/).test(f.what));
const CLEAR = 3e4;      // Pa: the air over molten rock is drawn no thicker, or nobody would see it; the panel says so
// Molten rock: of what it comes and where it lies (lava.js).
const depths = (p, m) => D.of(sys, p, m, known(p, m));
const starId = () => JSON.stringify(sys.star); let zoneOf = '', zoneLight = 1;
const waters = () => { const s = O.star(sys.star), k = Math.sqrt(s.light); return zone ? zone.map(v => v * k / zoneLight) : [.75 * k, .95 * k, 1.67 * k, 1.77 * k]; };

const paints = new Map(), looked = new Map();
// A planet without a ground in the words of world/gas.js: the scene and the picture in the list are painted from the same map.
function cloudy(q, p, r) { const locked = !!value(r, 'locked'); return { massEarth: p.m, gravityG: p.m / p.r ** 2, fluxEarth: O.star(q.star).light / p.a ** 2, teqK: value(r, 'equilibriumK'), locked, hours: locked ? S.days(q, p) * 24 : p.day || 10, seed: p.seed }; }
function look(p, m) {      // the picture on the wheel and the colour from afar, from the model's numbers
  const r = known(p, m), b = m || p, own = m ? { mass: O.moonMass(m.r, m.rho), radius: m.r / O.RE } : { mass: p.m, radius: p.r }, gas = !m && O.made(p.m, p.r) === 'gas';
  const g = made.get(b.id), soil = g && g.key === mapKey(p, m) && g.info.sea === 'none' && g.info.ground, bed = soil && soil.soil ? { soil: soil.soil, rock: soil.rock, sand: soil.sand.map(x => x * 1.3) } : null;      // dry ground is all one sees: the ball has the colour the model drew
  const lava = depths(p, m), rivers = lava.melt === 'rivers' ? { soil: [.07, .062, .058], rock: [.045, .04, .038], sand: [.10, .055, .035] } : null;      // black glass with threads of melt, as Melt.h paints it
  const q = { id: 'my-' + b.id + b.seed, radius: own.radius, surface: r ? r.verdict.surface : gas ? 'envelope' : 'rocky', climate: r && r.verdict.climate, ground: r && value(r, 'surfaceK'), teq: r && value(r, 'equilibriumK'), warm: r && value(r, 'warmestK'), night: null, pa: value(r, 'pressurePa'), ocean: value(r, 'oceanPermille'), stage: r ? STAGES.indexOf(r.verdict.stage) : 0, teff: O.star(sys.star).kelvin, locked: !!value(r, 'locked'), melt: !!value(r, 'magmaOcean') || !!lava.melt, ...((rivers || b.rock || bed) && { tone: rivers ? rivers : b.rock ? S.ROCKS[b.rock] : bed }), ...(b.craters != null && { craters: b.craters }), ...(b.cloud != null && { cloud: b.cloud }) };
  const veil = r && solid(r) && r.verdict.liquidWater ? b.cloud ?? (q.locked ? .6 : .49) : 0;      // white clouds over a dark sea: the camera of the scene sets its exposure by this colour
  const air = airOf(p, m), hazy = air && tarOf(air), airy = !m && r && !solid(r) && window.GenesisGas, key = JSON.stringify(q) + !!p.ring + (airy ? p.m : '') + hazy; if (looked.get(b.id) !== key || !paints.has(b.id)) { const v = GenesisView.look(q), c = airy ? GenesisGas.face({ id: q.id.slice(0, q.id.length - String(b.seed).length), radiusEarth: p.r, gas: cloudy(sys, p, r) }, O.star(sys.star), 192, .9) : document.createElement('canvas'); if (!airy) { c.width = c.height = 192; GenesisView.paint(c, v, { fill: .9 }); const wash = (how, tint) => { const g = c.getContext('2d'); g.globalCompositeOperation = how; g.fillStyle = tint; g.beginPath(); g.arc(96, 96, 86, 0, 7); g.fill(); }, thick = bed && !b.rock ? clamp(q.pa / 1e5, 0, 1) : 0; if (hazy) wash('multiply', '#dd9a55'); else if (thick > .05 && !request(p, m).acidClouds) wash('color-dodge', `rgb(${[75, 85, 97].map(x => Math.round(x * thick))})`);      // clear thick air lies blue over dark ground, the night side stays dark
    } looked.set(b.id, key); paints.set(b.id, { url: c.toDataURL('image/webp', .9), colour: request(p, m).acidClouds ? [.72, .66, .5] : hazy ? [.3, .19, .07] : (v.kind ? v.land[0] > .5 ? v.c3 : v.c1 : v.c2).map((x, i) => clamp(x * .7 + ([.36, .46, .6][i] - x * .7) * veil, .01, .9)) }); }
  return paints.get(b.id);
}
let sunFace = {}; function sunPicture(k) { if (sunFace.k !== k) { const c = document.createElement('canvas'); c.width = c.height = 192; GenesisStar.paint(c.getContext('2d'), 96, 96, 82, k, .25); sunFace = { k, url: c.toDataURL('image/webp', .9) }; } return sunFace.url; }

const SIGN = { n2: 'N₂', co2: 'CO₂', o2: 'O₂', h2o: 'H₂O', ch4: 'CH₄', nh3: 'NH₃', so2: 'SO₂', h2: 'H₂', he: 'He', ar: 'Ar' };
// ---- its past and its future (past.js) -------------------------------------------------------------------------------------------
// One planet at a time has a history: another one, or other numbers of the same, end the work on the last.
let tale = null; const endTale = () => { if (!tale) return; const t = tale; tale = null; for (const h of t.hands) h.end(); t.done.then(s => s && s.made.stop(), () => {}); };
const talked = b => { const { p, m } = body(b), g = p && made.get((m || p).id); return g && !g.failed && g.key === mapKey(p, m) && solid(climate(p, m)) ? { p, m, g } : null; };
function history(id) {
  const it = talked(id); if (!it) return null; const { p, m, g } = it, b = m || p; if (tale && tale.key === g.key && tale.id === id) return tale.done; endTale();
  const few = (navigator.hardwareConcurrency || 4) < 6, hands = Array.from({ length: few ? 1 : 2 }, () => hand(() => {})), size = m ? { radiusKm: m.r, gravityG: O.moonMass(m.r, m.rho) / (m.r / O.RE) ** 2 } : null, own = tale = { key: g.key, id, hands }; let n = 0;
  const work = async () => {
    await Promise.all([o.need('atlas/time.js'), o.need('forge/past.js')]); const height = await (await fetch(g.files['height.bin'])).arrayBuffer(), high = await GenesisTime.heights(new Blob([height]));
    return GenesisPast({ id, key: (++tales).toString(36), request: request(p, m), info: g.info, files: g.files, high, seed: b.seed, radiusKm: m ? m.r : p.r * O.RE, gravityG: g.info.gravityG, hands: hands.length, ask: async q => (await hands[n++ % hands.length].ask({ ask: q })).reply,
      plates: async drift => (await Promise.all(hands.map(h => h.ask({ height, width: high.w, seed: b.seed, drift }))))[0].drift, paint: ({ t, level, request }) => hands[n++ % hands.length].ask({ paint: { t, level }, ground: request, size, globe: S.posed(b), seed: b.seed }) });
  };
  own.done = work().catch(e => { if (tale === own) { console.warn('forge: ' + e.message); endTale(); } return null; }); return own.done;
}
let tales = 0;
/// The numbers of the world whose history is told have changed: the slider goes back to today and starts anew.
const past_ = id => dispatchEvent(new CustomEvent('genesis:past', { detail: { world: world(id) } })), retell = () => { if (!tale) return; const it = talked(tale.id); if (it && it.g.key === tale.key) return; const id = tale.id; endTale(); past_(id); };
const today = () => { const E = window.GenesisEpochs; if (E && E.year != null && E.world && E.world.set === 'mine') E.setYear(null); if (E && E.t != null && E.world && E.world.set === 'mine') E.set(null); };

const kept = new Map(); const world = id => kept.get(id) || kept.set(id, { id, set: 'mine' }).get(id);
function worlds() {
  const s = O.star(sys.star), k = Math.round(s.kelvin), cls = GenesisStar.klass(k, s.radius, sys.star.k ? undefined : s.kind), light = { starK: k, starL: s.light, starM: s.mass }, calc = T('расчёт'), out = [];
  out.push(Object.assign(world(STAR), light, { title: sys.name, sub: '', line: T('Ваша система'), kind: 'star', order: -1, parent: null, kids: [], system: () => system(), thumb: sunPicture(k), cls, type: T(cls.name), badge: cls.letter, radiusKm: s.radius * O.SUN, meanC: k - 273, moons: sys.planets.length, span: Math.max(.02, ...sys.planets.map(p => p.a * (1 + p.e))), gravity: 28 * s.mass / s.radius ** 2, calculated: true, notes: { heat: calc, size: calc, mass: T('Вы выбрали'), light: calc } }));
  const about = (p, m, i, j) => {
    const r = known(p, m), b = m || p, bad = fault(i, j), ground = solid(r), t = r && value(r, ground ? 'surfaceK' : 'equilibriumK'), pa = ground ? value(r, 'pressurePa') : null, air = pa > 1 && airOf(p, m), warm = r && ground ? value(r, 'warmestK') : null;
    return Object.assign(world('my-' + b.id), light, { title: b.n || T(m ? 'Спутник' : 'Планета') + ' ' + ((m ? j : i) + 1), kind: m ? 'moon' : 'planet', parent: m ? 'my-' + p.id : null, order: p.a, flies: true, calculated: true, past: ground ? () => history('my-' + b.id) : null, face: (made.get(b.id) || { files: {} }).files['color.jpg'] || null, thumb: look(p, m).url, cls: null, kids: null,
      line: bad ? T({ burnt: 'Звезда сожгла её', ring: 'Планета разорвала его, осталось кольцо', lost: 'Улетит от планеты' }[bad.what]) : r ? ground ? T(STAGE[r.verdict.stage]) : T('Газовая планета, твёрдой земли нет') : T('Считаю климат…'), radiusKm: m ? m.r : p.r * O.RE, gravity: r ? value(r, 'gravityG') : m ? O.moonMass(m.r, m.rho) / (m.r / O.RE) ** 2 : p.m / p.r ** 2,
      meanC: t == null ? null : Math.round(t - 273.15), minC: null, maxC: warm ? Math.round(warm - 273.15) : null, pressurePa: pa, gassy: !!r && !ground, gases: air ? Object.entries(SIGN).map(([g, n]) => [n, air.mix[g] || 0]).filter(g => g[1] > 1e-6).sort((x, y) => y[1] - x[1]) : [], ...(air && { precipitation: air.rain.precipitation }), au: p.a, periodDays: m ? S.moonDays(p, m) : S.days(sys, p), orbitKm: m ? m.a : null, dayHours: m ? S.moonDays(p, m) * 24 : value(r, 'dayHours'), locked: m ? false : !!value(r, 'locked'), ecc: m ? m.e || 0 : p.e, M0: p.f, moons: m ? undefined : p.moons.length || undefined, notes: { heat: T('расчёт GENESIS') },
      sub: bad ? T(bad.what === 'burnt' ? 'сгорела' : bad.what === 'ring' ? 'стал кольцом' : 'улетит') : r && t != null ? T.num(Math.round(t - 273.15)) + ' °C' : '', mild: !bad && ground });
  };
  sys.planets.forEach((p, i) => { out.push(about(p, null, i)); p.moons.forEach((m, j) => out.push(about(p, m, i, j))); });
  return out;
}

// ---- for the scene ------------------------------------------------------------------------------------------------------------
const rings = new Map();
function ring(p, seed, torn) {      // light let through each distance: bands and gaps drawn from the seed, warm ice or grey stone
  const wide = torn ? 1 : p.ringw ?? 1, much = torn ? 1 : p.ringd ?? 1, inner = torn ? 1.15 : 1.3, outer = inner + (Math.max(.3, O.roche(p) / (p.r * O.RE) * (torn ? 1 : .95) - inner)) * wide, key = [p.id, seed, torn ? 1 : 0, wide, much].join(); let q = rings.get(key);
  if (!q) {
    const W = 2048, d = new Uint8Array(W * 4), rnd = i => { const x = Math.sin(i * 127.1 + seed * 311.7) * 43758.5453; return x - Math.floor(x); }, wave = (x, f) => { const i = Math.floor(x * f), t = x * f - i, u = t * t * (3 - 2 * t); return rnd(i + f * 13) * (1 - u) + rnd(i + 1 + f * 13) * u; };
    for (let i = 0; i < W; i++) { const x = i / W, thick = clamp((.55 * wave(x, 9) + .3 * wave(x, 47) + .25 * wave(x, 211) - (torn ? .1 : .28)) * 1.9 * much, 0, 1) * Math.min(1, x * 14, (1 - x) * 14), gap = Math.abs(x - .62 - .1 * rnd(3)) < .016 ? .06 : 1, tone = .75 + .25 * wave(x, 31), c = torn ? [150, 138, 126] : [214, 196, 170];
      c.forEach((v, k) => { d[i * 4 + k] = v * tone; }); d[i * 4 + 3] = 255 * (1 - .93 * thick * gap); }
    q = { width: W, height: 1, data: d }; rings.set(key, q);
  }
  return { inner, outer, picture: q, key };
}
function system(q = sys, still = true) {
  const at = W.of(q.place), s = O.star(q.star), alive = (i, k) => !still || !fault(i, k), of = (p, m) => still ? known(p, m) : null;
  const globe = (p, m) => { const b = m || p, g = still && made.get(b.id); if (!g) return {}; const info = m || Math.abs(g.info.radiusKm / (p.r * O.RE) - 1) > .01 ? { ...g.info, radiusKm: m ? m.r : p.r * O.RE } : { ...g.info }, air = airOf(p, m); info.precipitation = air ? air.rain.precipitation : null; const tar = air ? tarOf(air) : 0; if (tar && info.air) info.air = { ...info.air, miePermille: Math.round(info.air.miePermille + 9e4 * tar), mieHeightM: Math.round(info.air.rayleighHeightM * .8), mieTint: [1000, 620, 250] };      // what falls there, for the weather of the scene
    const d = depths(p, m); if (d.heat) info.heatMw = d.heat;      // volcanoes awake by it (examples/planet/Heat.h), and what is molten (Melt.h)
    if (d.melt && info.sea === 'none') { Object.assign(info, { vistas: 'melt,cone', craters: 0, plants: { canopy: null, ground: null, aquatic: null } }); if (d.sea !== null) info.meltSea = d.sea; const pa = value(known(p, m), 'pressurePa') || 0, a = info.air; if (a && pa > 2e4) { info.air = { ...a, miePermille: 2500, mieTint: [1000, 640, 400] }; if (pa > CLEAR) { for (const k of ['densityPermille', 'rayleighPermille', 'columnPermille', 'hazeMicroPerM']) info.air[k] = Math.round(a[k] * CLEAR / pa); Object.assign(info.air, { direct: [900, 800, 475], ground: [904, 801, 621] }); info.overcast = false; } } }      // ash hangs over it where there is air to carry it
    return { globe: { info, files: g.files, posed: S.posed(b) }, key: [g.key, info.heatMw, info.meltSea, info.vistas].join('|'), ...(info.stage === 'animals' && !info.vistas ? { animals: true, numbers: info } : {}) }; };      // animals: the scene makes them from the numbers of the ground
  return { star: { id: STAR, name: q.name, radiusSun: s.radius, massSun: s.mass, kelvin: Math.round(s.kelvin), turns: 0 }, turn: .25, ra: at.ra, dec: at.dec, pc: at.pc, crowd: at.crowd, among: !!at.among, drawn: true, jd: epoch, zone: waters(),
    planets: q.planets.flatMap((p, i) => {
      if (!alive(i)) return []; const r = of(p), locked = !!value(r, 'locked'), torn = still && p.moons.find((m, k) => (fault(i, k) || {}).what === 'ring'), day = value(r, 'dayHours') || p.day || 24;
      return [{ id: 'my-' + p.id, name: p.n, au: p.a, e: p.e, days: O.period(p.a, s.mass), phase: p.f, apsis: p.w, ...(p.tip && { lean: p.tip, node: O.node(p) }), tiltDeg: locked ? 0 : p.tilt, dayHours: locked ? 0 : day, radiusEarth: p.r, color: (paints.get(p.id) || {}).colour,
        ...(r && !solid(r) ? { gas: cloudy(q, p, r) } : globe(p)),
        ...(torn ? { rings: ring(p, torn.seed, true) } : p.ring ? { rings: ring(p, p.seed) } : {}),
        moons: p.moons.flatMap((m, k) => alive(i, k) ? [{ id: 'my-' + m.id, name: m.n, radiusKm: m.r, km: m.a, days: S.moonDays(p, m), e: m.e || 0, phase: m.f, apsis: m.w || 0, ...(m.tip && { lean: m.tip, node: O.node(m) }), color: (paints.get(m.id) || {}).colour, ...globe(p, m) }] : []) }];
    }) };
}
let quickAt = 0, wanted = 0, later = 0, sent = null; const view = () => { const s = o.scene(); return s && s.view; };
const there = () => { const v = view(); return v && v.others && v.others[STAR]; };
// A world that stands at another age (epochs.js) is not put in anew under the camera: the scene hears of the changes when it is today again.
function send(quick, q = sys) { const v = view(); if (!open || !there() || !v.system) return;
  if (v.aged) { clearTimeout(later); later = setTimeout(() => send(quick), 700); return; } if (!quick) return sent = v.system(system(q)).then(() => o.stands && o.stands()).catch(e => console.warn(e)); wanted = q; const t = performance.now(); if (t - quickAt < 50) return; quickAt = t; v.system(system(q, false), true).catch(e => console.warn(e)); }

// ---- after each change ------------------------------------------------------------------------------------------------------------
let settling = 0, turn = 0, open = false, busy = 0; const made = new Map();
function settle(now) { clearTimeout(settling); settling = setTimeout(settled, now ? 0 : 350); }
async function settled() {
  const me = ++turn; faults = O.check(sys); store(); verdict = null; thinker.tell({ future: { star: sys.star, planets: sys.planets.filter((p, i) => !fault(i)) }, orbits: 1e5 });
  refresh(); const jobs = [];
  if (!sys.planets.length) jobs.push([{ ...sys.planets[0], id: '-', m: 1, r: 1, a: 1, e: 0, water: 1, air: 1000, tilt: 0 }]); sys.planets.forEach((p, i) => { jobs.push([p]); p.moons.forEach(m => jobs.push([p, m])); });
  const sel = o.now() && o.now().id, order = jobs.sort((a, b) => ('my-' + (b[1] || b[0]).id === sel) - ('my-' + (a[1] || a[0]).id === sel)); let fresh = false;
  for (const [p, m] of order) {
    const q = request(p, m), k = JSON.stringify(q); if (answers.has(k)) { near(answers.get(k)); continue; }
    try { const { reply } = await thinker.ask({ ask: q }); keep(answers, k, reply, 400); near(reply); fresh = true; } catch (e) { console.warn('forge: ' + e.message); } if (me !== turn) return; if ('my-' + (m || p).id === sel) refresh();
  }
  // The answers of the climate say what else cannot be there: a gas that freezes, more air than the star leaves.
  if (!film && !gesture) { const was = JSON.stringify(sys); told.push(...N.settle(sys, { last: touched, known: facts })); if (JSON.stringify(sys) !== was && ++rounds < 7) return settled(); rounds = 0; tell(); if (mode === 'build' && told.length) panel(); }
  refresh(); retell(); send(false); paintGrounds(); weigh(me); if (!film) note();
}
// ---- no world that could not be ------------------------------------------------------------------------------------------------------
// nature.js moves what cannot be to the nearest thing that can; here it is said why, in one line. Orbits that break up in the long count get more room, until they hold.
let told = [], touched = {}, rounds = 0, tries = 0, good = null, refused = null; const WHY = {
  old: 'звезда такой массы столько не живёт', 'gas-mass': 'газовая планета весит от 2 до 4000 масс Земли', 'gas-size': 'при такой массе газовая планета других размеров не бывает', bare: 'ближе звезда сдула бы с неё весь газ', core: 'больше железа не бывает: камень с планеты не снимает целиком даже самый сильный удар',
  ice: 'льда и воды бывает не больше половины массы', heavy: 'тело тяжелее десяти Земель притянуло бы газ и само стало газовой планетой', small: 'тело легче сотой доли Земли уже не планета', 'far-lock': 'так далеко от звезды она не успела бы остановиться', 'near-lock': 'так близко к звезде она давно повёрнута к ней одной стороной', fast: 'быстрее нельзя, вращение разорвало бы планету',
  'ring-hot': 'так близко к звезде кольца испарились бы', burnt: 'ближе звезда сожгла бы её', crowd: 'здесь ей мешает соседняя планета, это ближайшая орбита, где обе уцелеют', 'no-room': 'для неё не осталось устойчивой орбиты', 'moon-big': 'такой большой спутник у этой планеты не появится', 'moon-near': 'ближе планета разорвала бы спутник', 'moon-far': 'дальше звезда увела бы спутник', 'moon-e': 'на более вытянутой орбите спутник не удержится', moons: 'здесь ему мешает соседний спутник', 'no-moon': 'спутнику рядом с ней не удержаться',
  'rock-rust': 'ржавчине нужны вода или атмосфера', 'rock-sulphur': 'серу приносят живые вулканы', 'rock-white': 'белая земля это лёд или соль высохшего моря', 'gas-light': 'водород и гелий слишком лёгкие и отсюда улетают', 'gas-flies': 'этот газ отсюда улетает: тяжесть слабая, а вверху слишком жарко', 'gas-frost': 'лишний углекислый газ здесь замерзает и выпадает снегом', 'gas-burns': 'рядом с кислородом метан сгорает', 'gas-liquid': 'лишний газ здесь становится жидкостью или льдом', 'gas-bang': 'водород с кислородом взрываются', 'gas-fire': 'при таком кислороде горит даже мокрый лес', 'gas-solves': 'этот газ растворяется в море', 'gas-light-breaks': 'аммиак распадается на свету, если вокруг мало водорода', 'gas-dust': 'больше сернистого газа не бывает: он оседает пылью и кислотой', 'gas-rocks': 'аргон приходит только из камня, его много не бывает', 'gas-most': 'больше этого газа здесь не бывает',
  'air-heavy': 'под атмосферой тяжелее двухсот земных модель уже не считает', 'air-held': 'больше атмосферы тело не удержит', 'air-frost': 'здесь так холодно, что сама атмосфера замерзает и ложится инеем' };
function tell() { if (!told.length) return; const n = told.find(n => n.id === touched.id) || told[0], more = told.length - 1, { p, m } = body(n.id), b = m || p; say((n.name || b && b.n ? (n.name || b.n) + ': ' : '') + T(WHY[n.why] || WHY['gas-most']) + (more ? ' · ' + T('и ещё поправок: {n}', { n: more }) : '')); told = []; }
function judged() {
  const v = verdict; if (film || gesture || !v) return; if (v.fate !== 'breaks' && !(v.done && v.events.length)) { if (v.done) { good = copy(sys); tries = 0; } return; }      // two that only met came close enough to throw each other about later
  const e = v.events.find(e => e.what !== 'meet') || v.events[0], alive = sys.planets.filter((p, i) => !fault(i)); if (!refused) refused = { sys: copy(sys), verdict: v }; const was = JSON.stringify(sys);
  rebase(); if (++tries < 7) N.settle(sys, { last: touched, known: facts, tight: [e.at, e.with].filter(i => alive[i]).map(i => alive[i].id), room: 8 + 3 * tries }); if (tries >= 7 || JSON.stringify(sys) === was) { if (tries < 7) return judged(); if (!good) return; sys = copy(good); tries = 0; }
  settle(true); refresh();
}
const near = r => { if (zoneOf === starId() || !r.zone) return; const z = r.zone; zone = [z.optimistic.innerAU, z.conservative.innerAU, z.conservative.outerAU, z.optimistic.outerAU]; zoneLight = Math.sqrt(O.star(sys.star).light); zoneOf = starId(); };
let pressed = false, late = false; for (const n of ['pointerup', 'pointercancel']) addEventListener(n, () => { if (!pressed) return; pressed = false; setTimeout(() => { if (late && !pressed) { late = false; refresh(); } }); }, true);      // a button replaced under a finger never gets its click
let list = []; function refresh() { list = worlds(); o.changed(list); draw(); if (open && mode === 'build' && !gesture && !film && side.querySelector('.forge-group') && !/text/.test((document.activeElement || {}).type)) { if (pressed) late = true; else panel(); } else if (open) values(); }      // what the groups say follows the answers
// Somebody pressed «Подлететь» before the ground was drawn: the camera goes when it is.
let wish = null; const awaited = id => { const { p, m } = body(id); if (!p || made.has((m || p).id)) return false; const r = climate(p, m); return !r || !!m || solid(r) && !(grounds.get(mapKey(p, m)) || {}).failed; };
async function ready(id, still) {
  for (let told = false; still(); await new Promise(ok => setTimeout(ok, 120))) {
    const { p, m } = body(id); if (!p) return; const i = sys.planets.indexOf(p), r = climate(p, m), g = made.get((m || p).id); if (fault(i) || m && fault(i, p.moons.indexOf(m)) || r && !solid(r) && !m || (grounds.get(mapKey(p, m)) || {}).failed) return;
    if (r && g && g.key === mapKey(p, m)) { await sent; return; } if (!told) { told = true; say(T('Рисую поверхность…')); }
  }
}
// The ground of the chosen world first, then of the others: nobody waits for it when they fly there.
async function paintGrounds() {
  if (busy || !open) return; const all = sys.planets.flatMap((p, i) => fault(i) ? [] : [[p, null], ...p.moons.flatMap((m, k) => fault(i, k) ? [] : [[p, m]])]), sel = o.now() && o.now().id, at = all.findIndex(([p, m]) => 'my-' + (m || p).id === sel); if (at > 0) all.unshift(...all.splice(at, 1));
  for (const [p, m] of all) {
    const b = m || p, r = climate(p, m); if (!r || !solid(r) && !m) { if (r) made.delete(b.id); continue; } const q = request(p, m), key = mapKey(p, m), globe = S.posed(b); if ((made.get(b.id) || {}).key === key) continue;
    let g = grounds.get(key);
    if (!g) {
      busy = b.id; draw(); painter = painter || hand(() => {}); const wide = m || p.r < .5 ? 512 : 1024;
      try { const { info, spot, files } = await painter.ask({ ground: q, size: m ? { radiusKm: m.r, gravityG: O.moonMass(m.r, m.rho) / (m.r / O.RE) ** 2 } : null, globe, seed: b.seed, width: wide }); g = { key, info, spot, files: Object.fromEntries(Object.entries(files).map(([n, d]) => [n === 'face.jpg' ? 'color.jpg' : n, URL.createObjectURL(new Blob([d], { type: /jpg$/.test(n) ? 'image/jpeg' : 'application/octet-stream' }))])) }; keep(grounds, key, g, 40); }
      catch (e) { console.warn('forge: ' + e.message); busy = 0; draw(); grounds.set(key, g = { key, failed: true }); }
      busy = 0;
    }
    if (g.failed) continue; if (mapKey(p, m) === key) { made.set(b.id, g); const put = send(false); refresh(); values(); retell(); if ('my-' + b.id === sel) past_(sel); if (hungry && hungry[0] === 'my-' + b.id) { const f = hungry[1]; Promise.resolve(put).then(() => { const now = o.now(); if (hungry && now && now.id === hungry[0]) meet(f); else hungry = null; }); } if (wish === 'my-' + b.id) Promise.resolve(put).then(() => { const now = o.now(); if (now && now.id === wish) ACTS.fly(); else wish = null; }); }      // after the new ground is in the scene: a body put in anew stops the camera
    draw(); setTimeout(paintGrounds, 30); return;
  }
}
/// Every change goes through here. quick: a hand still holds the slider.
// While a slider is held every step starts from what was there when it was taken: neighbours that had to give way come back when it goes back.
let gesture = false, base = null, pool = null;
const give = (o, q) => { const f = o.f; for (const k in o) if (k !== 'moons') delete o[k]; for (const k in q) if (k !== 'moons') o[k] = q[k]; if (f !== undefined) o.f = f; return o; };
function again() { give(sys.star, base.star); sys.planets = base.planets.map(q => { const p = give(pool.get(q.id), q); p.moons = q.moons.map(m => give(pool.get(m.id), m)); return p; }); }
function edit(change, quick, field) {
  today(); rebase(); if (!gesture) { past.push(copy(sys)); if (past.length > 80) past.shift(); ahead = []; base = copy(sys); pool = new Map(sys.planets.flatMap(p => [[p.id, p], ...p.moons.map(m => [m.id, m])])); refused = null; tries = rounds = 0; } else again();
  const w = o.now(); touched = { id: drag ? drag.p : w ? w.id.replace(/^my-/, '') : '', field }; gesture = !!quick; change(); told = N.settle(sys, { last: touched, known: quick ? null : facts }); dirty = true; judging = !!task(); faults = O.check(sys); if (quick) { send(true); values(); draw(); clearTimeout(settling); settling = setTimeout(settled, 700); } else { tell(); settle(); }
}
const tidy = () => { sys = S.clean(sys); };
// What it is made of is the cause, its mass follows. Another size or core: ice keeps its share of the mass, the atmosphere stays as much as it was.
const body3 = (p, m) => { const b = m || p, k = m ? O.RE : 1; return { b, r: b.r / k, k }; }, iceOf = (p, m) => I.shares(weight(p, m), (m || p).core || 0, (m || p).water).ice;
function reshape(p, m, change) { const { b, k } = body3(p, m), was = weight(p, m), ice = iceOf(p, m); change(b, k); if (ice > .01) b.water = +I.waterFor(b.r / k, b.core, Math.min(ice, .499)).toPrecision(4); b.air = +(b.air * was / I.mass(b.r / k, b.core, b.water)).toPrecision(4); }
const kindOf = p => N.isGas(p) ? 'gas' : iceOf(p) > .1 ? 'water' : (p.core || 0) > .72 ? 'iron' : 'rock';
function travel(from, to) { if (!from.length) return; to.push(copy(sys)); sys = from.pop(); epoch = day; dirty = true; judging = !!task(); const w = o.now(); settle(true); refresh(); if (w && w.id !== STAR && !body(w.id).p) o.choose(STAR); else panel(); }

// ---- the panel ------------------------------------------------------------------------------------------------------------------
const side = el('aside', 'forge'), strip = el('div', 'forge-strip glass', '<canvas></canvas>'), pill = el('div', 'forge-pill glass'), sheet = el('div', 'forge-sheet glass'), tip = el('div', 'forge-say glass'); sheet.hidden = tip.hidden = true; side.setAttribute('aria-label', T('Мои системы')); for (const e of [side, pill, strip, sheet, tip]) { e.hidden = true; o.box.insertBefore(e, o.before); }
let mode = 'build', telling = 0, dials = [], drag = null; const say = t => { tip.textContent = t; tip.hidden = false; clearTimeout(telling); telling = setTimeout(() => { tip.hidden = true; }, 6500); };
const ICON = { goal: 'M6 21V4M6 5h12l-3 4 3 4H6', tick: 'M5 12l5 5 9-10', paw: 'M12 12c-3 0-5.5 2.7-5.5 5.2 0 1.7 1.2 2.6 2.7 2.6 1.1 0 1.8-.5 2.8-.5s1.7.5 2.8.5c1.5 0 2.7-.9 2.7-2.6C17.5 14.7 15 12 12 12zM5 9.5v1.5M9.5 5v2M14.5 5v2M19 9.5v1.5', undo: 'M9 7L4 12l5 5M4 12h10a6 6 0 0 1 0 12h-2', redo: 'M15 7l5 5-5 5M20 12H10a6 6 0 0 0 0 12h2', plus: 'M12 5v14M5 12h14', bin: 'M5 7h14M10 7V4h4v3M7 7l1 13h8l1-13', twin: 'M8 8h12v12H8zM4 16V4h12', link: 'M10 14a4 4 0 0 0 6 0l3-3a4 4 0 0 0-6-6l-1 1M14 10a4 4 0 0 0-6 0l-3 3a4 4 0 0 0 6 6l1-1', save: 'M5 4h11l3 3v13H5zM8 4v5h7V4M8 20v-6h8v6', down: 'M12 4v11M7 11l5 5 5-5M5 20h14', open: 'M4 19V6h6l2 2h8v11z', dice: 'M5 5h14v14H5zM9 9h.01M15 9h.01M12 12h.01M9 15h.01M15 15h.01', list: 'M4 5h7v7H4zM13 5h7v7h-7zM4 14h7v6H4zM13 14h7v6h-7z', fold: 'M7 10l5 5 5-5' };
const icon = k => `<svg viewBox="0 0 24 ${/undo|redo/.test(k) ? 28 : 24}" width="20" height="20" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="${ICON[k]}"/></svg>`, button = (act, k, t, cls = '') => `<button type="button" data-act="${act}" class="${cls}" ${t && cls.includes('only') ? `title="${esc(t)}" aria-label="${esc(t)}"` : ''}>${k ? icon(k) : ''}${cls.includes('only') ? '' : `<span>${esc(t)}</span>`}</button>`;
const chip = (act, pic, t, on) => `<button type="button" class="chip" data-act="${act}" ${on === undefined ? '' : `aria-pressed="${on}"`}><i style="${pic}"></i><span>${esc(t)}</span></button>`;
// A slider on a scale of equal steps or of equal ratios (log); from zero upwards a ratio scale has its zero at the very left end.
function dial(key, label, { min, max, log, get, set, say: words, marks = [], back = '', steps, low: least, own, act }) {
  // steps: the ends of stretches of equal length, each with equal ratios inside.
  const N = 1000, zero = log && min <= 0, low = zero ? least || max / 1e4 : min, wide = steps && N / (steps.length - 1), to = v => steps ? (i => (i + Math.log(v / steps[i]) / Math.log(steps[i + 1] / steps[i])) * wide)(clamp(steps.findIndex(s => s > v) - 1, 0, steps.length - 2) + (v >= steps[steps.length - 1] ? steps.length - 2 : 0)) : log ? zero && v < low ? 0 : (zero ? 30 : 0) + (N - (zero ? 30 : 0)) * Math.log(v / low) / Math.log(max / low) : N * (v - min) / (max - min), from = x => steps ? (i => steps[i] * (steps[i + 1] / steps[i]) ** (x / wide - i))(Math.min(steps.length - 2, Math.floor(x / wide))) : log ? zero && x < 15 ? 0 : low * (max / low) ** clamp((x - (zero ? 30 : 0)) / (N - (zero ? 30 : 0)), 0, 1) : min + (max - min) * x / N;
  dials.push({ key, get, set, words, to, from, own }); const tag = act ? 'div' : 'label';      // act: the arrow that gives the setting back to the model; a button cannot stand in a label
  return `<${tag} class="dial-row" data-key="${key}"><span>${esc(label)}${act ? button(act, 'undo', T('Вернуть как в модели'), 'only own') : ''}</span><output></output><input type="range" min="0" max="${N}" step="1" aria-label="${esc(label)}" style="${back}">${marks.length ? `<em>${marks.map(([v, t]) => `<i style="left:${clamp(to(v) / 10, 0, 100)}%" title="${esc(t)}">${esc(t)}</i>`).join('')}</em>` : ''}</${tag}>`;
}
const swatch = c => `background:radial-gradient(circle at 34% 30%,${c})`, LOOKS = { rock: '#e2b48c,#8a5b3e 55%,#1d120d', water: '#bfe4ff,#2f78c4 50%,#071a36', iron: '#d6d2ce,#6f6964 55%,#161412', gas: '#fbe6c4,#c99a68 50%,#3a2415', moon: '#e8e6e2,#8f8c88 55%,#1b1a1a', twin: '#d8f0ff,#3f8f6a 45%,#0a2a3a' };
const NOW = '<p class="forge-now" data-now></p>', LIFE = `<section class="forge-life" data-lava></section><section class="forge-life" data-life></section>`, LIMITS = '<p class="forge-facts forge-why" data-why hidden></p>', compare = (x, one) => '×' + sig(x) + ' ' + one;
const HEFT = '<p class="forge-facts" data-heft></p>', span3 = p => { const [min, max] = N.sizes(sys, p); return { min, max }; };
/// Size, iron core, water and ice: what the mass, the pull and the density follow from.
function matter(p, m) {
  const { b, k, r } = body3(p, m), at = m ? 'm' : '', most = Math.max(I.mostWater(r, b.core || 0), 1e-6), share = v => I.shares(I.mass(r, b.core || 0, v), b.core || 0, v).ice;
  return (m ? dial('mr', T('Размер'), { min: 50, max: Math.min(8000, p.r * O.RE * .5), log: true, get: () => m.r, set: v => reshape(p, m, b => { b.r = Math.round(v); }), say: v => compare(v / 1737, T('Луны')), marks: [[1737, T('Луна')]] })
    : dial('r', T('Размер'), { ...span3(p), log: true, get: () => p.r, set: v => reshape(p, null, b => { b.r = +v.toPrecision(4); }), say: () => compare(p.r, T('Земли')), marks: [[.53, T('Марс')], [1, T('Земля')]] }))
    + dial(at + 'core', T('Железное ядро'), { min: 0, max: I.MOST_CORE, get: () => b.core || 0, set: v => reshape(p, m, b => { b.core = +v.toFixed(3); }), say: v => v < .01 ? T('нет') : T('{n} % радиуса', { n: Math.round(v * 100) }), marks: [[.2, T('Луна')], [.55, T('Земля')], [.82, T('Меркурий')]] })
    + dial(at + 'water', T('Вода и лёд'), { min: 0, max: most, low: Math.min(1e-4, most / 1e3), log: true, get: () => Math.min(b.water, holds(p, m).water), set: v => { const was = weight(p, m); b.water = +Math.min(v, holds(p, m).water).toPrecision(3); b.air = +(b.air * was / I.mass(r, b.core, b.water)).toPrecision(4); }, say: v => !v ? T('сухо') : share(v) > .01 ? T('{n} % массы', { n: sig(share(v) * 100) }) : compare(v, T('от земной')), marks: m ? [] : [[1, T('Земля')]] }) + HEFT;
}
/// How much atmosphere, its whole mass against the Earth's: the pressure follows from it, from the pull and from the ground it lies on.
function amount(p, m) {
  const b = m || p, one = weight(p, m) / 1e3, most = Math.max(holds(p, m).air * one, 1e-9); return dial(m ? 'mair' : 'air', T('Сколько атмосферы'), { min: 0, max: most, low: Math.min(1e-4, most / 1e3), log: true, get: () => Math.min(b.air * one, most), set: v => { b.air = +(v / one).toPrecision(4); }, say: v => v ? compare(v, T('от земной')) : T('нет'), marks: [[.0049, T('Марс')], [1, T('Земля')], [93, T('Венера')]].filter(x => x[0] < most) });
}
const groups = GenesisForgeGroups({ dial, chip, swatch, sig, icon, esc, reply: known, air: airOf, system: () => sys, facts: (p, m) => facts(p, m, true), high: b => { const g = made.get(b.id); return g && g.info.heightM ? g.info.heightM[1] : 0; } });
const aged = v => v < 1 ? (n => T('{n} млн лет', { n: T.num(n), w: T.num(n * 100) }))(v < .1 ? Math.round(v * 1e3) : Math.round(v * 100) * 10) : T('{n} млрд лет', { n: T.num(v, 1), e: T.num(v * 10) });
// ---- where in the Universe the system stands (universe.js) ----------------------------------------------------------------------------
const placeName = p => p ? p.k ? T(W.LIST.find(q => q.key === p.k).name) : T('Своя точка в Галактике') : T('Недалеко от Солнца'), scenic = p => `background-image:url(${p && !p.k ? 'galaxy.webp' : HERE + 'universe/' + (p ? p.k : 'home') + '.webp'}${V})${p && !p.k ? `;background-size:400%;background-position:${[p.x, -p.y].map(v => (clamp((.5 + v / (2 * W.HALF)) * 4 - .5, 0, 3) / 3 * 100).toFixed(1) + '%').join(' ')}` : ''}`;
const lightYears = ly => ly < 1e3 ? T('{n} св. лет', { n: sig(ly) }) : ly < 1e6 ? T('{n} тыс. св. лет', { n: sig(ly / 1e3), w: sig(ly / 1e4) }) : T('{n} млн св. лет', { n: sig(ly / 1e6), w: sig(ly / 1e4, 3) }), remote = p => T('{d} от Солнца', { d: lightYears(W.far(p)) });
/// The whole system is carried there at once, the camera with it; then the camera turns so that what is worth seeing stands behind the star.
function stand(p) {
  sheet.hidden = true; edit(() => { if (p) sys.place = p; else delete sys.place; }); panel(); say(placeName(sys.place) + ', ' + remote(sys.place));
  const v = view(), at = W.facing(sys.place); if (!v || !v.system || !there()) return; v.system(system(sys, false), true).then(() => { const s = v.state(); if (at && s.body === STAR) v.go({ body: STAR, ...at, distance: s.distance, tilt: 0, heading: 0, fly: !o.calm }); }).catch(e => console.warn(e));
}
function placeSheet() {
  const p = sys.place || null, now = W.map(p), dot = ({ x, y }) => `left:${(50 + 50 * x / W.HALF).toFixed(2)}%;top:${(50 - 50 * y / W.HALF).toFixed(2)}%`, inside = Math.hypot(now.x, now.y) < W.HALF, card = q => `<div class="card"><button type="button" data-act="stand:${q ? q.key : ''}" aria-pressed="${q ? !!p && p.k === q.key : !p}"><i style="${scenic(q && { k: q.key })}"></i><b>${esc(placeName(q && { k: q.key }))}</b><small>${esc(q ? T(q.told) : T('Обычное место: вокруг те же звёзды, что видны с Земли'))}</small></button></div>`;
  sheetOf = placeSheet; sheet.hidden = false; sheet.innerHTML = `<div class="forge-head"><h2>${T('Где во Вселенной')}</h2>${button('close', '', '×', 'x')}</div><div class="forge-where"><button type="button" class="forge-map" data-act="spot" aria-label="${T('Карта Галактики: нажмите, куда поставить систему')}"><img src="galaxy.webp${V}" alt="" draggable="false"><i class="sun" style="${dot({ x: 0, y: -W.SUN })}"><span>${T('Солнце')}</span></i>${inside ? `<i class="here" style="${dot(now)}"></i>` : ''}</button><div><p>${T('Нажмите на любую точку нашей Галактики, и система встанет туда. Или выберите готовое место ниже.')}</p><p class="forge-facts">${T('От места зависят небо над планетами, соседние звёзды и встречи с ними. Климат от него не зависит: влияние чужих звёзд на климат модель не считает.')}</p><div class="forge-keep">${button('anywhere', 'dice', T('Случайная точка'))}</div></div></div><div class="cards forge-places">${[null, ...W.LIST].map(card).join('')}</div><p class="forge-note">${T('Направления и расстояния измерены. Соседние звёзды там, где их не измерил никто, нарисованы.')}</p>`;
}
function placed() {
  const box = side.querySelector('[data-place]'); if (!box) return; const q = W.story(sys.place, sys), line = ([t, n]) => T(t, n && Object.fromEntries(Object.entries(n).map(([k, v]) => [k, k === 'ly' ? v < 10 && +v.toPrecision(2) % 1 ? T('{n} св. года', { n: sig(v) }) : lightYears(v) : aged(v)])));
  const h = q.lines.map(l => `<p>${esc(line(l))}</p>`).join('') + (q.age ? `<div class="forge-keep">${button('coeval', '', T('Сделать ровесницей'))}</div>` : ''); if (box.dataset.said !== h) { box.dataset.said = h; box.innerHTML = h; }
}
function panel() {
  if (!open) return; const w = o.now(), { p, m } = w ? body(w.id) : {}; dials = []; const s = O.star(sys.star);
  let h = `<div class="forge-top"><div class="forge-two" role="group"><button type="button" data-act="mode" data-v="build" aria-pressed="${mode === 'build'}">${T('Настроить')}</button><button type="button" data-act="mode" data-v="look" aria-pressed="${mode === 'look'}">${T('Показания')}</button></div>${button('undo', 'undo', T('Отменить'), 'only')}${button('redo', 'redo', T('Повторить'), 'only')}</div>${task() ? '<section class="forge-task" data-task aria-live="polite"></section>' : ''}`;
  if (mode === 'build') {
    const name = (v, hint) => `<input class="forge-name" type="text" maxlength="40" value="${esc(v)}" placeholder="${esc(hint)}" aria-label="${T('Имя')}">`;
    if (!p) {
      const cls = [...'MKGFABO'], steps = [O.LIGHTEST, .6, .9, 1.08, 1.65, 2.3, 17, O.HEAVIEST];
      h += `<div class="forge-in">${name(sys.name, T('Имя системы'))}`
        + dial('star', T('Звезда'), { steps, get: () => sys.star.m, set: v => { sys.star.m = +v.toPrecision(3); delete sys.star.k; delete sys.star.r; if (sys.star.age) sys.star.age = Math.min(sys.star.age, O.star(sys.star).lives); }, say: () => { const q = O.star(sys.star), c = GenesisStar.klass(Math.round(q.kelvin), q.radius, sys.star.k ? undefined : q.kind); return c.text + ', ' + T(c.name); }, marks: cls.map((c, i) => [Math.sqrt(steps[i] * steps[i + 1]), c]), back: `--track:linear-gradient(90deg,${cls.map((c, i) => `${GenesisStar.tint(c)} ${(100 * (i + .5) / 7).toFixed(1)}%`).join()})` })
        + `<p class="forge-facts" data-facts></p>`
        + dial('age', T('Возраст'), { min: S.YOUNGEST, max: Math.min(s.lives, 13.8), log: true, get: () => Math.min(sys.star.age || 4.57, s.lives), set: v => { sys.star.age = +v.toPrecision(3); }, say: aged })
        + `<h3>${T('Где во Вселенной')}</h3><button type="button" class="forge-place" data-act="places"><i style="${scenic(sys.place)}"></i><span><b>${esc(placeName(sys.place))}</b><small>${esc(remote(sys.place))}</small></span></button><section class="forge-life" data-place></section>`
        + `<h3>${T('Добавить планету')}</h3><div class="chips">${chip('add:twin', swatch(LOOKS.twin), T('Как Земля'))}${chip('add:rock', swatch(LOOKS.rock), T('Каменную'))}${chip('add:water', swatch(LOOKS.water), T('Океан'))}${chip('add:gas', swatch(LOOKS.gas), T('Газовую'))}</div>`
        + `<h3>${T('Попробовать задачу')}</h3><div class="chips one">${button('tasks', 'goal', T('Короткие задачи'), 'chip')}</div>`
        + `<h3>${T('Начать с готовой')}</h3><div class="chips">${chip('start:sun', swatch('#fff7e0,#ffd27a 50%,#8a4b10'), T('Солнечная система'))}${chip('start:trappist', swatch('#ffc9a0,#e0572a 50%,#4a1206'), 'TRAPPIST-1')}${button('start:random', 'dice', T('Случайная'), 'chip')}${button('start:empty', 'plus', T('Пустая'), 'chip')}</div>`
        + `<div class="forge-keep">${button('save', 'save', T('Сохранить'), 'main')}${button('shelf', 'list', T('Сохранённые'))}${button('link', 'link', T('Поделиться'))}${button('file', 'down', T('В файл'))}${button('load', 'open', T('Из файла'))}</div></div>`;
    } else if (!m) {
      const of = kindOf(p);
      h += `<div class="forge-in">${name(p.n, w.title)}${NOW}<div class="chips four">${Object.keys(KIND).map(k => chip('kind:' + k, swatch(LOOKS[k]), T(KIND[k]), k === of)).join('')}</div>`
        + (of === 'gas' ? dial('m', T('Масса планеты'), { min: N.GAS[0], max: N.GAS[1], log: true, get: () => p.m, set: v => { const was = p.r / O.radius(p.m, 'gas'); p.m = +v.toPrecision(3); p.r = O.radius(p.m, 'gas') * was; }, say: v => v < 130 ? compare(v, T('Земли')) : compare(v / 317.8, T('Юпитера')), marks: [[17, T('Нептун')], [317.8, T('Юпитер')]] })
          + dial('r', T('Размер'), { ...span3(p), log: true, get: () => p.r, set: v => { p.r = +v.toPrecision(4); }, say: () => compare(p.r, T('Земли')) }) : matter(p))
        + dial('a', T('Орбита'), { min: .005, max: 80, log: true, get: () => p.a, set: v => { p.a = +v.toPrecision(4); }, say: v => v < .1 ? T('{n} млн км', { n: sig(v * 149.6) }) : T('{n} а. е.', { n: sig(v, 3) }), back: '--track:var(--zone)' })
        + (of === 'gas' ? HEFT : amount(p) + LIMITS)
        + LIFE
        + groups.planet(p, sys.star)
        + `<h3>${T('Спутники')}</h3><canvas class="forge-moons" role="img" aria-label="${T('Спутники')}"></canvas><div class="chips one">${chip('moon', swatch(LOOKS.moon), T('Добавить спутник'))}</div>`
        + `<div class="forge-keep">${button('fly', 'down', T('Подлететь'), 'main')}${button('link', 'link', T('Поделиться'))}${button('twin', 'twin', T('Копия'))}${button('drop', 'bin', T('Убрать'))}</div></div>`;
    } else {
      h += `<div class="forge-in">${name(m.n, w.title)}${NOW}<canvas class="forge-moons" role="img" aria-label="${T('Спутники')}"></canvas>`
        + matter(p, m) + dial('ma', T('Расстояние'), { min: p.r * O.RE * 1.05, max: Math.max(O.leash(p, s.mass) * 1.3, p.r * O.RE * 4), log: true, get: () => m.a, set: v => { m.a = Math.round(v); }, say: v => T('{n} тыс. км', { n: sig(v / 1000, 3) }), back: '--track:var(--leash)' })
        + amount(p, m) + LIMITS + LIFE
        + groups.moon(p, m) + `<p class="forge-facts">${T('Ближе красной черты планета разорвала бы спутник, дальше второй он улетел бы')}</p><div class="forge-keep">${button('fly', 'down', T('Подлететь'), 'main')}${button('link', 'link', T('Поделиться'))}${button('twin', 'twin', T('Копия'))}${button('drop', 'bin', T('Убрать'))}</div></div>`;
    }
    h += `<p class="forge-note">${T('Всё здесь расчёт: климат считает модель GENESIS, движение считается по закону тяготения')}</p>`;
  }
  const at = side.querySelector('.forge-in'), top = at && panel.of === (w && w.id) ? at.scrollTop : 0; const held = side.contains(document.activeElement) && document.activeElement.closest('[data-key]'); const sat = !held && side.contains(document.activeElement) && document.activeElement.dataset.act; panel.of = w && w.id; if (panel.h !== h) side.innerHTML = panel.h = h; if (held || sat) { const i = held ? side.querySelector(`[data-key="${held.dataset.key}"] input`) : side.querySelector(`[data-act="${sat}"]`); if (i && i !== document.activeElement) i.focus({ preventScroll: true }); } const now = side.querySelector('.forge-in'); if (now) now.scrollTop = top; o.box.classList.toggle('looking', mode === 'look'); values(); draw();
}
function values() {
  for (const [k, l] of [['undo', past], ['redo', ahead]]) { const b = side.querySelector(`[data-act="${k}"]`); if (b) b.disabled = !l.length; }
  taskCard(); if (mode !== 'build') return; const s = O.star(sys.star), w = o.now(), { p, m } = w ? body(w.id) : {};
  if (p && !m) { const at = v => clamp(100 * Math.log(v / .005) / Math.log(80 / .005), 0, 100).toFixed(1) + '%', z = waters(), hot = Math.max(O.torn(p, s), s.radius * O.SUN / AU); side.style.setProperty('--zone', `linear-gradient(90deg,#e0452f ${at(hot)},#ffffff70 ${at(hot)},#ffffff70 ${at(z[0])},#4fd18b80 ${at(z[0])},#4fd18b ${at(z[1])},#4fd18b ${at(z[2])},#4fd18b80 ${at(z[3])},#ffffff70 ${at(z[3])})`); }
  if (m) { const lo = p.r * O.RE * 1.05, hi = Math.max(O.leash(p, s.mass) * 1.3, p.r * O.RE * 4), at = v => clamp(100 * Math.log(v / lo) / Math.log(hi / lo), 0, 100).toFixed(1) + '%', a = at(O.roche(p)), b = at(O.leash(p, s.mass)); side.style.setProperty('--leash', `linear-gradient(90deg,#e0452f ${a},#ffffffb0 ${a},#ffffffb0 ${b},#e0452f ${b})`); }
  for (const d of dials) { const row = side.querySelector(`[data-key="${d.key}"]`); if (!row) continue; const v = d.get(), i = row.querySelector('input'); if (document.activeElement !== i || !gesture) i.value = d.to(v); const t = d.words(v); row.querySelector('output').textContent = t; if (d.own) row.classList.toggle('owned', !!d.own()); i.setAttribute('aria-valuetext', t); }
  const q = side.querySelector('[data-now]'); if (q && p) { const r = known(p, m), t = r && value(r, solid(r) ? 'surfaceK' : 'equilibriumK'), pa = r && solid(r) ? value(r, 'pressurePa') : 0; q.textContent = t == null ? '' : (solid(r) ? T('На поверхности') : T('У верхушек облаков')) + ' ' + T.num(Math.round(t - 273.15)) + ' °C' + (pa > 100 ? ' · ' + sig(pa / 101325) + ' ' + T('атм') : ''); }
  const g = side.querySelector('[data-heft]'); if (g && p) { const { r } = body3(p, m), mass = weight(p, m), den = 5.514 * mass / r ** 3; g.textContent = [T('Масса {x}', { x: mass < .01 ? compare(mass * 81.3, T('Луны')) : mass < 130 ? compare(mass, T('Земли')) : compare(mass / 317.8, T('Юпитера')) }), T('притяжение {n} g', { n: sig(mass / r ** 2) }), T('плотность {n} г/см³', { n: sig(den) })].join(' · ') + (m || !N.isGas(p) ? '. ' + T('Притягивает вся масса, не только ядро, но железо тяжелее камня, а камень тяжелее льда') : ''); }
  const n = side.querySelector('[data-why]'); if (n && p) { const t = plainly(why(p, m).join('. ').replace(/\.\. /g, '. ')); n.textContent = t; n.hidden = !t; }
  lava(p, m); alive(p, m); placed();
  const f = side.querySelector('[data-facts]'); if (f) f.textContent = [compare(s.mass, T('массы Солнца')), T.num(Math.round(s.kelvin / 10) * 10) + ' K', T('светит {x} Солнца', { x: '×' + sig(s.light) }), T('живёт {n} млрд лет', { n: sig(s.lives), e: sig(s.lives * 10) })].join(' · ');
}
// ---- the task somebody has taken, over the sliders -----------------------------------------------------------------------------
function taskCard() {
  const box = side.querySelector('[data-task]'), t = task(); if (!box || !t) return; const num = (k, v) => /[xy]/.test(k) ? '×' + sig(v) : Number.isInteger(v) ? T.num(v) : Math.abs(v) < 10 ? sig(v) : T.num(Math.round(v)), line = ([s, q]) => esc(T(s, q && Object.fromEntries(Object.entries(q).map(([k, v]) => [k, num(k, v)])))), say = (l, cls = '') => l.map(x => `<p class="${cls}">${line(x)}</p>`).join('');
  const a = answer, who = a && a.who && sys.planets.reduce((n, p) => n + 1 + p.moons.length, 0) > 1 ? (b => b && b.n)((q => q.m || q.p)(body(a.who))) : '', next = J.LIST.find(x => !jobs.done[x.id] && x.id !== t.id);
  const h = `<div class="forge-task-top"><b>${esc(T(t.title))}</b>${button('endTask', '', T('Закончить задачу'), 'only').replace('></button>', '>×</button>')}</div><p>${esc(T(t.goal))}</p>`
    + `<p class="forge-task-now"><i class="${judging || !a ? 'run' : a.done ? '' : 'warn'}"></i><b>${T(judging || !a ? 'Считаю…' : a.done ? 'Получилось!' : 'Пока не получилось')}</b>${who ? ` <span>${esc(who)}</span>` : ''}</p>`
    + (a ? `<div class="forge-task-why${judging ? ' old' : ''}">` + say(a.lines) + (a.changed.length ? `<h3>${T('Что изменилось с начала задачи')}</h3>` + say(a.changed) : '') + (a.advice ? say([a.advice], 'forge-why') : '') + '</div>' : '')      // while it is counted the last answer stands there pale: the sliders below keep their places under the finger
    + (a && a.done ? `<div class="forge-keep">${next ? button('task:' + next.id, 'goal', T('Следующая задача'), 'main') : ''}${button('tasks', 'list', T('Все задачи'))}</div>` : '');
  if (box.dataset.said !== h) { box.dataset.said = h; box.innerHTML = h; }
}
function taskSheet() {
  sheetOf = taskSheet; sheet.hidden = false; sheet.innerHTML = `<div class="forge-head"><h2>${T('Короткие задачи')}</h2>${button('close', '', '×', 'x')}</div><div class="cards">${J.LIST.map(t => `<div class="card${jobs.done[t.id] ? ' solved' : ''}"><button type="button" data-act="task:${t.id}"><canvas width="440" height="200"></canvas><b>${esc(T(t.title))}</b><small>${esc(T(t.goal))}</small>${jobs.done[t.id] ? `<em>${icon('tick')}${T('Решена')}</em>` : ''}</button></div>`).join('')}</div><p class="forge-note">${T('Цель проверяет тот же расчёт, что и ползунки, поэтому подходит любое решение. Если вы уже что-то собрали, это останется среди сохранённых систем.')}</p>`;
  sheet.querySelectorAll('.card canvas').forEach((c, i) => plan(c.getContext('2d'), firstOf(J.LIST[i]), 440, 200));
}
// ---- who lives there ------------------------------------------------------------------------------------------------------------
// How far life can go is known from the climate at once, what grows when the ground is drawn, the animals when the camera is there: the scene makes them (genesis:kinds).
/// Why there is lava, or what it lacks: nobody switches it on, the orbit, the age and the star do.
function lava(p, m) {
  const box = side.querySelector('[data-lava]'); if (!box || !p) return; const r = known(p, m); if (!solid(r) || !m && N.isGas(p)) { if (box.innerHTML) box.innerHTML = ''; return; }
  const d = depths(p, m), s = D.story(d, p, m, O.star(sys.star).light), n = q => q && Object.fromEntries(Object.entries(q).map(([k, v]) => [k, k === 'x' ? '×' + sig(v) : v < 10 ? sig(v) : T.num(v >= 1e3 ? +v.toPrecision(3) : Math.round(v))])), line = ([t, q]) => T(t, n(q));
  const alone = d.cause === 'tide' && m && p.moons.length < 2, h = `<h3>${T('Лава')}</h3>${s.lines.map(l => `<p>${esc(line(l))}</p>`).join('')}${s.advice ? `<p class="forge-why">${esc(line(s.advice))}</p>` : ''}`
    + (alone ? `<p class="forge-facts">${T('Без соседнего спутника такая орбита со временем стала бы кругом, и лава бы застыла')}</p>` : '') + (d.melt && value(r, 'pressurePa') > CLEAR ? `<p class="forge-facts">${T('Воздух нарисован прозрачнее, чем он был бы: иначе лавы под ним не увидеть')}</p>` : '') + (d.melt === 'rivers' ? `<p class="forge-facts">${T('Реки по всей поверхности дорисованы: на самой Ио лава стоит озёрами и течёт у вулканов')}</p>` : '');
  if (box.dataset.said !== h) { box.dataset.said = h; box.innerHTML = h; }
}
const dwellers = id => { const v = view(), t = v && v.wild && v.wild.table.planets[id]; return t ? t.kinds.filter(k => k.made) : []; };
// The main kinds have buttons, all of them a number: the scene counts them (wildlife.js), again when the kinds are others.
let tolled = {}; const total = id => {
  const H = window.GENESIS_HERDS, v = view(), t = v && v.wild && v.wild.table.planets[id], key = t && id + '|' + t.kinds.length + (t.kinds[0] || {}).file; if (!H || !t) return 0;
  if (tolled.key !== key) { const mine = tolled = { key, n: 0 }; H.census(v, id, { kinds: t.kinds, sea: { kinds: v.shoals ? v.shoals(id) : [] } }).then(c => { mine.n = c ? c.animals : 0; if (tolled === mine && mine.n) values(); }).catch(e => console.warn(e)); } return tolled.n; };
// Has it a people (works.js), and if not, why.
const NOBODY = { beasts: 'Чтобы появился народ, нужны крупные животные.', young: 'Для народа рано: на Земле разум появился примерно через 4,5 млрд лет. Увеличьте возраст звезды.', never: 'Ни один вид здесь не стал разумным. Другие вода, воздух или тепло дадут другой исход.', limbs: 'Разумный вид здесь есть, но руки ему освободить не удалось: городов он не построит.', taken: 'Здесь уже живёт другой народ.', place: 'Народу негде поселиться: подходящей суши нет.' };
function peopled(b, stage) {
  const q = stage !== 'animals' ? { no: 'beasts' } : window.GenesisWorks && GenesisWorks.people('my-' + b.id); if (!q) return ''; const h = q.nation;
  return `<h3>${T('Народ')}</h3><p>${esc(T(q.no ? NOBODY[q.no] || NOBODY.never : !h ? 'Считаю историю народа…' : h.ended != null && h.ended <= 0 ? 'Здесь жил народ, но он вымер. Его годы стоят на шкале под планетой.' : 'Здесь живёт народ. Его прошлое, будущее и след на планете стоят на шкале лет под планетой.'))}</p>`;
}
function alive(p, m) {
  const box = side.querySelector('[data-life]'); if (!box || !p) return; const r = known(p, m), b = m || p; if (!r) { if (box.innerHTML) box.innerHTML = ''; return; }
  const g = made.get(b.id), s = GenesisLife.story(r, g && g.info), all = s.stage === 'animals' ? dwellers('my-' + b.id) : [], kinds = window.GENESIS_HERDS ? GENESIS_HERDS.main(all) : all.slice(0, 6), many = all.length ? total('my-' + b.id) : 0, grown = /animals|plants/.test(s.stage) && g ? GenesisLife.plants(g.info) : [], num = q => q && Object.fromEntries(Object.entries(q).map(([k, v]) => [k, T.num(v, v < 10 && v % 1 ? 1 : 0)])), line = ([t, q]) => T(t, num(q));
  const h = `<h3>${T('Жизнь')}</h3>${s.lines.map(l => `<p>${esc(line(l))}</p>`).join('')}${s.advice ? `<p class="forge-why">${esc(line(s.advice))}</p>` : ''}`
    + (grown.length ? `<p>${esc(grown.map(line).join('. '))}</p>` : '') + (s.stage === 'animals' ? `<div class="forge-keep">${button('beasts', 'paw', T('К животным'), 'main')}</div>` : '')
    + (kinds.length ? `<div class="chips folk">${kinds.map(k => `<button type="button" class="chip" data-act="beast:${esc(k.file)}" title="${esc(T(k.line))}"><span>${esc(T(k.name))}</span></button>`).join('')}</div>` : '')
    + (many ? `<p>${esc(T('Всего {n}', { n: T.n(many, 'вид животных', 0) }))}</p>` : '')
    + peopled(b, s.stage)
    + (/animals|plants/.test(s.stage) ? `<p class="forge-facts">${T('Это один из возможных вариантов, а не предсказание')}</p>` : '');
  if (box.dataset.said !== h) { box.dataset.said = h; box.innerHTML = h; }
}
addEventListener('genesis:nation', () => { if (open) values(); });
addEventListener('genesis:kinds', e => { const w = o.now(); if (open && w && e.detail.body === w.id) values(); });
/// Down to a herd: of this kind, or of any. The ground may still be drawn, then the camera goes when it is there.
let sought = 0, hungry = null; async function meet(file) {
  const w = o.now(), s = o.scene(), me = ++sought; if (!w || !s || !s.fauna) return; const g = made.get(w.id.replace('my-', '')); if (!g && awaited(w.id)) { hungry = [w.id, file]; say(T('Рисую поверхность…')); return; } hungry = null;
  say(T('Ищу животных…')); await s.fauna.read(); const all = s.fauna.kinds, land = all.filter(k => !k.fly && !k.grove), list = file ? all.filter(k => k.file === file) : land.length ? land : all; let spot = null;
  for (let i = 0; i < list.length && !spot; i++) { if (me !== sought || o.now() !== w) return; const k = list[(i + me) % list.length]; spot = await s.fauna.find(k.body).catch(() => null); if (spot) spot = { ...k, ...spot }; }
  if (me !== sought || o.now() !== w) return; if (!spot) { say(T('Сейчас их нигде не видно')); return; } tip.hidden = true; if (window.GENESIS_HERDS) window.GENESIS_HERDS.show(spot); else s.view.go({ lat: spot.lat, lon: spot.lon, distance: spot.distance, tilt: spot.tilt, heading: spot.heading, hour: 10 });
}
side.addEventListener('pointerdown', e => { pressed = !!e.target.closest('button'); });
side.addEventListener('input', e => {
  if (e.target.classList.contains('forge-name')) { const w = o.now(), { p, m } = body(w.id), v = e.target.value.replace(/[<>]/g, ''); edit(() => { if (p) (m || p).n = v; else sys.name = v || 'GENESIS'; }, true); return; }
  const row = e.target.closest('[data-key]'), d = row && dials.find(d => d.key === row.dataset.key); if (d) edit(() => d.set(d.from(+e.target.value)), true, d.key.replace(/^own-|^m(?=.)/, ''));
});
side.addEventListener('change', e => { gesture = false; tell(); settle(true); if (e.target.type === 'range') panel(); });      // the ends of the other sliders depend on this one
const free = letter => { const l = new Set(sys.planets.flatMap(p => [p.id, ...p.moons.map(m => m.id)])); for (let i = 1; ; i++) if (!l.has(letter + i)) return letter + i; };
function place(m) {      // the widest quiet gap between the orbits, near the warm belt while there is none there
  const z = waters(), mid = Math.sqrt(z[1] * z[2]), l = sys.planets.map(p => p.a).sort((a, b) => a - b); if (!l.length || l.every(a => Math.abs(Math.log(a / mid)) > .45)) return mid;
  const s = O.star(sys.star), lo = Math.max(.01, s.radius * O.SUN / AU * 5), edges = [lo / 1.6, ...l, Math.min(75, l[l.length - 1] * 3.2)]; let best = 0, a = mid; for (let i = 0; i + 1 < edges.length; i++) { const g = Math.log(edges[i + 1] / edges[i]) * (i + 2 === edges.length ? .8 : 1); if (g > best) { best = g; a = Math.sqrt(edges[i] * edges[i + 1]); } } return a;
}
const ACTS = {
  places() { placeSheet(); }, stand(k) { stand(k ? { k } : null); }, coeval() { const { age } = W.story(sys.place, sys); if (age) { edit(() => { sys.star.age = +age.toPrecision(3); }, false, 'age'); panel(); } },
  spot(_, b, e) { const r = b.getBoundingClientRect(); stand(W.clean({ x: ((e.clientX - r.left) / r.width * 2 - 1) * W.HALF, y: (1 - (e.clientY - r.top) / r.height * 2) * W.HALF })); },
  anywhere() { const r = 1.5 + 13.5 * Math.sqrt(Math.random()), a = Math.random() * TAU; stand(W.clean({ x: r * Math.cos(a), y: r * Math.sin(a) })); },
  fresh() {      // the plus in the list: what stands now stays in the list, then an empty system
    if (dirty && sys.planets.length && !shelve(true)) { say(T('Браузер не дал сохранить: не хватает места. Сохраните файл.')); return; } sheet.hidden = true; mode = 'build'; replace(start('empty'));
  },
  tasks() { taskSheet(); }, task(id) { begin(id); }, endTask() { leaveTask(); panel(); },
  mode(v, b) { mode = b.dataset.v; panel(); if (mode === 'look') dispatchEvent(new Event('genesis:panel')); }, undo() { travel(past, ahead); }, redo() { travel(ahead, past); },
  add(k) {
    if (sys.planets.length >= S.MOST) { say(T('Больше {n} планет не поместится', { n: S.MOST })); return; } const [m, core, ice] = { twin: [1, .569, 0], rock: [.6, .55, 0], water: [3, .4, .3], gas: [200] }[k], id = free('p'), r = Math.random, water = k === 'twin' ? 1 : k === 'rock' ? .02 : ice ? m * ice / I.OCEAN : 0;
    edit(() => { sys.planets.push({ id, n: S.name(r, T.code === 'ru'), m, r: k === 'gas' ? O.radius(m, k) : I.radius(m, core, water), core, a: +place(m).toPrecision(3), e: .01, w: r() * TAU, f: r() * TAU, water, air: 1000 / (k === 'gas' ? 1 : m), ring: 0, day: 0, tilt: k === 'twin' ? 23 : 10, seed: Math.floor(r() * 1e6), moons: [] }); const p = sys.planets[sys.planets.length - 1]; for (const q of S.moons(sys.star, p, r, T.code === 'ru')) p.moons.push({ id: free('m'), ...q }); tidy(); touched = { id, field: 'a' }; }); refresh(); o.choose('my-' + id);
  },
  kind(k) {
    const { p } = body(o.now().id); edit(() => {
      if (k === 'gas') { p.m = Math.max(p.m, 10); p.r = O.radius(p.m, k); p.water = 0; for (const g of [...N.GASES, 'core', 'rock', 'cloud', 'rise', 'craters', 'fire']) delete p[g]; p.air = 1000; }
      else { const m = Math.min(p.m, 5), was = p.water; p.core = { iron: .83, rock: .55, water: .4 }[k]; p.water = k === 'water' ? m * .3 / I.OCEAN : was < .01 * m / I.OCEAN ? was : 1; p.r = +I.radius(m, p.core, p.water).toPrecision(4); p.m = m; }
      tidy(); }); panel();
  },
  moon() {
    const { p } = body(o.now().id); if (p.moons.length >= S.MOONS) { say(T('Больше {n} спутников не поместится', { n: S.MOONS })); return; } const near = O.roche(p), far = O.leash(p, O.star(sys.star).mass), l = p.moons.map(m => m.a).filter(a => a > near && a < far).sort((a, b) => a - b), top = l.length ? l[l.length - 1] : 0, a = top && top * 1.7 < far * .8 ? top * 1.7 : top ? Math.sqrt(Math.max(near * 1.1, near) * l[0]) : Math.min(far * .6, near * 6), id = free('m');
    if (far < near * 1.15) say(T('Планета слишком близко к звезде: спутник рядом с ней не удержится')); edit(() => { p.moons.push({ id, n: S.name(Math.random, T.code === 'ru'), r: Math.round(clamp(p.r * O.RE * .2, 200, 1900)), a: Math.round(a), f: Math.random() * TAU, water: 0, air: 0, seed: Math.floor(Math.random() * 1e6) }); tidy(); }); refresh(); o.choose('my-' + id);
  },
  ring() { const { p } = body(o.now().id); edit(() => { p.ring = p.ring ? 0 : 1; }, false, 'ring'); panel(); }, fold(k) { groups.fold(k); panel(); const b = side.querySelector(`[data-act="fold:${k}"]`); if (b) { b.focus({ preventScroll: true }); if (b.getAttribute('aria-expanded') === 'true') b.parentElement.scrollIntoView({ block: 'nearest', behavior: o.calm ? 'auto' : 'smooth' }); } },
  ...Object.fromEntries(Object.entries(groups.acts).map(([k, act]) => [k, v => { const { p, m } = body(o.now().id); if (p) { edit(act(v, p, m), false, k); panel(); } }])),
  twin() { const { p, m } = body(o.now().id), id = free(m ? 'm' : 'p'); if (m ? p.moons.length >= S.MOONS : sys.planets.length >= S.MOST) return; edit(() => { if (m) p.moons.push({ ...m, id, a: Math.round(m.a * 1.5), seed: m.seed + 1 }); else { const q = copy(p); Object.assign(q, { id, a: +place().toPrecision(3), seed: p.seed + 1, moons: [] }); sys.planets.push(q); } tidy(); }); refresh(); o.choose('my-' + id); },
  drop() { const { p, m } = body(o.now().id); edit(() => { if (m) p.moons.splice(p.moons.indexOf(m), 1); else sys.planets.splice(sys.planets.indexOf(p), 1); }); refresh(); o.choose(m ? 'my-' + p.id : STAR); say(T('Убрано. Вернуть можно стрелкой назад')); },
  beasts() { meet(null); }, beast(f, b) { meet(b.dataset.act.slice(6)); },
  fly() { const s = o.scene(), w = o.now(); wish = null; if (!w) return; const g = (made.get(w.id.replace('my-', '')) || {}).spot; if (!g && awaited(w.id)) { wish = w.id; return; } if (!s) return; if (g) s.go({ ...g, distance: 5000, tilt: 74, hour: 10 }); else s.go({ distance: s.view.state().distance * .3 }); },
  start(k) { replace(start(k)); }, save() { shelve(); panel(); }, shelf() { shelfSheet(); }, file() { const a = document.createElement('a'); a.href = URL.createObjectURL(new Blob([JSON.stringify(sys, null, 1)], { type: 'application/json' })); a.download = (sys.name.replace(/[\\/:*?"|]+/g, ' ').trim() || 'genesis') + '.genesis.json'; a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 6e4); },
  load() { const i = document.createElement('input'); i.type = 'file'; i.accept = '.json,application/json'; i.onchange = async () => { const f = i.files[0]; if (!f) return; try { if (f.size > 1e6) throw new Error('size'); replace(proper(JSON.parse(await f.text()))); dirty = true; sheet.hidden = true; } catch (e) { say(T('В этом файле нет системы GENESIS')); } }; i.click(); },
  async link() {
    const w = o.now(), id = w && body(w.id).p ? w.id : STAR, place = id !== STAR && o.place ? o.place() : null, u = new URL(location.href); u.search = ''; u.hash = await forge.address(id, place);
    if (navigator.share && matchMedia('(pointer:coarse)').matches) { try { await navigator.share({ title: id === STAR ? sys.name : w.title, url: u.href }); return; } catch (e) { if (e.name === 'AbortError') return; } }
    try { await navigator.clipboard.writeText(u.href); } catch (_) { const a = document.createElement('textarea'); a.value = u.href; document.body.append(a); a.select(); document.execCommand('copy'); a.remove(); } say(place ? T('Ссылка скопирована: она откроет это место') : T('Ссылка скопирована: в ней вся система'));
  },
  watch() { play(); }, back() { stop(true); }, leave() { stop(false); }, close() { sheet.hidden = true; }, take(i) { const x = shelf()[+i]; if (x) { sheet.hidden = true; replace(proper(x.sys), x.sid); } },
  copy(i) { const l = shelf(), x = l[+i]; if (!x) return; l.splice(+i + 1, 0, { sid: Date.now().toString(36), at: Date.now(), sys: { ...copy(x.sys), name: x.sys.name + ' 2' } }); write(SHELF, l); shelfSheet(); },
  bin(i) { const l = shelf(), [x] = l.splice(+i, 1); write(SHELF, l); if (x && x.sid === sid) { sid = null; dirty = true; store(); } binned = x; shelfSheet(); }, unbin() { if (binned) { write(SHELF, [binned, ...shelf()]); binned = null; shelfSheet(); } },
};
let binned = null, sheetOf = null;
for (const e of [side, pill, sheet]) e.addEventListener('click', x => { const b = x.target.closest('[data-act]'); if (!b || b.disabled) return; const [k, v] = b.dataset.act.split(':'); ACTS[k](v, b, x); });
function shelfSheet() {
  sheetOf = shelfSheet; const l = shelf(); sheet.hidden = false; sheet.innerHTML = `<div class="forge-head"><h2>${T('Сохранённые системы')}</h2>${button('close', '', '×', 'x')}</div><div class="cards"><div class="card fresh"><button type="button" data-act="fresh"><i>${icon('plus')}</i><b>${T('Создать систему')}</b><small>${T('Пустая, со звездой как Солнце')}</small></button></div>${l.map((x, i) => `<div class="card"><button type="button" data-act="take:${i}"><canvas width="440" height="200"></canvas><b>${esc(x.sys.name)}</b><small>${T('Планет: {n}', { n: x.sys.planets.length })} · ${new Date(x.at).toLocaleDateString(T.locale, { day: 'numeric', month: 'long' })}</small></button><div>${button('copy:' + i, 'twin', T('Копия'), 'only')}${button('bin:' + i, 'bin', T('Удалить'), 'only')}</div></div>`).join('')}</div>${l.length ? '' : `<p>${T('Здесь появятся ваши системы, когда вы их сохраните')}</p>`}${binned ? `<p>${button('unbin', 'undo', T('Вернуть удалённую'))}</p>` : ''}<p class="forge-note">${T('Системы лежат в этом браузере. Safari стирает их, если не заходить на сайт неделю: сохраните ссылку или файл.')}</p><div class="forge-keep">${button('load', 'open', T('Из файла'))}</div>`;
  sheet.querySelectorAll('.card canvas').forEach((c, i) => { try { plan(c.getContext('2d'), S.clean(l[i].sys), 440, 200); } catch (e) { console.warn(e); } });
}
function plan(g, q, W, H) {      // a system from above, distances by their logarithm
  const s = O.star(q.star), c = GenesisStar.colour(s.kelvin).map(v => Math.round(255 * v)), x = W / 2, y = H / 2, a = q.planets.map(p => p.a), lo = Math.min(...a, 1) / 1.7, hi = Math.max(...a, lo * 4), R = v => 16 + (W / 2 - 34) * Math.log(v / lo) / Math.log(hi / lo); g.fillStyle = '#070b18'; g.fillRect(0, 0, W, H);
  g.lineWidth = 1.2; for (const p of q.planets) { g.strokeStyle = '#ffffff40'; g.beginPath(); g.ellipse(x, y, R(p.a), R(p.a) * .42, 0, 0, 7); g.stroke(); }
  const glow = g.createRadialGradient(x, y, 0, x, y, 46); glow.addColorStop(0, '#fff'); glow.addColorStop(.2, `rgb(${c})`); glow.addColorStop(1, `rgba(${c},0)`); g.fillStyle = glow; g.beginPath(); g.arc(x, y, 46, 0, 7); g.fill();
  for (const p of q.planets) { const of = O.made(p.m, p.r), r = clamp(3.4 * p.r ** .55, 2.5, 13), px = x + R(p.a) * Math.cos(p.f), py = y + R(p.a) * .42 * Math.sin(p.f), l = LOOKS[of === 'rock' && p.water > .3 ? 'twin' : of].split(/,| \d+%/).filter(Boolean), q2 = g.createRadialGradient(px - r * .35, py - r * .4, r * .1, px, py, r); q2.addColorStop(0, l[0]); q2.addColorStop(.6, l[1]); q2.addColorStop(1, l[2]); if (p.ring) { g.strokeStyle = '#e2cfae'; g.lineWidth = 2; g.beginPath(); g.ellipse(px, py, r * 1.9, r * .6, -.3, 0, 7); g.stroke(); } g.fillStyle = q2; g.beginPath(); g.arc(px, py, r, 0, 7); g.fill(); }
}

// ---- the strip: the star, its warm belt and the planets in a row, each can be taken and moved ------------------------------------------
const imgs = {}, img = u => { let i = imgs[u]; if (!i) { i = imgs[u] = new Image(); i.onload = () => draw(); i.src = u; } return i; }, pen = c => { const w = c.clientWidth, h = c.clientHeight, d = Math.min(2, devicePixelRatio || 1); if (!w || !h) return null; if (c.width !== Math.round(w * d) || c.height !== Math.round(h * d)) { c.width = Math.round(w * d); c.height = Math.round(h * d); } const g = c.getContext('2d'); g.setTransform(d, 0, 0, d, 0, 0); g.clearRect(0, 0, w, h); g.font = '12px Geologica,system-ui,sans-serif'; return { g, w, h }; };
const cv = strip.firstChild; let span = [.01, 40], planned = 0; const X = (v, W) => 46 + (W - 70) * Math.log(v / span[0]) / Math.log(span[1] / span[0]), away = (x, W) => span[0] * (span[1] / span[0]) ** clamp((x - 46) / (W - 70), 0, 1);
function draw() { if (!planned && open) planned = requestAnimationFrame(() => { planned = 0; strips(); moonStrip(); stability(); }); }
function strips() {
  const s = O.star(sys.star), z = waters(); if (!drag) { const l = [...sys.planets.map(p => p.a), z[0], z[3]]; span = [Math.max(.004, Math.min(...l) / 1.6), Math.max(...l) * 1.6]; } const q = pen(cv); if (!q) return; const { g, w: W, h: H } = q, y = H * .5, c = GenesisStar.colour(s.kelvin).map(v => Math.round(255 * v));
  const x0 = X(z[0], W), x3 = X(z[3], W), b = g.createLinearGradient(x0, 0, x3, 0), t = v => clamp((X(v, W) - x0) / (x3 - x0), 0, 1); b.addColorStop(0, '#4fd18b00'); b.addColorStop(t(z[1]), '#4fd18b66'); b.addColorStop(t(z[2]), '#4fd18b66'); b.addColorStop(1, '#4fd18b00'); g.fillStyle = b; g.fillRect(x0, 8, x3 - x0, H - 16); if (x3 - x0 > 90) { g.fillStyle = '#bff3d6'; g.textAlign = 'center'; g.fillText(T('вода жидкая'), (x0 + x3) / 2, 20); }
  g.fillStyle = '#ffffff45'; g.fillRect(30, y - .5, W - 44, 1); const glow = g.createRadialGradient(0, y, 4, 0, y, 44); glow.addColorStop(0, '#fff'); glow.addColorStop(.45, `rgb(${c})`); glow.addColorStop(1, `rgba(${c},0)`); g.fillStyle = glow; g.fillRect(0, 0, 44, H);
  const sel = o.now() && o.now().id, busyAt = []; for (const i of sys.planets.map((p, i) => i).sort((a, b) => sys.planets[a].a - sys.planets[b].a)) {
    const p = sys.planets[i], x = X(p.a, W), r = clamp(5 + 6 * Math.log2(1 + p.r), 7, 25), bad = faults.find(f => (f.at === i || f.with === i) && /cross|close|burnt/.test(f.what)), on = sel === 'my-' + p.id || body(sel).p === p; g.strokeStyle = bad ? '#ff6a4d' : '#ffffff80'; g.lineWidth = bad ? 2 : 1; if (p.e > .02) { g.beginPath(); g.moveTo(X(p.a * (1 - p.e), W), y); g.lineTo(X(p.a * (1 + p.e), W), y); g.lineWidth = 3; g.stroke(); }
    const u = paints.get(p.id), im = u && img(u.url); g.globalAlpha = fault(i) ? .3 : 1; if (p.ring) { g.strokeStyle = '#e2cfae'; g.lineWidth = 2; g.beginPath(); g.ellipse(x, y, r * 1.75, r * .5, -.25, 0, 7); g.stroke(); } if (im && im.complete && im.naturalWidth) g.drawImage(im, x - r / .9, y - r / .9, 2 * r / .9, 2 * r / .9); else { g.fillStyle = '#8d97ad'; g.beginPath(); g.arc(x, y, r, 0, 7); g.fill(); } g.globalAlpha = 1;
    if (on || bad) { g.strokeStyle = bad ? '#ff6a4d' : '#fff'; g.lineWidth = 1.6; g.beginPath(); g.arc(x, y, r + 4, 0, 7); g.stroke(); }
    const name = (list.find(w => w.id === 'my-' + p.id) || {}).title || p.n, w2 = g.measureText(name).width / 2, xx = clamp(x, w2 + 2, W - w2 - 2); if (on || !busyAt.some(([a, b]) => xx - w2 < b + 6 && xx + w2 > a - 6)) { busyAt.push([xx - w2, xx + w2]); g.fillStyle = on ? '#fff' : '#c5cfe4'; g.textAlign = 'center'; g.fillText(name, xx, H - 8); }
  }
}
const hit = (e, W) => { const r = cv.getBoundingClientRect(), x = e.clientX - r.left; let best = null, d = 26; for (const p of sys.planets) { const q = Math.abs(X(p.a, W) - x); if (q < d) { d = q; best = p; } } return { p: best, x }; };
cv.addEventListener('pointerdown', e => { const W = cv.clientWidth, { p, x } = hit(e, W); if (!p) { if (x < 44) o.choose(STAR); return; } drag = { p: p.id, x, off: X(p.a, W) - x, moved: false }; cv.setPointerCapture(e.pointerId); e.preventDefault(); });
cv.addEventListener('pointermove', e => { const W = cv.clientWidth; if (!drag) { cv.style.cursor = hit(e, W).p ? 'grab' : ''; return; } const x = e.clientX - cv.getBoundingClientRect().left; if (!drag.moved && Math.abs(x - drag.x) < 5) return; drag.moved = true; const p = sys.planets.find(p => p.id === drag.p); if (p) edit(() => { p.a = +away(x + drag.off, W).toPrecision(4); }, true, 'a'); });
for (const n of ['pointerup', 'pointercancel']) cv.addEventListener(n, () => { if (!drag) return; const d = drag; drag = null; if (d.moved) { gesture = false; tell(); settle(true); } o.choose('my-' + d.p); draw(); });
function moonStrip() {
  const c = side.querySelector('.forge-moons'), w0 = o.now(), { p, m } = w0 ? body(w0.id) : {}; if (!c || !p) return; const q = pen(c); if (!q) return; const { g, w: W, h: H } = q, s = O.star(sys.star), R = p.r * O.RE, near = O.roche(p), far = O.leash(p, s.mass), lo = R, hi = Math.max(far * 1.5, near * 2, ...p.moons.map(m => m.a * 1.1)), at = v => 34 + (W - 48) * Math.log(v / lo) / Math.log(hi / lo), y = H * .46, i = sys.planets.indexOf(p); moonStrip.at = at;
  const zone = (a, b) => { g.fillStyle = '#e0452f38'; g.fillRect(a, 4, b - a, H - 24); }; zone(at(R), at(near)); zone(at(far), W); g.fillStyle = '#ff7a5c'; g.fillRect(at(near), 4, 1, H - 24); g.fillRect(at(far), 4, 1, H - 24); g.fillStyle = '#ffb39f'; g.textAlign = 'left'; g.fillText(T('кольцо'), Math.min(at(near) - 2, at(R) + 2), H - 5); g.textAlign = 'right'; g.fillText(T('улетит'), W - 2, H - 5); g.fillStyle = '#ffffff45'; g.fillRect(28, y, W - 34, 1);
  const face = (id, x, r, dim) => { const u = paints.get(id), im = u && img(u.url); g.globalAlpha = dim ? .35 : 1; if (im && im.complete && im.naturalWidth) g.drawImage(im, x - r / .9, y - r / .9, 2 * r / .9, 2 * r / .9); g.globalAlpha = 1; }; face(p.id, 6, 26);
  p.moons.forEach((n, k) => { const x = at(n.a), r = clamp(3 + 5 * Math.sqrt(n.r / 1737), 4, 13), bad = fault(i, k); face(n.id, x, r, bad); if (n === m || bad) { g.strokeStyle = bad ? '#ff6a4d' : '#fff'; g.lineWidth = 1.5; g.beginPath(); g.arc(x, y, r + 3, 0, 7); g.stroke(); } });
  if (!c.wired) { c.wired = true; c.addEventListener('click', e => { const { p } = body(o.now().id), x = e.clientX - c.getBoundingClientRect().left, n = p.moons.map(n => [Math.abs(moonStrip.at(n.a) - x), n]).sort((a, b) => a[0] - b[0])[0]; if (x < 34) o.choose('my-' + p.id); else if (n && n[0] < 24) o.choose('my-' + n[1].id); }); }
}

// ---- does it hold ---------------------------------------------------------------------------------------------------------------------------
const age = y => y < 1 ? T('{n} сут', { n: T.num(Math.max(1, Math.round(y * 365))) }) : y < 1e4 ? T.n(Math.round(y), 'год') : y < 1e6 ? T('{n} тыс. лет', { n: sig(y / 1e3) }) : T('{n} млн лет', { n: sig(y / 1e6), w: T.num(Math.round(y / 1e4)) }), called = (i, l = sys.planets) => { const p = l[i]; return p ? (list.find(w => w.id === 'my-' + p.id) || {}).title || p.n : ''; };
function stability() {
  if (!open) return; const alive = sys.planets.map((p, i) => i).filter(i => !fault(i)), name = i => called(alive[i]), now = faults.find(f => /burnt|ring|lost/.test(f.what)), v = verdict; let kind = 'ok', text, act = '';
  if (film) { kind = film.over ? 'bad' : 'run'; text = film.text || T('Прошло {t}', { t: age(film.years) }); act = `${button('back', 'undo', T('Вернуть как было'))}${film.over ? button('leave', '', T('Оставить так')) : ''}`; }
  else if (!sys.planets.length) text = T('Добавьте первую планету');
  else if (!refused && v && v.events && v.events.length && (v.done || v.fate === 'breaks')) { const e = v.events.find(e => e.what !== 'meet') || v.events[0]; kind = 'bad'; text = T({ out: '{a}: улетит из системы через {t}', star: '{a}: упадёт на звезду через {t}', merge: '{a} и {b} столкнутся через {t}', meet: '{a} и {b} сойдутся слишком близко через {t}' }[e.what], { a: name(e.at), b: name(e.with), t: age(e.t) }); act = button('watch', '', T('Посмотреть')); }
  else if (now) { kind = 'warn'; const p = sys.planets[now.at]; text = now.what === 'burnt' ? T('{a}: звезда её сожжёт', { a: called(now.at) }) : T(now.what === 'ring' ? '{a}: спутник разорван, теперь это кольцо' : '{a}: спутник улетит', { a: called(now.at) }); }
  else if (refused && v && v.done) { const l = refused.sys.planets, e = refused.verdict.events.find(e => e.what !== 'meet') || refused.verdict.events[0]; text = T({ out: 'Орбиты сдвинуты: {a} улетела бы из системы через {t}', star: 'Орбиты сдвинуты: {a} упала бы на звезду через {t}', merge: 'Орбиты сдвинуты: {a} и {b} столкнулись бы через {t}', meet: 'Орбиты сдвинуты: {a} и {b} сошлись бы слишком близко через {t}' }[e.what], { a: called(e.at, l), b: called(e.with, l), t: age(e.t) }); act = button('watch', '', T('Посмотреть')); }
  else if (!v || refused) { kind = 'run'; text = T(refused ? 'Ищу устойчивую орбиту…' : 'Проверяю орбиты…'); }
  else if (!v.done) { kind = 'run'; text = T('Проверяю орбиты: {t}, пока держится', { t: age(v.years) }); }
  else text = T('Устойчива: {t} без столкновений', { t: age(v.years) });
  const paint = busy && !film ? `<small>${T('Рисую поверхность…')}</small>` : '', h = `<i class="${kind}"></i><span>${esc(text)}${paint}</span>${act}`; if (stability.h !== h) pill.innerHTML = stability.h = h;
}
// What the pulls will do, shown in some seconds: the same count as in the worker, its orbits drawn as they change.
let film = null;
function play() {
  rebase(); const src = refused || { sys, verdict }, e = src.verdict.events.find(e => e.what !== 'meet') || src.verdict.events[0], alive = src.sys.planets.map(copy), was = copy(sys), q = { star: sys.star, planets: alive }, sim = O.future(q, { orbits: 1e6 }), first = Math.min(...alive.map(p => S.days(sys, p))), end = Math.max(e.t * 365.25 * 1.03, first * 30); o.choose(STAR);
  film = { was, sim, years: 0, over: false, text: '' }; const me = film, t0 = performance.now(), base = day; let told = 0;
  const angle = f => { const [x, y] = f.x, [u, v] = f.v, mu = O.G * (O.star(sys.star).mass + f.m * O.EARTH), r = Math.hypot(x, y), k = (u * u + v * v - mu / r) / mu, d = (x * u + y * v) / mu, ex = k * x - d * u, ey = k * y - d * v, ec = Math.hypot(ex, ey), a = 1 / (2 / r - (u * u + v * v) / mu), w = ec > 1e-6 ? Math.atan2(ey, ex) : 0, E = Math.atan2((x * u + y * v) / Math.sqrt(mu * Math.abs(a)), 1 - r / a); return { a, e: Math.min(ec, .97), w, f: E - ec * Math.sin(E) }; };
  (function step() {
    if (film !== me) return; const u = Math.min(1, (performance.now() - t0) / 14e3), until = end * u ** 1.6; sim.run(14, until); me.years = sim.t / 365.25; me.over = u >= 1 && sim.t >= until * .999 || sim.done;
    const next = { ...was, planets: sim.frame().flatMap(f => { const src = f.ids.map(i => alive[i]).sort((a, b) => b.m - a.m)[0], k = angle(f); if (!(k.a > 0) || k.a > 400) return []; const [lo, hi] = O.limits(f.m); return [{ ...src, m: f.m, r: f.ids.length > 1 ? clamp(src.r * Math.cbrt(f.m / src.m), lo, hi) : src.r, ...k }]; }) };
    epoch = day; const gone = next.planets.length !== (me.n ?? alive.length); me.n = next.planets.length; sys = next; faults = gone ? O.check(sys) : faults; send(!gone);
    if (sim.events.length > told) { const x = sim.events[told++]; if (x.what !== 'meet') { const n = i => (alive[i] || {}).n || ''; me.text = T({ out: '{a}: улетает из системы, прошло {t}', star: '{a}: падает на звезду, прошло {t}', merge: '{a} и {b} столкнулись, прошло {t}' }[x.what], { a: n(x.at), b: n(x.with), t: age(x.t) }); } } draw();
    if (me.over) { sys = S.clean(sys); send(false); refresh(); return; } setTimeout(() => requestAnimationFrame(step), 0);
  })();
}
function stop(back) { if (!film) return; const f = film; film = null; if (back) sys = f.was; else { past.push(f.was); ahead = []; dirty = true; } epoch = day; settle(true); panel(); }

// ---- the tab opens and closes ------------------------------------------------------------------------------------------------------------------
let running = 0, before = 0, rushed = 0;
function run(t) {
  running = 0; if (!open) return; const v = view(), w = o.now(), dt = Math.min(.1, (t - before) / 1000); before = t;
  // Over the star the planets go round by themselves: the viewer runs its date (`rush`) and the camera stays among the stars. At a planet the panel of the day sets the speed.
  let days = 0; if (v && there() && w && w.id === STAR && !o.calm && !document.hidden) { const s = v.state(); if (s.body === STAR && s.distance > 5 * w.radiusKm * 1e3) days = pace(); }
  if (days) held = true; if (!v || !v.rush) { if (days) { day += days * dt; v.time(day); } } else { if (days !== rushed) v.rush(rushed = days); if (held && there()) day = v.jd; }
  running = requestAnimationFrame(run);
}
const forge = {
  get worlds() { return list; }, system: () => system(), star: STAR, get film() { return !!film; },
  show(w) { const first = !open; open = true; for (const e of [side, pill, strip]) e.hidden = false; o.box.classList.add('mine'); if (film && w.id !== STAR) stop(true); if (first) { before = performance.now(); settle(true); } if (!running) running = requestAnimationFrame(run); panel(); paintGrounds(); },
  hide() { if (!open) return; if (film) stop(true); open = false; endTale(); for (const e of [side, pill, strip, sheet, tip]) e.hidden = true; o.box.classList.remove('mine', 'looking'); cancelAnimationFrame(running); running = 0; thinker.tell({ stop: true }); rebase(); store(); if (held) { held = false; const v = view(); if (v && rushed) v.rush(rushed = 0); if (v) v.time(real()); day = epoch = real(); } },
  async load(text) {
    let q; try { q = proper(await S.decode(text)); } catch (e) { say(T('Ссылка повреждена или сделана в более новой версии сайта')); throw e; }
    rename(q); if (S.alike(q, sys)) return true;      // the page was only opened again: the past of the system and its place on the shelf stay
    const own = dirty && sys.planets.length > 0, laid = own && shelve(true); leaveTask(); past = [sys]; ahead = []; sys = q; forget(); sid = null; dirty = true; epoch = day; store(); await code(); faults = O.check(sys); refresh(); if (open) settle(true); if (laid) say(T('Ваша прежняя система лежит в «Моих системах»')); return false;
  },
  async address(id, place) { return linked(await code(S.advance(copy(sys), day - epoch)), id, place); }, at: (id, place) => coded.text && linked(coded.text, id, place), ready,
  speak() { rename(sys); learn(); store(); note(); side.setAttribute('aria-label', T('Мои системы')); stability.h = ''; refresh(); panel(); if (!sheet.hidden && sheetOf) sheetOf(); }, get state() { return sys; }, edit, body, get faults() { return faults; }, get verdict() { return verdict; }, get made() { return made; }, act: (k, v) => ACTS[k](v)
};
new ResizeObserver(draw).observe(strip); addEventListener('pagehide', () => { if (open) { rebase(); store(); } });
addEventListener('keydown', e => { if (!open || !(e.metaKey || e.ctrlKey) || e.key.toLowerCase() !== 'z' || /text/.test(e.target.type)) return; e.preventDefault(); e.shiftKey ? travel(ahead, past) : travel(past, ahead); });
faults = O.check(sys); list = worlds(); await code().catch(e => console.warn(e)); return forge;
};
