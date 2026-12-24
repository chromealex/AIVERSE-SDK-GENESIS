// What a traveller at a black hole sees beside the picture: two clocks alike, his own, second for second, and what has passed on the Earth. The rest is under "More".
//
//   const f = GenesisFall.mount(parent, {view: () => view});  f.words();  f.dispose();
//
// `view` is the viewer of examples/world: falling, fall(), hang(), gazeFree(), home(), state(), and a body whose look is 'hole'.
// Beside a planet with `clock` (Miller's, docs/film-planets.md) the same two clocks go as on the last steady orbit of its hole, where the film has the planet.
// Else the panel is there only beside a black hole; inside the horizon the sky closes into a point, then the camera is back in its orbit.
(function () {
'use strict';
const T = window.T || Object.assign(t => t, { locale: 'ru-RU' });
// .brief: both clocks in one line, for a page that is short of room (site/phone.css): a press opens the panel (class `open`) and folds it again.
const CSS = `
.g-fall{position:absolute;right:24px;bottom:24px;z-index:6;width:276px;padding:16px;border-radius:26px;color:#f6f8fc;font:500 13px/1.35 -apple-system,"SF Pro Text",system-ui,sans-serif;font-variant-numeric:tabular-nums;user-select:none;-webkit-user-select:none;max-height:calc(100vh - 24px);box-sizing:border-box;overflow:hidden auto;background:linear-gradient(160deg,#ffffff2e,#ffffff0a 42%,#ffffff17),#10162699;-webkit-backdrop-filter:blur(18px) saturate(1.7);backdrop-filter:blur(18px) saturate(1.7);box-shadow:inset 0 0 0 .5px #ffffff4d,inset 0 1px 1px #ffffff40,0 12px 36px #0007}
.g-fall[hidden],.g-fall [hidden]{display:none!important}
/* The panel stands still while its numbers run: every line has room for the longest text it may say. */
.g-fall .hold{display:grid}.g-fall .hold>*{grid-area:1/1}.g-fall .hold>i{visibility:hidden;font:inherit}
.g-fall .faces{display:grid;grid-template-columns:1fr 1fr;gap:8px;text-align:center}
.g-fall .faces>div{padding:10px 4px;border-radius:16px;background:#0b1020a6;box-shadow:inset 0 0 0 .5px #ffffff40}
.g-fall .faces span{display:block;font-size:12px;color:#dfe5f1;white-space:nowrap}.g-fall .faces b{display:block;font-size:24px;line-height:1.3;font-weight:700;white-space:nowrap}
.g-fall .faces em{display:block;font-style:normal;min-height:1.35em;color:#dfe5f1;white-space:nowrap}.g-fall .far b{color:#ffc27d}
.g-fall small{display:block;font-size:12px;font-weight:500;color:#d2d9e8}
.g-fall .pace{display:flex;justify-content:center;align-items:baseline;gap:6px;margin:10px 0 0;white-space:nowrap}.g-fall .pace b{min-width:4.5em;color:#ffc27d}
.g-fall .say{margin:6px 0 0;text-align:center}
.g-fall .true{margin:8px 0 0;padding-top:7px;border-top:.5px solid #ffffff2e;text-align:center}
.g-fall .more{margin-top:8px;color:#d2d9e8;font-size:12px}.g-fall .more summary{cursor:pointer;font-weight:600;padding:4px 0}.g-fall .more p{margin:4px 0 0}
.g-fall dl{display:grid;grid-template-columns:1fr auto;gap:3px 10px;margin:6px 0}.g-fall dd{margin:0;text-align:right;color:#f6f8fc;font-weight:600;white-space:nowrap}
.g-fall .do{display:flex;gap:8px;margin-top:12px}
.g-fall button{flex:1 1 auto;min-height:44px;padding:0 6px;border:0;border-radius:22px;font:inherit;font-weight:600;color:inherit;background:#ffffff24;cursor:pointer}
.g-fall button:hover{background:#ffffff38}.g-fall .fall:hover{background:#fff}.g-fall button:focus-visible{outline:2px solid #fff;outline-offset:2px}
.g-fall .fall{background:#f6f8fc;color:#10162a}
.g-fall .brief{display:none}
.g-fall-dark{position:absolute;inset:0;z-index:5;background:#000;pointer-events:none;opacity:0}
@media (max-width:640px){.g-fall{right:50%;transform:translateX(50%);bottom:12px;width:min(336px,calc(100% - 24px));padding:12px}}
@media (max-height:480px){.g-fall{right:12px;transform:none;bottom:12px;width:300px;padding:10px 12px}.g-fall .faces>div{padding:5px 4px}.g-fall .faces b{font-size:20px}.g-fall .say,.g-fall .do{margin-top:8px}.g-fall .more{margin-top:2px}}
`;
const num = (x, d = 0) => x.toLocaleString(T.locale, { minimumFractionDigits: d, maximumFractionDigits: d });
const YEAR = 31557600, years = n => n < 1e4 && n % 10 === 1 && n % 100 !== 11 ? T('год') : n < 1e4 && n % 10 > 1 && n % 10 < 5 && (n % 100 < 10 || n % 100 > 20) ? T('года') : T('лет');
/// A face of a clock, a large line and a small one: 47.3 s, for far out the two part by tenths; 12 min, 5 s; 3 h, 40 min; 120 days, 7 h; 18 years, 84 days.
function face(s) {
  s *= 1 + 1e-9; const n = (x, u) => num(Math.floor(x)) + ' ' + T(u);
  if (s < 1) return [s < .01 ? num(s * 1e3, 2) + ' ' + T('мс') : num(Math.floor(s * 1e3)) + ' ' + T('мс'), '']; if (s < 60) return [num(Math.floor(s * 10) / 10, 1) + ' ' + T('с'), '']; if (s < 3600) return [n(s / 60, 'мин'), n(s % 60, 'с')]; if (s < 86400) return [n(s / 3600, 'ч'), n(s % 3600 / 60, 'мин')];
  if (s < YEAR) return [n(s / 86400, 'сут'), n(s % 86400 / 3600, 'ч')]; const y = Math.floor(s / YEAR); return [large(y) + ' ' + years(y), y < 1e4 ? n(s % YEAR / 86400, 'сут') : ''];
}
/// The same in a line, and shorter times: 28 s, 4 min 12 s, 10 years.
function span(s) {
  if (s < 1e-3) return num(s * 1e6) + ' ' + T('мкс'); if (s < 1) return num(s * 1e3) + ' ' + T('мс'); if (s < 10) return num(s, 2) + ' ' + T('с');
  const y = s / YEAR; return y > .999 && y < 1e4 && Math.abs(y - Math.round(y)) < .01 * y ? num(Math.round(y)) + ' ' + years(Math.round(y)) : face(s).join(' ').trim();
}
/// One number and one unit, for a line that has no room for two: 38.9 s, 17.2 h, 9.5 years, 10 years.
function brief(s) {
  if (s < 60) return span(s); const [k, u] = s < 3600 ? [60, 'мин'] : s < 86400 ? [3600, 'ч'] : s < YEAR * .9995 ? [86400, 'сут'] : [YEAR, ''], x = s / k, whole = x >= 99.95 || Math.abs(x - Math.round(x)) < .01 * x;
  return (x >= 1e4 ? large(x) : num(x, whole ? 0 : 1)) + ' ' + (u ? T(u) : whole ? years(Math.round(x)) : T('года'));
}
const far = m => m >= 1e4 ? large(m / 1e3) + ' ' + T('км') : m >= 1 ? num(m, m < 10 ? 1 : 0) + ' ' + T('м') : num(m * 1e3, m < .01 ? 2 : 0) + ' ' + T('мм');
/// A large number in words: 3,6 млн.
const large = x => x >= 1e12 ? num(x / 1e12, x < 1e13 ? 1 : 0) + ' ' + T('трлн') : x >= 1e9 ? num(x / 1e9, x < 1e10 ? 1 : 0) + ' ' + T('млрд') : x >= 1e6 ? num(x / 1e6, x < 1e7 ? 1 : 0) + ' ' + T('млн') : x >= 1e4 ? num(x / 1e3) + ' ' + T('тыс.') : num(x, x < 10 ? 1 : 0);
const times = x => x >= 1e4 ? large(x) : x < .1 ? x.toLocaleString(T.locale, { maximumSignificantDigits: 2 }) : x >= 100 || Math.abs(x - 1) < 5e-3 ? num(x) : num(x, x < 10 ? 2 : 1);

/// Seconds far away in one of a planet on the last steady orbit of a hole that turns so fast (Bardeen, Press, Teukolsky 1972), as Kerr.h.
function orbit(a) {
  const z = 1 + Math.cbrt((1 - a) * (1 + a)) * (Math.cbrt(1 + a) + Math.cbrt(1 - a)), w = Math.sqrt(3 * a * a + z * z), r = 3 + w - Math.sqrt((3 - z) * (3 + z + 2 * w)), q = r ** -1.5;
  return (1 + a * q) / Math.sqrt(1 - 3 / r + 2 * a * q);
}

function mount(parent, o) {
  if (!document.getElementById('g-fall-css')) { const s = document.createElement('style'); s.id = 'g-fall-css'; s.textContent = CSS; document.head.append(s); }
  const dark = document.createElement('div'), box = document.createElement('section'); dark.className = 'g-fall-dark'; box.className = 'g-fall'; box.hidden = true; parent.append(dark, box);
  let live = true, lit = 0, last = 0, was = '', kept = '';
  // The planet of a film: its clocks run in true time from the moment the camera has come to it.
  let there = null;
  function planet(v, now) {
    const s = v.state(), b = !s.flying && !v.falling && v.scene.bodies.find(b => b.id === s.body); if (!b || !b.clock) { there = null; return null; }
    if (!there || there.id !== b.id) there = { id: b.id, from: now, pace: orbit(b.clock.spin.a) }; const own = (now - there.from) / 1000; return { own, earth: own * there.pace, pace: there.pace };
  }
  function beside(q) {
    $('.run').hidden = $('.brief').hidden = false; $('.do').hidden = true; short(face(q.own), face(q.earth)); for (const e of box.querySelectorAll('details>:not(summary)')) e.hidden = !e.classList.contains('planet');
    show('.own', face(q.own)); show('.far', face(q.earth)); $('.pace small').textContent = T('За вашу секунду на Земле'); $('.pace b').hidden = false; $('.pace b').textContent = brief(q.pace);
    const all = 'planet'; if (was !== all) { was = all; kept = ''; for (const k of ['.say', '.true']) $(k).replaceChildren(document.createElement('span')); const y = Math.round(q.pace * 3600 / YEAR); line($('.say').firstChild, [T('Здесь час, на Земле') + ' ' + num(y) + ' ' + years(y)]); line($('.true').firstChild, [T('Вращение из фильма: ≈100 %'), T('Счёт для орбиты фильма')]); }
  }
  function unfold(on) { box.classList.toggle('open', on); $('.brief').setAttribute('aria-expanded', on); }
  const short = (a, b) => { const l = $('.brief').querySelectorAll('b'); l[0].textContent = a[0]; l[1].textContent = b[0]; };
  const hole = v => { const id = v.state().body, b = v.scene.bodies.find(b => b.id === id); return !!b && b.look === 'hole'; };
  const $ = q => box.querySelector(q);
  function words() {
    box.setAttribute('aria-label', T('Падение в чёрную дыру'));
    const clock = (k, name) => `<div class="${k}"><span>${T(name)}</span><b></b><em></em></div>`, row = (k, name) => `<dt class="${k}">${T(name)}</dt><dd class="${k}"></dd>`;
    box.innerHTML = `<button type="button" class="brief"><svg viewBox="0 0 24 24" width="18" height="18" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" aria-hidden="true"><circle cx="12" cy="12" r="8.500"/><path d="M12 7.200V12l3.200 2"/></svg><b></b><span>${T('Земля')}</span><b></b></button><div class="run"><div class="faces">${clock('own', 'Ваши часы')}${clock('far', 'На Земле прошло')}</div><p class="pace"><small>${T('За вашу секунду на Земле')}</small><b></b></p><p class="say hold" role="status"></p><p class="true hold"></p><details class="more"><summary>${T('Подробнее')}</summary><p>${T('Висеть у края можно только на двигателе, и чем ближе к горизонту, тем быстрее стареет Земля. В свободном падении там не остановиться: это место пролетают за доли секунды, и на Земле проходят минуты.')}</p><dl>${row('high', 'до горизонта')}${row('felt', 'перегрузка')}${row('zoom', 'увеличение')}${row('turn', 'Оборот с дырой, часы Земли')}${row('seen', 'Ход часов Земли в телескоп')}</dl><p>${T('Часы считают настоящее время пути в эту дыру: у лёгких это доли секунды, у Стрельца A* минуты, у самых тяжёлых недели и месяцы. Поэтому показ ускорен или замедлен, и ваши часы идут вместе с ним. На зависании секунда равна секунде.')}</p><p>${T('Путь, часы и приливы посчитаны по формулам Керра для вращающейся дыры, 100 % это предел вращения. Она увлекает пространство за собой, поэтому стоять на месте у края нельзя: вы держите высоту и кружите вместе с ней.')}</p><p class="film">${T('Планета Миллер в фильме обходит дыру у самого горизонта. Там час равен семи годам, если дыра вращается почти на пределе. Здесь планета нарисована дальше.')}</p><p>${T('Небо показано таким, каким его видит падающий рядом с вами. Для того, кто висит, оно сжалось бы в пятнышко уже здесь.')}</p><p>${T('Время Земли здесь отсчитано по часам далёкого наблюдателя. Одного «сейчас» для вас и Земли у чёрной дыры нет, это принятый способ счёта.')}</p><p class="planet" hidden>${T('Счёт точный для самой близкой устойчивой орбиты у почти предельно вращающейся дыры, как в фильме. Сама планета нарисована дальше: там она обходила бы дыру за десятую долю своей секунды, а притяжение дыры её разорвало бы.')}</p></details></div>`
      + `<div class="do"><button type="button" class="fall">${T('Падать')}</button><button type="button" class="hang">${T('Висеть дальше')}</button><button type="button" class="plunge">${T('Без остановки')}</button><button type="button" class="out">${T('На орбиту')}</button></div>`;
    $('.brief').onclick = () => unfold(!box.classList.contains('open')); unfold(box.classList.contains('open'));
    $('.fall').onclick = () => o.view().fall(); $('.hang').onclick = () => o.view().hang(); $('.plunge').onclick = () => o.view().plunge(); $('.out').onclick = () => o.view().home(); was = kept = '';
    keep('.true', [[T('Вращение из фильма: ≈100 %'), T('Схлопывание неба: рисунок, не расчёт')], [T('Вращение не измерено, взят ноль'), T('Небо: как у падающего мимо вас')]]);
    keep('.say', [[T(COMING), quick(1e6)], [T(NEVER), T(DRAWN)], [T('Аппарат уже разорван притяжением'), quick(1e6)], [T('Двигатель держит'), quick(1e6)], [T('Падение, вы невесомы'), quick(1e6)]]);
  }
  /// What of this is known and what is not, always in sight: the spin the clocks are counted with, and the sky of the picture.
  const share = a => num(a * 100, a > .99 && a < .9999 ? 1 : 0) + '\u00a0%';
  function known(v, f) {
    const b = v.scene.bodies.find(b => b.id === v.state().body), q = b && b.spin || { a: 0, kind: 'assumed' };
    const spin = q.kind === 'film' ? T('Вращение из фильма: ≈100 %') : q.kind === 'assumed' ? T('Вращение не измерено, взят ноль') : T('Вращение') + ' ' + share(q.a) + ', ' + T(q.kind === 'measured' ? 'измерено' : 'оценки') + ' ' + num(q.low * 100) + '–' + share(q.high);
    return [spin, f.inside ? T('Схлопывание неба: рисунок, не расчёт') : f.mode === 'hang' && f.r < f.rim * 1.6 ? T('Небо: как у падающего мимо вас') : T('Вид дыры рассчитан')];
  }
  // Lines of a place: a text, or a text and a small line under it. The first child is what is said, the unseen ones keep the room.
  const line = (e, t) => { const [a, b] = [].concat(t); e.replaceChildren(a); if (b) { const s = document.createElement('small'); s.textContent = b; e.append(s); } return e; };
  const keep = (q, all) => $(q).replaceChildren(document.createElement('span'), ...all.map(t => { const i = line(document.createElement('i'), t); i.setAttribute('aria-hidden', true); return i; }));
  const COMING = 'Подлёт к чёрной дыре', NEVER = 'Для Земли вы падаете вечно', DRAWN = 'что внутри, не знает никто: это рисунок';
  const quick = k => k > 1.05 ? T('показ ускорен в') + ' ' + large(k) + ' ' + T('раз') : k < .95 ? T('показ замедлен в') + ' ' + large(1 / k) + ' ' + T('раз') : '';
  const show = (k, [a, b]) => { const e = $(k), [, big, low] = e.children; big.textContent = a; low.textContent = b; };
  /// The one thing worth saying now, and a line under it.
  function say(f) {
    if (f.inside) return [T(NEVER), T(DRAWN)]; if (!f.running) return [T(COMING), quick(f.tempo)];
    return [f.r <= f.craft ? T('Аппарат уже разорван притяжением') : f.mode === 'brake' ? T('Торможение') : f.mode === 'fall' ? T('Падение, вы невесомы') : f.sinking ? T('Спуск к самому краю') : T('Двигатель держит'), f.wait !== null ? T('падение через') + ' ' + num(Math.ceil(f.wait)) + ' ' + T('с') : quick(f.tempo)];
  }
  function more(f) {
    const put = (k, t) => { for (const e of box.querySelectorAll('dl .' + k)) e.hidden = !t; if (t) $('dd.' + k).textContent = t; };
    put('high', f.inside ? '' : far(f.height)); put('felt', f.inside || f.felt < 1 ? '' : large(f.felt / 9.80665) + ' g'); put('zoom', f.zoom > 1.5 && !f.inside ? '×' + times(f.zoom) : ''); put('turn', f.inside || f.mode !== 'hang' || !f.drag ? '' : span(2 * Math.PI / f.drag)); put('seen', f.inside ? '' : '×' + times(f.rate));
  }
  function draw(now) {
    if (!live) return; requestAnimationFrame(draw); const v = o.view(); if (!v || !v.state) return;
    const f = v.falling, dt = Math.min(.1, (now - last) / 1000); last = now;
    lit = f ? Math.max(f.dark, lit - dt) : Math.max(0, lit - dt * .8); dark.style.opacity = lit;
    const p = f ? null : planet(v, now); if (p) { if (box.hidden) box.hidden = false; box.classList.add('at'); return beside(p); }
    if (box.classList.contains('at')) { box.classList.remove('at'); words(); }
    const h = f || hole(v) && !v.state().flying; if (box.hidden !== !h) box.hidden = !h; if (!h) return void (box.classList.contains('open') && unfold(false));
    // Out of it: the whole way, or without a stop. On the way: let go, stay, or home.
    $('.run').hidden = $('.brief').hidden = $('.out').hidden = !f; $('.plunge').hidden = !!f; $('.fall').hidden = !!f && (f.inside || f.mode === 'fall'); $('.hang').hidden = !f || f.inside || f.mode === 'brake' || f.mode === 'hang' && !f.tour;
    const name = (k, t) => { if ($(k).textContent !== t) $(k).textContent = t; }; name('.fall', f ? T('Упасть') : T('Падать')); name('.hang', f && f.mode === 'fall' ? T('Зависнуть') : T('Висеть дальше')); if (!f) return;
    if (f.dark < 1) { short(face(f.own), f.inside ? ['∞'] : face(f.earth)); show('.own', face(f.own)); show('.far', f.inside ? ['∞', T('вечность')] : face(f.earth)); }
    $('.pace small').textContent = f.inside ? quick(f.tempo) || '\u00a0' : T('За вашу секунду на Земле'); $('.pace b').hidden = f.inside; $('.pace b').textContent = brief(f.pace);
    if ($('.more').open) more(f); const said = say(f), all = said.join('|'); if (all !== was) { was = all; line($('.say').firstChild, said); }
    const sure = known(v, f), one = sure.join('|'); if (one !== kept) { kept = one; line($('.true').firstChild, sure); $('.film').hidden = !sure[0].startsWith(T('Вращение из фильма: ≈100 %')); }
  }
  words(); requestAnimationFrame(draw);
  return { words, dispose() { live = false; dark.remove(); box.remove(); } };
}
window.GenesisFall = { mount, span, large };
})();
