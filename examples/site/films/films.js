// «Планеты из фильмов»: the tab with places that films have made up, built anew from what the film says of them (docs/film-planets.md).
//   const films = await GenesisFilms({dive});
//   films.worlds            // for the wheel of explore.js: the middle of a system with its planets, `system()` says it to the scene
//   films.cells(world, cell)   // its panel: what the film says, what is ours
//   films.paper(el, world)  // its page for the tab «Атлас»
// systems.json holds the numbers (tools/world/films.py), pictures/ frames of the same scene.
(() => {
'use strict';
const esc = s => String(s ?? '').replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c])), V = window.GENESIS_V || '';
const FILM = { 'film-gargantua': { name: 'Интерстеллар', year: 2014 }, 'film-yavin-star': { name: 'Звёздные войны', year: 1977 }, 'film-canopus': { name: 'Дюна', year: 2021 } };

// told: what the film says. ours: what is different here and why. why: more parts of its page, [heading, words]. facts: cells of the panel. go: buttons on the picture.
/// A place whose id stands here is not on the site at all: neither in the scene nor in the lists. The one line to change when the owner of a film asks to take
/// something away, for instance ['film-death-star'].
const AWAY = [];

const PLACES = {
  'film-gargantua': { name: 'Гаргантюа', sub: 'чёрная дыра', line: 'Чёрная дыра, вокруг которой ходят все планеты фильма',
    told: 'Дыра в сто миллионов раз тяжелее Солнца. По сюжету она вращается почти с предельной скоростью, а газ вокруг неё светит, как обычная звезда.',
    ours: 'Свет вокруг дыры изгибается по расчёту. Вращения в расчёте нет, поэтому тень круглая, а планеты стоят дальше, чем в фильме. Разница яркости двух сторон диска ослаблена, как в фильме.' },
  'film-miller': { name: 'Миллер', sub: 'волны 1200 м', line: 'Океан без берегов, по которому ходят волны выше километра',
    told: 'Воды там по колено, суши нет, раз в час проходит волна высотой 1200 метров. Час на этой планете длится семь лет на Земле: так сильно дыра замедляет время.',
    ours: 'Высота волн и час между ними взяты из фильма. Идея научная: дыра стягивает воду в два горба, планета покачивается, и горбы ходят по ней. Остальное с наукой не сходится. Обычная волна не бывает выше 0,8 глубины под ней, а вал в 1200 метров по воде до колена шёл бы 4 километра в секунду. Здесь он идёт 440 километров в час, это выбрали мы. Дно у нас неровное: отмели по колено и ямы до 30 метров, а перед волной море отступает. Планета нарисована дальше от дыры, чем в фильме, и время на таком расстоянии почти не замедлено. Часы рядом с картинкой считают его для орбиты из фильма.',
    life: 'Горячие источники с цветными плёнками микробов на дне придумали мы, в фильме их нет. Своей жизни здесь не хватило бы времени: пока снаружи проходит 10 миллиардов лет, на планете из фильма проходит около 160 тысяч, а на Земле первым микробам понадобились сотни миллионов. К тому же дыра усиливает падающий к ней свет. По расчёту физиков, даже слабое фоновое излучение космоса нагрело бы такую планету почти до 900 градусов.',
    facts: [['Волны', '1200 м', 'Одна проходит каждый час'], ['Час здесь, в фильме', '7 лет на Земле', 'У нас орбита дальше, и время почти не отстаёт']], go: [['wave', 'К волне'], ['springs', 'Горячие источники'], ['sky', 'Гаргантюа в небе']] },
  'film-mann': { name: 'Манн', sub: 'лёд и аммиак', line: 'Ледяной мир с атмосферой, которой нельзя дышать',
    told: 'Сутки длятся 67 холодных часов и ещё 67 холодных ночных, тяжесть 80 % земной. В атмосфере аммиак, облака замёрзли насквозь, а твёрдую поверхность доктор Манн выдумал.',
    ours: 'Сутки, тяжесть и холод взяты из фильма. Облака здесь замёрзли и лежат на горах, потому что висеть в небе лёд не может. Подо льдом пустота глубже километра, а на её дне рассол, который густеет от холода.',
    facts: [['Дышать', 'нельзя', 'В фильме в атмосфере аммиак'], ['До рассола', 'больше километра', 'Сквозь провал во льду']],
    go: [['glacier', 'Над ледником'], ['clouds', 'Замёрзшие облака'], ['hollow', 'В провал'], ['brine', 'К рассолу'], ['deep', 'В рассол'], ['out', 'Наружу'], ['sky', 'Гаргантюа в небе']] },
  'film-edmunds': { name: 'Эдмундс', sub: 'можно дышать', line: 'Сухая каменистая планета, где люди начинают заново',
    told: 'Последняя из трёх планет и единственная, где можно снять шлем. Её видно лишь в конце фильма: камни, песок и лагерь.',
    ours: 'Фильм почти ничего о ней не говорит. Атмосфера, климат и рельеф посчитаны так, чтобы человек там выжил. Лагерь придуман нами, на лагерь из фильма он не похож: стоит на дне каньона, в 120 метрах от реки. Ползунок лет показывает, как от него расходится земная жизнь. Скорости взяты с Земли: трава с острова Сюртсей, почвенные корки и лишайники из пустыни на юге Испании. Что земная жизнь здесь приживётся, это наше допущение.',
    facts: [['Дышать', 'можно', 'Так показано в конце фильма'], ['Дождей за год', '124 мм', 'Как в полупустыне: трава держится только у реки'], ['Трава', '8 метров в год', 'Так быстро она шла по острову Сюртсей'], ['Каньон', '1200 м глубиной', 'Река течёт по его дну']], go: [['camp', 'Лагерь'], ['shore', 'Берег реки'], ['canyon', 'Каньон'], ['sky', 'Гаргантюа в небе']], years: true },
  'film-yavin-star': { name: 'Звезда Явина', sub: 'система Явина', line: 'Звезда, у которой повстанцы взорвали «Звезду смерти»',
    told: 'Вокруг неё ходит красный гигант Явин. На его четвёртой луне прячется база повстанцев, и боевая станция империи летит туда, чтобы уничтожить луну одним выстрелом.',
    ours: 'О самой звезде фильм ничего не говорит. Её размер, яркость и расстояния до планеты выбраны нами.' },
  'film-death-star': { name: 'Звезда смерти', sub: 'поперечник 160 км', line: 'Боевая станция величиной с небольшую луну',
    rights: 'Неофициальная работа поклонников, не связана с Lucasfilm и Disney.',
    told: 'Луч из чаши на её боку раскалывает планету. Слабое место одно: узкая траншея, а в её конце шахта, ведущая прямо к реактору.',
    ours: 'Модель сделана нами с нуля: поперечник взят из справочников по фильму, размеры траншей, чаши и надстроек выбраны на глаз. Ангар, коридор и мост над шахтой построены по мотивам фильма, а их расположение, туннель и зал реактора придуманы нами.',
    facts: [['Поперечник', '160 км', 'Как у небольшого астероида'], ['Большая траншея', '1,4 км шириной', 'Идёт по всему экватору'], ['Узкая траншея', '75 м шириной', 'Такой летели истребители'], ['Чаша излучателя', '43 км', 'Отсюда бьёт луч'], ['Тяжесть внутри', 'как на Земле', 'Так в фильме. Сама станция притягивала бы к своей середине в 400 раз слабее']], go: [['hangar', 'В ангар'], ['shaft', 'Шахта'], ['reactor', 'Реактор'], ['out', 'Наружу'], ['trench', 'Большая траншея'], ['run', 'Узкая траншея'], ['dish', 'Чаша излучателя']] },
  'film-yavin': { name: 'Явин', sub: 'красный гигант', line: 'Газовая планета, вокруг которой ходит «Звезда смерти»',
    told: 'Огромная красная планета без твёрдой поверхности. Боевая станция обходит её, чтобы увидеть четвёртую луну и выстрелить.',
    ours: 'Размер взят из справочников по фильму. Облака и ветры посчитаны, красный цвет задан по фильму.' },
  'film-yavin-4': { name: 'Явин-4', sub: 'спутник Явина', line: 'Четвёртый спутник газового гиганта Явин, весь в джунглях',
    told: 'Луну покрывают джунгли, из которых торчат древние каменные храмы. В одном из них база, откуда взлетают истребители.',
    ours: 'Климат, моря и рельеф посчитаны для луны такого размера, только дождей задано вдвое больше: иначе джунгли не выросли бы. Храмов и базы здесь нет.',
    facts: [['Дышать', 'можно', 'В фильме люди ходят там без масок']] },
  'film-canopus': { name: 'Канопус', sub: 'звезда Арракиса', line: 'Настоящая звезда, у которой роман поместил Арракис',
    told: 'Фильм звезду не называет. В романе Фрэнка Герберта Арракис ходит вокруг Канопуса, второй по яркости звезды земного неба.',
    ours: 'Размер, температура и место звезды измерены: она в 73 раза шире Солнца и светит примерно как 16 000 Солнц. Поэтому планета стоит в 115 раз дальше от неё, чем Земля от Солнца. Планет у Канопуса никто не находил.' },
  'film-arrakis': { name: 'Арракис', sub: 'море песка', line: 'Планета почти без воды, где песок лежит вместо моря',
    told: 'Пустыня от полюса до полюса, вода дороже всего, люди живут на скалах среди песка. Бури там сдирают обшивку с кораблей, а в небе стоят две луны.',
    ours: 'Из фильма взяты только имя и общая идея. Песок у нас покрывает три четверти планеты, скалы торчат из него островами. Климат посчитал GENESIS, форма суши, луны и бури наши. Зданий, машин и червей здесь нет.',
    why: [['Откуда кислород', 'На Земле его дают растения и водоросли, а им нужна вода. На сухой планете пополнять запас некому, и породы за миллионы лет его свяжут. В романе кислород выделяют песчаные черви, это вымысел. Правдоподобнее, что запас остался от высохшего моря: его делала жизнь или сам свет звезды, который разбивал пар, а водород улетал. На такой запас хватило бы слоя воды около трёх метров. Мы кислород задали, а не посчитали.'],
      ['Какой высоты бывают дюны', 'Песок осыпается, если склон круче 30–34 градусов, при любой тяжести. Самые большие дюны растут всё медленнее, и решают запас песка и время. На Земле рекорд около 460 метров, в пустыне Бадын-Джаран. У нас гряды стоят через 5 километров и поднимаются на 350–470 метров. Песчаных гор выше километра нет ни на Земле, ни на Марсе.'],
      ['Бури и шапки', 'В романе ветер бури доходит до 700 километров в час. У нас около 100, как в сильных пыльных бурях Земли, а пыль поднимается на 5 километров. Лёд на полюсах держится потому, что ось планеты наклонена всего на 3 градуса: при большом наклоне он таял бы каждое лето.'],
      ['Слабое место', 'Канопусу лишь десятки миллионов лет. За это время не накопились бы ни кислород, ни столько песка, поэтому климат посчитан для планеты постарше.']],
    facts: [['Дюны', 'до 470 м', 'Как самые высокие на Земле'], ['Дышать', 'можно', 'Кислород задан по фильму, а не посчитан'], ['Год', '394 земных года', 'Звезда так ярка, что планета стоит далеко']], go: [['dunes', 'Море песка'], ['sandstorm', 'Песчаная буря'], ['icecap', 'Полярная шапка'], ['moons', 'Луны в небе']] },
  'film-arrakis-moon-1': { name: 'Луна-1', sub: 'первая луна', line: 'Большая из двух лун Арракиса',
    told: 'Над Арракисом две луны. Роман рассказывает о рисунках на их дисках.',
    ours: 'Размер и расстояние выбраны нами: с планеты эта луна видна чуть больше земной. Рисунков из романа на ней нет, только кратеры.' },
  'film-arrakis-moon-2': { name: 'Луна-2', sub: 'вторая луна', line: 'Малая и тёмная луна Арракиса',
    told: 'Над Арракисом две луны. Роман рассказывает о рисунках на их дисках.',
    ours: 'Размер и расстояние выбраны нами: в небе она заметно меньше первой и обходит планету вдвое быстрее.' } };

