// «Неземная жизнь»: the tab with seven invented systems, each with life made for one trait of its planet (docs/alien-systems.md).
//   const alien = await GenesisAlien({wanted, dive});
//   alien.worlds            // for the wheel of explore.js: a star with its planets, `system()` says it to the scene
//   alien.paper(el, world)  // its page for the tab «Атлас»: who lives there and why it looks so
//   alien.speak()           // the words in another language
// systems.json holds the numbers (tools/world/alien.py), world/fauna.json who stands where, pictures/ frames of the same scene.
(() => {
'use strict';
const esc = s => String(s ?? '').replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c])), V = window.GENESIS_V || '';

// What each planet asks of a body, and what answers it. file: as in fauna.json; metres: the side one would name.
const LIFE = {
  'life-aera': { name: 'Аэра', line: 'Густая атмосфера и слабая тяжесть: здесь живут на плаву', beasts: [
    ['aera.drifter', 'Плавун', 6.5, 'Пузырь с водородом не даёт ему упасть. На землю он не садится никогда, а ест щупальцами на лету.'],
    ['aera.ribbon', 'Лента', 2.8, 'Плывёт в густой атмосфере волной, как угорь в воде. Крыльев у неё нет.'],
    ['aera.kite', 'Привязной сад', 18, 'Вместо ствола верёвка: листья держат на свету шары с газом.']] },
  'life-nox': { name: 'Нокс', line: 'Красная звезда всегда стоит на одном месте неба', beasts: [
    ['nox.dish', 'Чёрная чаша', 4.9, 'Звезда не движется, поэтому все чаши смотрят в одну сторону. Чёрные они, чтобы не терять слабый красный свет.'],
    ['nox.tripod', 'Тренога', 2.2, 'Ни переда, ни зада: три ноги и кольцо ямок, которые видят тепло.'],
    ['nox.rotor', 'Вертун', 1.9, 'Ветер с дневной стороны не стихает, и он вертится в нём, как семя клёна.']] },
  'life-grava': { name: 'Грава', line: 'Тяжесть в 2,7 раза больше земной: всё прижато к земле', beasts: [
    ['grava.disc', 'Панцирник', 1.7, 'Упасть здесь значит разбиться. Двенадцать коротких ног не поднимают брюхо выше ладони.'],
    ['grava.rug', 'Ползучий ковёр', 2.4, 'Без ног и без рта: течёт волнами и переваривает то, на чём лежит.'],
    ['grava.dome', 'Витой купол', 3.3, 'Дерево здесь сломалось бы. Купол завит, как раковина, а зелень спрятана в ямках.']] },
  'life-lethe': { name: 'Лета', line: 'Треть земной тяжести: можно расти вверх почти даром', beasts: [
    ['lethe.strider', 'Ходульник', 9.4, 'Пять тонких ног держат тело размером с корову. Хобот достаёт до земли с высоты третьего этажа.'],
    ['lethe.comb', 'Гребенник', 3.1, 'Семь пар узких крыльев машут по очереди: волна бежит вдоль тела и несёт его.'],
    ['lethe.helix', 'Винтовая башня', 26, 'Высота девятиэтажного дома почти из ничего: три нити и один лист, закрученный винтом.']] },
  'life-vihor': { name: 'Вихор', line: 'Пустыня, где вместо мышц работает ветер', beasts: [
    ['vihor.wheel', 'Катун', 1.25, 'Шар из упругих рёбер. Его катит ветер, а живое тело висит внутри.'],
    ['vihor.net', 'Туманная сеть', 5.2, 'Стоит поперёк ветра и ловит туман: капли стекают по нитям к корню.'],
    ['vihor.salt', 'Соляной дом', 2, 'Строит из соли прозрачные клинки. Они затеняют живую середину.']] },
  'life-quartz': { name: 'Кварц', line: 'Белая звезда жжёт: здесь живут под зеркалами', beasts: [
    ['quartz.mirror', 'Зеркальник', 3.2, 'Колония под общей крышей: пластины отражают жгучий свет, а живые спрятаны под ними.'],
    ['quartz.organ', 'Стеклянный орган', 5.4, 'Стенки пропускают свет и задерживают ультрафиолет. Зелень живёт внутри труб.'],
    ['quartz.halo', 'Кольцекрыл', 2.2, 'Крыло без концов: замкнутое кольцо, серебряное сверху.']] },
  'life-moros': { name: 'Морось', line: 'Спутник газового гиганта, весь в тёплых мокрых джунглях', beasts: [
    ['gen:life-moros:0', 'Шелохи', 2.2, 'Лесной народ. Верхними руками лазают, нижними работают, а по длинной шерсти стекает дождь.'],
    ['gen:life-moros:1', 'Башенник', 5.2, 'Самый крупный зверь там, где больше всего корма.']] },
  'life-krona': { name: 'Крона', line: 'Половина земной тяжести: деревья-великаны и посёлки в их кронах', beasts: [
    ['gen:life-krona:0', 'Верховники', 2.3, 'Лесной народ. Верхними руками лазают, нижними работают, а по длинной шерсти стекает дождь.'],
    ['gen:life-krona:1', 'Дом-дерево', 55, 'Дерево-великан: в кроне настилы, плетёные хижины и лестницы лесного народа. Тяжесть мала, поэтому ствол вырос таким высоким.']] } };
