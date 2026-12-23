// «Планеты из фильмов»: the tab with places that films have made up, built anew from what the film says of them (docs/film-planets.md).
//   const films = await GenesisFilms({dive});
//   films.worlds            // for the wheel of explore.js: the middle of a system with its planets, `system()` says it to the scene
//   films.cells(world, cell)   // its panel: what the film says, what is ours
//   films.paper(el, world)  // its page for the tab «Атлас»
// systems.json holds the numbers (tools/world/films.py), pictures/ frames of the same scene.
(() => {
'use strict';
const esc = s => String(s ?? '').replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c])), V = window.GENESIS_V || '';
const FILM = { 'film-gargantua': { name: 'Интерстеллар', year: 2014 } };

// told: what the film says. ours: what is different here and why. facts: cells of the panel. go: buttons on the picture.
const PLACES = {
  'film-gargantua': { name: 'Гаргантюа', sub: 'чёрная дыра', line: 'Чёрная дыра, вокруг которой ходят все планеты фильма',
    told: 'Дыра в сто миллионов раз тяжелее Солнца. По сюжету она вращается почти с предельной скоростью, а газ вокруг неё светит, как обычная звезда.',
    ours: 'Свет вокруг дыры изгибается по расчёту. Вращения в расчёте нет, поэтому тень круглая, а планеты стоят дальше, чем в фильме. Разница яркости двух сторон диска ослаблена, как в фильме.' },
  'film-miller': { name: 'Планета Миллер', sub: 'волны 1200 м', line: 'Океан без берегов, по которому ходят волны выше километра',
    told: 'Воды там по колено, суши нет, раз в час проходит волна высотой 1200 метров. Час на этой планете длится семь лет на Земле: так сильно дыра замедляет время.',
    ours: 'Высота волн и час между ними взяты из фильма, их скорость посчитана: 440 километров в час. Глубина моря обычная, а не по колено. Время здесь почти не замедлено: так близко к дыре без вращения планета не удержалась бы.',
    facts: [['Волны', '1200 м', 'Одна проходит каждый час'], ['Час здесь, в фильме', '7 лет на Земле', 'У нас орбита дальше, и время почти не отстаёт']], go: [['wave', 'К волне'], ['sky', 'Гаргантюа в небе']] },
  'film-mann': { name: 'Планета Манна', sub: 'лёд и аммиак', line: 'Ледяной мир с воздухом, которым нельзя дышать',
    told: 'Сутки длятся 67 холодных часов и ещё 67 холодных ночных, тяжесть 80 % земной. В воздухе аммиак, облака замёрзли насквозь, а твёрдую поверхность доктор Манн выдумал.',
    ours: 'Сутки, тяжесть и холод взяты из фильма, лёд и горы построил GENESIS. Облака у нас обычные: лёд не может висеть в воздухе глыбами.',
    facts: [['Дышать', 'нельзя', 'В фильме в воздухе аммиак']], go: [['sky', 'Гаргантюа в небе']] },
  'film-edmunds': { name: 'Планета Эдмундса', sub: 'можно дышать', line: 'Сухая каменистая планета, где люди начинают заново',
    told: 'Последняя из трёх планет и единственная, где можно снять шлем. Её видно лишь в конце фильма: камни, песок и лагерь.',
    ours: 'Фильм почти ничего о ней не говорит. Воздух, климат и рельеф посчитаны так, чтобы человек там выжил.',
    facts: [['Дышать', 'можно', 'Так показано в конце фильма']], go: [['sky', 'Гаргантюа в небе']] } };

window.GenesisFilms = async o => {
  const got = await fetch('films/systems.json' + V); if (!got.ok) throw new Error('films/systems.json: ' + got.status); const { systems } = await got.json();
  const worlds = [], picture = id => `films/pictures/${id}.webp${V}`;
  systems.forEach((q, n) => {
    const s = q.star, light = { starK: s.kelvin, starL: null, starM: s.massSun }, common = { set: 'films', invented: true, film: s.id, calculated: true };
    const middle = { id: s.id, ...common, kind: 'star', parent: null, order: n, ...light, main: q.planets[0].id, system: () => q, thumb: picture(s.id), cls: null, radiusKm: 2.95325 * s.massSun, massSun: s.massSun, meanC: null, moons: q.planets.length, span: Math.max(...q.planets.map(p => p.au)), notes: {} };
    middle.kids = q.planets.map(p => {
      const m = p.numbers, air = m.make.env, o2 = air[2] / 1e3, co2 = air[8] / 1e6;
      return { id: p.id, ...common, kind: 'planet', parent: s.id, flies: true, order: p.au, ...light, thumb: picture(p.id), kids: null, cls: null, radiusKm: p.radiusEarth * 6371, gravity: m.gravityG, meanC: Math.round(m.surfaceC), minC: null, maxC: null, pressurePa: m.pressurePa,
        gases: [['N₂', Math.max(0, 1 - o2 - co2)], ['O₂', o2], ['CO₂', co2]].filter(g => g[1] > 1e-4), au: p.au, periodDays: p.days, dayHours: m.locked ? null : m.dayHours, locked: m.locked, ecc: p.e, M0: p.phase, notes: {} };
    }); worlds.push(middle, ...middle.kids);
  });
  const find = id => worlds.find(w => w.id === id), film = w => FILM[w.film], title = w => T('Фильм «{n}», {y}', { n: T(film(w).name), y: film(w).year });
  function speak() {
    for (const w of worlds) { const p = PLACES[w.id]; Object.assign(w, { title: T(p.name), sub: T(p.sub), line: T(p.line), type: T('Вымышленная система'), made: title(w), caption: `${title(w)}. ${T('Место вымышлено, облик условный.')}`, notes: { heat: T('расчёт GENESIS'), size: '', mass: '', light: '' } }); }
  }
  speak(); if (T.onchange) T.onchange(speak);

  const big = x => x.toLocaleString(T.locale, { notation: 'compact', maximumSignificantDigits: 2 });
  function cells(w, cell) {
    if (w.kids) {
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
      <nav>${all.map(x => `<a href="#atlas/${x.id}"><img src="${picture(x.id)}" alt="" width="64" height="64">${esc(T(PLACES[x.id].name))}</a>`).join('')}</nav>
      <p class="fine">${esc(T('Это работа поклонников, а не создателей фильма. Все места построены заново по описаниям: кадров, музыки и моделей из фильма здесь нет. Права на фильм принадлежат его владельцам.'))}</p></section>`; el.scrollTop = 0;
  }
  return { worlds, find, paper, cells, speak, visit, lead: worlds[0].id };
};
window.GenesisFilms.PLACES = PLACES;
})();
