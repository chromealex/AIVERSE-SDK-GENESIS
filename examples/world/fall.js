// What a traveller at a black hole sees beside the picture: two clocks, his own and the one on the Earth, the stretch, the engine.
//
//   const f = GenesisFall.mount(parent, {view: () => view});  f.words();  f.dispose();
//
// `view` is the viewer of examples/world: falling, fall(), hang(), gazeFree(), home(), state(), and a body whose look is 'hole'.
// The panel is there only beside a black hole; the picture goes dark at the centre and the camera is back in its orbit.
(function () {
'use strict';
const T = window.T || Object.assign(t => t, { locale: 'ru-RU' });
const CSS = `
.g-fall{position:absolute;right:24px;bottom:24px;z-index:6;width:276px;padding:16px;border-radius:26px;color:#f6f8fc;font:500 13px/1.35 -apple-system,"SF Pro Text",system-ui,sans-serif;font-variant-numeric:tabular-nums;user-select:none;-webkit-user-select:none;background:linear-gradient(160deg,#ffffff2e,#ffffff0a 42%,#ffffff17),#10162699;-webkit-backdrop-filter:blur(18px) saturate(1.7);backdrop-filter:blur(18px) saturate(1.7);box-shadow:inset 0 0 0 .5px #ffffff4d,inset 0 1px 1px #ffffff40,0 12px 36px #0007}
.g-fall[hidden],.g-fall [hidden]{display:none}
.g-fall .faces{display:grid;grid-template-columns:1fr 1fr;gap:12px;text-align:center}
.g-fall svg{display:block;margin:0 auto}
.g-fall .faces b{display:block;font-weight:600;margin-top:6px}.g-fall .faces span{color:#dfe5f1}
.g-fall .rate{margin:6px 0 0;text-align:center;font-size:15px;font-weight:600}
.g-fall .why{display:flex;justify-content:center;align-items:flex-start;gap:7px;margin-top:10px;text-align:center}.g-fall .why b{display:block;font-size:17px;font-weight:650;white-space:nowrap}.g-fall .why i{font-style:normal;font-size:17px;color:#d2d9e8}
.g-fall .why:not(.one){display:grid;grid-template-columns:minmax(0,1fr) auto minmax(0,1fr) auto minmax(max-content,1fr)}.g-fall .why small{white-space:nowrap}
/* Every line has room for the longest text it may say: the numbers run, the panel stands. */
.g-fall .hold{display:grid}.g-fall .hold>*{grid-area:1/1}.g-fall .hold>i{visibility:hidden;font-style:normal;font-weight:inherit;font-size:inherit}
.g-fall .up b,.g-fall .fast b{color:#9fe3b4}.g-fall .up b::before,.g-fall .fast b::before{content:"▲";font-size:10px;margin-right:3px;vertical-align:2px}
.g-fall .drag:not(.fast) b,.g-fall .slow b{color:#ffc27d}.g-fall .drag:not(.fast) b::before,.g-fall .slow b::before{content:"▼";font-size:10px;margin-right:3px;vertical-align:2px}
.g-fall small{display:block;font-size:12px;font-weight:500;color:#d2d9e8}
.g-fall .say{display:grid;grid-template-columns:34px 1fr;gap:12px;align-items:center;margin-top:12px;min-height:54px}
.g-fall .say p{margin:0}
.g-fall .do{display:flex;gap:8px;margin-top:12px}
.g-fall button{flex:1;min-height:44px;border:0;border-radius:22px;font:inherit;font-weight:600;color:inherit;background:#ffffff24;cursor:pointer}
.g-fall button:hover{background:#ffffff38}.g-fall button:focus-visible{outline:2px solid #fff;outline-offset:2px}
.g-fall button[aria-pressed=true]{background:#f6f8fc;color:#10162a}
.g-fall-dark{position:absolute;inset:0;z-index:5;background:#000;pointer-events:none;opacity:0}
@media (max-width:640px){.g-fall{right:50%;transform:translateX(50%);bottom:12px;width:min(336px,calc(100% - 24px));padding:12px}.g-fall .faces svg{width:56px;height:56px}.g-fall .say{margin-top:8px}}
@media (max-height:480px){.g-fall{right:12px;transform:none;bottom:12px;width:300px;padding:10px 12px}.g-fall .faces svg{width:44px;height:44px}.g-fall .faces b{margin-top:2px}.g-fall .light{display:none}.g-fall .why{margin-top:4px}.g-fall .rate{margin-top:2px}.g-fall .say{margin-top:2px;min-height:44px}.g-fall .do{margin-top:8px}}
`;
const two = x => x.toLocaleString(T.locale, { minimumIntegerDigits: 2 });
const num = (x, d = 0) => x.toLocaleString(T.locale, { minimumFractionDigits: d, maximumFractionDigits: d });
/// 28 s, 4 min 02 s, 11 h 52 min, 3 days.
function span(s) {
  if (s < 1e-3) return num(s * 1e6) + ' ' + T('мкс'); if (s < 1) return num(s * 1e3) + ' ' + T('мс'); if (s < 60) return num(s, s < 10 ? 1 : 0) + ' ' + T('с');
  if (s < 3600) return num(Math.floor(s / 60)) + ' ' + T('мин') + ' ' + two(Math.floor(s % 60)) + ' ' + T('с'); if (s < 172800) return num(Math.floor(s / 3600)) + ' ' + T('ч') + ' ' + two(Math.floor(s % 3600 / 60)) + ' ' + T('мин');
  return num(s / 86400, s < 864000 ? 1 : 0) + ' ' + T('сут');
}
/// A large number in words: 3,6 млн.
const large = x => x >= 1e12 ? num(x / 1e12, x < 1e13 ? 1 : 0) + ' ' + T('трлн') : x >= 1e9 ? num(x / 1e9, x < 1e10 ? 1 : 0) + ' ' + T('млрд') : x >= 1e6 ? num(x / 1e6, x < 1e7 ? 1 : 0) + ' ' + T('млн') : x >= 1e4 ? num(x / 1e3) + ' ' + T('тыс.') : num(x, x < 10 ? 1 : 0);
const times = x => x >= 1e4 ? large(x) : x < .1 ? x.toLocaleString(T.locale, { maximumSignificantDigits: 2 }) : x >= 100 || Math.abs(x - 1) < 5e-3 ? num(x) : num(x, x < 10 ? 2 : 1);
const FACE = `<svg width="72" height="72" viewBox="-36 -36 72 72" aria-hidden="true"><circle r="34" fill="#0b1020" fill-opacity=".55" stroke="#fff" stroke-opacity=".55"/>${Array.from({ length: 12 }, (_, i) => `<path d="M0-31V${i % 3 ? -28 : -25}" stroke="#fff" stroke-width="${i % 3 ? 1 : 2}" transform="rotate(${i * 30})"/>`).join('')}<path class="h" d="M0 4V-16" stroke="#fff" stroke-width="3" stroke-linecap="round"/><path class="m" d="M0 5V-25" stroke="#fff" stroke-width="2" stroke-linecap="round"/><path class="s" d="M0 7V-28" stroke="#ffb35c" stroke-width="1.2" stroke-linecap="round"/><circle r="2.2" fill="#ffb35c"/></svg>`;
const CRAFT = `<svg width="34" height="54" viewBox="-17 -27 34 54" aria-hidden="true"><g class="a"><path d="M0-15C4-11 5-7 5-3V0H-5V-3C-5-7-4-11 0-15Z" fill="#f6f8fc"/><circle cy="-5" r="1.8" fill="#28406e"/></g><g class="b"><path d="M-5 0H5V9H-5Z" fill="#c9d3e6"/><path d="M-5 3L-10 11H-5ZM5 3L10 11H5Z" fill="#8fa0bf"/></g><path class="fire" d="M-3 10H3L0 21Z" fill="#ffb35c"/></svg>`;

function mount(parent, o) {
  if (!document.getElementById('g-fall-css')) { const s = document.createElement('style'); s.id = 'g-fall-css'; s.textContent = CSS; document.head.append(s); }
  const dark = document.createElement('div'), box = document.createElement('section'); dark.className = 'g-fall-dark'; box.className = 'g-fall'; box.hidden = true; parent.append(dark, box);
  let live = true, lit = 0, last = 0, was = '';
  const hole = v => { const id = v.state().body, b = v.scene.bodies.find(b => b.id === id); return !!b && b.look === 'hole'; };
  const $ = q => box.querySelector(q);
  function words() {
    box.setAttribute('aria-label', T('Падение в чёрную дыру'));
    box.innerHTML = `<div class="run"><div class="faces"><div class="own">${FACE}<b>${T('Ваши часы')}</b><span></span></div><div class="far">${FACE}<b>${T('Часы Земли')}</b><span></span><small>${T('какими вы их видите')}</small></div></div><div class="why"><div class="up"><b></b><small>${T('тяготение')}</small></div><i class="dot">·</i><div class="drag"><b></b><small>${T('скорость')}</small></div><i class="is">=</i><div class="sum"><b></b><small>${T('видимый ход')}</small></div></div><p class="rate"><small class="light hold"></small><small class="pace hold"></small></p><div class="say">${CRAFT}<p role="status" class="hold"></p></div></div>`
      + `<div class="do"><button type="button" class="fall">${T('Падать')}</button><button type="button" class="hang">${T('Зависнуть')}</button><button type="button" class="out">${T('На орбиту')}</button></div>`;
    $('.fall').onclick = () => o.view().fall(); $('.hang').onclick = () => o.view().hang(); $('.out').onclick = () => o.view().home(); was = '';
    const g = T('перегрузка') + ' 000 ' + T('трлн') + ' g', left = T('до центра') + ' ' + ['00 ' + T('мин') + ' 00 ' + T('с'), '00 ' + T('ч') + ' 00 ' + T('мин'), '000 ' + T('сут')].reduce((a, b) => a.length < b.length ? b : a);
    keep('.light', [FASTER, SLOWER].map(t => T(t))); keep('.pace', [T('показ ускорен в'), T('показ замедлен в')].map(t => t + ' 000 ' + T('трлн') + ' ' + T('раз')).concat(T('показ в настоящем времени')));
    keep('.say p', [[T('Горизонт пройден, назад пути нет'), T('двигатель лишь меняет срок') + ', ' + left], [T('Аппарат уже разорван притяжением'), T('дальше летит только взгляд')], [T('Двигатель держит'), g + ', ' + T('живой не выдержит')], [T('Торможение'), g], [T('Разгон до свободного падения'), left], [T('Падение, вы невесомы'), left]]);
  }
  // Lines of a place: a text, or a text and a small line under it. The first child is what is said, the unseen ones keep the room.
  const line = (e, t) => { const [a, b] = [].concat(t); e.replaceChildren(a); if (b !== undefined) { const s = document.createElement('small'); s.textContent = b; e.append(s); } return e; };
  const keep = (q, all) => $(q).replaceChildren(document.createElement('span'), ...all.map(t => { const i = line(document.createElement('i'), t); i.setAttribute('aria-hidden', true); return i; }));
  const FASTER = 'на Земле время идёт быстрее вашего', SLOWER = 'сами часы не замедлились: их свет с трудом догоняет вас';
  const hands = (el, s) => { const f = q => el.querySelector(q); f('.h').setAttribute('transform', `rotate(${s / 120 % 360})`); f('.m').setAttribute('transform', `rotate(${s / 10 % 360})`); f('.s').setAttribute('transform', `rotate(${s * 6 % 360})`); el.querySelector('span').textContent = span(s); };
  /// Why the Earth's clock is seen so. Over the horizon the rate is a product: gravity speeds it up against one who hangs there, 1/sqrt(1-2/r);
  /// the way down past him makes its light catch up more seldom, sqrt((1-w)/(1+w)). Inside nobody can hang and only the whole is left.
  function why(f) {
    const up = f.r > 2 ? 1 / Math.sqrt(1 - 2 / f.r) : 0, down = up ? f.rate / up : 0, both = up && Math.abs(down - 1) > .01;
    for (const q of ['.up', '.drag', '.dot', '.is']) $(q).hidden = !both;
    $('.why').classList.toggle('one', !both);
    if (both) { $('.up b').textContent = '×' + times(up); $('.drag b').textContent = '×' + times(down); $('.drag').classList.toggle('fast', down > 1); }
    $('.sum small').textContent = up && !both ? T('тяготение') : T('видимый ход');
    $('.sum b').textContent = '×' + times(f.rate); $('.sum').classList.toggle('fast', f.rate > 1.005); $('.sum').classList.toggle('slow', f.rate < .995);
    $('.light').firstChild.textContent = f.rate > 1.005 ? T(FASTER) : f.rate < .995 ? T(SLOWER) : '';
  }
  /// The one thing worth saying now, and a line under it.
  function say(f) {
    const g = f.felt / 9.80665, broken = f.r <= f.craft, hour = f.left === null ? '' : T('до центра') + ' ' + span(f.left);
    if (f.inside) return [T('Горизонт пройден, назад пути нет'), f.mode === 'brake' ? T('двигатель лишь меняет срок') + ', ' + hour : hour];
    if (broken && f.mode !== 'hang') return [T('Аппарат уже разорван притяжением'), T('дальше летит только взгляд')];
    if (f.mode === 'hang') return [T('Двигатель держит'), T('перегрузка') + ' ' + large(g) + ' g' + (g > 100 ? ', ' + T('живой не выдержит') : '')];
    if (f.mode === 'brake') return [T('Торможение'), T('перегрузка') + ' ' + large(g) + ' g'];
    return [f.felt > 1 ? T('Разгон до свободного падения') : T('Падение, вы невесомы'), hour];
  }
  function draw(now) {
    if (!live) return; requestAnimationFrame(draw); const v = o.view(); if (!v || !v.state) return;
    const f = v.falling, dt = Math.min(.1, (now - last) / 1000); last = now;
    lit = f ? Math.max(f.dark, lit - dt) : Math.max(0, lit - dt * .8); dark.style.opacity = lit;
    const h = f || hole(v) && !v.state().flying; if (box.hidden !== !h) box.hidden = !h; if (!h) return;
    $('.run').hidden = $('.out').hidden = !f; $('.fall').setAttribute('aria-pressed', !!f && f.mode === 'fall'); $('.hang').setAttribute('aria-pressed', !!f && f.mode !== 'fall'); $('.hang').hidden = !!f && f.inside; if (!f) return;
    if (f.dark < 1) { hands($('.own'), f.own); hands($('.far'), f.far); }
    const pace = f.tempo > 1.05 ? T('показ ускорен в') + ' ' + large(f.tempo) + ' ' + T('раз') : f.tempo < .95 ? T('показ замедлен в') + ' ' + large(1 / f.tempo) + ' ' + T('раз') : T('показ в настоящем времени');
    why(f); $('.pace').firstChild.textContent = pace;
    const said = say(f), all = said.join('|'); if (all !== was) { was = all; line($('.say p').firstChild, said); }
    // The craft is drawn out as the stretch comes near to what breaks it, then it is in two pieces.
    const k = Math.min(1, (f.craft / f.r) ** 3), torn = k >= 1, gap = torn ? Math.min(9, 3 + 3 * Math.log2(f.craft / f.r)) : 0;
    $('.a').setAttribute('transform', `translate(0 ${-gap}) scale(${1 - .35 * k} ${1 + .5 * k})`); $('.b').setAttribute('transform', `translate(0 ${gap}) scale(${1 - .35 * k} ${1 + .5 * k})`); $('.fire').style.display = f.felt > 0 && !torn ? '' : 'none';
  }
  words(); requestAnimationFrame(draw);
  return { words, dispose() { live = false; dark.remove(); box.remove(); } };
}
window.GenesisFall = { mount, span, large };
})();
