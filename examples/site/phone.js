// The main screen of a phone: the world takes all of it, the instruments are small, and what is not looked at all the time
// is folded: the hours of the day and the age of the system into plates with one number, the facts into the button «i»,
// the search among the stars into a magnifier. A tap opens one of them, a tap beside it folds it again. The look is phone.css.
//
//   slim   on the main screen: a phone, upright or on its side (low), outside the article and the workshop of systems
(() => {
'use strict';
const T = window.T, V = window.GENESIS_V || '', box = document.querySelector('#top'), $ = s => box.querySelector(s);
const css = document.createElement('link'); css.rel = 'stylesheet'; css.href = 'phone.css' + V; document.head.append(css);
const small = matchMedia('(max-width:820px),(max-height:500px)'), low = matchMedia('(max-height:500px)');
const button = (name, d) => { const b = document.createElement('button'); b.type = 'button'; b.className = 'tool glass ' + name; b.setAttribute('aria-expanded', false); b.innerHTML = `<svg viewBox="0 0 24 24" aria-hidden="true">${d}</svg>`; box.append(b); return b; };
const facts = button('to-facts', '<circle cx="12" cy="12" r="9"/><path d="M12 11v5.500M12 7.400v.100"/>'), find = button('to-seek', '<circle cx="10.500" cy="10.500" r="6.500"/><path d="M15.500 15.500L20 20"/>');
const shade = document.createElement('div'); shade.className = 'shade'; box.append(shade);

// One of them at a time
let open = '';
function show(name) {
  if (name === open) name = ''; open = name; words();
  for (const n of ['facts', 'seeking', 'hours']) box.classList.toggle(n, n === name);
  facts.setAttribute('aria-expanded', name === 'facts'); find.setAttribute('aria-expanded', name === 'seeking');
  if (name === 'facts') { $('#gauges').scrollTop = 0; dispatchEvent(new Event('genesis:panel')); }      // the drawings had no size while they were hidden
  if (name === 'seeking') { const i = $('#seek input'); if (i) i.focus({ preventScroll: true }); }
}
facts.addEventListener('click', () => show('facts')); find.addEventListener('click', () => show('seeking')); shade.addEventListener('click', () => show(''));
box.addEventListener('click', e => { const d = e.target.closest('.daytime'); if (d && box.classList.contains('slim') && open !== 'hours') { e.preventDefault(); e.stopPropagation(); show('hours'); } }, true);
addEventListener('pointerdown', e => { if (open === 'hours' && !e.target.closest('.daytime')) show(''); }, true);
addEventListener('keydown', e => { if (e.key === 'Escape' && open) show(''); });
for (const n of ['genesis:leave', 'genesis:card']) addEventListener(n, () => { if (open && open !== 'seeking') show(''); });
$('#wheel').addEventListener('pointerdown', () => { if (open) show(''); });

// The row of sets is written anew with each choice: the chosen one stays in sight
new MutationObserver(() => { const e = $('#sets'), b = e.querySelector('[aria-pressed=true]'); if (b && box.classList.contains('slim')) e.scrollLeft = b.offsetLeft - (e.clientWidth - b.offsetWidth) / 2; }).observe($('#sets'), { childList: true });

const words = () => { facts.setAttribute('aria-label', T('Показания')); find.setAttribute('aria-label', T('Имя планеты или звезды')); };
words(); if (T.onchange) T.onchange(words);
function fit() {
  const was = box.classList.contains('slim'), on = small.matches && !box.classList.contains('reading') && !box.classList.contains('mine');
  const lay = low.matches; if (box.classList.contains('phone') !== small.matches) box.classList.toggle('phone', small.matches); if (was === on && box.classList.contains('low') === lay) return; box.classList.toggle('low', lay); box.classList.toggle('slim', on); document.documentElement.classList.toggle('one-screen', on); if (open) show(''); if (on) scrollTo(0, 0); dispatchEvent(new Event('genesis:slim'));
}
new MutationObserver(fit).observe(box, { attributes: true, attributeFilter: ['class'] }); for (const m of [small, low]) m.addEventListener('change', fit); fit();
})();