/// A kind made by the generator has a colon in its name, a picture has none.
const shot = f => `alien/pictures/${f.replace(/:/g, '-')}.webp${V}`;
const GAS = 'Газовая планета, твёрдой земли нет', BARE = 'Жизни здесь нет';

const svg = s => 'data:image/svg+xml,' + encodeURIComponent('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 96 96">' + s + '</svg>');
const ball = (c, bands) => svg(`<defs><radialGradient id="a" cx=".33" cy=".3" r=".8"><stop offset="0" stop-color="${c}"/><stop offset=".45" stop-color="${c}" stop-opacity=".75"/><stop offset="1" stop-color="#05060a"/></radialGradient><clipPath id="c"><circle cx="48" cy="48" r="43"/></clipPath></defs><circle cx="48" cy="48" r="43" fill="#0a0a0c"/><circle cx="48" cy="48" r="43" fill="url(#a)"/>${bands ? '<g clip-path="url(#c)" fill="#fff" opacity=".13"><path d="M0 22h96v7H0zM0 40h96v4H0zM0 55h96v10H0zM0 74h96v4H0z"/></g>' : ''}`);
const sun = (k, r) => { const c = document.createElement('canvas'); c.width = c.height = 192; window.GenesisStar.paint(c.getContext('2d'), 96, 96, 82, k, .25); return c.toDataURL('image/webp', .9); };

