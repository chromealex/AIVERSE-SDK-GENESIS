// The short tasks of «Собрать свою систему» (examples/site/forge/tasks.js): none is solved as it begins, each can be solved with what the sliders set, and the judge asks the model itself.
//   node tests/tasks.mjs GENESIS_EXOPLANET      the command line of the model, which answers as the page's own build of it does
import { createRequire } from 'module'; import { execFile } from 'child_process'; import { fileURLToPath } from 'url'; import path from 'path';
const here = path.join(path.dirname(fileURLToPath(import.meta.url)), '../examples/site/forge/'), need = createRequire(import.meta.url), [O, N, S, J] = ['orbits', 'nature', 'system', 'tasks'].map(f => need(here + f + '.js')), tool = process.argv[2];
let bad = 0; const is = (ok, what) => { if (!ok) { bad++; console.log('FAIL', what); } }, copy = q => JSON.parse(JSON.stringify(q)), heard = new Map();
const ask = q => { const k = JSON.stringify(q); if (!heard.has(k)) heard.set(k, new Promise((ok, no) => execFile(tool, [k], { maxBuffer: 1 << 26 }, (e, out) => { if (e) return no(e); const r = JSON.parse(out); r.error ? no(new Error(r.error + ' ' + k)) : ok(r); }))); return heard.get(k); };
const value = (r, k) => r.derived[k] ? r.derived[k].value : null;
/// After each change the page lets nature.js move what cannot be, first without the climate and then with it.
async function settled(q, last) {
  N.settle(q, { last }); const facts = new Map();
  for (let i = 0; i < 6; i++) {
    for (const p of q.planets) for (const m of [null, ...p.moons]) { const r = await ask(S.climate(q, p, m)); facts.set(m || p, r.verdict.surface === 'envelope' ? null : { k: value(r, 'surfaceK'), teq: value(r, 'equilibriumK'), sea: !!r.verdict.liquidWater, held: value(r, 'volatilesHeldPermille'), mix: null }); }
    const was = JSON.stringify(q); N.settle(q, { last, known: (p, m) => facts.get(m || p) || null }); if (JSON.stringify(q) === was) return q;
  }
  return q;
}
const moon = (id, a) => ({ id, n: '', r: 1000, a, f: 0, water: 0, air: 0, seed: 1 });
// What somebody moves, one step after the other: only the last one is enough.
const WAYS = {
  ice: [[q => { q.planets[0].a = 1.2; }, 'p1']], rings: [[q => { q.planets[0].ring = 1; }, 'p1'], [q => { q.planets[0].a = .4; q.planets[0].ring = 1; }, 'p1'], [q => { q.planets[0].moons.push(moon('m1', 6e4), moon('m2', 12e4)); }, 'p1']],
  lava: [[q => { q.planets[0].moons[0].a = 5e5; }, 'm1'], [q => { q.planets[0].moons[0].e = .02; }, 'm1']], dwarf: [[q => { q.star.m = .3; }, 'star'], [q => { q.planets[0].a = .15; }, 'p1']],
  long: [[q => { q.star.m = .85; }, 'star'], [q => { q.planets[0].a = .75; }, 'p1']], moon: [[q => { q.planets[0].moons[0].r = 6000; }, 'm1'], [q => { Object.assign(q.planets[0].moons[0], { air: 1000, water: .5 }); }, 'm1']],
};
const words = a => [...a.changed, ...a.lines, ...(a.advice ? [a.advice] : [])];
is(J.LIST.map(t => t.id).sort().join() === Object.keys(WAYS).sort().join(), 'every task has a way through it');
await Promise.all(J.LIST.map(async t => {
  const begun = S.clean({ name: 'x', ...t.start }); N.settle(begun); const q = copy(begun), as = JSON.stringify(q); await settled(q, {}); is(JSON.stringify(q) === as, t.id + ': begins with a system that can be');
  is(t.open === 'star' || q.planets.some(p => [p, ...p.moons].some(b => b.id === t.open)), t.id + ': shows a world that is there');
  const look = () => J.judge(t.id, { system: q, begun, chosen: null, ask }), first = await look(); is(!first.done && first.lines.length && first.advice && !first.changed.length, t.id + ': not solved as it begins, and says why: ' + JSON.stringify(first));
  let a = first; for (const [i, [change, id]] of WAYS[t.id].entries()) {
    change(q); await settled(q, { id }); a = await look(); is(a.done === (i + 1 === WAYS[t.id].length), `${t.id}, step ${i + 1}: ${JSON.stringify(a)}`);
    for (const [s, n] of words(a)) is((s.match(/\{(\w)\}/g) || []).every(k => n && Number.isFinite(n[k[1]])), t.id + ': numbers for ' + s);
  }
  is(!O.check(q).some(f => f.what !== 'doubt'), t.id + ': the solution holds together');
  const none = await J.judge(t.id, { system: { ...copy(q), planets: [] }, begun, chosen: null, ask }); is(none && !none.done && none.lines.length, t.id + ': an empty system is no solution');
}));
is(await J.judge('ice', { system: S.clean({ name: 'x', ...J.LIST[0].start }), begun: S.clean({ name: 'x', ...J.LIST[0].start }), ask, over: () => true }) === null, 'nobody is told an answer that is out of date');
console.log(bad ? bad + ' failed' : `short tasks: all ${J.LIST.length} can be solved, ${heard.size} questions to the model`); process.exit(bad ? 1 : 0);
