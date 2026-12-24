// The main screen of a phone: the world takes all of it, the instruments are small, and what is not looked at all the time
// is folded: the hours of the day and the age of the system into plates with one number, the facts into the button «i»,
// the search among the stars into a magnifier. A tap opens one of them, a tap beside it folds it again. The look is phone.css.
//
//   slim   on the main screen: a phone, upright or on its side (low), outside the article and the workshop of systems
(() => {
'use strict';
const T = window.T, box = document.querySelector('#top'), $ = s => box.querySelector(s);
const small = matchMedia('(max-width:820px),(max-height:500px)'), low = matchMedia('(max-height:500px)');
const button = (name, d) => { const b = document.createElement('button'); b.type = 'button'; b.className = 'tool glass ' + name; b.setAttribute('aria-expanded', false); b.innerHTML = `<svg viewBox="0 0 24 24" aria-hidden="true">${d}</svg>`; box.append(b); return b; };
const facts = button('to-facts', '<circle cx="12" cy="12" r="9"/><path d="M12 11v5.500M12 7.400v.100"/>'), find = button('to-seek', '<circle cx="10.500" cy="10.500" r="6.500"/><path d="M15.500 15.500L20 20"/>');
const spots = button('to-spots', '<path d="M12 21s6.500-6.300 6.500-11.300a6.500 6.500 0 0 0-13 0C5.500 14.700 12 21 12 21z"/><circle cx="12" cy="9.700" r="2.300"/>');
const shade = document.createElement('div'); shade.className = 'shade'; box.append(shade);

// One of them at a time
let open = '';
function show(name) {
  if (name === open) name = ''; open = name; words();
  for (const n of ['facts', 'seeking', 'hours', 'going']) box.classList.toggle(n, n === name);
  facts.setAttribute('aria-expanded', name === 'facts'); find.setAttribute('aria-expanded', name === 'seeking'); spots.setAttribute('aria-expanded', name === 'going');
  if (name === 'facts') { $('#gauges').scrollTop = 0; dispatchEvent(new Event('genesis:panel')); }      // the drawings had no size while they were hidden
  if (name === 'seeking') { const i = $('#seek input'); if (i) i.focus({ preventScroll: true }); }
}
facts.addEventListener('click', () => show('facts')); find.addEventListener('click', () => show('seeking')); spots.addEventListener('click', () => show('going')); shade.addEventListener('click', () => show(''));
box.addEventListener('click', e => { const d = e.target.closest('.daytime'); if (d && box.classList.contains('slim') && open !== 'hours') { e.preventDefault(); e.stopPropagation(); show('hours'); } }, true);
addEventListener('pointerdown', e => { if (open === 'hours' && !e.target.closest('.daytime')) show(''); }, true);
// Near the ground the buttons of the places wait behind one: they come in its place, and go with the choice, with the ground and with a touch beside them
addEventListener('pointerdown', e => { if (open === 'going' && !e.target.closest('#spots,.to-spots')) show(''); }, true);
$('#spots').addEventListener('click', e => { if (open === 'going' && e.target.closest('button')) show(''); });
const choice = () => box.classList.toggle('spotted', !$('#spots').hidden && !!$('#spots').querySelector('div>button:not([hidden])'));
new MutationObserver(choice).observe($('#spots'), { childList: true, subtree: true, attributes: true, attributeFilter: ['hidden'] }); choice();
addEventListener('keydown', e => { if (e.key === 'Escape' && open) show(''); });
for (const n of ['genesis:leave', 'genesis:card']) addEventListener(n, () => { if (open && open !== 'seeking') show(''); });
$('#wheel').addEventListener('pointerdown', () => { if (open) show(''); });

// The row of sets is written anew with each choice: the chosen one stays in sight
new MutationObserver(() => { const e = $('#sets'), b = e.querySelector('[aria-pressed=true]'); if (b && box.classList.contains('slim')) e.scrollLeft = b.offsetLeft - (e.clientWidth - b.offsetWidth) / 2; }).observe($('#sets'), { childList: true });

const words = () => { facts.setAttribute('aria-label', T('Показания')); find.setAttribute('aria-label', T('Имя планеты или звезды')); spots.setAttribute('aria-label', T('Места')); };
words(); if (T.onchange) T.onchange(words);
function fit() {
  const was = box.classList.contains('slim'), on = small.matches && !box.classList.contains('reading') && !box.classList.contains('mine');
  if (open === 'going' && !box.classList.contains('pilot')) show(''); const lay = low.matches; if (box.classList.contains('phone') !== small.matches) box.classList.toggle('phone', small.matches); if (was === on && box.classList.contains('low') === lay) return; box.classList.toggle('low', lay); box.classList.toggle('slim', on); document.documentElement.classList.toggle('one-screen', on); if (open) show(''); if (on) scrollTo(0, 0); dispatchEvent(new Event('genesis:slim'));
}
let carded = false; const card = () => { const on = box.matches('.slim.low.crafts'); if (on !== carded) { carded = on; requestAnimationFrame(() => dispatchEvent(new Event('genesis:slim'))); } };      // on its side an open card stands beside the planet
new MutationObserver(() => { fit(); card(); }).observe(box, { attributes: true, attributeFilter: ['class'] }); for (const m of [small, low]) m.addEventListener('change', fit); fit();
})();
