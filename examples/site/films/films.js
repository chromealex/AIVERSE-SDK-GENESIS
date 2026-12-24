// «Планеты из фильмов»: the tab with places that films have made up, built anew from what the film says of them (docs/film-planets.md).
//   const films = await GenesisFilms({dive});
//   films.worlds            // for the wheel of explore.js: the middle of a system with its planets, `system()` says it to the scene
//   films.cells(world, cell)   // its panel: what the film says, what is ours
//   films.paper(el, world)  // its page for the tab «Атлас»
// systems.json holds the numbers (tools/world/films.py), pictures/ frames of the same scene.
(() => {
'use strict';
const esc = s => String(s ?? '').replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c])), V = window.GENESIS_V || '';
const FILM = { 'film-gargantua': { name: 'Интерстеллар', year: 2014 }, 'film-yavin-star': { name: 'Звёздные войны', year: 1977 }, 'film-tatoo-1': { name: 'Звёздные войны', year: 1977 } };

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
    facts: [['Поперечник', '160 км', 'Как у небольшого астероида'], ['Большая траншея', '3 км шириной', 'Идёт по всему экватору'], ['Узкая траншея', '90 м шириной', 'Такой летели истребители'], ['Чаша излучателя', '37 км', 'Отсюда бьёт луч']], go: [['trench', 'Большая траншея'], ['run', 'Узкая траншея'], ['dish', 'Чаша излучателя']] },
  'film-yavin': { name: 'Явин', sub: 'красный гигант', line: 'Газовая планета, вокруг которой ходит «Звезда смерти»',
    told: 'Огромная красная планета без твёрдой поверхности. Боевая станция обходит её, чтобы увидеть четвёртую луну и выстрелить.',
    ours: 'Размер взят из справочников по фильму. Облака и ветры посчитаны, красный цвет задан по фильму.' },
  'film-yavin-4': { name: 'Явин-4', sub: 'луна повстанцев', line: 'Тёплая луна в джунглях, где прячется база повстанцев',
    told: 'Луну покрывают джунгли, из которых торчат древние каменные храмы. В одном из них база, откуда взлетают истребители.',
    ours: 'Климат, моря и рельеф посчитаны для луны такого размера, только дождей задано вдвое больше: иначе джунгли не выросли бы. Храмов и базы здесь нет.',
    facts: [['Дышать', 'можно', 'В фильме люди ходят там без масок']] },
  'film-tatoo-1': { name: 'Тату I и Тату II', sub: 'двойная звезда', line: 'Два солнца, вокруг которых ходит пустынная планета',
    told: 'Над Татуином висят два солнца, желтоватое и красноватое, и вечером они садятся одно за другим. Справочники по фильму зовут их Тату I и Тату II.',
    ours: 'Массы, яркость и расстояние между солнцами выбраны нами. Друг друга они обходят за 11 суток, а планета ходит вокруг обоих. Ближе 0,31 а. е. её орбита не удержалась бы, но Татуин втрое дальше. Настоящие планеты у двух солнц известны, первой нашли Kepler-16 b.',
    facts: [['Второе солнце', '4700 °C', 'Холоднее и краснее первого'], ['Между солнцами', '18 млн км', 'Втрое меньше, чем от Меркурия до Солнца']] },
  'film-tatooine': { name: 'Татуин', sub: 'два солнца', line: 'Пустынная планета, над которой заходят два солнца',
    told: 'Сухой мир из песка, камня и солончаков на краю галактики. Вечером здесь садятся сразу два солнца. По справочникам сутки длятся 23 часа, а год 304 дня.',
    ours: 'Сутки и год взяты из справочников. У каждого солнца здесь свой свет, свои тени и свой закат. Климат посчитал GENESIS: в среднем около 15 °C, открытой воды нет. Дюны, каньоны и солончаки построены генератором. Посёлков, машин и существ из фильма здесь нет.',
    facts: [['Солнца в небе', 'два', 'Тени от камней и скал тоже двойные'], ['Дышать', 'можно', 'В фильме люди ходят там без масок']], go: [['dusk', 'Двойной закат'], ['dunes', 'Море дюн'], ['canyon', 'Каньон'], ['buttes', 'Столовые горы'], ['salt', 'Солончак'], ['dust', 'Пыльная буря']] } };

