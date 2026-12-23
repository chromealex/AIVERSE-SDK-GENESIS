// The first thing on the screen: a picture of the world as the scene will draw it, in the same place, turned the same way, in the same light.
// examples/site.py writes this file into the page itself, so it runs before any other script is asked for. The scene takes over when it is sharp
// (clear() in explore.js) and opens on the view of the picture, so nothing moves then. Pictures: site/open/, made by tools/site/opening.js.
//
//   GENESIS_OPENING        {id, src, lat, lon, sun: [lat, lon], real}   the picture on the screen; real: the light of the scene is its own at that moment
(() => {
'use strict';
if (window.GENESIS_SCENE !== 'new') return;
const box = document.querySelector('#top'), still = document.querySelector('#still'), all = window.GENESIS_OPEN || {}, clamp = (x, a, b) => Math.max(a, Math.min(b, x));
const phone = matchMedia('(max-width:820px),(max-height:500px)').matches, low = innerHeight < 501, [, atlas, id, spot] = /^#?(atlas\/)?([\w-]*)(@.*)?$/.exec(location.hash) || [0, 0, '?'];      // spot: a link to a place (address.js), the picture of its world stands until the scene is there
if (phone) box.classList.add('phone', ...(atlas || id === 'mine' ? [] : ['slim', ...(low ? ['low'] : [])]));
let name = id || 'earth', turn = '', at = all[name];
if (name === 'earth' && at) {      // one of 24, by where the Sun stands now: the page opens as far east of it as the scene does
  const t = Date.now() / 864e5 + 2440587.5 - 2451545, g = (357.529 + .98560028 * t) * Math.PI / 180, q = 280.459 + .98564736 * t, l = (q + 1.915 * Math.sin(g) + .02 * Math.sin(2 * g)) * Math.PI / 180;
  const ra = Math.atan2(Math.cos(.40909) * Math.sin(l), Math.cos(l)) * 180 / Math.PI, sun = ra - (280.46062 + 360.98564737 * t), k = ((Math.round((sun + at.east + 180) / 15) % 24) + 24) % 24;
  turn = '-' + k; at = { ...at, lon: k * 15 - 180, real: true };
}
if (!at || atlas) return;
const src = 'open/' + name + turn + '.webp' + (window.GENESIS_V || ''); window.GENESIS_OPENING = { id: name, src, ...at, ...(spot ? { spot: true } : {}) };
// The place of the world: the sums of middle() in explore.js, before there is anything to measure.
const w = innerWidth, h = innerHeight; let x, y, r;
if (phone && low) { const l = Math.max(w * .46, 330); r = Math.max(50, Math.min((h - 114) / 2 - 4, (w - 70 - l) / 2)); x = w - 64 - r; y = (h - 34) / 2; }
else if (phone) { r = Math.max(60, Math.min((h - 312) / 2 - 4, w / 2 - 50)); x = w / 2; y = (h - 216) / 2; }
else { const edge = Math.max(20, w * .026), room = w * .67 - (w > 1100 ? clamp(w * .27, 330, 430) : 300) - edge - 70, top = w > 1360 && h > 830 ? 200 : 142; r = Math.max(60, Math.min(.37 * h, room * .52, (h - top - 228) / 2)); x = w * .33 + room / 2; y = clamp(top + r, h * .5, h * .6); }
still.onerror = () => { still.onerror = null; still.hidden = true; window.GENESIS_OPENING = null; };      // no such picture: the scene comes out of the dark
still.fetchPriority = 'high'; still.dataset.square = 1; still.src = src; still.hidden = false;
Object.assign(still.style, { width: r * 5 / 2 + 'px', height: r * 5 / 2 + 'px', left: x - r * 5 / 4 + 'px', top: y - r * 5 / 4 + 'px' });
})();
