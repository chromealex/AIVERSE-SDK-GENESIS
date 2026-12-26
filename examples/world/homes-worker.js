// Looks for a house of a people, one try at a time (Homes.cpp). Who gives out the tries and keeps what is found: homes-pool.js.
// {wasm, ease} first. {key, numbers, who} -> {key, name}. {job, numbers, who, year, attempt, plot, early, trials} -> {job, plot}, {job, early} where asked for, a rough one as soon as something stands, {job, found, house, heap: bytes of its memory} at the end.
// {job, numbers, who, year, village: {land}} -> {job, plan: {head, plots, tail, kinds, houses, aloft, people}}, null where nobody lives up in the trees; {..., village: {kind, number, trials}} -> {job, house}: a house of that kind (Village.cpp).
// {job, numbers, who, later: {moons}} -> {job, plan: {lights, ages: [{from, engines, town}]}}, null where nobody ever has kilns; {..., later: {town, number, trials}} -> {job, house, root, told: {kind, from, engines, net, heads, high, wide, land, count, quarter, grows, grown, means, built, sky}}: a building of that age, null: none that stands or pays (LaterYard.cpp); {..., later: {town, root, number}}: the same house for others, root as it came with it.
// {job, numbers, plants: {tries}} -> {job, lines}: the plants the planet chooses (Sowing.cpp), text; {key, numbers, plants: true} -> {key, name}: under what name they are kept, empty: it has none.
// {stop: true} drops the try at hand -> {job, stopped}; {pause: true} rests, {pause: false} goes on. ease: how long it rests for each stretch of work, 0: not at all.
'use strict';
importScripts('homes.js' + self.location.search);
let begin, turn = 0, still = false, ease = 0;
const module_ = wasm => GenesisHomes({ locateFile: (f, at) => at + f + self.location.search, ...(wasm ? { instantiateWasm: (has, ok) => { WebAssembly.instantiate(wasm, has).then(i => ok(i, wasm)); return {}; } } : {}) });
const ready = new Promise(ok => { begin = ok; });      // what is asked before the module is here waits for it
const rest = ms => new Promise(ok => setTimeout(ok, ms)), gate = new MessageChannel(); let through = null; gate.port1.onmessage = () => through();
const breath = () => new Promise(ok => { through = ok; gate.port2.postMessage(0); });      // a timer costs 4 ms each time, a tenth of all work
onmessage = async e => {
  const m = e.data; if ('wasm' in m) { ease = m.ease || 0; module_(m.wasm).then(begin, x => postMessage({ dead: x.message || String(x) })); return; } if (m.pause !== undefined) { still = m.pause; return; }
  if (m.stop) { ++turn; return; } const own = m.job ? ++turn : turn;
  try {
    const g = await ready, text = s => { const b = new TextEncoder().encode(s + '\0'), p = g._malloc(b.length); g.HEAPU8.set(b, p); return p; }, take = () => { const n = g._homes_take(), at = g._homes_bytes(); return g.HEAPU8.slice(at, at + n); };
    const bytes = b => { const p = g._malloc(b.length); g.HEAPU8.set(b, p); return p; }, part = i => { const n = g._village_part(i), at = g._village_bytes(); return g.HEAPU8.slice(at, at + n); };
    const work = async (step, n) => { for (let over = 0; !over;) { const t = performance.now(); over = step(n); const ms = performance.now() - t; n = Math.max(1, Math.min(400, Math.round(n * Math.min(2, 30 / Math.max(ms, 1))))); await (ease ? rest(ms * ease) : breath()); while (still && own === turn) await rest(300); if (own !== turn) return false; } return true; };
    if (m.village) {      // years of a village, or one of its houses (Village.cpp)
      const p = text(m.numbers), who = text(m.who); let may; try { may = g._village_open(p, who, m.year); } finally { g._free(p); g._free(who); } const end = o => postMessage({ job: m.job, heap: g.HEAPU8.length, ...o });
      if (m.village.land) {
        if (may) { const at = bytes(m.village.land); may = g._village_begin(at, m.village.land.length); g._free(at); } if (!may) return end({ plan: null }); if (!await work(() => g._village_step(), 1)) return postMessage({ job: m.job, stopped: true });
        const n = g._village_plan(), kinds = Array.from({ length: g._village_kinds() }, (_, i) => { const at = g._village_kind(i); return g.HEAPU8.slice(at, at + 80); }); return end({ plan: g._village_houses(1) ? { head: part(-1), plots: Array.from({ length: n }, (_, i) => part(i)), tail: part(n), kinds, houses: g._village_houses(0), aloft: g._village_houses(1), people: g._village_people() } : null });
      }
      const at = bytes(m.village.kind); g._village_seek(at, m.village.number, m.village.trials); g._free(at); if (!await work(n => g._village_try(n), 4)) return postMessage({ job: m.job, stopped: true }); const n = g._village_take(), b = g._village_bytes(); return end({ house: n ? g.HEAPU8.slice(b, b + n) : null });
    }
    if (m.plants) {
      const p = text(m.numbers); try { if (!m.job) return postMessage({ key: m.key, name: g.UTF8ToString(g._sowing_name(p)) }); g._sowing_begin(p, m.plants.tries || 0); } finally { g._free(p); }
      if (!await work(n => g._sowing_step(n), 20)) return postMessage({ job: m.job, stopped: true }); return postMessage({ job: m.job, heap: g.HEAPU8.length, lines: g.UTF8ToString(g._sowing_lines()) });
    }
    if (m.later) {      // years of a people up to its engines, or one of the buildings of an age (LaterYard.cpp)
      const end = o => postMessage({ job: m.job, heap: g.HEAPU8.length, ...o }), stopped = () => postMessage({ job: m.job, stopped: true });
      if (!m.later.town) {
        const p = text(m.numbers), who = text(m.who); let may; try { may = g._later_open(p, who, m.later.moons || 0); } finally { g._free(p); g._free(who); } if (!may) return end({ plan: null }); if (!await work(() => g._later_step(), 1)) return stopped();
        const lit = g._later_lights(), from_ = lit && g._later_lit(), lights = lit ? g.HEAPU8.slice(from_, from_ + lit) : null;
        return end({ plan: g._later_ages() ? { lights, ages: Array.from({ length: g._later_ages() }, (_, i) => { const at = g._later_age(i), town = g.HEAPU8.slice(at, at + g._later_size()), [from, engines, grown] = new Float64Array(town.buffer, 0, 3); const kits = Array.from({ length: g._later_kits() }, (_, k) => { const n = g._later_kit(i, k), b = n && g._later_lit(), house = n ? g.HEAPU8.slice(b, b + n) : null, [use, wide, high, share] = [0, 1, 2, 3].map(q => g._later_kit_told(q)); return { kind: ['market', 'yard', 'among', 'work', 'rim'][use - 4], wide, high, share, house }; }).filter(t => t.house); return { from, engines, grown, town, kits, folk: town.slice(g._later_folk(), g._later_folk() + g._later_folk_size()) }; }) } : null });
      }
      const at = bytes(m.later.town), like = m.later.root && bytes(m.later.root); if (like) { g._later_kin(at, like, m.later.number); g._free(like); } else g._later_seek(at, m.later.number, m.later.trials); g._free(at); if (!await work(n => g._later_try(n), 4)) return stopped(); const n = g._later_take(), b = n && g._later_bytes(), [from, engines, net, heads, high, wide, land, use, count, quarter, grows, grown, means, built, sky] = Array.from({ length: 15 }, (_, k) => g._later_told(k));
      return end({ house: n ? g.HEAPU8.slice(b, b + n) : null, told: { kind: ['house', 'hall', 'vats', 'water'][use], from, engines, net, heads, high, wide, land, count, quarter, grows, grown, means, built, sky }, root: !like && n && m.later.number < 4 ? (r => g.HEAPU8.slice(r, r + g._later_root_size()))(g._later_root()) : null });
    }
    const p = text(m.numbers), who = text(m.who); try {
      if (!m.job) return postMessage({ key: m.key, name: g.UTF8ToString(g._homes_name(p, who)) }); g._homes_people(p, who); g._homes_begin(who, m.year, m.attempt, m.trials || 0); if (m.plot) postMessage({ job: m.job, plot: take() });
    } finally { g._free(p); g._free(who); }
    let early = !m.early, over = 0, n = 4, done = 0, next = 100; while (!over) {      // portions of some 30 ms, so that a word to stop is heard
      const t = performance.now(); over = g._homes_step(n); done += n; const ms = performance.now() - t; n = Math.max(1, Math.min(400, Math.round(n * Math.min(2, 30 / Math.max(ms, 1))))); await (ease ? rest(ms * ease) : breath()); while (still && own === turn) await rest(300);
      if (own !== turn) return postMessage({ job: m.job, stopped: true }); if (!early && !over && done >= next) { const n = g._homes_rough(), at = g._homes_bytes(); next = done * 1.6; if (n) { early = true; postMessage({ job: m.job, early: g.HEAPU8.slice(at, at + n) }); } }      // a rough one by a seventh of the way: what stands then is seldom the last word, but it is theirs
    }
    const found = g._homes_found(); postMessage({ job: m.job, found, house: found > 0 ? take() : null, heap: g.HEAPU8.length });
  } catch (x) { postMessage({ job: m.job, key: m.key, why: x.message || String(x) }); }
};
