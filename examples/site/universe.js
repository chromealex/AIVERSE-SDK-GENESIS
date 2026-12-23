// The history of the Universe: from the hot plasma to the birth of the Sun, as a film that can be stopped, turned and looked at. The scale of the
// Solar System (epochs.js) takes over from there and goes on to today.
//
//   await GenesisUniverse.open(second)   the mode stands over the whole main screen; close() gives the scene back as it was
//   GenesisUniverse.seek(second)         a moment of the film; .s the one shown
//
// Loaded when it is first asked for (explore.js, epochs.js). Numbers and the camera of the film: world/cosmos.js; the picture: view.cosmos() of
// world/world.js (Cosmos.h); what is measured and what is not: docs/cosmos.md.
(() => {
'use strict';
const T = window.T, V = window.GENESIS_V || '', C = window.GenesisCosmos, box = document.querySelector('#top'), calm = matchMedia('(prefers-reduced-motion:reduce)').matches;
const clamp = (x, a, b) => Math.max(a, Math.min(b, x)), icon = d => `<svg viewBox="0 0 24 24" width="20" height="20" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">${d}</svg>`;

// ---- the chapters: [years since the beginning, where the picture comes from, title, text] ------------------------
const YEAR = 3.15576e7, FROM = { measured: () => T('измерено'), model: () => T('рассчитано'), drawn: () => T('условно') };
const CHAPTERS = [
  [0, 'drawn', () => [T('Большой взрыв'), T('Так начало обычно рисуют: точка и вспышка в темноте. На деле посмотреть со стороны было неоткуда: пространство расширялось сразу везде.')]],
  [1e-32 / YEAR, 'drawn', () => [T('Первое мгновение'), T('Плотно и горячо было повсюду, и расширялось само пространство. Самое начало науке пока неизвестно.')]],
  [1e-6 / YEAR, 'model', () => [T('Рождаются частицы'), T('Вселенная остывает, и из раскалённой смеси собираются протоны и нейтроны.')]],
  [120 / YEAR, 'model', () => [T('Первые ядра'), T('За несколько минут четверть вещества стала гелием. Остальное почти целиком осталось водородом.')]],
  [2e4, 'model', () => [T('Светящийся туман'), T('Свет не может пролететь и малой доли пути: его всё время рассеивают свободные электроны.')]],
  [3.8e5, 'measured', () => [T('Туман рассеялся'), T('Появились атомы, и свет вырвался на свободу. Пятна сняты телескопом «Планк»: их контраст усилен, на деле он равен одной стотысячной.')]],
  [4e6, 'model', () => [T('Тёмные века'), T('Свет остыл и ушёл из видимых лучей, звёзд ещё нет. Вещество медленно стягивается туда, где его чуть больше.')]],
  [1.3e8, 'model', () => [T('Первые звёзды'), T('Они загораются в самых плотных местах. Точное время пока неизвестно: примерно от 100 до 200 млн лет.')]],
  [3.5e8, 'model', () => [T('Первые галактики'), T('Самые ранние из них уже видны телескопу «Джеймс Уэбб».')]],
  [1.3e9, 'model', () => [T('Космическая паутина'), T('Тяготение вытянуло вещество в нити, а на их пересечениях собрались галактики.')]],
  [3.45e9, 'drawn', () => [T('Растёт Млечный Путь'), T('Наша Галактика притягивает малых соседок и вплетает их звёзды в себя.')]],
  [4.1e9, 'drawn', () => [T('Большое столкновение'), T('Около 10 млрд лет назад в неё упала крупная галактика. Её звёзды до сих пор летают вокруг нас, их нашёл телескоп «Гайя».')]],
  [6e9, 'drawn', () => [T('Спокойный диск'), T('Газ улёгся в тонкий диск, и в нём закрутились рукава. Рождаются поколения звёзд, а с ними железо, кислород и углерод.')]],
  [9.1e9, 'drawn', () => [T('Облако, из которого вышло Солнце'), T('Холодное облако газа и пыли сжимается под собственной тяжестью.')]],
  [9.23e9, 'drawn', () => [T('Родилось Солнце'), T('Это случилось 4,57 млрд лет назад. Дальше в кадре остаётся Солнечная система.')]],
  [11.5e9, 'model', () => [T('Расширение ускоряется'), T('Паутина почти перестала расти: пространство между скоплениями расходится всё быстрее.')]],
  [13.6e9, 'measured', () => [T('Сегодня'), T('Это настоящие соседние галактики на своих местах. Мы в середине.')]] ].map(([y, from, words]) => ({ s: y ? C.second(y) : 0, y, from, words }));
const chapter = s => { let r = CHAPTERS[0]; for (const c of CHAPTERS) if (c.s <= s + 1e-6) r = c; return r; };

// ---- numbers -------------------------------------------------------------------------------------------------------
const UP = '⁰¹²³⁴⁵⁶⁷⁸⁹', power = e => '10' + String(e).replace('-', '⁻').replace(/\d/g, d => UP[d]), two = x => x >= 100 ? Number(x.toPrecision(2)) : x, num = x => T.num(two(x), x < 10 ? 1 : 0);
function since(y) {
  const s = y * YEAR; if (s < .01) return T('{n} секунды', { n: power(Math.round(Math.log10(s))) }); if (s < 100) return T('{n} с', { n: num(s) }); if (s < 6e3) return T('{n} мин', { n: num(s / 60) }); if (s < 1.7e5) return T('{n} ч', { n: num(s / 3600) }); if (y < 1.5) return T('{n} сут', { n: num(s / 86400) });
  if (y < 1e4) return T('{n} лет', { n: num(y) }); if (y < 1e6) return T('{n} тыс. лет', { n: num(y / 1e3), w: num(y / 1e4) }); if (y < .9995e9) return T('{n} млн лет', { n: num(y / 1e6), w: num(y / 1e4) }); return T('{n} млрд лет', { n: T.num(y / 1e9, y < 9.995e9 ? 2 : 1), e: T.num(y / 1e8, 1) });
}
const heat = k => k >= 1e9 ? T('{n} К', { n: power(Math.round(Math.log10(k))) }) : k >= 1e6 ? T('{n} млн К', { n: num(k / 1e6), w: num(k / 1e4) }) : T('{n} К', { n: k < 1e4 ? num(k) : T.num(Number(k.toPrecision(2))) });
function size(mpc) {      // of a piece of space
  const m = mpc * 3.0857e22, ly = m / 9.4607e15; if (m < 1e-2) return T('{n} м', { n: power(Math.round(Math.log10(m))) }); if (m < 1e3) return T('{n} м', { n: num(m) }); if (m < 1e9) return T('{n} км', { n: T.num(two(m / 1e3)) }); if (ly < .1) return T('{n} млрд км', { n: num(m / 1e12), e: num(m / 1e11) });
  if (ly < 1e3) return T('{n} св. лет', { n: num(ly) }); if (ly < 1e6) return T('{n} тыс. св. лет', { n: num(ly / 1e3), w: num(ly / 1e4) }); return T('{n} млн св. лет', { n: num(ly / 1e6), w: num(ly / 1e4) });
}

// ---- the panel -----------------------------------------------------------------------------------------------------
const el = document.createElement('section'); el.className = 'universe'; el.id = 'universe'; el.hidden = true;
el.innerHTML = `<div class="air"></div><div class="sunmark" hidden><i></i><span></span></div>
<div class="story" aria-live="polite"><h2></h2><p></p><em></em></div>
<button type="button" class="shut glass"><span></span>${icon('<path d="M6 6l12 12M18 6 6 18"/>')}</button>
<div class="deck glass"><div class="head"><button type="button" class="glass-round run">${icon('<path class="go-on" d="M8 5.500v13l10.500-6.500z" fill="currentColor"/><path class="halt" d="M8.500 6v12M15.500 6v12"/>')}</button>
<div class="clock"><small></small><b></b></div><dl><div class="hot"><dt></dt><dd></dd></div><div class="wide"><dt></dt><dd></dd></div></dl>
<div class="look" role="group"><button type="button" data-look="web"></button><button type="button" data-look="galaxy"></button></div><button type="button" class="on"></button></div>
<div class="line"><button type="button" class="step" data-step="-1">${icon('<path d="M14.500 6 8.500 12l6 6"/>')}</button><div class="rail"><i class="track"></i><div class="ticks"></div><i class="knob"></i><input type="range" min="0" max="${Math.round(C.END * 100)}" step="1" data-edge="0"></div><button type="button" class="step" data-step="1">${icon('<path d="m9.500 6 6 6-6 6"/>')}</button></div></div>
<div class="veil"></div>`;
const $ = q => el.querySelector(q), input = $('input'); box.append(el);
$('.ticks').innerHTML = CHAPTERS.slice(1).map(c => `<i style="left:${c.s / C.END * 100}%"></i>`).join('');

let view = null, s = 0, look = null, part = null, playing = false, raf = 0, then = 0, told = null, wrote = 0, opening = 0, back = null, spin = 0;
const set = (e, t) => { if (e.textContent !== t) e.textContent = t; };
function words(all) {
  const m = C.moment(s, look, part), c = chapter(s), q = view.cosmoState;
  if (all) {
    set($('.clock small'), T('От начала прошло')); set($('.shut span'), T('Закрыть')); $('.shut').setAttribute('aria-label', T('Закрыть')); set($('.hot dt'), T('Температура света')); set($('[data-look=web]'), T('Паутина')); set($('[data-look=galaxy]'), T('Млечный Путь')); set($('.on'), T('К Солнечной системе')); set($('.sunmark span'), T('Солнце'));
    $('.look').setAttribute('aria-label', T('Что показать')); input.setAttribute('aria-label', T('Время от начала Вселенной')); el.setAttribute('aria-label', T('История Вселенной')); $('.ticks').querySelectorAll('i').forEach((i, n) => { i.title = CHAPTERS[n + 1].words()[0]; }); told = null;
  }
  if (told !== c) { told = c; const [a, b] = c.words(); set($('h2'), a); set($('.story p'), b); $('.story').classList.remove('fresh'); void $('.story').offsetWidth; $('.story').classList.add('fresh'); }
  const from = m.galaxy > .5 && s < C.SUN + 6 ? 'drawn' : c.from === 'drawn' && s > C.PRE + 20 && m.galaxy < .5 ? 'model' : c.from; set($('.story em'), FROM[from]()); $('.story em').className = from;
  const time = since(m.years), home = m.galaxy > .5; set($('.clock b'), time); set($('.hot dd'), heat(m.kelvin)); set($('.wide dt'), home ? T('В кадре') : T('Этот участок космоса')); set($('.wide dd'), size(home ? q.across / 1e3 : q.box * m.a));
  $('.run').setAttribute('aria-pressed', playing); $('.run').setAttribute('aria-label', playing ? T('Остановить') : T('Показать всю историю')); $('.run').title = $('.run').getAttribute('aria-label');
  for (const b of el.querySelectorAll('[data-look]')) b.setAttribute('aria-pressed', (b.dataset.look === 'galaxy') === home); $('.look').hidden = s < C.WEB; $('.on').hidden = s < C.SUN - 1;
  const next = $('[data-step="1"]'), prev = $('[data-step="-1"]'), n = step(1), p = step(-1); next.disabled = !n; prev.disabled = !p; next.title = n ? n.words()[0] : ''; prev.title = p ? p.words()[0] : ''; next.setAttribute('aria-label', T('Следующее событие')); prev.setAttribute('aria-label', T('Предыдущее событие'));
  input.setAttribute('aria-valuetext', time + '. ' + c.words()[0]);
}
const step = way => way < 0 ? [...CHAPTERS].reverse().find(c => c.s < s - 1.2) : CHAPTERS.find(c => c.s > s + .05);
function tick(now) {
  raf = requestAnimationFrame(tick); const dt = Math.min(.1, Math.max(0, now - then) / 1000), was = s; then = now;
  if (playing) { s = Math.min(C.END, s + dt); if (was < C.SUN && s >= C.SUN) { s = C.SUN; play(false); onward(); } else if (s >= C.END) play(false); }
  // The hand's choice of a picture comes over the film's own in a second.
  const want = look === 'galaxy' ? C.moment(s, 'galaxy').galaxy : look === 'web' ? 0 : C.film(s); part = part == null ? want : look == null ? want : part + clamp(want - part, -dt, dt);
  spin += ((playing ? .022 : .008) * (calm ? 0 : 1) - spin) * Math.min(1, dt * 2); view.moment(C.moment(s, look, part), spin);
  const x = s / C.END * 100; if (Math.abs(x - tick.x) > .005) { tick.x = x; $('.knob').style.left = $('.track').style.width = x + '%'; if (+input.value !== Math.round(s * 100)) input.value = Math.round(s * 100); }
  const q = view.cosmoState.sun, mark = $('.sunmark'), lit = q.strength > .05; if (mark.hidden === lit) mark.hidden = !lit; if (lit) { mark.style.transform = `translate(${(q.x * el.clientWidth).toFixed(1)}px,${(q.y * el.clientHeight).toFixed(1)}px)`; mark.style.opacity = Math.min(1, q.strength).toFixed(2); }
  if (now - wrote > 120) { wrote = now; words(); }
}
function play(on) { if (on && s >= C.END - .01) s = 0; if (on) { look = null; } playing = on; wrote = 0; }
function seek(to) { s = clamp(to, 0, C.END); if (look && s < C.WEB) look = null; if (!look) part = null; wrote = 0; }

// ---- the hand --------------------------------------------------------------------------------------------------------
const air = $('.air'), hands = new Map(); let gap = 0;
air.addEventListener('pointerdown', e => { if (e.button) return; hands.set(e.pointerId, [e.clientX, e.clientY]); gap = 0; try { air.setPointerCapture(e.pointerId); } catch (_) {} air.classList.add('held'); });
air.addEventListener('pointermove', e => { const p = hands.get(e.pointerId); if (!p) return; if (e.pointerType === 'mouse' && !e.buttons) { hands.delete(e.pointerId); air.classList.remove('held'); return; } const dx = e.clientX - p[0], dy = e.clientY - p[1], h = el.clientHeight; p[0] = e.clientX; p[1] = e.clientY;
  if (hands.size === 1) { view.roam(dx / h, dy / h); return; } const [a, b] = [...hands.values()], g = Math.hypot(a[0] - b[0], a[1] - b[1]); if (gap > 10 && g > 10) view.roam(dx / h / 2, dy / h / 2, gap / g); gap = g; });
for (const n of ['pointerup', 'pointercancel', 'lostpointercapture']) air.addEventListener(n, e => { hands.delete(e.pointerId); gap = 0; if (!hands.size) air.classList.remove('held'); });
air.addEventListener('wheel', e => { e.preventDefault(); e.stopPropagation(); view.roam(0, 0, Math.exp(clamp(e.deltaY * (e.deltaMode ? 30 : 1), -240, 240) * (e.ctrlKey ? .01 : .0016))); }, { passive: false });
air.addEventListener('dblclick', () => view.roam());
input.addEventListener('input', () => { play(false); seek(input.value / 100); });
el.addEventListener('click', e => { const b = e.target.closest('button'); if (!b) return;
  if (b.classList.contains('run')) play(!playing); else if (b.classList.contains('shut')) close(); else if (b.classList.contains('on')) onward(); else if (b.dataset.look) { play(false); part = part ?? C.film(s); look = b.dataset.look; view.roam(); wrote = 0; }
  else if (b.dataset.step) { const c = step(+b.dataset.step); if (c) { look = null; part = null; seek(c.s + .01); } } });
// The keys belong to the film while it stands: the engine under it hears the whole window.
for (const n of ['keydown', 'keyup']) addEventListener(n, e => {
  if (el.hidden || e.metaKey || e.ctrlKey || e.altKey || e.key === 'Tab') return; e.stopImmediatePropagation(); if (n === 'keyup') return; const b = e.target.closest && e.target.closest('#universe button'), done = () => { delete e.preventDefault; e.preventDefault(); };
  if (e.key === 'Escape') { done(); close(); } else if (b && (e.key === 'Enter' || e.key === ' ')) { done(); b.click(); } else if (e.key === ' ') { done(); play(!playing); }
  else if (e.key === 'ArrowLeft' || e.key === 'ArrowRight') { done(); const w = e.key === 'ArrowLeft' ? -1 : 1; if (e.shiftKey) { const c = step(w); if (c) { play(false); seek(c.s + .01); } } else { play(false); seek(s + w * .5); } }
}, true);

// ---- in and out --------------------------------------------------------------------------------------------------------
const wait = ms => new Promise(ok => setTimeout(ok, ms)), veil = async on => { el.classList.toggle('dark', on); await wait(calm ? 0 : on ? 450 : 60); };
async function scene() { for (let i = 0; i < 600; i++) { const x = window.GENESIS_EXPLORE, v = x && x.flight && x.flight.view; if (v && v.cosmos) return v; await wait(100); } throw new Error('no scene'); }
async function open(at = 0) {
  const me = ++opening; if (!el.hidden && view) { seek(at); return true; } back = document.activeElement; const e = window.GenesisEpochs; if (e && e.t != null) e.set(null);
  el.hidden = false; el.classList.add('dark'); box.classList.add('cosmos'); dispatchEvent(new Event('genesis:universe'));
  try { view = await scene(); if (me !== opening) return false; await view.cosmos(true); if (me !== opening) { if (el.hidden) view.cosmos(false); return false; } } catch (x) { if (me === opening) leave(); throw x; }
  view.roam(); s = 0; look = part = null; tick.x = -1; seek(at); then = performance.now(); cancelAnimationFrame(raf); raf = requestAnimationFrame(tick); play(!calm && at < C.SUN); words(true); $('.run').focus({ preventScroll: true }); await veil(false); return true;
}
function leave() { opening++; cancelAnimationFrame(raf); raf = 0; playing = false; el.hidden = true; el.classList.remove('dark'); box.classList.remove('cosmos'); if (back && back.isConnected) back.focus({ preventScroll: true }); back = null; dispatchEvent(new Event('genesis:universe')); }
async function close() { if (el.hidden) return; const me = opening; await veil(true); if (me !== opening) return; if (view) view.cosmos(false); await wait(120); if (me === opening) leave(); }
// The Sun is born: from here on the scale of the Solar System tells it.
async function onward() { if (el.hidden || el.classList.contains('dark')) return; const me = opening; playing = false; await veil(true); if (me !== opening) return; cancelAnimationFrame(raf); view.cosmos(false);
  try { if (window.GenesisEpochs && GenesisEpochs.run) await Promise.race([GenesisEpochs.run(0), wait(15000)]); } catch (x) { console.warn(x); } if (me === opening) leave(); }
T.onchange(() => { if (!el.hidden && view) words(true); });
window.GenesisUniverse = { open, close, seek(q) { play(false); seek(q); }, onward, get s() { return s; }, get on() { return !el.hidden; }, get playing() { return playing; }, chapters: CHAPTERS };
})();
