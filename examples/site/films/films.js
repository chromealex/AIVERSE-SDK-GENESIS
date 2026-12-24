// «Планеты из фильмов»: the tab with places that films have made up, built anew from what the film says of them (docs/film-planets.md).
//   const films = await GenesisFilms({dive});
//   films.worlds            // for the wheel of explore.js: the middle of a system with its planets, `system()` says it to the scene
//   films.cells(world, cell)   // its panel: what the film says, what is ours
//   films.paper(el, world)  // its page for the tab «Атлас»
// systems.json holds the numbers (tools/world/films.py), pictures/ frames of the same scene.
(() => {
'use strict';
const esc = s => String(s ?? '').replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c])), V = window.GENESIS_V || '';
const FILM = { 'film-gargantua': { name: 'Интерстеллар', year: 2014 }, 'film-yavin-star': { name: 'Звёздные войны', year: 1977 }, 'film-m6-117-star': { name: 'Чёрная дыра (Pitch Black)', year: 2000 } };

// told: what the film says. ours: what is different here and why. facts: cells of the panel. go: buttons on the picture.
const PLACES = {
  'film-gargantua': { name: 'Гаргантюа', sub: 'чёрная дыра', line: 'Чёрная дыра, вокруг которой ходят все планеты фильма',
    told: 'Дыра в сто миллионов раз тяжелее Солнца. По сюжету она вращается почти с предельной скоростью, а газ вокруг неё светит, как обычная звезда.',
    ours: 'Свет вокруг дыры изгибается по расчёту. Вращения в расчёте нет, поэтому тень круглая, а планеты стоят дальше, чем в фильме. Разница яркости двух сторон диска ослаблена, как в фильме.' },
  'film-miller': { name: 'Миллер', sub: 'волны 1200 м', line: 'Океан без берегов, по которому ходят волны выше километра',
    told: 'Воды там по колено, суши нет, раз в час проходит волна высотой 1200 метров. Час на этой планете длится семь лет на Земле: так сильно дыра замедляет время.',
    ours: 'Высота волн и час между ними взяты из фильма, их скорость посчитана: 440 километров в час. Глубина моря обычная, а не по колено. Время здесь почти не замедлено: так близко к дыре без вращения планета не удержалась бы.',
    facts: [['Волны', '1200 м', 'Одна проходит каждый час'], ['Час здесь, в фильме', '7 лет на Земле', 'У нас орбита дальше, и время почти не отстаёт']], go: [['wave', 'К волне'], ['sky', 'Гаргантюа в небе']] },
  'film-mann': { name: 'Манн', sub: 'лёд и аммиак', line: 'Ледяной мир с атмосферой, которой нельзя дышать',
    told: 'Сутки длятся 67 холодных часов и ещё 67 холодных ночных, тяжесть 80 % земной. В атмосфере аммиак, облака замёрзли насквозь, а твёрдую поверхность доктор Манн выдумал.',
    ours: 'Сутки, тяжесть и холод взяты из фильма, лёд и горы построил GENESIS. Облака у нас обычные: лёд не может висеть в небе глыбами.',
    facts: [['Дышать', 'нельзя', 'В фильме в атмосфере аммиак']], go: [['sky', 'Гаргантюа в небе']] },
  'film-edmunds': { name: 'Эдмундс', sub: 'можно дышать', line: 'Сухая каменистая планета, где люди начинают заново',
    told: 'Последняя из трёх планет и единственная, где можно снять шлем. Её видно лишь в конце фильма: камни, песок и лагерь.',
    ours: 'Фильм почти ничего о ней не говорит. Атмосфера, климат и рельеф посчитаны так, чтобы человек там выжил.',
    facts: [['Дышать', 'можно', 'Так показано в конце фильма']], go: [['sky', 'Гаргантюа в небе']] },
  'film-yavin-star': { name: 'Звезда Явина', sub: 'система Явина', line: 'Звезда, у которой повстанцы взорвали «Звезду смерти»',
    told: 'Вокруг неё ходит красный гигант Явин. На его четвёртой луне прячется база повстанцев, и боевая станция империи летит туда, чтобы уничтожить луну одним выстрелом.',
    ours: 'О самой звезде фильм ничего не говорит. Её размер, яркость и расстояния до планеты выбраны нами.' },
  'film-death-star': { name: 'Звезда смерти', sub: 'поперечник 160 км', line: 'Боевая станция величиной с небольшую луну',
    told: 'Луч из чаши на её боку раскалывает планету. Слабое место одно: узкая траншея, а в её конце шахта, ведущая прямо к реактору.',
    ours: 'Модель сделана нами с нуля: поперечник взят из справочников по фильму, размеры траншей, чаши и надстроек выбраны на глаз. Шахты и залов внутри нет.',
    facts: [['Поперечник', '160 км', 'Как у небольшого астероида'], ['Большая траншея', '1,4 км шириной', 'Идёт по всему экватору'], ['Узкая траншея', '75 м шириной', 'Такой летели истребители'], ['Чаша излучателя', '43 км', 'Отсюда бьёт луч']], go: [['trench', 'Большая траншея'], ['run', 'Узкая траншея'], ['dish', 'Чаша излучателя']] },
  'film-yavin': { name: 'Явин', sub: 'красный гигант', line: 'Газовая планета, вокруг которой ходит «Звезда смерти»',
    told: 'Огромная красная планета без твёрдой поверхности. Боевая станция обходит её, чтобы увидеть четвёртую луну и выстрелить.',
    ours: 'Размер взят из справочников по фильму. Облака и ветры посчитаны, красный цвет задан по фильму.' },
  'film-yavin-4': { name: 'Явин-4', sub: 'луна повстанцев', line: 'Тёплая луна в джунглях, где прячется база повстанцев',
    told: 'Луну покрывают джунгли, из которых торчат древние каменные храмы. В одном из них база, откуда взлетают истребители.',
    ours: 'Климат, моря и рельеф посчитаны для луны такого размера, только дождей задано вдвое больше: иначе джунгли не выросли бы. Храмов и базы здесь нет.',
    facts: [['Дышать', 'можно', 'В фильме люди ходят там без масок']] },
  'film-m6-117-star': { name: 'Карлик', sub: 'красное солнце', line: 'Ближнее из трёх солнц, вокруг него ходит планета',
    told: 'Планету освещают три солнца: красное и жёлтое стоят рядом, голубое с другой стороны неба. Поэтому там всегда день.',
    ours: 'Красный карлик и планета рядом с ним образуют устойчивую систему. Два других солнца, жёлтый гигант и голубая звезда, стоят в 13 раз дальше, чем Земля от Солнца, и обходят карлика за 22 года. Размеры, яркость и расстояния выбраны нами.',
    facts: [['Похожая настоящая система', 'LTT 1445', 'Там планета ходит вокруг одного из трёх красных карликов']] },
  'film-m6-117': { name: 'M6-117', sub: 'три солнца', line: 'Пустыня, где темнеет только в затмение',
    told: 'Планета стоит между своими солнцами, и ночи на ней нет. Раз в 22 года соседняя планета с кольцами закрывает свет, и наступает тьма.',
    ours: 'Между солнцами планета не удержалась бы: такое место неустойчиво. У нас она ходит близко к красному карлику, а два других солнца стоят далеко. Когда они оказываются с разных сторон, ночи нет нигде на планете, это около четырёх суток за год в 58 суток. В остальное время ночь бывает. По расчёту моря при таком свете давно испарились.',
    facts: [['День без ночи', '4 суток из 58', 'Когда солнца стоят с разных сторон'], ['Большое затмение', 'раз в 15 лет', 'Наш расчёт, в фильме раз в 22 года'], ['Темнота', 'меньше часа', 'Ещё три часа света меньше половины. В фильме она длится намного дольше']], go: [['suns', 'Три солнца'], ['dark', 'Затмение'], ['white', 'День без ночи']] },
  'film-m6-117-giant': { name: 'Сосед', sub: 'гигант с кольцами', line: 'Планета с кольцами, которая закрывает красное солнце',
    told: 'Огромная планета с кольцами проходит перед солнцами, и на соседней планете становится темно.',
    ours: 'Гигант рыхлый: он почти с Юпитер, но в четыре раза легче. Ближе он сбил бы соседа с орбиты, меньше не закрыл бы солнце целиком. Кольца из камней: лёд так близко к звезде испарился бы. Чтобы темнело на недели, кольца нужны огромные: у звезды V1400 Центавра что-то подобное закрывало свет 56 дней.' } };
