// The settings of a world that are not asked first (forge.js shows mass, size, orbit, water and air above them): folded groups, each with one line of what is
// in it. What nobody has set the model decides, the slider then stands where the model has it, and an arrow gives a setting back to the model.
//
//   const g = GenesisForgeGroups({dial, chip, swatch, sig, icon, esc, body, reply, high});
//   g.planet(p, star), g.moon(p, m, star)    the groups as text of the page
//   g.acts                                   what their buttons do: {name: (value, planet, moon) => a change of the system, or nothing}
//
// dial, chip, swatch, sig, esc, icon: of forge.js; reply(p, m): what the model answered, or nothing yet; high(b): metres of the highest place of the map drawn, or nothing.
// A setting stands here only when it changes what is counted or what is drawn. Fields and limits: OWN of system.js.
'use strict';
window.GenesisForgeGroups = ({ dial, chip, swatch, sig, icon, esc, reply, high }) => {
const O = GenesisOrbits, S = GenesisSystem, L = GenesisMoons, open = new Set(), css = c => 'rgb(' + c.map(v => Math.round(255 * Math.min(1, v * 1.25) ** (1 / 2.2))).join() + ')';
const value = (r, k) => r && r.derived[k] ? r.derived[k].value : null, percent = v => v >= 1e3 ? sig(v / 1e4) + ' %' : v ? T('{n} на миллион', { n: sig(v) }) : T('нет'), times = v => '×' + sig(v), given = v => v == null ? '…' : null;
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
    + `<h3>${T('Вращение')}</h3><div class="chips three">${[['auto', 'Как выйдет'], ['free', 'Свои сутки'], ['lock', 'Одной стороной']].map(([k, n]) => chip('spin:' + k, '', T(n), k === mode)).join('')}</div>`
    + (locked ? '' : dial('day', T('Длина суток'), { min: least, max: 5000, log: true, get: () => p.day || value(r, 'dayHours') || 24, set: v => { p.day = +v.toPrecision(3); delete p.lock; }, say: hours })
      + dial('tilt', T('Наклон оси'), { min: 0, max: 180, get: () => p.tilt, set: v => { p.tilt = Math.round(v); }, say: v => Math.round(v) + '°' + (v > 90 ? ', ' + T('кружится назад') : '') }))
    + notes([locked && T('Одна сторона всегда на свету, другая всегда в темноте. Смены дня, ночи и времён года нет'), p.lock && t > gyr && T('Сама планета так не остановилась бы: она далеко от звезды, на это нужно больше времени, чем живёт система'), !locked && p.day && t < gyr && T('Так близко к звезде планета давно повернулась бы к ней одной стороной. Здесь она вращается, потому что вы так решили'),
      p.day && p.day < least * 1.1 && T('Быстрее нельзя: собственное вращение разорвёт планету'), uneven > 1.5 && T('Вблизи звезды света в {n} раза больше, чем вдали', { n: sig(uneven) })]));
}
const ellipse = (p, m, s) => group('orbit', T('Орбита спутника'), m.e || m.tip ? [m.e ? T('вытянутость {n}', { n: T.num(m.e, 2) }) : '', m.tip ? m.tip + '°' : ''].filter(Boolean).join(' · ') : T('круг'), () =>
  dial('me', T('Вытянутость орбиты'), { min: 0, max: .6, get: () => m.e || 0, set: v => { if (v < .005) { delete m.e; delete m.w; } else { m.e = +v.toFixed(3); m.w = m.w ?? +O.node({ seed: m.seed + 1 }).toFixed(3); } }, say: v => v < .005 ? T('круг') : T.num(v, 2) }) + lean(m, 180)
  + notes([(() => { const k = L.kneaded(p, m); return k > .01 && T('Планета мнёт спутник приливами и греет его: {n} от нагрева Ио, самого вулканического спутника Юпитера', { n: times(k) }); })(), m.tip > 90 && T('Так летают пойманные спутники, например Тритон у Нептуна'), T('Спутник всегда повёрнут к планете одной стороной')]));

// ---- air ----------------------------------------------------------------------------------------------------------------------
function air(p, m) {
  const b = m || p, r = reply(p, m), pa = value(r, 'pressurePa'), gone = r && b.air > 0 && !b.kept && pa < 611, wet = r && r.verdict.liquidWater, co2 = value(r, 'carbonDioxidePpm'), bar = pa == null ? '…' : pa < 100 ? T('воздуха нет') : T('{n} бар', { n: sig(pa / 1e5) }), ch4 = value(r, 'methanePpm'), o2 = value(r, 'oxygenPermille');
  return group('air', T('Состав воздуха и облака'), pa >= 100 && co2 != null ? `${bar} · CO₂ ${percent(co2)}` : bar, () => (b.air ? '' : notes([T('Сначала добавьте воздух ползунком «Атмосфера»')]))
    + (b.air ? free(b, 'co2', T('Углекислый газ'), { min: 0, max: 9.5e5, low: 10, log: true, model: () => co2, say: percent }) + free(b, 'o2', T('Кислород'), { min: 0, max: 9e5, low: 100, log: true, model: () => o2 == null ? null : o2 * 1e3, say: percent }) + free(b, 'ch4', T('Метан'), { min: 0, max: 9e5, low: 1, log: true, model: () => ch4, say: percent })
      + (wet ? free(b, 'cloud', T('Облачность'), { min: .05, max: .9, model: () => value(r, 'locked') ? .6 : .49, say: v => Math.round(v * 100) + ' %' }) : '')
      + `<div class="chips one">${chip('kept', '', T('Звезда не сдувает воздух'), !!b.kept)}</div>` : '')
    + notes([gone && T('Звезда сдула почти весь воздух: притяжение здесь слабое. Кнопка выше оставит его на месте, хотя в природе он бы не удержался'), b.kept && T('Воздух и вода остаются все, сколько бы их ни уносила звезда. Это ваше условие, а не расчёт'),
      b.air && r && !wet && T('Облака из воды бывают только там, где есть открытая вода'), (b.o2 ?? 0) > 1e4 && (b.ch4 ?? 0) > 1e4 && T('Кислород и метан вместе не живут: они сгорают друг в друге, и такой воздух кто-то должен всё время пополнять'), b.co2 != null && pa * co2 / 1e6 > 5000 && T('От такого количества углекислого газа крупные животные погибнут'),
      b.co2 + b.o2 + b.ch4 >= 999e3 && T('Газов уже на весь воздух: прибавите один, убавятся остальные')]));
}

