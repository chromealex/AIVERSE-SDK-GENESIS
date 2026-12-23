// The way inside an icy moon beside the picture: a cut through the moon in true proportions, where you are in it, the stops on the way down.
//
//   const i = GenesisInside.mount(parent, {view: () => view});  i.words();  i.dispose();
//
// `view` is the viewer of examples/world: within, inside(stop), insideLit(k), state(). The panel is there only beside a moon with a known way in (docs/inside.md).
// Keys, for the mouse is caught inside: I in and out, 1 2 3 the stops, V the invented light.
(function () {
'use strict';
if (window.GenesisInside) return;
const T = window.T || Object.assign(t => t, { locale: 'ru-RU' });
/// Metres. ice, ocean: under the south pole; mean: the ice on average.
const MOONS = { enceladus: { radius: 252e3, core: 200e3, ice: 5e3, mean: 26e3, bed: 52e3, level: 534 },
  // No way in is known there: a shaft nobody has bored, and the panel says so before one goes in.
  europa: { radius: 1560.8e3, core: 1440e3, ice: 24.8e3, mean: 24.8e3, bed: 120.8e3, level: 2862, bored: true } };
const CSS = `
.g-in{--glass-r:26px;position:absolute;right:24px;bottom:24px;z-index:7;width:292px;padding:16px;font:500 13px/1.35 -apple-system,"SF Pro Text",system-ui,sans-serif;font-variant-numeric:tabular-nums;user-select:none;-webkit-user-select:none;box-sizing:border-box;max-height:calc(100vh - 24px);overflow:auto}
.g-in[hidden],.g-in [hidden]{display:none!important}
.g-in .cut{position:relative;display:block;width:100%;height:auto;overflow:visible}.g-in .cut text{font:600 11px -apple-system,system-ui,sans-serif;fill:#f6f8fc}.g-in .cut .on-ice{fill:#0d1a2c}
.g-in .map{position:relative}.g-in .stops{position:absolute;right:0;top:0;bottom:0;width:136px}
.g-in button{font:inherit;font-weight:600;color:inherit;border:0;border-radius:22px;min-height:44px;background:#ffffff24;cursor:pointer}
.g-in button:hover{background:#ffffff40}.g-in button:focus-visible{outline:2px solid #fff;outline-offset:2px}.g-in button[aria-pressed=true]{background:#f6f8fc;color:#10162a}
.g-in .stops button{position:absolute;left:0;right:0;display:flex;align-items:center;gap:8px;padding:0 10px;text-align:left;border-radius:14px;line-height:1.15}.g-in .stops small{display:block;font-weight:500;opacity:.8;font-size:12px}
.g-in .now{display:grid;grid-template-columns:repeat(3,1fr);gap:4px;margin:12px 0 0;text-align:center}.g-in .now b{display:block;font-size:17px;line-height:1.2;font-weight:700;white-space:nowrap}.g-in .now span{color:#d2d9e8;font-size:12px}
.g-in .do{display:flex;gap:8px;margin-top:12px}.g-in .do button{flex:1 1 auto;padding:0 12px;display:flex;align-items:center;justify-content:center;gap:8px}
.g-in .into{background:#f6f8fc;color:#10162a}.g-in .into:hover{background:#fff}
.g-in kbd{display:inline-grid;place-items:center;box-sizing:border-box;min-width:20px;height:20px;padding:0 4px;border-radius:6px;border:1.5px solid currentColor;font:600 11px/1 -apple-system,system-ui,sans-serif;flex:none}
.g-in.far{width:auto;padding:10px;display:flex;align-items:center;gap:10px}.g-in.far .map .stops,.g-in.far .cut:not(.disc),.g-in.far details{display:none}.g-in .disc{display:none}.g-in.far .disc{display:block;width:44px;height:44px}.g-in.far .do{margin:0}
.g-in .drawn,.g-in .bore{margin:10px 0 0;font-size:12px;color:#ffd9a0}.g-in.far{flex-wrap:wrap;max-width:270px}.g-in.far .bore{margin:0;flex-basis:100%}
.g-in details{margin-top:8px;font-size:12px;color:#d2d9e8}.g-in summary{cursor:pointer;font-weight:600;padding:4px 0}.g-in details p{margin:6px 0 0}.g-in details b{color:#f6f8fc}
@media(pointer:coarse){.g-in kbd{display:none}}
@media(max-width:640px){.g-in{right:12px;left:12px;bottom:12px;width:auto;padding:12px}.g-in.in .map{display:none}}
@media(max-height:560px){.g-in{bottom:12px;padding:10px 12px}.g-in.in .map{display:none}.g-in .now{margin:0}}`;
const num = (x, d = 0) => x.toLocaleString(T.locale, { minimumFractionDigits: d, maximumFractionDigits: d });
const metres = m => m < 1e3 ? num(Math.max(0, m)) + ' ' + T('м') : num(m / 1e3, m < 1e4 ? 1 : 0) + ' ' + T('км');
const STOPS = [['water', 'Вода в трещине', '1'], ['ice', 'Под льдом', '2'], ['bed', 'Дно', '3']];
const KNOWN = {
  enceladus: ['струи из трещин, соль и крупинки кремнезёма в них, океан подо льдом по качанию спутника (Cassini).', 'толщина льда, глубина, давление, уровень воды в трещине, горячая вода из дна.', 'форма трещины, низ льда, дно и его трубы, прозрачность воды. Внутри никто не был.'],
  europa: ['лёд толщиной 29 ± 10 км там, где прошла Juno, и отклик солёного океана на магнитное поле Юпитера (Galileo).', 'глубина океана, давление, уровень воды в скважине. Дно, скорее всего, спокойное, без горячих источников.', 'сама скважина: за настоящим зондом узкий ход сразу замёрзнет. Низ льда, скалы на дне, прозрачность воды. Внутри никто не был.'] };

function mount(parent, o) {
  if (!document.getElementById('g-in-css')) { const s = document.createElement('style'); s.id = 'g-in-css'; s.textContent = CSS; document.head.append(s); }
  const box = document.createElement('section'); box.className = 'g-in glass'; box.hidden = true; parent.append(box);
  const $ = q => box.querySelector(q), H = 190, TOP = 8; let live = true, moon = null, lit = false, last = 0;
  /// Left: the whole moon. Middle: its south pole down to the bed, both to scale.
  function picture(m) {
    const k = 30 / m.radius, y = d => TOP + d / m.bed * H, icy = y(m.ice), down = y(m.bed), thick = (m.radius - m.core) * k;
    return `<svg class="cut" viewBox="0 0 260 ${H + 34}" aria-hidden="true"><defs><linearGradient id="g-in-sea" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#2f86b5"/><stop offset="1" stop-color="#0a2140"/></linearGradient></defs>`
      + `<circle cx="32" cy="48" r="30" fill="#e9f3fa"/><ellipse cx="32" cy="${48 + (m.mean - m.ice) * k / 2 + .4}" rx="${30 - m.mean * k}" ry="${30 - (m.mean + m.ice) * k / 2}" fill="#2773a3"/><circle cx="32" cy="48" r="${30 - thick}" fill="#7d6a5a"/>`
      + `<rect x="28" y="${78 - thick - 1}" width="8" height="${thick + 3}" fill="none" stroke="#ffc27d" stroke-width="1.5"/><path d="M36 ${78 - thick}L70 ${TOP}M36 80L70 ${down}" stroke="#ffc27d" stroke-opacity=".6"/>`
      + `<rect x="70" y="${TOP}" width="46" height="${icy - TOP}" fill="#e9f3fa"/><rect x="70" y="${icy}" width="46" height="${down - icy}" fill="url(#g-in-sea)"/><path d="M70 ${down}h46v20h-46z" fill="#7d6a5a"/><path d="M98 ${TOP}V${icy}" stroke="#0a2140" stroke-width="1.6"/><path d="M98 ${y(m.level)}V${icy}" stroke="#2f86b5" stroke-width="1.6"/>`
      + `<text x="74" y="${(TOP + icy) / 2 + 4}" class="on-ice">${T('лёд')}</text><text x="74" y="${(icy + down) / 2 + 4}">${T('океан')}</text><text x="74" y="${down + 14}">${T('ядро')}</text>`
      + STOPS.map(([id], i) => `<path d="M116 ${y({ water: m.level, ice: m.ice, bed: m.bed }[id])}L132 ${[26, 82, down][i]}" stroke="#fff" stroke-opacity=".5"/>`).join('')
      + `<g class="you" style="display:none"><path d="M98 0l-7-5v10z" fill="#ffb35c" stroke="#10162a"/><circle cx="98" r="2.4" fill="#ffb35c"/></g></svg>`;
  }
  /// Before one goes in: the moon alone, cut through, beside the button.
  const small = m => { const k = 30 / m.radius; return `<svg class="cut disc" viewBox="0 16 64 64" aria-hidden="true"><circle cx="32" cy="48" r="30" fill="#e9f3fa"/><ellipse cx="32" cy="${48 + (m.mean - m.ice) * k / 2 + .4}" rx="${30 - m.mean * k}" ry="${30 - (m.mean + m.ice) * k / 2}" fill="#2f86b5"/><circle cx="32" cy="48" r="${m.core * k}" fill="#7d6a5a"/></svg>`; };
  function words() {
    const m = moon && MOONS[moon]; if (!m) return; box.setAttribute('aria-label', T('Внутрь спутника'));
    box.innerHTML = `<div class="map">${small(m)}${picture(m)}<div class="stops">${STOPS.map(([id, name, key], i) => `<button type="button" data-stop="${id}" style="top:${[2, 28.5, 78][i]}%"><kbd>${key}</kbd><span>${T(m.bored && !i ? 'Вода в скважине' : name)}<small>${metres({ water: m.level, ice: m.ice, bed: m.bed }[id])}</small></span></button>`).join('')}</div></div>`
      + `<div class="now"><div><b class="d"></b><span>${T('глубина')}</span></div><div><b class="p"></b><span>${T('атм')}</span></div><div><b class="t"></b><span>${T('температура')}</span></div></div>`
      + `<div class="do"><button type="button" class="into">${T('Погрузиться внутрь')}<kbd>I</kbd></button><button type="button" class="light" aria-pressed="false">${T('Осветить')}<kbd>V</kbd></button><button type="button" class="out">${T('Наружу')}<kbd>I</kbd></button></div>`
      + `<p class="drawn" hidden>${T('Такого света там нет: он добавлен, чтобы увидеть всё сразу.')}</p>`
      + (m.bored ? `<p class="bore">${T('Скважина условная: путь в океан ещё не нашли.')}</p>` : '')
      + `<details><summary>${T('Что здесь известно')}</summary><p><b>${T('Измерено')}:</b> ${T(KNOWN[moon][0])}</p><p><b>${T('Рассчитано')}:</b> ${T(KNOWN[moon][1])}</p><p><b>${T('Нарисовано')}:</b> ${T(KNOWN[moon][2])}</p></details>`;
    for (const b of box.querySelectorAll('[data-stop]')) b.onclick = () => go(b.dataset.stop);
    $('.into').onclick = () => go('bed'); $('.out').onclick = () => go('out'); $('.light').onclick = light; draw();
  }
  const go = stop => { const v = o.view(); if (v && moon) v.inside(stop, moon); draw(); };
  const light = () => { lit = !lit; o.view().insideLit(lit ? 1 : 0); draw(); };
  function draw() {
    const v = o.view(); let w = null, id = null; if (v && v.state) { w = v.within; const s = v.state(); id = s.craft ? null : s.body; }
    const here = v && v.inside && MOONS[id] ? id : null; if (here !== moon) { moon = here; words(); return; }
    if (box.hidden !== !moon) box.hidden = !moon; if (!moon) return;
    const m = MOONS[moon], on = !!w && !w.coming; box.classList.toggle('in', on); box.classList.toggle('far', !w); if (!w && lit) { lit = false; v.insideLit(0); }
    $('.now').hidden = $('.light').hidden = !on; $('.out').hidden = !w; $('.into').hidden = !!w; $('.drawn').hidden = !(on && lit); $('.light').setAttribute('aria-pressed', lit);
    for (const b of box.querySelectorAll('[data-stop]')) b.setAttribute('aria-pressed', on && (w.goal || w.stop) === b.dataset.stop && (w.goal !== null || Math.abs(w.depthM - { water: m.level, ice: m.ice, bed: m.bed }[b.dataset.stop]) < 250));
    const you = $('.you'); you.style.display = on ? '' : 'none'; if (!on) return;
    you.setAttribute('transform', `translate(0 ${TOP + Math.max(0, Math.min(1, w.depthM / m.bed)) * H})`);
    const put = (q, s) => { const e = $(q); if (e.textContent !== s) e.textContent = s; }; put('.d', metres(w.depthM)); const atm = w.pressurePa / 101325; put('.p', atm < .05 ? '0' : num(atm, atm < 10 ? 1 : 0)); put('.t', num(Math.round(w.temperatureC) || 0) + ' °C');
  }
  /// The depth goes with every picture, as the number beside the scale does; the rest is not looked at so often.
  const deep = () => { const w = !box.hidden && box.classList.contains('in') && o.view().within, e = w && !w.coming && $('.d'); if (e) { const s = metres(w.depthM); if (e.textContent !== s) e.textContent = s; } };
  const beat = now => { if (!live) return; requestAnimationFrame(beat); if (now - last > 90) { last = now; draw(); } else deep(); };
  const press = e => {
    if (box.hidden || e.repeat || e.ctrlKey || e.metaKey || e.altKey || e.target.isContentEditable || /TEXTAREA|SELECT/.test(e.target.tagName) || (e.target.tagName === 'INPUT' && !/range|checkbox|radio|button/.test(e.target.type))) return;
    const w = o.view().within, n = ['Digit1', 'Digit2', 'Digit3'].indexOf(e.code);
    if (e.code === 'KeyI') go(w ? 'out' : 'bed'); else if (w && n >= 0) go(STOPS[n][0]); else if (w && !w.coming && e.code === 'KeyV') light(); else return; e.preventDefault();
  };
  addEventListener('keydown', press); requestAnimationFrame(beat);
  return { words, dispose() { live = false; removeEventListener('keydown', press); box.remove(); } };
}
window.GenesisInside = { mount, metres, moons: Object.keys(MOONS) };
})();