// Turned about the axis of the ground and the line of sight: azimuth from a place to where a star stands overhead, and a place where `mid` stands so high over the horizon, off the line from a to b.
const SUNS_NEAR = 22.6, DARK = 2.25;      // days before the eclipse, when the red sun and the far pair stand 35 degrees apart; hours of the eclipse to each side of its middle
const RAD = Math.PI / 180, way = p => [Math.cos(p.lat * RAD) * Math.cos(p.lon * RAD), Math.cos(p.lat * RAD) * Math.sin(p.lon * RAD), Math.sin(p.lat * RAD)], unit = v => { const l = Math.hypot(...v) || 1; return v.map(x => x / l); }, over = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const placeOf = v => ({ lat: Math.asin(v[2]) / RAD, lon: Math.atan2(v[1], v[0]) / RAD });
function stand(mid, along, high) { const t = (90 - high) * RAD, side = unit(over(mid, along)), k = side[2] < 0 ? -1 : 1, p = placeOf(mid.map((v, i) => v * Math.cos(t) + side[i] * k * Math.sin(t))), at = way(p), east = [-Math.sin(p.lon * RAD), Math.cos(p.lon * RAD), 0], north = over(at, east), d = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; return { ...p, heading: Math.atan2(d(mid, east), d(mid, north)) / RAD }; }