window.GenesisAlien = async o => {
  const got = await fetch('alien/systems.json' + V); if (!got.ok) throw new Error('alien/systems.json: ' + got.status); const { systems } = await got.json();
  if (!window.GenesisGas) await window.GENESIS_LOAD('world/gas.js', 'GenesisGas').catch(e => console.warn(e));      // paints the gas planets of the list as the scene does
  const worlds = [], star = window.GenesisStar;
  systems.forEach((q, n) => {
    const s = q.star, light = { starK: s.kelvin, starL: s.radiusSun ** 2 * (s.kelvin / 5772) ** 4, starM: s.massSun }, main = q.planets.flatMap(p => [p, ...p.moons || []]).find(p => LIFE[p.id]), cls = star.klass(s.kelvin, s.radiusSun);
    const sunny = { id: s.id, set: 'life', invented: true, kind: 'star', parent: null, order: n, ...light, main: main.id, system: () => q, thumb: sun(s.kelvin), cls, badge: cls.letter, radiusKm: s.radiusSun * 695700, meanC: s.kelvin - 273, moons: q.planets.length, span: Math.max(...q.planets.map(p => p.au)), gravity: 28 * s.massSun / s.radiusSun ** 2, notes: {} };
    sunny.kids = q.planets.map(p => {
      const m = p.numbers, air = m && m.pressurePa > 100 ? m.make.env : null, own = LIFE[p.id], o2 = air ? air[2] / 1e3 : 0, co2 = air ? air[8] / 1e6 : 0;
      return { id: p.id, set: 'life', invented: true, calculated: true, caption: 'Таких миров никто не видел. Климат посчитала модель GENESIS, а существ придумали и нарисовали под этот климат.', living: own ? own.beasts.map(b => b[0]) : null, kind: 'planet', parent: s.id, flies: true, order: p.au, ...light, thumb: own ? `alien/pictures/${p.id}.webp${V}` : p.gas && window.GenesisGas ? GenesisGas.face(p, s).toDataURL('image/webp', .92) : ball(p.color, !!p.gas), kids: null, cls: null,
        radiusKm: p.radiusEarth * 6371, gravity: m ? m.gravityG : p.gas.gravityG, meanC: Math.round(m ? m.surfaceC : p.gas.teqK - 273), minC: null, maxC: null, pressurePa: m ? m.pressurePa : null, gassy: !m,
        gases: air ? [['N₂', Math.max(0, 1 - o2 - co2)], ['O₂', o2], ['CO₂', co2]].filter(g => g[1] > 1e-4) : [], au: p.au, periodDays: p.days, dayHours: m && !m.locked ? m.dayHours : m ? null : p.gas.hours, locked: m ? m.locked : p.gas.locked, ecc: 0, M0: p.phase * 2 * Math.PI, notes: {} };
    }).flatMap((w, i) => { const l = (q.planets[i].moons || []).map(m => Object.assign(window.GenesisInvented.world(m, w, 'life'), { invented: true }, LIFE[m.id] && { moonlet: undefined, living: LIFE[m.id].beasts.map(b => b[0]), thumb: `alien/pictures/${m.id}.webp${V}` })); w.moons = l.length || undefined; return [w, ...l]; });      // each planet with its moons behind it
    worlds.push(sunny, ...sunny.kids);
  });
  const find = id => worlds.find(w => w.id === id);
  function speak() {
    for (const w of worlds) {
      if (w.moonlet) { window.GenesisInvented.words(w); continue; }
      const own = LIFE[w.id], home = LIFE[w.main || (find(w.parent) || {}).main], calc = T('расчёт GENESIS');
      if (w.kids) Object.assign(w, { title: T('Система «{n}»', { n: T(home.name) }), sub: '', line: T(home.line), type: T(w.cls.name), caption: T('Система придумана.'), notes: { heat: '', size: '', mass: '', light: '' } });
      else Object.assign(w, { title: own ? T(own.name) : T(home.name) + ' ' + w.id.slice(-1), sub: own ? T(w.kind === 'moon' ? 'Придуманный спутник' : 'Придуманный мир') : T.num(w.meanC) + ' °C', line: T(own ? own.line : w.gassy ? GAS : BARE), notes: { heat: calc, mass: '' }, caption: T(own ? 'Мир придуман. Климат посчитан моделью, существа нарисованы под него.' : 'Мир придуман, климат посчитан моделью.') });
    }
  }
  speak(); if (T.onchange) T.onchange(speak);

  // ---- on the picture: a button for everybody who lives here
  let at = null, run = 0; const spots = () => at && at.spots.querySelector('div:not(.clock)');
  function buttons() {
    if (!at || !at.world.living) return; let row = spots(); if (!row) { row = document.createElement('div'); at.spots.prepend(row); }
    row.innerHTML = LIFE[at.world.id].beasts.map(([f, n]) => `<button type="button" data-beast="${f}" aria-pressed="false">${esc(T(n))}</button>`).join(''); at.spots.hidden = false;
  }
  /// Down to the nearest one, close enough to see the whole body.
  let late = null;
  async function visit(file) {
    const mine = at, me = ++run, view = mine && mine.view, d = mine && mine.world.living && LIFE[mine.world.id].beasts.find(b => b[0] === file); if (!d) late = file; if (!d || !view.fauna) return false;      // asked for on the way there: it waits for the landing
    const row = spots(); if (row) for (const b of row.querySelectorAll('[data-beast]')) b.setAttribute('aria-pressed', b.dataset.beast === file);
    // From the lit side: a planet that never turns has its day where the star stands, elsewhere the scene sets the hour.
    const s = view.state(), sun = s.sun; const here = await view.fauna.find(file, sun && mine.world.locked ? { lat: sun.lat + 4, lon: sun.lon - 42 } : null);
    if (at !== mine || me !== run || !here) return false; const flies = here.fly || (view.fauna.kinds.find(k => k.file === file) || {}).fly;
    // The light comes from behind one shoulder.
    const R = Math.PI / 180, up = sun ? sun.lat * R : 0, turn = (mine.world.locked && sun ? sun.lon - here.lon : 45) * R, la = here.lat * R, az = Math.atan2(Math.sin(turn) * Math.cos(up), Math.cos(la) * Math.sin(up) - Math.sin(la) * Math.cos(up) * Math.cos(turn)) / R;
    view.go({ lat: here.lat, lon: here.lon, distance: flies ? Math.max(16, d[2] * 4.5) : Math.max(here.distance, 6), tilt: flies ? 88 : here.tilt, heading: az + 140, ...(mine.world.locked ? {} : { hour: 9 }) });
    const p = mine.spots.querySelector('p'); if (p) p.textContent = T(d[3]); return true;
  }
  addEventListener('genesis:land', e => { at = e.detail; buttons(); const f = o.wanted && o.wanted() || late; late = null; if (f && at.world.living && at.world.living.includes(f)) visit(f); });
  addEventListener('genesis:leave', () => { at = null; run++; });
  document.addEventListener('click', e => { const b = e.target.closest && e.target.closest('[data-beast]'); if (!b) return; if (b.closest('.alien')) o.dive(b.dataset.beast); else visit(b.dataset.beast); });
  if (T.onchange) T.onchange(buttons);

  // ---- the page
  const size = m => T('{x} м', { x: T.num(m, m < 10 && m % 1 ? 1 : 0) });
  function paper(el, w) {
    const id = w.main || w.id, own = LIFE[id], up = find(w.parent), s = up && !up.kids && find(up.parent) || up || w;
    if (!own) { el.innerHTML = `<section class="far-paper alien"><p class="kind">${esc(T('Придуманная система'))}</p><h2>${esc(w.title)}</h2><p>${esc(w.line)}</p><p><a href="#atlas/${esc(s.main)}">${esc(T('Где здесь живут: {n}', { n: T(LIFE[s.main].name) }))}</a></p></section>`; el.scrollTop = 0; return; }
    el.innerHTML = `<section class="far-paper alien"><p class="kind">${esc(T('Придуманная система'))}</p><h2>${esc(T(own.name))}</h2><p>${esc(T(own.line))}</p>
      <ul>${own.beasts.map(([f, n, m, why]) => `<li><button type="button" data-beast="${f}"><img src="${shot(f)}" alt="" loading="lazy" width="720" height="440"><b>${esc(T(n))}</b><i>${esc(size(m))}</i><span>${esc(T(why))}</span></button></li>`).join('')}</ul>
      <p class="fine">${esc(T('Таких миров никто не видел. Климат посчитала модель GENESIS, а существ придумали и нарисовали под этот климат.'))}</p>
      <nav>${worlds.filter(x => x.kids && x !== s).map(x => `<a href="#atlas/${x.main}"><img src="alien/pictures/${x.main}.webp${V}" alt="" width="64" height="64">${esc(T(LIFE[x.main].name))}</a>`).join('')}</nav></section>`; el.scrollTop = 0;
  }
  return { worlds, find, paper, speak, visit, lead: worlds[0].main };
};
window.GenesisAlien.LIFE = LIFE;
})();
