// Moons of invented planets for the wheel, the panel and the tab «Атлас»: «Неземная жизнь» (alien/alien.js) and the hypothetical planets of the atlas
// (stars.js). Their numbers: tools/world/moons.py, docs/invented-moons.md.
//   const I = GenesisInvented;
//   I.world(moon, planet, set)   a moon of systems.json as a world of explore.js; planet: the world it goes round
//   I.words(w)                   its words again, in the language of the page
//   I.paper(el, w, planet)       its page for the tab «Атлас»
(() => {
'use strict';
const esc = s => String(s ?? '').replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
const KIND = {
  rock: 'Серый камень в кратерах, атмосферы нет', sulphur: 'Приливы греют его изнутри, вся земля в сере', ice: 'Старый лёд в кратерах', fresh: 'Молодой лёд: приливы обновляют его',
  dark: 'Лёд под слоем тёмной пыли', haze: 'Под дымкой лёд и тёмный песок', sea: 'Атмосфера и вода, как у маленькой планеты' };
const FROM = { disc: 'Такие спутники вырастают вместе с планетой, из газа и льда вокруг неё.', impact: 'Такой спутник остаётся после удара: обломки собираются на орбите.', caught: 'Такие спутники планета ловит: они летели мимо.' };
/// Its face on the wheel: a ball of its own colour with craters, always the same for the same moon.
function face(m) {
  let h = 2166136261; for (const c of m.id) h = Math.imul(h ^ c.charCodeAt(0), 16777619); const d = () => (h = Math.imul(h ^ h >>> 15, 2246822519) + 0x6D2B79F5 | 0, (h >>> 0) / 4294967296);
  const c = Array.isArray(m.color) ? `rgb(${m.color.map(v => Math.round(255 * Math.min(1, v * 2.2) ** (1 / 2.2))).join()})` : m.color, holes = m.numbers.pressurePa > 300 ? '' : Array.from({ length: 11 }, () => { const a = d() * 6.283, q = Math.sqrt(d()) * 38, r = 1.5 + 6.5 * d() ** 3; return `<circle cx="${(48 + q * Math.cos(a)).toFixed(1)}" cy="${(48 + q * Math.sin(a)).toFixed(1)}" r="${r.toFixed(1)}"/>`; }).join('');
  return 'data:image/svg+xml,' + encodeURIComponent(`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 96 96"><defs><radialGradient id="a" cx=".32" cy=".3" r=".85"><stop offset="0" stop-color="#0000"/><stop offset=".4" stop-color="#0003"/><stop offset="1" stop-color="#000e"/></radialGradient></defs><circle cx="48" cy="48" r="43" fill="${c}"/><g fill="#0003" stroke="#fff3" stroke-width=".7">${holes}</g><circle cx="48" cy="48" r="43" fill="url(#a)"/></svg>`);
}
function world(m, p, set) {
  const n = m.numbers, air = n.pressurePa > 100 ? n.make.env : null, o2 = air ? air[2] / 1e3 : 0, co2 = air ? air[8] / 1e6 : 0;
  return words({ id: m.id, set, moonlet: m, kind: 'moon', parent: p.id, flies: true, calculated: true, order: p.order, starK: p.starK, starL: p.starL, starM: p.starM, thumb: face(m), kids: null, cls: null,
    radiusKm: m.radiusKm, gravity: n.gravityG, meanC: Math.round(n.surfaceC), minC: null, maxC: null, pressurePa: n.pressurePa, gases: air ? [['N₂', Math.max(0, 1 - o2 - co2)], ['O₂', o2], ['CO₂', co2]].filter(g => g[1] > 1e-4) : [],
    au: p.au, periodDays: m.days, orbitKm: m.km, dayHours: m.days * 24, locked: false, ecc: p.ecc || 0, M0: p.M0 });
}
const words = w => Object.assign(w, { title: T.code === 'ru' ? w.moonlet.name.ru : w.moonlet.name.en, sub: T.num(w.meanC) + ' °C', mild: true, line: T(KIND[w.moonlet.kind]), notes: { heat: T('расчёт Nemi Space'), mass: '' }, caption: T('Спутник смоделирован, как и его планета') });
function paper(el, w, p) {
  const s = w.moonlet; el.innerHTML = `<section class="far-paper"><p class="kind">${esc(T('Смоделированный спутник'))}</p><h2>${esc(w.title)}</h2><p>${esc(w.line)}. ${esc(T(FROM[s.from]))}</p>
    ${p ? `<p><a href="#atlas/${esc(p.id)}">${esc(T('Планета: {n}', { n: p.title }))}</a></p>` : ''}<p class="fine">${esc(T('Размер и орбита посчитаны по законам, по которым спутники появляются и уходят. Спутников у планет других звёзд пока никто не видел.'))}</p></section>`; el.scrollTop = 0;
}
window.GenesisInvented = { world, words, paper, KIND, FROM };
})();