window.GenesisFilms = async o => {
  const got = await fetch('films/systems.json' + V); if (!got.ok) throw new Error('films/systems.json: ' + got.status); const systems = (await got.json()).systems.map(q => ({ ...q, planets: q.planets.filter(p => !AWAY.includes(p.id)).map(p => ({ ...p, moons: p.moons && p.moons.filter(m => !AWAY.includes(m.id)) })) }));
  const worlds = [], picture = id => `films/pictures/${id}.webp${V}`;
  // On the wheel and in the cells a body is a square: its own small picture, a star is painted from its temperature.
  const face = id => `films/pictures/${id}-face.webp${V}`, sun = k => { const c = document.createElement('canvas'); c.width = c.height = 192; window.GenesisStar.paint(c.getContext('2d'), 96, 96, 82, k, .25); return c.toDataURL('image/webp', .9); };
  systems.forEach((q, n) => {
    const s = q.star, light = { starK: s.kelvin, starL: s.radiusSun ? s.radiusSun ** 2 * (s.kelvin / 5772) ** 4 : null, starM: s.massSun }, common = { set: 'films', invented: true, film: s.id, calculated: true };
    const middle = { id: s.id, ...common, kind: 'star', parent: null, order: n, ...light, main: q.planets[0].id, system: () => q, thumb: s.radiusSun ? sun(s.kelvin) : face(s.id), cls: null, radiusKm: s.radiusSun ? s.radiusSun * 695700 : 2.95325 * s.massSun, massSun: s.massSun, hole: !s.radiusSun, meanC: s.radiusSun ? s.kelvin - 273 : null, moons: q.planets.length + q.planets.flatMap(p => p.moons || []).length, span: Math.max(...q.planets.map(p => p.au)), notes: {} };
    // A planet, then its moons: on the wheel all of them stand beside the star.
    middle.kids = q.planets.flatMap(p => [p, ...(p.moons || []).map(m => ({ ...m, au: p.au, around: p.id, orbitKm: m.km, radiusEarth: m.radiusKm / 6371 }))]).map(p => {
      const plain = { id: p.id, ...common, kind: p.orbitKm ? 'moon' : 'planet', parent: s.id, around: p.around, flies: true, camp: p.camp, order: p.au + (p.orbitKm || 0) / 1e9, ...light, thumb: face(p.id), kids: null, cls: null, radiusKm: p.radiusEarth * 6371, meanC: null, minC: null, maxC: null, gases: [], au: p.orbitKm ? null : p.au, orbitKm: p.orbitKm, periodDays: p.days, dayHours: p.dayHours || null, locked: false, ecc: p.e, M0: p.phase, notes: {} };
      if (!p.numbers) return Object.assign(plain, p.gas ? { gravity: p.gas.gravityG } : {});
      const m = p.numbers, air = m.make.env, o2 = air[2] / 1e3, co2 = air[8] / 1e6;
      return { ...plain, gravity: m.gravityG, meanC: Math.round(m.surfaceC), minC: null, maxC: null, pressurePa: m.pressurePa,
        gases: [['N₂', Math.max(0, 1 - o2 - co2)], ['O₂', o2], ['CO₂', co2]].filter(g => g[1] > 1e-4), dayHours: m.locked ? null : m.dayHours, locked: m.locked };
    }); worlds.push(middle, ...middle.kids);
  });
  const find = id => worlds.find(w => w.id === id), film = w => FILM[w.film], title = w => T('Фильм «{n}», {y}', { n: T(film(w).name), y: film(w).year });
  function speak() {
    for (const w of worlds) { const p = PLACES[w.id]; Object.assign(w, { title: T(p.name), sub: T(p.sub), line: T(p.line), type: T('Вымышленная система'), made: title(w), caption: `${title(w)}. ${T(p.rights || 'Место вымышлено, облик условный.')}`, notes: { heat: T('расчёт GENESIS'), size: '', mass: '', light: '' } }); }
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
    cell('tale', T('Из фильма'), T(film(w).name), T(PLACES[w.id].rights || 'Место вымышлено, облик условный.'));
  }

  // ---- on the picture: where to look
  let at = null; const row = () => at && at.spots.querySelector('div:not(.clock)');
  // Edmunds: how far the life brought by people has come, by the years since they landed (planet/Verdure.h).
  const STAGES = [[1, 'Голая пустыня, растений ещё нет'], [8, 'Первые грядки у лагеря'], [22, 'Вокруг лагеря темнеет корка из бактерий и лишайников'], [45, 'Трава дошла до реки и идёт по берегу'], [101, 'Вдоль реки зелёная полоса, дальше ей не хватает воды']];
  let years = 0, asked = 0;
  function calendar(e) {
    const box = document.createElement('label'); box.className = 'film-years'; box.innerHTML = '<b></b><input type="range" min="0" max="100" step="1" data-edge="11"><small></small>'; const knob = box.querySelector('input'); knob.value = years;
    const tell = () => { const text = T('Лет после высадки: {n}', { n: years }), stage = T(STAGES.find(s => years < s[0])[1]); box.querySelector('b').textContent = text; box.querySelector('small').textContent = stage; knob.setAttribute('aria-valuetext', text + '. ' + stage); };
    knob.setAttribute('aria-label', T('Годы после высадки')); knob.addEventListener('input', () => { years = +knob.value; tell(); clearTimeout(asked); asked = setTimeout(grow, 120); if (at && at.view.state().altitude > 4000) visit('camp'); }); tell(); e.append(box);
  }
  const green = () => at && PLACES[at.world.id]?.years && [at.view, at.view.view].find(v => v && v.verdure);      // the page hands over its own view, the scene's lies inside
  const grow = () => { const v = green(); if (v) v.verdure(at.world.id, years).catch(e => console.warn(e)); };
  function buttons() {
    const go = at && at.world.film && PLACES[at.world.id].go; if (!go) return; let e = row(); if (!e) { e = document.createElement('div'); at.spots.prepend(e); }
    e.innerHTML = go.map(([k, n]) => `<button type="button" data-film="${k}" aria-pressed="false">${esc(T(n))}</button>`).join(''); at.spots.hidden = false; if (green()) calendar(e);
  }
  function visit(k) {
    // `v` is the view of the page, `world` the scene behind it.
    if (!at || !at.world.film) return; const v = at.view, world = v.view || v, e = row(); if (e) for (const b of e.querySelectorAll('[data-film]')) b.setAttribute('aria-pressed', b.dataset.film === k);
    if (k === 'camp' || k === 'shore' || k === 'canyon') camp(k, v);
    // The way there takes some ten seconds; the wave is then so far that one sees all of it and of the sea that draws back, and comes in a minute.
    if (k === 'wave') { const q = world.surge && world.surge(at.world.id, 9500, 10); if (q) v.go({ lat: q.lat, lon: q.lon, heading: q.heading, distance: 70, tilt: 88 }); }
    // To the bed of a hollow, seven metres from the first of the springs of examples/planet/Shoals.h.
    if (k === 'springs') v.dive({ body: at.world.id, lat: 16.4 - 7 / 122300, lon: -9.2, depth: 27, heading: 0, look: -18 });
    // Over the clouds, and from far north: there the disc lies along the horizon, at the equator it would stand upright.
    // Along the great trench low over its floor; along the narrow one between its walls; over the edge of the dish.
    // Into the station and through it (world/Deck.h): one movement of the camera each.
    // Over the glacier of Mann, down through its ice and to the brine (world/Rime.h).
    if (['glacier', 'clouds', 'hollow', 'brine', 'deep'].includes(k) || k === 'out' && at.world.id === 'film-mann') { if (world.glacier) world.glacier(k, at.world.id); return; }
    if (['hangar', 'shaft', 'reactor', 'out'].includes(k)) { if (world.deck) world.deck(k, at.world.id); return; }
    if (k === 'trench') v.go({ lat: 0, lon: 50, heading: 90, distance: 1900, tilt: 80 });
    if (k === 'run') v.go({ lat: 24, lon: 90, heading: 0, distance: 170, tilt: 80 });
    if (k === 'dish') v.go({ lat: 16, lon: -14, heading: 55, distance: 60000, tilt: 40 });
    // Arrakis: the light is put low, for dunes without shadows are flat. The storm is called when the camera has come: a chosen weather belongs to the place under the eye.
    if (k === 'dunes') v.go({ lat: 10, lon: -120, heading: 200, distance: 5000, tilt: 83, sun: [0, 166] });
    // From just over its tops: within it nothing is seen but brown.
    if (k === 'sandstorm') v.go({ lat: 10, lon: -121.19, heading: 90, distance: 30000, tilt: 80, sun: [0, -178] });
    if (k === 'sandstorm') { const me = at, t0 = Date.now(), call = () => { if (at !== me || Date.now() - t0 > 6e4) return; const s = v.state(); if (s.flying || s.altitude > 2e4 || !v.weather) return setTimeout(call, 400); v.sky('dust'); }; setTimeout(call, 1200); }
    if (k === 'icecap') { const s = v.state().sun; if (s) v.go({ lat: 74, lon: s.lon, heading: 0, distance: 2.6e6, tilt: 30 }); }
    if (k === 'moons') { const q = moonrise(v); if (q) v.go(q); }
    const s = k === 'sky' && v.state().sun; if (s) v.go({ lat: 78, lon: s.lon, heading: 180, distance: 15000, tilt: 98 });
  }
  // The camp lies on the floor of a canyon: two hours before or after noon the star stands over its walls.
  function camp(k, v) {
    const { lat, lon } = find(at.world.id).camp, s = v.state(), turn = lon - 32; if (v.sunOver) v.sunOver(s.sun && s.sun.lat != null ? s.sun.lat : -9, turn);
    v.go({ body: at.world.id, lat, lon, ...{ camp: { heading: 110, distance: 95, tilt: 80 }, shore: { lat: lat - .0008, lon: lon + .00115, heading: 330, distance: 60, tilt: 82 }, canyon: { heading: 200, distance: 1500, tilt: 80 } }[k] });
  }
  // Where a moon of Arrakis stands low in a dark sky, in the middle of the picture, clear of the panels, the fuller of the two first. The light is the true one: moving the star would leave the moons their old phase.
  function moonrise(v) {
    const raw = v.view, sun = raw && raw.facing && raw.facing('film-arrakis', 'film-canopus'); if (!sun) return null;
    const R = Math.PI / 180, lat = 10, high = (q, lon) => Math.asin(Math.sin(lat * R) * Math.sin(q.lat * R) + Math.cos(lat * R) * Math.cos(q.lat * R) * Math.cos((q.lon - lon) * R)) / R; let best = null;
    for (const m of ['film-arrakis-moon-1', 'film-arrakis-moon-2']) {
      const q = raw.facing('film-arrakis', m); if (!q) continue; const full = (1 - Math.cos((q.lon - sun.lon) * R)) / 2;
      for (let lon = -180; lon < 180; lon += 2) {
        const h = high(q, lon), low = high(sun, lon); if (h < 8 || low > -4) continue; const cost = Math.abs(h - 18) + Math.abs(low + 9) / 2 - 60 * full - (m.endsWith('1') ? 10 : 0);
        if (!best || cost < best.cost) best = { cost, lon, h, heading: (Math.atan2(Math.sin((q.lon - lon) * R) * Math.cos(q.lat * R), Math.cos(lat * R) * Math.sin(q.lat * R) - Math.sin(lat * R) * Math.cos(q.lat * R) * Math.cos((q.lon - lon) * R)) / R + 360) % 360 };
      }
    }
    return best && { lat, lon: best.lon, heading: best.heading, distance: 1500, tilt: 90 + best.h * .75 };
  }
  let late = null;
  addEventListener('genesis:land', e => { at = e.detail; buttons(); if (years) grow(); if (late && late.id === at.world.id) { const k = late.k; late = null; visit(k); } });
  addEventListener('genesis:leave', () => { at = null; });
  document.addEventListener('click', e => { const b = e.target.closest && e.target.closest('[data-film]'); if (!b) return; if (b.closest('.films')) { late = { id: b.dataset.world, k: b.dataset.film }; o.dive(b.dataset.world, () => { late = null; visit(b.dataset.film); }); } else visit(b.dataset.film); });
  if (T.onchange) T.onchange(buttons);

  // ---- the page
  function paper(el, w) {
    const p = PLACES[w.id], all = worlds.filter(x => x.film === w.film && x !== w);
    el.innerHTML = `<section class="far-paper films"><p class="kind">${esc(title(w))}</p><h2>${esc(T(p.name))}</h2><p>${esc(T(p.line))}</p><img class="view" src="${picture(w.id)}" alt="" width="720" height="440">
      <h3>${esc(T('В фильме'))}</h3><p>${esc(T(p.told))}</p><h3>${esc(T('Здесь'))}</h3><p>${esc(T(p.ours))}</p>${p.life ? `<h3>${esc(T('Жизнь'))}</h3><p>${esc(T(p.life))}</p>` : ''}${(p.why || []).map(([h, t]) => `<h3>${esc(T(h))}</h3><p>${esc(T(t))}</p>`).join('')}
      ${(p.go || []).map(([k, n]) => `<button type="button" data-film="${k}" data-world="${w.id}">${esc(T(n))}</button>`).join('')}
      <nav>${all.map(x => `<a href="#atlas/${x.id}"><img src="${x.thumb}" alt="" width="64" height="64">${esc(T(PLACES[x.id].name))}</a>`).join('')}</nav>
      <p class="fine">${esc(T('Это работа поклонников, а не создателей фильма. Все места построены заново по описаниям: кадров, музыки и моделей из фильма здесь нет. Права на фильм принадлежат его владельцам.'))}${p.rights ? ' ' + esc(T(p.rights)) : ''}</p></section>`; el.scrollTop = 0;
  }
  return { worlds, find, paper, cells, speak, visit, buttons, lead: worlds[0].id };
};
window.GenesisFilms.PLACES = PLACES;
})();
