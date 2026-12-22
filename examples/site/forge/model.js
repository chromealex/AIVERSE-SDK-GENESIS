// The worker of the tab «Собрать свою систему»: the climate of a planet, its ground and the future of the orbits, all counted beside the page.
//   {id, ask: request}                      -> {id, reply}           docs/exoplanet.md, 0.1-0.2 s
//   {id, ground: request, seed, width}      -> {id, info, files}     the files of examples/Globe.cpp, 2-9 s
//   {future: system, orbits}                -> {years, goal, fate, events, done}, several times; the next one stops the last
'use strict';
importScripts('orbits.js');
const core = {}, load = (name, make) => core[name] = core[name] || (importScripts(name + '.js'), self[make]({ locateFile: f => f }));
let turn = 0;
async function follow(q, orbits) {
  const me = ++turn, it = GenesisOrbits.future(q, { orbits }); let told = 0;
  const began = performance.now(), over = () => it.fate === 'breaks' || it.fate === 'shaken' && performance.now() - began > 15e3;      // after a close meeting: what comes of it
  for (;;) {
    it.run(40); if (me !== turn) return; const now = performance.now();
    if (it.done || over() || now - told > 250) { told = now; postMessage({ future: true, years: it.years, goal: it.goal / 365.25, fate: it.fate, events: it.events.slice(0, 40), done: it.done || over() }); }
    if (it.done || over()) return;
    await new Promise(r => setTimeout(r, 4));      // questions about the climate go first
  }
}
onmessage = async e => {
  const m = e.data; if (m.future) { follow(m.future, m.orbits).catch(x => postMessage({ future: true, error: String(x.message || x) })); return; } if (m.stop) { turn++; return; }
  try {
    if (m.ask) { const M = await load('model-core', 'GenesisModel'), reply = JSON.parse(M.ccall('genesis_ask', 'string', ['string'], [JSON.stringify(m.ask)])); if (reply.error) throw new Error(reply.error); postMessage({ id: m.id, reply }); return; }
    const M = await load('surface-core', 'GenesisSurface'), F = M.FS; if (!F.analyzePath('/globe').exists) F.mkdir('/globe'); for (const n of F.readdir('/globe')) if (n[0] !== '.') F.unlink('/globe/' + n);
    const lost = M.ccall('genesis_globe_run', 'string', ['string', 'string', 'string'], [JSON.stringify({ exoplanet: m.ground }), String(m.seed), String(m.width)]); if (lost) throw new Error(lost);
    const files = {}; for (const n of F.readdir('/globe')) if (/\.(bin|jpg)$/.test(n)) files[n] = F.readFile('/globe/' + n).slice();
    postMessage({ id: m.id, info: JSON.parse(F.readFile('/globe/globe.json', { encoding: 'utf8' })), files }, Object.values(files).map(f => f.buffer));
  } catch (x) { postMessage({ id: m.id, error: String(x && x.message || x) }); }
};
