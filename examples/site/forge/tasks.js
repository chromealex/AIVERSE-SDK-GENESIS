// Short tasks of «Собрать свою систему»: a goal, a system to begin with and the judge. Nobody has to take one. The judge knows no answer by heart: it asks the same
// model and the same laws as the sliders do, so whatever reaches the goal is right. Only numbers and words, no page: forge.js shows them (docs/own-system.md).
//
//   GenesisTasks.LIST                      [{id, title, goal, start: a system for GenesisSystem.clean, open: 'star' or the id of the world to show first}]
//   await GenesisTasks.judge(id, {system, begun, chosen, ask, over})
//        system: as it stands; begun: as the task began; chosen: id of the world somebody looks at; ask(request): the reply of docs/exoplanet.md; over(): nobody waits any more
//     => {done, who: id of the world it is about or null, changed: [[text, numbers]], lines: [[text, numbers]], advice: [text, numbers] | null}, or null when over
//        changed: what is different from the beginning and by which law; lines: why it holds, or what is missing
//   await GenesisTasks.span(system, p, m, ask, over)   {from, to, end}: the longest time without a break in which life is possible, Gyr after the birth; end: the climate that ended it, or null
// Numbers: x and y are ratios, n and the letters a, b plain; e and f are tens of the same billions of years, as some languages count.
(root => {
'use strict';
const need = (name, file) => root[name] || require(file), O = need('GenesisOrbits', './orbits.js'), S = need('GenesisSystem', './system.js'), N = need('GenesisNature', './nature.js'), D = need('GenesisLava', './lava.js'), L = need('GenesisLife', './life.js');
const GOAL = 5, STEP = .5, LAST = 14;      // Gyr: how long life has to last, the steps in which it is looked for and how far
const RING_LIGHT = 1.5e3;      // of nature.js: more light than this and the ice and dust of rings are gone
const value = (r, k) => r.derived[k] ? r.derived[k].value : null, celsius = r => Math.round(value(r, 'surfaceK') - 273.15), solid = r => r.verdict.surface !== 'envelope', sea = r => solid(r) && !!r.verdict.liquidWater && r.verdict.climate === 'temperate';
const P = (n, m, r, a, more = {}) => ({ id: 'p1', n, m, r, a, e: .01, w: 1, f: 1, water: 0, air: 0, tilt: 20, seed: 42, moons: [], ...more }), of = (star, ...planets) => ({ v: 1, star, planets });
const LIST = [
  { id: 'ice', title: 'Растопить ледяной мир', goal: 'Сделайте так, чтобы на планете Норис появилось открытое море.', open: 'p1', start: of({ m: 1, age: 4.57 }, P('Норис', 1, 1, 1.8, { water: 1, air: 1000 })) },
  { id: 'rings', title: 'Кольца и две луны', goal: 'Дайте твёрдой планете кольца и два спутника.', open: 'p1', start: of({ m: 1, age: 4.57 }, P('Арра', 1, 1, .022, { seed: 11 })) },
  { id: 'lava', title: 'Лавовая луна', goal: 'Расплавьте спутник приливами, чтобы по нему потекли реки лавы.', open: 'm1', start: of({ m: 1, age: 4.57 }, P('Зелдон', 300, 11.2, 4, { air: 1000, seed: 3, day: 10, moons: [{ id: 'm1', n: 'Кида', r: 1800, a: 1e6, f: 1, water: 0, air: 0, seed: 8 }] })) },
  { id: 'dwarf', title: 'Море у красного карлика', goal: 'Получите открытое море на планете у звезды класса M.', open: 'star', start: of({ m: 1, age: 4.57 }, P('Велора', 1, 1, 1, { water: 1, air: 1000 })) },
  { id: 'long', title: 'Жизнь на пять миллиардов лет', goal: 'Соберите мир, где жизнь сможет продержаться без перерыва 5 млрд лет.', open: 'star', start: of({ m: 1.5, age: 2 }, P('Велора', 1, 1, 2.8, { water: 1, air: 1000 })) },
  { id: 'moon', title: 'Звери на спутнике', goal: 'Сделайте спутник газовой планеты пригодным для животных.', open: 'm1', start: of({ m: 1, age: 4.57 }, P('Зелдон', 300, 11.2, 1, { air: 1000, seed: 3, day: 10, moons: [{ id: 'm1', n: 'Тарна', r: 1500, a: 1.2e6, f: 1, water: 0, air: 0, seed: 9 }] })) },
];
const bodies = q => q.planets.flatMap(p => [[p, null], ...p.moons.map(m => [p, m])]), find = (q, id) => bodies(q).find(([p, m]) => (m || p).id === id);
/// The one somebody looks at first, then the others.
const first = (l, chosen) => [...l].sort((x, y) => ((y[1] || y[0]).id === chosen) - ((x[1] || x[0]).id === chosen));
const light = (q, p) => O.star(q.star).light / p.a ** 2;

// ---- what has changed since the task began, and the law behind it ------------------------------------------------------------------
async function changed(o, p, m, warmth) {
  const old = find(o.begun, (m || p).id); if (!old || !old[1] !== !m) return []; const [p0, m0] = old, out = [], x = light(o.system, p) / light(o.begun, p0), star = o.system.star.m / o.begun.star.m, near = p.a / p0.a, b = m || p, b0 = m0 || p0;
  if (Math.abs(Math.log(x)) > .05) out.push(['Света от звезды: {x} от прежнего.', { x }]);
  if (warmth) {
    const [now, was] = [await o.ask(S.climate(o.system, p, m)), await o.ask(S.climate(o.begun, p0, m0))]; if (solid(now) && solid(was) && Math.abs(celsius(now) - celsius(was)) > 1) out.push(['Средняя температура: было {a} °C, стало {b} °C.', { a: celsius(was), b: celsius(now) }]);
    if (Math.abs(Math.log(star)) > .03) out.push(['Яркость звезды меняется намного сильнее массы: масса {x} от прежней, яркость {y}.', { x: star, y: O.star(o.system.star).light / O.star(o.begun.star).light }]);
    if (Math.abs(Math.log(near)) > .03) out.push(['Вдвое ближе к звезде значит вчетверо больше света.']);
    const warm = r => value(r, 'surfaceK') - value(r, 'equilibriumK'); if ((b.air !== b0.air || N.GASES.some(g => b[g] !== b0[g])) && solid(now) && solid(was) && warm(now) - warm(was) > 3) out.push(['Атмосфера стала сильнее держать тепло: поверхность теплее, чем была бы без неё, на {n} °C.', { n: Math.round(warm(now)) }]);
  }
  return out;
}

// ---- how long life can last ---------------------------------------------------------------------------------------------------
/// The same world at other ages of its star. What somebody has mixed of oxygen and methane is of today: at other ages the model has its own.
function then(q, p, m, t) { const r = S.climate(q, p, m); for (const k of ['oxygenPpm', 'methanePpm', 'temperatureC']) delete r[k]; return { ...r, atAgeGyr: +t.toFixed(3) }; }
const lives = r => /microbial|plants|animals/.test(r.verdict.stage);
async function span(q, p, m, ask, over = () => false) {
  let best = null, run = null, dead = null, last = null; const at = t => ask(then(q, p, m, t)), edge = async (a, b, want) => { let r = null; for (let i = 0; i < 4; i++) { const t = (a + b) / 2, x = await at(t); if (lives(x) === want) { b = t; r = x; } else a = t; } return [b, r]; };      // to a thirtieth of a billion
  const close = (to, end) => { if (run !== null && (!best || to - run > best.to - best.from)) best = { from: run, to, end }; run = null; };
  for (let t = STEP; t <= LAST; t += STEP) {
    if (over()) return null; const r = await at(t);
    if (lives(r)) { if (run === null) run = dead === null ? t : (await edge(dead, t, true))[0]; last = t; }
    else { if (run !== null) { const [to, x] = await edge(last, t, false); close(to, (x || r).verdict.climate); } dead = t; if (r.verdict.climate === 'giant-star') break; }
  }
  if (run !== null) close(LAST, null); return best;
}

// ---- the judges ------------------------------------------------------------------------------------------------------------------
const no = (who, lines, advice = null) => ({ done: false, who, lines, advice }), yes = (who, lines) => ({ done: true, who, lines, advice: null }), none = [['Планет пока нет.']];
/// A sea is what is asked for: the words of the panel say why there is none.
const without = (b, r) => { const s = L.story(r); return no(b.id, s.lines.slice(0, 1), s.advice); };
const JUDGES = {
  async ice(o) {
    const it = find(o.system, 'p1'); if (!it) return no(null, [['Планеты из этой задачи больше нет.']], ['Начните задачу заново']); const r = await o.ask(S.climate(o.system, it[0])); if (!sea(r)) return without(it[0], r);
    return yes('p1', [['Лёд отражает свет, а тёмная вода поглощает: когда лёд тает, планета греется ещё сильнее.']]);
  },
  async rings(o) {
    const l = first(o.system.planets.filter(p => !N.isGas(p)).map(p => [p, null]), o.chosen).map(([p]) => p); if (!l.length) return no(null, [['Твёрдых планет пока нет.']]);
    const room = p => ({ a: O.roche(p) / 1e3, b: O.leash(p, o.system.star.m) / 1e3 }), have = p => !!p.ring + Math.min(2, p.moons.length), p = l.reduce((x, y) => have(y) > have(x) ? y : x), z = room(p);
    if (have(p) === 3) return yes(p.id, [['Кольца лежат там, где приливы планеты разорвали бы спутник. Спутники держатся дальше, но не там, где их уводит звезда: здесь это от {a} до {b} тыс. км.', z], ['Чем дальше звезда, тем больше места для спутников.']]);
    const lines = [], hot = light(o.system, p) > RING_LIGHT; if (!p.ring) lines.push([hot ? 'Колец пока нет: так близко к звезде они испарились бы.' : 'Колец пока нет.']); if (p.moons.length < 2) lines.push(['Спутников пока {n}, а нужно два.', { n: p.moons.length }]);
    const tight = p.moons.length < 2 && z.b < 1.8 * z.a; if (tight) lines.push(z.b > z.a ? ['Звезда слишком близко: спутникам остаётся место только от {a} до {b} тыс. км.', z] : ['Звезда слишком близко: места для спутников нет.']);
    return no(p.id, lines, hot || tight ? ['Отодвиньте от звезды'] : p.ring ? ['Добавьте спутник внизу панели планеты'] : ['Кольца включаются в группе «Кольца» у планеты']);
  },
  async lava(o) {
    const l = first(bodies(o.system).filter(([, m]) => m), o.chosen); if (!l.length) return no(null, [['Спутников пока нет.']], ['Добавьте спутник внизу панели планеты']); let hot = null;
    for (const [p, m] of l) { const d = D.of(o.system, p, m, await o.ask(S.climate(o.system, p, m))); if (d.melt === 'rivers' && d.cause === 'tide') return yes(m.id, [['Планета тянет ближнюю сторону спутника сильнее, чем дальнюю. На вытянутой орбите эта сила всё время меняется, спутник мнётся, и камень плавится от трения.'], ['Вдвое ближе к планете: тепла больше примерно в 180 раз. Вдвое более вытянутая орбита: вчетверо.']]); if (!hot || d.tide > hot.d.tide) hot = { p, m, d }; }
    const s = D.story(hot.d, hot.p, hot.m, O.star(o.system.star).light), round = !(hot.m.e > 0); return no(hot.m.id, hot.d.melt ? [...s.lines, ['Но расплавили его не приливы.']] : round ? [...s.lines, ['Орбита у спутника круглая, поэтому планета его не мнёт, как близко он ни был бы.']] : s.lines, round ? ['Вытяните орбиту спутника в группе «Орбита и вращение»'] : s.advice);
  },
  async dwarf(o) {
    const s = O.star(o.system.star), l = first(o.system.planets.filter(p => !N.isGas(p)).map(p => [p, null]), o.chosen); if (s.kind[0] !== 'M') return no(null, [['Звезда пока слишком горячая: {n} K, это не класс M.', { n: Math.round(s.kelvin / 10) * 10 }]], ['Сделайте звезду легче']); if (!l.length) return no(null, none); let miss = null;
    for (const [p] of l) { const r = await o.ask(S.climate(o.system, p)); if (sea(r)) return yes(p.id, [['Красный карлик светит слабо, поэтому море возможно только рядом с ним: здесь до звезды {n} а. е.', { n: p.a }], ...(value(r, 'locked') ? [['Так близко приливы повернули планету к звезде одной стороной.']] : [])]); miss = miss || without(p, r); }
    return miss;
  },
  async long(o) {
    const s = O.star(o.system.star), l = first(bodies(o.system).filter(([p, m]) => (m || !N.isGas(p)) && (m || p).water > 0 && (m || p).air > 0), o.chosen); if (!l.length) return no(null, [['Нет ни одного мира с водой и атмосферой.']]); let best = null;
    for (const [p, m] of l) { const t = await span(o.system, p, m, o.ask, o.over); if (o.over && o.over()) return null; if (!best || (t ? t.to - t.from : 0) > best.n) best = { p, m, t, n: t ? t.to - t.from : 0 }; if (best.n >= GOAL) break; }
    const { p, m, t, n } = best, b = m || p; if (!t) { const r = await o.ask(S.climate(o.system, p, m)), w = L.story(r); return no(b.id, [['Жизнь здесь не появится ни в каком возрасте.'], ...(lives(r) ? [] : w.lines)], lives(r) ? null : w.advice); }
    const when = [t.end ? 'Жизнь возможна {n} млрд лет: с {a} до {b} млрд лет после рождения планеты.' : 'Жизнь возможна больше {n} млрд лет, начиная с {a} млрд лет после рождения планеты.', { n, a: t.from, b: t.to, e: n * 10, f: t.from * 10, g: t.to * 10 }];
    if (n >= GOAL) return yes(b.id, [when, ['Лёгкие звёзды расходуют водород медленнее: эта проживёт {n} млрд лет.', { n: s.lives, e: s.lives * 10 }], ['Любая звезда с возрастом светит ярче, поэтому тёплый пояс постепенно уходит наружу.']]);
    if (s.lives < GOAL + .7) return no(b.id, [when, ['Такая тяжёлая звезда и сама проживёт только {n} млрд лет.', { n: s.lives, e: s.lives * 10 }]], ['Сделайте звезду легче']);      // .7: life does not begin before (life.js)
    const [why, advice] = { 'giant-star': ['Потом звезда состарится и раздуется.', 'Сделайте звезду легче'], runaway: ['Потом звезда разгорится, и море выкипит.', 'Отодвиньте от звезды'], frozen: ['Потом вся вода замёрзнет.', 'Придвиньте планету ближе к звезде или сделайте атмосферу плотнее'] }[t.end] || ['Потом условия станут непригодными.', 'Отодвиньте от звезды'];
    return no(b.id, [when, [why]], [advice]);
  },
  async moon(o) {
    const l = first(bodies(o.system).filter(([p, m]) => m && N.isGas(p)), o.chosen); if (!l.length) return no(null, [['У газовых планет пока нет спутников.']], ['Добавьте спутник внизу панели планеты']); let miss = null;
    for (const [p, m] of l) { const r = await o.ask(S.climate(o.system, p, m)); if (r.verdict.stage === 'animals') return yes(m.id, [['Спутник получает от звезды столько же света, сколько его планета, поэтому тёплый пояс у них общий.'], ['Удержать атмосферу и море может только достаточно тяжёлое тело: отсюда улетает лишь то, что быстрее {n} км/с.', { n: value(r, 'escapeKmS') }]]); miss = miss || without(m, r); }
    return miss;
  },
};
async function judge(id, o) {
  const out = await JUDGES[id](o); if (!out || o.over && o.over()) return null; const it = out.who && find(o.system, out.who); out.changed = it ? await changed(o, it[0], it[1], /ice|dwarf|moon/.test(id)) : [];
  if (it && id === 'lava' && it[1]) { const old = find(o.begun, out.who), heat = ([p, m]) => D.of(o.system, p, m, null).tide, was = old && old[1] ? heat(old) : 0, now = heat(it); out.changed = was > 0 && Math.abs(Math.log(now / was)) > .05 ? [['Приливный нагрев: {x} от прежнего.', { x: now / was }]] : []; }
  return o.over && o.over() ? null : out;
}
const out = { LIST, judge, span, then }; root.GenesisTasks = out; if (typeof module !== 'undefined') module.exports = out;
})(typeof self !== 'undefined' ? self : globalThis);
