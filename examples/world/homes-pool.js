// The houses of a people, looked for on all cores that can be spared, and kept for the next visit, one people a visitor (src/Own.h).
//
//   const homes = GenesisHomesPool({ at: 'world/', pair: '', wasm, lean });      // wasm: homes.wasm compiled, or a promise of it; count, tries, trials: for tests
//   const order = homes.ask({ numbers, who, year }, m => ...);      // {plot} at first, {houses, stage} each time there are better ones: 'early' the first that stands, 'some' a try is over, 'done' all of them; {stage: 'nobody' or 'none'}
//   homes.ask({ numbers, who, year, ahead: true });      // before anybody flies there: only while nothing else is asked for
//   homes.ask({ numbers, who, year, village: async () => bytes }, tell);      // a whole village up in the trees (Village.h): bytes of the ground it stands on, asked for only if it is not kept, null: no village there. {houses, stage}: 'plot' while
//                                                                         // ground marked out still stands for some of them, 'some', 'done'; {stage: 'nobody'} where these do not live up there
//   homes.ask({ numbers, who, year, later: true, moons }, tell);      // what they build once they have kilns, and once engines drive their towns (Later.h): asked for beside their houses, it goes behind them. {lights: bytes of the light on their ways (Found.h) or null, houses, later: [{kind, from, engines, net, heads, high, wide, land, count, quarter, grows, grown, house}], stage}: kind: house, hall, vats, water; count: so many of it for `quarter` heads; grows: years till it is of use; grown: that age began with walls that are planted;
//                                                              // houses: those of the last age that has begun by then, a file as the one of homes; later: all there are by then, kilns first, each with its own bytes; 'some', 'done'; {stage: 'none', from: [years]} where that age is still to come, 'nobody' where it never does
//   order.leave();                                       // nobody looks any more: it goes on behind all others, on a phone it ends
//
// Every try has luck of its own (homes_begin) and knows nothing of the others, so each core takes a whole one and nothing is lost. How many there are is fixed: what a visitor
// gets in the end does not depend on their computer, only how soon. The tries of who is being flown to go first, and the first of them before the second.
(() => {
'use strict';
const TRIES = 5, LINE = 6, MOST = 60, ROUGH = 300, FINE = 3000, RISE = 7, OWN = 4, SOUGHT = 4000;      // forms of a house that a place has, a search for each; orders in line; places kept; trials for a house of a village, so that all of it stands soon, and then so that it is a good one; buildings of an age, each with luck of its own: OWN houses, then the hall, the vats and the water; trials for a house
const once = q => new Promise(ok => { q.onsuccess = () => ok(q.result); q.onerror = q.onblocked = () => ok(null); });
const join = list => { const all = new Uint8Array(list.reduce((n, a) => n + a.length, 0)); let at = 0; for (const a of list) { all.set(a, at); at += a.length; } return all; };
/// Those of a village are of one worth: what a try left far behind the best is not built. The same tries give the same houses in whatever order they ended.
const good = tries => { const by = tries.filter(t => t.house).sort((a, b) => b.found - a.found || a.k - b.k); return by.filter(t => t.found > by[0].found * .2); };
/// Cores for it: a page needs one for its pictures and some for the ground. On a phone one: each takes some 50 MB, and it gets warm.
const cores = (lean, n = navigator.hardwareConcurrency || 4) => lean ? 1 : Math.max(1, Math.min(8, Math.floor(n * .75) - 1));

window.GenesisHomesPool = ({ at = '', pair = '', wasm = null, lean = false, count = cores(lean), tries = TRIES, trials = 0 } = {}) => {
  let base = null, next = 0, still = false, idle = 0; const orders = [], crew = [], keys = new Map(), store = () => base = base || new Promise(ok => { try { const q = indexedDB.open('genesis.homes', 1); q.onupgradeneeded = () => q.result.createObjectStore('homes', { keyPath: 'key' }); once(q).then(b => { if (b) b.onversionchange = () => b.close(); ok(b); }); setTimeout(ok, 2000, null); } catch (_) { ok(null); } });      // no room for it in this browser: they are looked for anew; a store that does not open holds nobody up
  const kept = async key => { const b = await store(); try { return b && await once(b.transaction('homes').objectStore('homes').get(key)); } catch (_) { return null; } };
  const keep = async o => { const b = await store(); if (b) try { const s = b.transaction('homes', 'readwrite').objectStore('homes'), row = { key: o.key, tries: [...o.done.values()], when: Date.now() }, all = await once(s.getAllKeys()); s.put(row); if (all && all.length >= MOST) { const rows = await once(s.getAll()); if (rows) rows.filter(r => r.key !== o.key).sort((a, b) => b.when - a.when).slice(MOST - 1).forEach(r => s.delete(r.key)); } } catch (_) {} };
  // A village: first its years are told, by one of the crew, then every kind of its houses is looked for, twice. What stands is the file of it with the best of each kind there is by now.
  const sorts = o => o.done.has(0) && o.done.get(0).plan ? o.done.get(0).plan.kinds.length : 0, told = o => { const n = sorts(o); o.all = 1 + n + (n ? o.done.get(0).plan.kinds.filter(k => new Float64Array(k.slice().buffer)[9] > 0).length : 0); };      // what stands in other years only stays rough; the commonest come first
  const stood = o => { const n = sorts(o), over = full(o); if (!n) { if (over) o.tell({ stage: 'nobody' }); return; } const p = o.done.get(0).plan, of = i => [o.done.get(1 + n + i), o.done.get(1 + i)].find(t => t && t.house), all = p.kinds.every((_, i) => o.done.has(1 + i) || o.done.has(1 + n + i)); o.shown = true; o.tell({ houses: join([p.head, ...p.plots.map((b, i) => i < n && of(i) ? of(i).house : b), p.tail]), stage: over ? 'done' : all ? 'some' : 'plot', village: { houses: p.houses, aloft: p.aloft, people: p.people } }); };
  // What is built with kilns and with engines: first the years are told, once for all of them, then RISE buildings of each age that has begun. It is kept without a year: who comes back in a later one has the first of them already.
  const begun = o => { const p = o.done.get(0), ages = p && p.plan ? p.plan.ages.filter(a => a.from <= o.year) : []; if (p) o.all = 1 + ages.length * RISE; return ages; };
  const risen = o => { const ages = begun(o), over = full(o), of = (i, from, to) => Array.from({ length: to - from }, (_, n) => o.done.get(1 + i * RISE + from + n)).filter(t => t && t.house), own = ages.map((_, i) => good(of(i, 0, OWN))), all = own.map((l, i) => l.length ? [...l, ...of(i, OWN, RISE)] : l), last = own.filter(l => l.length).pop(), p_ = o.done.get(0), lights = p_ && p_.plan && p_.plan.lights || null; if (last) { o.shown = true; o.tell({ lights, houses: join(last.map(t => t.house)), later: all.flat().map(t => ({ ...t.told, house: t.house })), stage: over ? 'done' : 'some' }); } else if (over) { const p = o.done.get(0).plan; o.tell(p ? { lights, stage: 'none', from: p.ages.map(a => a.from) } : { stage: 'nobody' }); } };
  const full = o => { for (let k = 0; k < o.all; k++) if (!o.done.has(k)) return false; return true; };
  const task = (o, k) => { if (o.later) { if (!k) return { later: { moons: o.moons } }; const i = Math.floor((k - 1) / RISE); return { later: { town: begun(o)[i].town, number: (k - 1) % RISE, trials: SOUGHT } }; } if (!o.village) return { attempt: k, trials, plot: !o.shown && !k }; if (!k) return { village: { land: o.land } }; const n = sorts(o), i = (k - 1) % n; return { village: { kind: o.done.get(0).plan.kinds[i], number: i, trials: k > n ? FINE : ROUGH } }; };
  const show = o => { if (o.later) return risen(o); if (o.village) return stood(o); const list = good([...o.done.values()]), over = full(o); if (list.length) { o.shown = true; o.tell({ houses: join(list.map(t => t.house)), stage: over ? 'done' : 'some' }); } else if (over) o.tell({ stage: 'none' }); };
  const end = o => { const i = orders.indexOf(o); if (i >= 0) orders.splice(i, 1); };
  /// The buildings of the age they live in come before those of an earlier one, which are the old quarters of the same town.
  const nth = (o, n) => !o.later || !n ? n : o.all - RISE - Math.floor((n - 1) / RISE) * RISE + (n - 1) % RISE;
  const spare = o => { for (let n = 0; n < o.all; n++) { const k = nth(o, n); if (!o.done.has(k) && !crew.some(c => c.job && c.job.o === o && c.job.k === k)) return k; } return -1; };
  // The first house comes before all. Once there is one, the late buildings of that age go before better houses: they are most of the town by then. Nothing is broken off for that.
  const turn = o => !o.rank && o.shown && !o.village ? .7 : o.rank, line = () => orders.filter(o => o.key).sort((a, b) => turn(a) - turn(b) || a.id - b.id);
  const hire = () => { const w = new Worker(at + 'homes-worker.js' + pair), c = { w, job: null, off: false }; crew.push(c); w.onmessage = e => heard(c, e.data); w.onerror = e => lost(c, e.message || 'did not load'); Promise.resolve(wasm).catch(() => null).then(m => w.postMessage({ wasm: m, ease: lean ? .5 : 0 })); if (still) w.postMessage({ pause: true }); return c; };
  const lost = (c, why) => { if (c.off) return; c.off = true; c.w.terminate(); crew.splice(crew.indexOf(c), 1); console.warn('homes: ' + why); for (const f of keys.values()) f(''); keys.clear(); if (c.job) { const o = c.job.o; if (++o.failed > 2) { end(o); o.tell({ stage: 'none', why }); } } pump(); };
  const heard = (c, m) => {
    if (m.dead !== undefined) return lost(c, m.dead); if (m.key !== undefined) { const f = keys.get(m.key); keys.delete(m.key); if (m.why) console.warn('homes: ' + m.why); return f && f(m.name || ''); } const j = c.job; if (!j || m.job !== j.id) return; const o = j.o;
    if (m.plot) { if (!o.shown) o.tell({ plot: m.plot }); return; } if (m.early) { if (!o.shown) { o.shown = true; o.tell({ houses: m.early, stage: 'early' }); } return; } c.job = null; if (m.why) { if (++o.failed > 2) { end(o); o.tell({ stage: 'none', why: m.why }); } return pump(); } if (m.stopped) return pump();
    api.heap = Math.max(api.heap, m.heap || 0); o.done.set(j.k, { k: j.k, found: m.told ? m.told.net : m.found, house: m.house, plan: m.plan, ...(m.told && { told: m.told }) }); if (o.village && !j.k) { o.land = null; told(o); } if (o.later) begun(o); keep(o); show(o); if (full(o)) end(o); pump();
  };
  const pump = () => {
    clearTimeout(idle); const want = line(), first = want[0]; let open = 0; for (const o of want) for (let k = 0; k < o.all; k++) if (!o.done.has(k)) ++open; while (crew.length < Math.min(count, open)) hire();
    for (const o of want) for (let k = spare(o), c; k >= 0 && (c = crew.find(c => !c.job)); k = spare(o)) { c.job = { o, k, id: ++next }; c.w.postMessage({ job: c.job.id, numbers: o.numbers, who: o.who, year: o.year, ...task(o, k) }); }
    // Who is being flown to does not wait for those left behind or asked for ahead: their youngest tries make room.
    if (first && turn(first) < 1) { let need = 0; for (let k = 0; k < first.all; k++) if (!first.done.has(k) && !crew.some(c => c.job && c.job.o === first && c.job.k === k)) ++need; const others = crew.filter(c => c.job && c.job.o.rank > Math.max(first.rank, .6) && !c.job.out).sort((a, b) => b.job.id - a.job.id), going = crew.filter(c => c.job && c.job.out).length; others.slice(0, Math.max(0, need - going)).forEach(c => { c.job.out = true; c.w.postMessage({ stop: true }); }); }
    if (!orders.length) idle = setTimeout(() => { for (const c of crew.splice(0)) { c.off = true; c.w.terminate(); } }, 3000);      // their memory goes back
  };
  const named = o => new Promise(ok => { const id = ++next; keys.set(id, ok); (crew[0] || hire()).w.postMessage({ key: id, numbers: o.numbers, who: o.who }); });
  const begin = async o => { const name = await named(o); if (!orders.includes(o)) return; if (!name) { end(o); o.tell({ stage: 'nobody' }); return pump(); } const key = name + (o.later ? '.later' : (o.village ? '.village.' : '.') + o.year) + (trials ? '.' + trials : ''), had = await kept(key); if (!orders.includes(o)) return; if (had) for (const t of had.tries) if (o.village || o.later || t.k < tries) o.done.set(t.k, t);
    if (o.village) { if (o.done.has(0)) told(o); else { o.done.clear(); o.land = await Promise.resolve().then(o.village).catch(e => { console.warn('homes: ' + e.message); return null; }); if (!orders.includes(o)) return; if (!o.land) { end(o); o.tell({ stage: 'nobody' }); return pump(); } } }
    if (o.later) begun(o); o.key = key; if (o.done.size) show(o); if (full(o)) end(o); pump(); };
  const pause = () => { if (still === document.hidden) return; still = document.hidden; for (const c of crew) c.w.postMessage({ pause: still }); }; document.addEventListener('visibilitychange', pause); still = document.hidden;
  const leave = o => { if (!orders.includes(o) || o.rank >= 1) return; o.tell = () => {}; o.rank = 2; if (lean) { end(o); for (const c of crew) if (c.job && c.job.o === o) { c.job.out = true; c.w.postMessage({ stop: true }); } } pump(); };
  const api = {
    count, tries, heap: 0,      // heap: the most memory one of them took, bytes
    ask({ numbers, who = '', year = 0, ahead = false, village = null, later = false, moons = 0 }, tell = () => {}) {
      const same = orders.find(o => o.numbers === numbers && o.who === who && (o.year === year || later) && !o.village === !village && !o.later === !later); if (same) { if (!ahead) { same.year = year; if (later) begun(same); same.tell = tell; same.rank = later ? .5 : 0; same.shown = false; if (same.done.size) show(same); pump(); } return { leave: () => ahead || same.tell !== tell || leave(same) }; }
      const o = { id: ++next, numbers, who, year, rank: ahead ? 1 : later ? .5 : 0, tell, key: '', done: new Map(), shown: false, failed: 0, village, later, moons, land: null, all: village || later ? 1 : tries }; orders.push(o);
      const last = orders.filter(o => o.rank).sort((a, b) => b.rank - a.rank || a.id - b.id); while (orders.length > LINE && last.length) { const x = last.shift(); if (x !== o) end(x); } begin(o); return { leave: () => ahead ? undefined : leave(o) };
    },
    close() { orders.length = 0; clearTimeout(idle); if (base) base.then(b => b && b.close()); document.removeEventListener('visibilitychange', pause); for (const c of crew.splice(0)) { c.off = true; c.w.terminate(); } }
  }; return api;
};
})();
