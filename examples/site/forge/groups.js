// The settings of a world that are not asked first (forge.js shows mass, size, orbit, water and air above them): folded groups, each with one line of what is
// in it. What nobody has set the model decides, the slider then stands where the model has it, and an arrow gives a setting back to the model.
//
//   const g = GenesisForgeGroups({dial, chip, swatch, sig, icon, esc, reply, high, air, system, facts});
//   g.planet(p, star), g.moon(p, m, star)    the groups as text of the page
//   g.acts                                   what their buttons do: {name: (value, planet, moon) => a change of the system, or nothing}
//
// dial, chip, swatch, sig, esc, icon: of forge.js; reply(p, m): what the model answered, or nothing yet; air(p, m): the world of air.js with its rain, or nothing; system(): all of it; facts(p, m): what nature.js wants to know; high(b): metres of the highest place of the map drawn, or nothing.
// A setting stands here only when it changes what is counted or what is drawn. Fields and limits: OWN of system.js.
'use strict';
window.GenesisForgeGroups = ({ dial, chip, swatch, sig, icon, esc, reply, high, air: airOf, system, facts }) => {
const O = GenesisOrbits, S = GenesisSystem, L = GenesisMoons, N = GenesisNature, A = GenesisAir, open = new Set(), css = c => 'rgb(' + c.map(v => Math.round(255 * Math.min(1, v * 1.25) ** (1 / 2.2))).join() + ')';
const value = (r, k) => r && r.derived[k] ? r.derived[k].value : null, percent = v => v >= 1e3 ? sig(v / 1e4) + ' %' : v >= .1 ? T('{n} на миллион', { n: sig(v) }) : T('нет'), times = v => '×' + sig(v), given = v => v == null ? '…' : null;
const ROCKS = { basalt: 'Базальт', grey: 'Серый', rust: 'Ржавый', sand: 'Песок', olivine: 'Оливин', sulphur: 'Сера', white: 'Белый' };
const group = (key, title, state, inside) => { const on = open.has(key); return `<section class="forge-group${on ? ' on' : ''}"><button type="button" data-act="fold:${key}" aria-expanded="${on}"><span>${esc(title)}</span><small>${esc(state)}</small>${icon('fold')}</button>${on ? `<div>${inside()}</div>` : ''}</section>`; };
const notes = l => l.filter(Boolean).map(t => `<p class="forge-facts">${esc(t)}</p>`).join('');
/// A slider of a setting the model decides until it is touched: `model` is where it stands then.
const free = (b, key, label, o) => dial('own-' + key, label, { ...o, get: () => b[key] ?? o.model() ?? o.min, set: v => { b[key] = o.round ? o.round(v) : +v.toPrecision(3); }, say: v => b[key] == null && o.model() == null ? '…' : o.say(v), own: () => b[key] != null, back: undefined, act: 'model:' + key });

// ---- orbit and turning ------------------------------------------------------------------------------------------------------
const lean = (b, max) => dial('tip', T('Наклон орбиты'), { min: 0, max, get: () => b.tip || 0, set: v => { const n = Math.round(v); if (n) b.tip = n; else delete b.tip; }, say: v => Math.round(v) + '°' + (v > 90 ? ', ' + T('летит назад') : '') });
const hours = h => h == null ? '…' : h < 72 ? T('{n} ч', { n: sig(h) }) : T('{n} сут', { n: sig(h / 24) });
function turning(p, s, gyr) {
  const r = reply(p), locked = !!p.lock || !p.day && !!value(r, 'locked'), least = Math.max(1, O.breakup(p)), mode = p.lock ? 'lock' : p.day ? 'free' : 'auto', t = O.locking(p, s.mass), uneven = ((1 + p.e) / (1 - p.e)) ** 2;
  return group('orbit', T('Орбита и вращение'), locked ? T('одной стороной к звезде') : T('сутки {t}', { t: hours(p.day ? Math.max(p.day, least) : value(r, 'dayHours')) }), () =>
    dial('e', T('Вытянутость орбиты'), { min: 0, max: .9, get: () => p.e, set: v => { p.e = +v.toFixed(3); }, say: v => v < .005 ? T('круг') : T.num(v, 2) }) + lean(p, 60)
    + `<h3>${T('Вращение')}</h3><div class="chips three">${[['auto', 'Как выйдет'], ...(t < gyr && p.e < .1 && !(p.air * p.m > 1e4) ? [] : [['free', 'Свои сутки']]), ...(t > 10 * gyr ? [] : [['lock', 'Одной стороной']])].map(([k, n]) => chip('spin:' + k, '', T(n), k === mode)).join('')}</div>`
    + (locked ? '' : dial('day', T('Длина суток'), { min: least, max: 5000, log: true, get: () => p.day || value(r, 'dayHours') || 24, set: v => { p.day = +v.toPrecision(3); delete p.lock; }, say: hours })
      + dial('tilt', T('Наклон оси'), { min: 0, max: 180, get: () => p.tilt, set: v => { p.tilt = Math.round(v); }, say: v => Math.round(v) + '°' + (v > 90 ? ', ' + T('кружится назад') : '') }))
    + notes([locked && !p.lock && t < gyr && T('Так близко к звезде планета давно повернулась к ней одной стороной, своих суток у неё быть не может'), t > 10 * gyr && T('Повернуться к звезде одной стороной она не успела бы: до звезды слишком далеко'), locked && T('Одна сторона всегда на свету, другая всегда в темноте. Смены дня, ночи и времён года нет'), 
      p.day && p.day < least * 1.1 && T('Быстрее нельзя: собственное вращение разорвёт планету'), uneven > 1.5 && T('Вблизи звезды света в {n} раза больше, чем вдали', { n: sig(uneven) })]));
}
const ellipse = (p, m, s) => group('orbit', T('Орбита спутника'), m.e || m.tip ? [m.e ? T('вытянутость {n}', { n: T.num(m.e, 2) }) : '', m.tip ? m.tip + '°' : ''].filter(Boolean).join(' · ') : T('круг'), () =>
  dial('me', T('Вытянутость орбиты'), { min: 0, max: .6, get: () => m.e || 0, set: v => { if (v < .005) { delete m.e; delete m.w; } else { m.e = +v.toFixed(3); m.w = m.w ?? +O.node({ seed: m.seed + 1 }).toFixed(3); } }, say: v => v < .005 ? T('круг') : T.num(v, 2) }) + lean(m, 180)
  + notes([(() => { const k = L.kneaded(p, m); return k > .01 && T('Планета мнёт спутник приливами и греет его: {n} от нагрева Ио, самого вулканического спутника Юпитера', { n: times(k) }); })(), m.tip > 90 && T('Так летают пойманные спутники, например Тритон у Нептуна'), T('Спутник всегда повёрнут к планете одной стороной')]));

// ---- atmosphere -----------------------------------------------------------------------------------------------------------------
// Somebody chooses how much there is and of what; pressure, clouds and what falls from them follow (air.js). Nitrogen is what the others leave.
const GAS = { co2: 'Углекислый газ', o2: 'Кислород', ch4: 'Метан', so2: 'Сернистый газ', nh3: 'Аммиак', h2: 'Водород', he: 'Гелий', ar: 'Аргон' }, LIKE = { '': 'Как выйдет', earth: 'Как у Земли', venus: 'Как у Венеры', mars: 'Как у Марса', titan: 'Как у Титана' };
const LEAST = { co2: 1, o2: 100, ch4: .1, so2: .1, nh3: .1, h2: 1, he: 1, ar: 10 }, ABSENT = { light: 'тяжести не хватает, чтобы удержать', flies: 'тяжести не хватает, чтобы удержать', frost: 'здесь это лёд', burns: 'сгорает в кислороде', liquid: 'здесь это лёд', bang: 'взрывается с кислородом', solves: 'море забирает всё себе', 'light-breaks': 'распадается на свету' };
const DROPS = { h2o: 'вода', acid: 'серная кислота', ch4: 'метан', nh3: 'аммиак', co2: 'сухой лёд' }, SKY = { thin: 'осадков нет', none: 'осадков нет', acid: 'кислотный дождь', 'acid-high': 'кислотные облака', sour: 'кислый дождь', soda: 'газированный дождь', virga: 'дождь высыхает на лету', snow: 'снег', water: 'дождь', methane: 'метановый дождь', ammonia: 'аммиачный снег', carbonDioxide: 'снег из сухого льда' };
function sky(w) {      // why it rains what it rains, in one or two sentences
  const q = w.rain, f = q.falls, km = v => sig(v / 1e3), h = f && { n: km(f.baseM), m: km(f.endM) }; if (!f) return [T(q.why === 'thin' ? 'Атмосфера слишком тонкая: ни облаков, ни дождя' : 'Облаков нет: ни один газ здесь не остывает до капель')];
  const say = { acid: 'Сернистый газ и следы воды на свету становятся серной кислотой. Капли доходят до земли', 'acid-high': 'Сернистый газ и следы воды на свету становятся серной кислотой. Дождь испаряется на высоте {m} км: ниже слишком жарко', sour: 'Дождь из воды, но в каплях растворён сернистый газ: он кислый, pH {p}', soda: 'Дождь из воды, а в каплях много углекислого газа, как в газировке: pH {p}', virga: 'Облака есть, но осадки высыхают на высоте {m} км и до земли не долетают', snow: 'Холодно: из облаков идёт снег', water: 'Море испаряется, вверху пар остывает и падает дождём, pH {p}',
    methane: f.endM ? 'Метан вверху остывает до капель, но они высыхают на высоте {m} км' : 'Так холодно, что метан здесь жидкий: он собирается в облака и падает дождём', ammonia: 'Аммиак вверху замерзает в белые облака', carbonDioxide: 'Так холодно, что углекислый газ замерзает и падает снегом' }[q.why];
  return [T(say, { ...h, p: q.ph == null ? '' : T.num(q.ph, 1) }), ...q.clouds.map(l => T('Облака: {x}, от {n} до {m} км', { x: T(DROPS[l.kind]), n: km(l.baseM), m: km(l.topM) }))];
}
function air(p, m) {
  const b = m || p, w = airOf(p, m), own = N.posed(b), pa = w ? w.pa : 0, bar = !(b.air > 0) ? T('атмосферы нет') : !w ? '…' : pa < 100 ? T('почти пусто') : T('{n} бар', { n: sig(pa / 1e5) });
  const now = g => own ? b[g] || 0 : w ? (w.mix[g] || 0) * 1e6 : 0, world = N.world(system(), p, m, () => facts(p, m)), most = Object.fromEntries(Object.keys(GAS).map(g => { const q = A.most(g, world); return [g, { ...q, share: Math.max(Math.min(q.share, 1), 0) * 1e6 }]; })), can = Object.keys(GAS).filter(g => most[g].share > LEAST[g] * 30 || own && b[g] > LEAST[g]), not = Object.keys(GAS).filter(g => !can.includes(g));
  const reasons = new Map(); for (const g of not) { const y = ABSENT[most[g].why]; if (y) reasons.set(y, [...reasons.get(y) || [], T(GAS[g])]); }
  return group('air', T('Состав атмосферы и дождь'), b.air > 0 && w ? `${bar} · ${T(SKY[w.rain.why])}` : bar, () => !(b.air > 0) ? notes([T('Сначала добавьте атмосферу ползунком «Сколько атмосферы»')]) :
    `<div class="chips three">${Object.entries(LIKE).map(([k, n]) => chip('like:' + k, '', T(n), k ? undefined : !own)).join('')}</div>`
    + can.map(g => dial('own-' + g, T(GAS[g]), { min: 0, max: Math.max(most[g].share, LEAST[g] * 30), low: LEAST[g], log: true, get: () => now(g), set: v => { pose(p, m); if (v < LEAST[g]) delete b[g]; else b[g] = +v.toPrecision(3); if (!N.posed(b)) b.ar = 1; }, say: percent })).join('')
    + `<p class="forge-facts">${esc(T('Азот: всё остальное, {n}', { n: percent(1e6 * (w ? w.mix.n2 : 0)) }))}</p>`
    + (w && w.sea ? free(b, 'cloud', T('Облачность'), { min: .3, max: .7, model: () => value(reply(p, m), 'locked') ? .6 : .49, say: v => Math.round(v * 100) + ' %' }) : '')
    + (w ? `<h3>${T('Что из этого выходит')}</h3>` + notes([T('Давление {n} бар: столько весит атмосфера при таком притяжении', { n: sig(pa / 1e5) }), ...sky(w), w.sea && w.mix.co2 * pa > 5000 && T('От такого количества углекислого газа крупные животные погибнут'), own && (b.so2 > 100 || b.nh3 > 10) && T('Сернистый газ и аммиак здесь дают облака и дождь, но сами планету не греют: такого в модели пока нет')]) : '')
    + notes([reasons.size && T('Чего здесь не бывает') + ': ' + [...reasons].map(([y, l]) => (T.code === 'de' ? l.join(', ') : l.join(', ').toLowerCase()) + ' (' + T(y) + ')').join('; ')]));
}
/// The first gas somebody touches: what the model had come to stands as given from now on.
function pose(p, m) { const b = m || p, w = N.posed(b) ? null : airOf(p, m); if (w) for (const g of ['co2', 'o2', 'ch4', 'ar']) if (w.mix[g] > 1e-7) b[g] = +(w.mix[g] * 1e6).toPrecision(3); }

// ---- ground ---------------------------------------------------------------------------------------------------------------------
function ground(p, m) {
  const b = m || p, r = reply(p, m), wet = r && r.verdict.liquidWater && !m, top = high(b), frozen = r && r.verdict.climate === 'frozen' && b.water > .02, scale = v => v < .01 ? T('нет') : times(Math.abs(v - 1) < .02 ? 1 : v), melt = GenesisLava.of(system(), p, m, r).melt, can = N.rocks(system(), p, m, () => facts(p, m));
  const one = (key, label, o) => dial('own-' + key, label, { ...o, get: () => b[key] ?? 1, set: v => { if (Math.abs(v - 1) < .02) delete b[key]; else b[key] = +v.toFixed(2); }, say: scale, own: () => b[key] != null, act: 'model:' + key });
  return group('ground', T('Поверхность'), [T(b.rock ? ROCKS[b.rock] : 'цвет по модели'), top ? T('горы до {n} км', { n: sig(top / 1e3) }) : ''].filter(Boolean).join(' · '), () =>
    `<h3>${T('Цвет породы')}</h3><div class="chips four">${chip('rock:', 'background:conic-gradient(#8a5b3e,#c9b27c,#77726c,#8a5b3e)', T('По модели'), !b.rock)}${Object.entries(ROCKS).filter(([k]) => can.includes(k)).map(([k, n]) => chip('rock:' + k, swatch([S.ROCKS[k].sand, S.ROCKS[k].soil].map(css).join() + ' 60%,#0d0b0a'), T(n), b.rock === k)).join('')}</div>`
    + one('rise', T('Горы'), { min: .5, max: 2, log: true, marks: [[1, T('обычно')]] }) + one('fire', T('Вулканы'), { min: .2, max: 3, log: true, marks: [[1, T('обычно')]] }) + (wet ? '' : one('craters', T('Кратеры'), { min: .3, max: 3, log: true, marks: [[1, T('обычно')]] }))
    + notes([melt ? T('Поверхность расплавлена: цвет породы скрыт под лавой') : frozen && T('Землю закрывает лёд, поэтому её цвет почти не виден'), b.rock && !melt && !frozen && T('Тёмная земля греется сильнее, светлая отражает свет и остаётся холоднее'), wet && T('Кратеров здесь нет: их стирают дожди и движение плит'),
      (b.fire ?? 1) > 1.5 && T('Вулканы добавляют в атмосферу углекислый газ и отнимают кислород, а лава засыпает кратеры')]));
}

// ---- rings ----------------------------------------------------------------------------------------------------------------------
const rings = p => group('rings', T('Кольца'), T(p.ring ? 'кольца есть' : 'колец нет'), () => `<div class="chips one">${chip('ring', 'background:none;border:3px double #e2cfae;border-radius:50%;transform:scaleY(.45)', T('Кольца вокруг планеты'), !!p.ring)}</div>`
  + (p.ring ? dial('ringw', T('Ширина колец'), { min: .1, max: 1, get: () => p.ringw ?? 1, set: v => { if (v > .99) delete p.ringw; else p.ringw = +v.toFixed(2); }, say: v => Math.round(v * 100) + ' %' }) + dial('ringd', T('Плотность колец'), { min: .1, max: 2, get: () => p.ringd ?? 1, set: v => { if (Math.abs(v - 1) < .02) delete p.ringd; else p.ringd = +v.toFixed(2); }, say: v => Math.abs(v - 1) < .02 ? T('обычно') : times(v) })
    + notes([T('Шире кольца не бывают: дальше обломки слипаются в спутник')]) : ''));

const put = (b, k, v) => { if (v === undefined) delete b[k]; else b[k] = v; };
return {
  planet(p, star) { const s = O.star(star), gas = N.isGas(p); return turning(p, s, Math.min(star.age || 4.57, s.lives)) + (gas ? '' : air(p) + ground(p)) + rings(p); },
  moon(p, m) { return ellipse(p, m) + air(p, m) + ground(p, m); },
  fold(k) { if (!open.delete(k)) open.add(k); },
  acts: {
    spin: (k, p) => () => { put(p, 'lock', k === 'lock' ? 1 : undefined); p.day = k === 'free' ? p.day || +(value(reply(p), 'locked') ? 24 : value(reply(p), 'dayHours') || 24).toPrecision(3) : 0; },
    rock: (k, p, m) => () => put(m || p, 'rock', k || undefined), like: (k, p, m) => () => { const b = m || p; for (const g of N.GASES) delete b[g]; if (k) for (const [g, v] of Object.entries(A.LIKE[k])) if (g !== 'n2' && g !== 'times') b[g] = +(v * 1e6).toPrecision(3); }, model: (k, p, m) => () => put(m || p, k),
  },
};
};
