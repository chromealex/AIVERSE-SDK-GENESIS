// What a people came upon, and what each thing rests on: a window over the picture, opened from the scale of years (epochs.js).
//   GenesisFinds.open({title, tree, year, when})      tree: world.nation.tree (craftTold() of world/NationLand.h); year: that of the scale; when(y): a year in words
// Nobody wrote the list: it is read off the history that the model reckoned (src/Discoveries.h). Above, the find in hand between what it rests on and what it opened; below, all of them by their years.
(() => {
'use strict';
const T = window.T, esc = s => String(s ?? '').replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
const GROUPS = [
  ['nature', '#7fd8d0', () => T('Природа'), ['nature', 'law']], ['stuff', '#e9b872', () => T('Вещества'), ['stuff']], ['tool', '#a9d67c', () => T('Инструменты'), ['tool']],
  ['machine', '#c9a6f5', () => T('Машины'), ['machine', 'clock', 'gate', 'sense', 'craft']], ['force', '#ffd35c', () => T('Сила'), ['force']], ['life', '#f39a8b', () => T('Пища и дорога'), ['food', 'way', 'home']] ];
const group = f => GROUPS.find(g => g[3].includes(f.kind)) || GROUPS[0], MOST = 6;
// The words come joined out of parts: the whole is looked up first, then each part.
const PARTS = [' → ', ': ', ', '], say = s => { const all = T(s); if (all !== s || T.code === 'ru') return all; const cut = PARTS.find(p => s.includes(p)); if (cut) return s.split(cut).map(say).join(cut); const m = /^(.+) \((.+)\)$/.exec(s); return m ? `${say(m[1])} (${say(m[2])})` : s.startsWith('ведут ') ? T(s.slice(6)) : s; };
const title = f => { const s = say(f.ru); return s.charAt(0).toLocaleUpperCase() + s.slice(1); };
const who = f => f.kind === 'tool' || f.kind === 'machine' ? f.how ? say(f.how.split(' → ')[0]) : '' : '';
let box = null, by = {}, opens = {}, list = [], told = null, held = null, kind = '';

const chip = f => `<button type="button" class="find" data-id="${esc(f.id)}" style="--of:${group(f)[1]}"><b>${esc(title(f))}</b>${who(f) ? `<small>${esc(who(f))}</small>` : ''}</button>`;
function side(name, ids, none) {
  const shown = ids.slice(0, MOST), more = ids.length - shown.length; return `<div class="side"><h3>${esc(name)}</h3>${ids.length ? shown.map(i => chip(by[i])).join('') + (more ? `<details><summary>${esc(T('Ещё {n}', { n: T.num(more) }))}</summary>${ids.slice(MOST).map(i => chip(by[i])).join('')}</details>` : '') : `<p>${esc(none)}</p>`}</div>`;
}
function card() {
  const f = by[held], num = x => T.num(x, x < 10 ? 1 : 0); box.querySelector('.hand').innerHTML = side(T('Держится на'), f.needs, f.year == null ? T('Этого у них нет') : T('Ни на чём из найденного раньше')) +
    `<article style="--of:${group(f)[1]}"><small>${esc(group(f)[2]())} · ${esc(f.year == null ? T('Не нашли') : told.when(f.year))}</small><h3>${esc(title(f))}</h3>${f.how ? `<ol>${f.how.split(' → ').map(s => `<li>${esc(say(s))}</li>`).join('')}</ol>` : ''}${f.times > 1.05 ? `<p>${esc(T('Быстрее голых рук: ×{n}', { n: num(f.times) }))}</p>` : ''}${f.fineM ? `<p>${esc(T('Точность: {n} мм', { n: T.num(f.fineM * 1e3, Math.max(0, Math.min(6, 1 - Math.floor(Math.log10(f.fineM * 1e3))))) }))}</p>` : ''}${f.over ? `<p>${esc(T('Выгоднее, чем: {x}', { x: say(f.over) }))}</p>` : ''}${f.why ? `<p>${esc(T('Почему нет: {x}', { x: say(f.why) }))}</p>` : ''}</article>` +
    side(T('Открыло дорогу к'), opens[held] || [], T('Пока ни к чему'));
  for (const b of box.querySelectorAll('.all [data-id]')) b.toggleAttribute('aria-current', b.dataset.id === held);
}
function rows() {
  const some = list.filter(f => !kind || group(f)[0] === kind), had = some.filter(f => f.year != null && f.year <= told.year), later = some.filter(f => f.year != null && f.year > told.year), never = some.filter(f => f.year == null);
  const part = (name, all) => all.length ? `<h3>${esc(name)}</h3><ul>${all.map(f => `<li><span>${esc(f.year == null ? '' : told.when(f.year))}</span>${chip(f)}</li>`).join('')}</ul>` : '';
  box.querySelector('.kinds').innerHTML = [['', '#fff', () => T('Всё')], ...GROUPS].map(g => `<button type="button" data-kind="${g[0]}" aria-pressed="${g[0] === kind}" style="--of:${g[1]}">${esc(g[2]())} ${T.num(list.filter(f => f.year != null && f.year <= told.year && (!g[0] || group(f)[0] === g[0])).length)}</button>`).join('');
  box.querySelector('.all').innerHTML = part(T('Уже нашли'), had.reverse()) + part(T('Найдут позже'), later) + part(T('Не нашли'), never);
}
function pick(id, look) { if (!by[id]) return; held = id; card(); if (look) box.querySelector('.scrolls').scrollTo({ top: 0, behavior: matchMedia('(prefers-reduced-motion:reduce)').matches ? 'auto' : 'smooth' }); }
function open(o) {
  if (!box) {
    box = document.createElement('dialog'); box.className = 'finds glass window'; box.innerHTML = `<div class="scrolls"><h2></h2><p class="how"></p><div class="hand" aria-live="polite"></div><div class="kinds"></div><div class="all"></div></div><button type="button" class="shut glass-round">×</button>`; document.body.append(box);
    box.addEventListener('click', e => { const b = e.target.closest('button'); if (e.target === box || b && b.matches('.shut')) box.close(); else if (b && b.dataset.id) pick(b.dataset.id, true); else if (b && b.dataset.kind != null) { kind = b.dataset.kind; rows(); card(); box.querySelector(`[data-kind="${kind}"]`).focus(); } });
    for (const n of ['keydown', 'wheel']) box.addEventListener(n, e => e.stopPropagation());
  }
  told = o; list = o.tree.all; by = Object.fromEntries(list.map(f => [f.id, f])); opens = {}; for (const f of list) { f.needs = f.needs.filter(n => by[n]); for (const n of f.needs) (opens[n] = opens[n] || []).push(f.id); }
  box.querySelector('h2').textContent = T('Открытия: {name}', { name: o.title }); box.querySelector('.how').textContent = T('Этот список никто не писал. Модель прожила историю народа и записала, что он нашёл и без чего бы не обошёлся.'); box.querySelector('.shut').setAttribute('aria-label', T('Закрыть'));
  kind = ''; rows(); const had = list.filter(f => f.year != null && f.year <= o.year), last = [...had].reverse().find(f => f.needs.length) || had[had.length - 1] || list[0]; pick(last.id); if (!box.open) box.showModal(); box.querySelector('.scrolls').scrollTop = 0;
}
const count = (tree, year) => tree && tree.all ? tree.all.filter(f => f.year != null && f.year <= year).length : 0;
window.GenesisFinds = { open, count, close: () => box && box.close() };
})();
