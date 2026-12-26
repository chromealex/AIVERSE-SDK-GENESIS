// Looks for a house of a people, one try at a time (Homes.cpp). Who gives out the tries and keeps what is found: homes-pool.js.
// {wasm, ease} first. {key, numbers, who} -> {key, name}. {job, numbers, who, year, attempt, plot, trials} -> {job, plot}, {job, early} once something stands, {job, found, house, heap: bytes of its memory} at the end.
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
    const p = text(m.numbers), who = text(m.who); try {
      if (!m.job) return postMessage({ key: m.key, name: g.UTF8ToString(g._homes_name(p, who)) }); g._homes_people(p, who); g._homes_begin(who, m.year, m.attempt, m.trials || 0); if (m.plot) postMessage({ job: m.job, plot: take() });
    } finally { g._free(p); g._free(who); }
    let early = false, over = 0, n = 4; while (!over) {      // portions of some 30 ms, so that a word to stop is heard
      const t = performance.now(); over = g._homes_step(n); const ms = performance.now() - t; n = Math.max(1, Math.min(400, Math.round(n * Math.min(2, 30 / Math.max(ms, 1))))); await (ease ? rest(ms * ease) : breath()); while (still && own === turn) await rest(300);
      if (own !== turn) return postMessage({ job: m.job, stopped: true }); if (!early && !over && g._homes_found() > 0) { early = true; postMessage({ job: m.job, early: take() }); }
    }
    const found = g._homes_found(); postMessage({ job: m.job, found, house: found > 0 ? take() : null, heap: g.HEAPU8.length });
  } catch (x) { postMessage({ job: m.job, key: m.key, why: x.message || String(x) }); }
};