window.GenesisFilms = async o => {
  const got = await fetch('films/systems.json' + V); if (!got.ok) throw new Error('films/systems.json: ' + got.status); const { systems } = await got.json();
  const worlds = [], picture = id => `films/pictures/${id}.webp${V}`;
  // On the wheel and in the cells a body is a square: its own small picture, a star is painted from its temperature.
  const face = id => `films/pictures/${id}-face.webp${V}`, sun = k => { const c = document.createElement('canvas'); c.width = c.height = 192; window.GenesisStar.paint(c.getContext('2d'), 96, 96, 82, k, .25); return c.toDataURL('image/webp', .9); };
  systems.forEach((q, n) => {
    const s = q.star, light = { starK: s.kelvin, starL: s.radiusSun ? s.radiusSun ** 2 * (s.kelvin / 5772) ** 4 : null, starM: s.massSun }, common = { set: 'films', invented: true, film: s.id, calculated: true };
    const middle = { id: s.id, ...common, kind: 'star', parent: null, order: n, ...light, main: q.planets[0].id, system: () => q, thumb: s.radiusSun ? sun(s.kelvin) : face(s.id), cls: null, radiusKm: s.radiusSun ? s.radiusSun * 695700 : 2.95325 * s.massSun, massSun: s.massSun, hole: !s.radiusSun, meanC: s.radiusSun ? s.kelvin - 273 : null, moons: q.planets.length + q.planets.flatMap(p => p.moons || []).length, span: Math.max(...q.planets.map(p => p.au)), notes: {} };
    // A planet, then its moons: on the wheel all of them stand beside the star.
    middle.kids = q.planets.flatMap(p => [p, ...(p.moons || []).map(m => ({ ...m, au: p.au, around: p.id, orbitKm: m.km, radiusEarth: m.radiusKm / 6371 }))]).map(p => {
      const plain = { id: p.id, ...common, kind: p.orbitKm ? 'moon' : 'planet', parent: s.id, around: p.around, flies: true, order: p.au + (p.orbitKm || 0) / 1e9, ...light, thumb: face(p.id), kids: null, cls: null, radiusKm: p.radiusEarth * 6371, meanC: null, minC: null, maxC: null, gases: [], au: p.orbitKm ? null : p.au, orbitKm: p.orbitKm, periodDays: p.days, dayHours: p.dayHours || null, locked: false, ecc: p.e, M0: p.phase, notes: {} };
      if (!p.numbers) return Object.assign(plain, p.gas ? { gravity: p.gas.gravityG } : {});
      const m = p.numbers, air = m.make.env, o2 = air[2] / 1e3, co2 = air[8] / 1e6;
      return { ...plain, gravity: m.gravityG, meanC: Math.round(m.surfaceC), minC: null, maxC: null, pressurePa: m.pressurePa,
        gases: [['N₂', Math.max(0, 1 - o2 - co2)], ['O₂', o2], ['CO₂', co2]].filter(g => g[1] > 1e-4), dayHours: m.locked ? null : m.dayHours, locked: m.locked };
    }); worlds.push(middle, ...middle.kids);
  });
  const find = id => worlds.find(w => w.id === id), film = w => FILM[w.film], title = w => T('Фильм «{n}», {y}', { n: T(film(w).name), y: film(w).year });
  function speak() {
    for (const w of worlds) { const p = PLACES[w.id]; Object.assign(w, { title: T(p.name), sub: T(p.sub), line: T(p.line), type: T('Вымышленная система'), made: title(w), caption: `${title(w)}. ${T('Место вымышлено, облик условный.')}`, notes: { heat: T('расчёт GENESIS'), size: '', mass: '', light: '' } }); }
  }
  speak(); if (T.onchange) T.onchange(speak);

  const big = x => x.toLocaleString(T.locale, { notation: 'compact', maximumSignificantDigits: 2 });
  function cells(w, cell) {
    if (w.kids && w.hole) {
      cell('mass', T('Масса дыры'), T('{n} масс Солнца', { n: big(w.massSun) }), T('Столько назвал научный консультант фильма Кип Торн'), true);
      cell('edge', T('Поперечник горизонта'), big(2 * w.radiusKm) + ' ' + T('км'), T('Из-под этой границы не выходит даже свет'), true);
      cell('kids', T('Планеты'), T.num(w.moons), T('Все из фильма'));
    }
    (PLACES[w.id].facts || []).forEach(([name, text, note], i) => cell('film' + i, T(name), T(text), T(note)));
    cell('tale', T('Из фильма'), T(film(w).name), T('Место вымышлено, облик условный.'));
  }

  // ---- on the picture: where to look
  let at = null; const row = () => at && at.spots.querySelector('div:not(.clock)');
  function buttons() {
    const go = at && at.world.film && PLACES[at.world.id].go; if (!go) return; let e = row(); if (!e) { e = document.createElement('div'); at.spots.prepend(e); }
    e.innerHTML = go.map(([k, n]) => `<button type="button" data-film="${k}" aria-pressed="false">${esc(T(n))}</button>`).join(''); at.spots.hidden = false;
  }
  function visit(k) {
    if (!at || !at.world.film) return; const v = at.view, e = row(); if (e) for (const b of e.querySelectorAll('[data-film]')) b.setAttribute('aria-pressed', b.dataset.film === k);
    if (k === 'suns' || k === 'dark' || k === 'white') return three(k, v);
    // The way there takes some ten seconds; the wave is then so far that one sees all of it, and comes in half a minute.
    if (k === 'wave') { const q = v.surge && v.surge(at.world.id, 5200, 10); if (q) v.go({ lat: q.lat, lon: q.lon, heading: q.heading, distance: 70, tilt: 88 }); }
    // Over the clouds, and from far north: there the disc lies along the horizon, at the equator it would stand upright.
    // Along the great trench low over its floor; along the narrow one between its walls; over the edge of the dish.
    if (k === 'trench') v.go({ lat: 0, lon: 50, heading: 90, distance: 1900, tilt: 80 });
    if (k === 'run') v.go({ lat: 24, lon: 90, heading: 0, distance: 170, tilt: 80 });
    if (k === 'dish') v.go({ lat: 16, lon: -14, heading: 55, distance: 60000, tilt: 40 });
    const s = k === 'sky' && v.state().sun; if (s) v.go({ lat: 78, lon: s.lon, heading: 180, distance: 15000, tilt: 98 });
  }
  // The planet of three suns. Its suns stand together, or its neighbour before the red one, only on certain days: the date goes there, and back when one leaves.
  let was = null, run = 0; const back = () => { run++; if (was) was[0].time(was[1]); was = null; };
  function three(k, v) {
    const { jd } = systems.find(q => q.planets.some(p => p.id === at.world.id)), id = at.world.id, mine = ++run; was = was || [v, v.jd]; v.time(jd + { suns: -SUNS_NEAR, dark: -DARK / 24, white: -1.2 }[k]);
    const s = v.suns(id).map(way); if (s.length < 3) return; const pair = unit(s[1].map((x, i) => x + s[2][i])), mid = unit(s[0].map((x, i) => x + pair[i])), along = s[0].map((x, i) => x - pair[i]);
    if (k === 'suns') { const q = stand(mid, along, 21); v.go({ ...q, distance: 60, tilt: 98 }); }
    if (k === 'white') v.go({ ...stand(mid, along, 90), distance: 2.4e7, tilt: 0, heading: 0 });
    if (k !== 'dark') return;
    // The sun goes by 2 degrees in 17 minutes; four and a half hours of it pass in three quarters of a minute once the camera stands.
    v.go({ ...stand(s[0], over([0, 0, 1], s[0]), 24), distance: 60, tilt: 101 }); let from = null;
    const step = now => { if (mine !== run) return; if (v.state().flying) return requestAnimationFrame(step); from ??= now; const x = Math.min(1, (now - from) / 45e3); v.time(jd + (2 * x - 1) * DARK / 24); if (x < 1) requestAnimationFrame(step); }; requestAnimationFrame(step);
  }
  let late = null;
  addEventListener('genesis:land', e => { at = e.detail; buttons(); if (late && late.id === at.world.id) { const k = late.k; late = null; visit(k); } });
  addEventListener('genesis:leave', () => { back(); at = null; });
  document.addEventListener('click', e => { const b = e.target.closest && e.target.closest('[data-film]'); if (!b) return; if (b.closest('.films')) { late = { id: b.dataset.world, k: b.dataset.film }; o.dive(b.dataset.world, () => { late = null; visit(b.dataset.film); }); } else visit(b.dataset.film); });
  if (T.onchange) T.onchange(buttons);

  // ---- the page
  function paper(el, w) {
    const p = PLACES[w.id], all = worlds.filter(x => x.film === w.film && x !== w);
    el.innerHTML = `<section class="far-paper films"><p class="kind">${esc(title(w))}</p><h2>${esc(T(p.name))}</h2><p>${esc(T(p.line))}</p><img class="view" src="${picture(w.id)}" alt="" width="720" height="440">
      <h3>${esc(T('В фильме'))}</h3><p>${esc(T(p.told))}</p><h3>${esc(T('Здесь'))}</h3><p>${esc(T(p.ours))}</p>
      ${(p.go || []).map(([k, n]) => `<button type="button" data-film="${k}" data-world="${w.id}">${esc(T(n))}</button>`).join('')}
      <nav>${all.map(x => `<a href="#atlas/${x.id}"><img src="${x.thumb}" alt="" width="64" height="64">${esc(T(PLACES[x.id].name))}</a>`).join('')}</nav>
      <p class="fine">${esc(T('Это работа поклонников, а не создателей фильма. Все места построены заново по описаниям: кадров, музыки и моделей из фильма здесь нет. Права на фильм принадлежат его владельцам.'))}</p></section>`; el.scrollTop = 0;
  }
  return { worlds, find, paper, cells, speak, visit, lead: worlds[0].id };
};
window.GenesisFilms.PLACES = PLACES;
})();