// at: latitude, longitude, distance, tilt, heading. sun: the place the first sun stands over.
const SPOTS = {
  dusk: { at: [34.8326, -131.5675, 796, 84, -84], sun: [7.77, 139.13] }, dunes: { at: [43.3027, 150.4379, 1970, 85.5, 12], sun: [1.79, -135.82] }, canyon: { at: [-1.8249, 52.8377, 7960, 85.8, -155.4], sun: [-.74, -13.17] },
  buttes: { at: [7.4691, 103.615, 846, 88.9, -3.7], sun: [4.08, 30.25] }, salt: { at: [-.6524, 128.4735, 441, 88.9, -49.1], sun: [3.78, 50.54] } };
let trip = 0;

window.GenesisFilms = async o => {
  const got = await fetch('films/systems.json' + V); if (!got.ok) throw new Error('films/systems.json: ' + got.status); const { systems } = await got.json();
  const worlds = [], picture = id => `films/pictures/${id}.webp${V}`;
  // On the wheel and in the cells a body is a square: its own small picture, a star is painted from its temperature.
  const face = id => `films/pictures/${id}-face.webp${V}`, sun = k => { const c = document.createElement('canvas'); c.width = c.height = 192; window.GenesisStar.paint(c.getContext('2d'), 96, 96, 82, k, .25); return c.toDataURL('image/webp', .9); };
  systems.forEach((q, n) => {
    const s = q.star, light = { starK: s.kelvin, starL: s.radiusSun ? [s, ...s.companions || []].reduce((a, m) => a + m.radiusSun ** 2 * (m.kelvin / 5772) ** 4, 0) : null, starM: s.massSun }, common = { set: 'films', invented: true, film: s.id, calculated: true };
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
    // The way there takes some ten seconds; the wave is then so far that one sees all of it, and comes in half a minute.
    if (k === 'wave') { const q = v.surge && v.surge(at.world.id, 5200, 10); if (q) v.go({ lat: q.lat, lon: q.lon, heading: q.heading, distance: 70, tilt: 88 }); }
    // Over the clouds, and from far north: there the disc lies along the horizon, at the equator it would stand upright.
    // Along the great trench low over its floor; along the narrow one between its walls; over the edge of the dish.
    if (k === 'trench') v.go({ lat: 0, lon: -100, heading: 90, distance: 420, tilt: 87 });
    if (k === 'run') v.go({ lat: 24, lon: -90, heading: 0, distance: 34, tilt: 87 });
    if (k === 'dish') v.go({ lat: 22, lon: -4, heading: 8, distance: 42000, tilt: 48 });
    // Tatooine: places of examples/planet/Vistas.h with the suns where the picture is best; a storm goes when another place is chosen.
    const spot = SPOTS[k === 'dust' ? 'buttes' : k];
    if (spot && at.world.id === 'film-tatooine') {
      const id = at.world.id, [lat, lon, distance, tilt, heading] = spot.at, q = ++trip; if (v.sky) v.sky(null); if (v.sunOver) v.sunOver(...spot.sun); v.go({ lat, lon, distance, tilt, heading });
      // The scene knows what weather a place has only once the camera is there.
      if (k === 'dust' && v.sky) (async () => { for (let i = 0; i < 80; i++) { await new Promise(r => setTimeout(r, 500)); if (q !== trip || !at || at.world.id !== id) return; if (!v.state().flying && v.weather && v.weather.choices.includes('dust')) { v.sky('dust'); return; } } })();
    }
    const s = k === 'sky' && v.state().sun; if (s) v.go({ lat: 78, lon: s.lon, heading: 180, distance: 15000, tilt: 98 });
  }
  let late = null;
  addEventListener('genesis:land', e => { at = e.detail; buttons(); if (late && late.id === at.world.id) { const k = late.k; late = null; visit(k); } });
  addEventListener('genesis:leave', () => { at = null; });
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
