// The settlements of the peoples of the page. Once the history of a people is known (works.js), the biggest of their settlements in the year of the scale under the picture (epochs.js) is
// put on the ground of their planet, and a button among the places of the world leads there. The houses are those of view.folktown() of world/world.js.
//
//   genesis:town {world, place}     place: a row for world.highlights of explore.js, null: nobody lives there in that year
//
// A telephone has no settlements yet: nobody has measured what they take there.
(() => {
'use strict';
// Clothes go with the year too, on a phone as well: a people that has learned something else since sews otherwise (dressed() of world/world.js), by whole levels, or every step of the scale would sew all of them anew.
{ let year = 0, timer = 0; const wear = () => { const E = window.GENESIS_EXPLORE, v = E && E.flight && E.flight.view, w = E && E.worlds.find(w => w.id === E.at), all = w && w.nation && w.nation.learned; if (!v || !v.dressed || !w) return; const row = all && all.filter(r => r[0] <= year).pop(); const by = row || all && all[0]; v.dressed(w.id, by ? by.slice(1).map(Math.floor) : null).catch(e => console.warn('towns: ' + e.message)); };
  const soon = ms => { clearTimeout(timer); timer = setTimeout(wear, ms); }; addEventListener('genesis:nation', () => soon(600)); addEventListener('genesis:land', () => soon(600)); addEventListener('genesis:stands', () => soon(600)); addEventListener('genesis:year', e => { year = e.detail.year || 0; soon(700); }); }
const lean = matchMedia('(pointer:coarse)').matches, slow = lean ? null : { land: 5000, year: 900 }; if (!slow) return;
const view = () => { const s = window.GENESIS_EXPLORE && window.GENESIS_EXPLORE.flight; return s && s.view; }, send = detail => dispatchEvent(new CustomEvent('genesis:town', { detail }));
let year = null, stands = null, timer = 0, turn = 0;      // stands: {id, year} of what is on the ground
const here = () => { const E = window.GENESIS_EXPLORE; return E && E.worlds.find(w => w.id === E.at) || null; };

/// From over the roofs of its middle: farther off the houses are dots between the trees.
const place = t => { const big = t.people > 3000; return { town: true, title: big ? 'Город' : 'Посёлок', count: t.people,
  text: big ? 'Самый большой город этого народа. Дома строят из того, что есть на планете.' : 'Самый большой посёлок этого народа. Дома строят из того, что есть на планете.', lat: t.lat, lon: t.lon, fair: 'clear', go: { lat: t.lat, lon: t.lon, distance: t.tall ? 160 : big ? 170 : 72, tilt: t.tall ? 64 : big ? 52 : 66, heading: Number.isFinite(t.outlook) ? t.outlook : 335, hour: 10 } }; };
async function raise() {
  const v = view(), w = here(); if (!v || !v.folktown) return;
  if (!w || !w.nation || ['springs', 'roof', 'clouds'].includes(w.nation.abode)) {      // nor are towns under ice and in clouds shown
    if (stands && w && w.id !== stands.id) { stands = null; ++turn; v.folktown(null).catch(() => {}); } return; }
  const y = year || 0, n = w.nation; if (stands && stands.id === w.id && stands.year === y) return; const me = ++turn;      // asked again for what is on its way: nothing to do
  if (n.steps && n.steps.length && y < n.steps[0].year || n.ended != null && y >= n.ended) { stands = null; send({ world: w, place: null }); await v.folktown(null); return; }
  const was = stands; stands = { id: w.id, year: y }; if (was && was.id !== w.id) { const o = window.GENESIS_EXPLORE.worlds.find(q => q.id === was.id); if (o) send({ world: o, place: null }); }
  let town = null; try { town = await v.folktown(w.id, { year: y, homes: m => { if (me === turn && town && m.town && m.town.people) send({ world: w, place: place(m.town) }); } }); } catch (e) { console.warn('towns: ' + e.message); }
  if (me !== turn) return; if (!town) stands = null; send({ world: w, place: town && town.people ? place(town) : null });
}
const soon = ms => { clearTimeout(timer); timer = setTimeout(() => raise().catch(e => console.warn('towns: ' + e.message)), ms); };
addEventListener('genesis:nation', () => soon(slow.land)); addEventListener('genesis:land', () => soon(slow.land));
addEventListener('genesis:year', e => { year = e.detail.year; soon(slow.year); });
window.GenesisTowns = { get stands() { return stands; } };
})();
