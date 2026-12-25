// Looks for the houses of a people while somebody flies there (Homes.cpp), and keeps them for the next visit, one people a visitor (src/Own.h).
// {own, numbers, who, year, tries} -> {plot} at once, {houses, stage} each time they have better ones: 'early' the first that stands, 'some' one try is over, 'done' all of them. {pause: true} rests, {pause: false} goes on.
'use strict';
importScripts('homes.js' + self.location.search);
const ready = GenesisHomes({ locateFile: (f, at) => at + f + self.location.search }), rest = ms => new Promise(ok => setTimeout(ok, ms)); let turn = 0, still = false;
const base = new Promise(ok => { try { const q = indexedDB.open('genesis.homes', 1); q.onupgradeneeded = () => q.result.createObjectStore('homes', { keyPath: 'key' }); q.onsuccess = () => ok(q.result); q.onerror = q.onblocked = () => ok(null); } catch (_) { ok(null); } });      // no room for it in this browser: they are looked for anew
const kept = async key => { const b = await base; return b && new Promise(ok => { try { const q = b.transaction('homes').objectStore('homes').get(key); q.onsuccess = () => ok(q.result || null); q.onerror = () => ok(null); } catch (_) { ok(null); } }); };
const MOST = 60, keep = async row => { const b = await base; if (b) try { const s = b.transaction('homes', 'readwrite').objectStore('homes'), q = s.getAll(); q.onsuccess = () => { s.put(row); q.result.filter(r => r.key !== row.key).sort((a, b) => b.when - a.when).slice(MOST - 1).forEach(r => s.delete(r.key)); }; } catch (_) {} };
const join = list => { const all = new Uint8Array(list.reduce((n, a) => n + a.length, 0)); let at = 0; for (const a of list) { all.set(a, at); at += a.length; } return all; };
// Those of a village are of one worth: what a try left far behind the best is not built.
const good = tries => { const best = Math.max(...tries.map(t => t.found)); return join(tries.filter(t => t.found > best * .6).sort((a, b) => b.found - a.found).map(t => t.house)); };
onmessage = async e => {
  const m = e.data; if (m.pause !== undefined) { still = m.pause; return; } const own = ++turn, tell = o => postMessage({ own: m.own, ...o }); if (m.numbers === undefined) return;
  try {
    const g = await ready; if (own !== turn) return; const text = s => { const b = new TextEncoder().encode(s + '\0'), p = g._malloc(b.length); g.HEAPU8.set(b, p); return p; }, take = () => { const n = g._homes_take(); return g.HEAPU8.slice(g._homes_bytes(), g._homes_bytes() + n); };
    const p = text(m.numbers), who = text(m.who); try {
      const name = g.UTF8ToString(g._homes_people(p, who)); if (!name) return tell({ stage: 'nobody' }); const key = name + '.' + m.year, had = await kept(key), tries = had ? had.tries : []; if (own !== turn) return;
      if (tries.length) tell({ houses: good(tries), stage: tries.length >= m.tries ? 'done' : 'some', kept: true });
      for (let k = had ? had.next : 0; k < m.tries; k++) {
        g._homes_begin(who, m.year, k, 0); if (!tries.length && !k) tell({ plot: take() });
        let early = !!tries.length, over = 0, n = 4; while (!over) {      // portions of some 30 ms, so that a word to stop is heard
          const t = performance.now(); over = g._homes_step(n); const ms = performance.now() - t; n = Math.max(1, Math.min(400, Math.round(n * Math.min(2, 30 / Math.max(ms, 1))))); await rest(0); while (still && own === turn) await rest(500); if (own !== turn) return;
          if (!early && !over && g._homes_found() > 0) { early = true; tell({ houses: take(), stage: 'early' }); }
        }
        if (g._homes_found() > 0) tries.push({ found: g._homes_found(), house: take() }); await keep({ key, tries, next: k + 1, when: Date.now() }); if (tries.length) tell({ houses: good(tries), stage: k + 1 < m.tries ? 'some' : 'done' });
      }
      if (!tries.length) tell({ stage: 'none' });
    } finally { g._free(p); g._free(who); }
  } catch (x) { tell({ stage: 'none', why: x.message }); }
};