// ---- ground ---------------------------------------------------------------------------------------------------------------------
function ground(p, m) {
  const b = m || p, r = reply(p, m), wet = r && r.verdict.liquidWater && !m, top = high(b), frozen = r && r.verdict.climate === 'frozen' && b.water > .02, scale = v => Math.abs(v - 1) < .02 ? T('обычно') : v < .01 ? T('нет') : times(v), melt = !!value(r, 'magmaOcean');
  const one = (key, label, o) => dial('own-' + key, label, { ...o, get: () => b[key] ?? 1, set: v => { if (Math.abs(v - 1) < .02) delete b[key]; else b[key] = +v.toFixed(2); }, say: scale, own: () => b[key] != null, act: 'model:' + key });
  return group('ground', T('Поверхность'), [T(b.rock ? ROCKS[b.rock] : 'цвет по модели'), top ? T('горы до {n} км', { n: sig(top / 1e3) }) : ''].filter(Boolean).join(' · '), () =>
    `<h3>${T('Цвет породы')}</h3><div class="chips four">${chip('rock:', 'background:conic-gradient(#8a5b3e,#c9b27c,#77726c,#8a5b3e)', T('По модели'), !b.rock)}${Object.entries(ROCKS).map(([k, n]) => chip('rock:' + k, swatch([S.ROCKS[k].sand, S.ROCKS[k].soil].map(css).join() + ' 60%,#0d0b0a'), T(n), b.rock === k)).join('')}</div>`
    + one('rise', T('Горы'), { min: .2, max: 3, log: true, marks: [[1, T('обычно')]] }) + one('fire', T('Вулканы'), { min: 0, max: 6, marks: [[1, T('обычно')]] }) + (wet ? '' : one('craters', T('Кратеры'), { min: 0, max: 3, marks: [[1, T('обычно')]] }))
    + notes([melt ? T('Поверхность расплавлена: цвет породы скрыт под лавой') : frozen && T('Землю закрывает лёд, поэтому её цвет почти не виден'), b.rock && !melt && !frozen && T('Тёмная земля греется сильнее, светлая отражает свет и остаётся холоднее'), wet && T('Кратеров здесь нет: их стирают дожди и движение плит'),
      (b.fire ?? 1) > 1.5 && T('Вулканы добавляют в воздух углекислый газ и отнимают кислород, а лава засыпает кратеры')]));
}

// ---- rings ----------------------------------------------------------------------------------------------------------------------
const rings = p => group('rings', T('Кольца'), T(p.ring ? 'кольца есть' : 'колец нет'), () => `<div class="chips one">${chip('ring', 'background:none;border:3px double #e2cfae;border-radius:50%;transform:scaleY(.45)', T('Кольца вокруг планеты'), !!p.ring)}</div>`
  + (p.ring ? dial('ringw', T('Ширина колец'), { min: .1, max: 1, get: () => p.ringw ?? 1, set: v => { if (v > .99) delete p.ringw; else p.ringw = +v.toFixed(2); }, say: v => Math.round(v * 100) + ' %' }) + dial('ringd', T('Плотность колец'), { min: .1, max: 2, get: () => p.ringd ?? 1, set: v => { if (Math.abs(v - 1) < .02) delete p.ringd; else p.ringd = +v.toFixed(2); }, say: v => Math.abs(v - 1) < .02 ? T('обычно') : times(v) })
    + notes([T('Шире кольца не бывают: дальше обломки слипаются в спутник')]) : ''));

const put = (b, k, v) => { if (v === undefined) delete b[k]; else b[k] = v; };
return {
  planet(p, star) { const s = O.star(star), gas = O.made(p.m, p.r) === 'gas'; return turning(p, s, Math.min(star.age || 4.57, s.lives)) + (gas ? '' : air(p) + ground(p)) + rings(p); },
  moon(p, m) { return ellipse(p, m) + (m.r > 1200 ? air(p, m) : '') + ground(p, m); },
  /// The slider of what a moon is made of: it belongs to the first ones.
  density: m => dial('rho', T('Плотность'), { min: 1000, max: 8000, log: true, get: () => m.rho || O.MOON, set: v => { m.rho = Math.round(v / 10) * 10; }, say: v => T('{n} г/см³', { n: sig(v / 1000) }), marks: [[1250, T('лёд')], [3300, T('камень')], [7000, T('железо')]] }),
  fold(k) { if (!open.delete(k)) open.add(k); },
  acts: {
    spin: (k, p) => () => { put(p, 'lock', k === 'lock' ? 1 : undefined); p.day = k === 'free' ? p.day || +(value(reply(p), 'locked') ? 24 : value(reply(p), 'dayHours') || 24).toPrecision(3) : 0; },
    rock: (k, p, m) => () => put(m || p, 'rock', k || undefined), kept: (k, p, m) => () => put(m || p, 'kept', (m || p).kept ? undefined : 1), model: (k, p, m) => () => put(m || p, k),
  },
};
};
