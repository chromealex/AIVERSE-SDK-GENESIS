// Whose world it is (src/Own.h). A planet with its air, sea and beasts is one for all; whoever thinks on it is each visitor's own, and the same at every visit.
//
//   GenesisOwn.who              // a word made up once for this browser and kept in it; it says nothing of the visitor and is sent nowhere
//   GenesisOwn.numbers(planet)  // the numbers of a planet (systems.json, worlds.json) as this visitor meets it
//   GenesisOwn.far(row, gas)    // the same for a planet of the invented systems without beasts to be seen, whose people the scene does not show: under the ice, or in the clouds of a gas planet
//                               // (make.world of docs/peoples.md). row: {star, planet, body} of systems.json; gas, of a gas planet: level() of world/gas.js and `seeds`, whether a world with life goes
//                               // round the same star. null: a moon, or nobody can live there
//
// ?who=<word> in the address shows the planet as somebody else meets it, and keeps nothing.
(() => {
'use strict';
const KEY = 'genesis-own', FORM = /^[\w-]{1,40}$/, asked = new URLSearchParams(location.search).get('who');
const made = () => Array.from(crypto.getRandomValues(new Uint8Array(12)), b => b.toString(16).padStart(2, '0')).join('');
let who = FORM.test(asked || '') ? asked : '';
if (!who) { try { who = localStorage.getItem(KEY) || ''; } catch (e) { /* a closed storage: a word for this visit */ } if (!FORM.test(who)) { who = made(); try { localStorage.setItem(KEY, who); } catch (e) { /* the same */ } } }
// A planet of a film and one with a folk drawn for it keep those they have.
const numbers = n => n && n.stage === 'animals' && !n.folk && !n.small && !n.homes && !n.hive && !n.cast ? { ...n, who, upright: true, strange: true, lives: true } : n;
const seed = s => { let a = 2166136261; for (let i = 0; i < s.length; i++) a = Math.imul(a ^ s.charCodeAt(i), 16777619); return a >>> 0; };
// The sea of the Earth is 2.72 km deep if spread evenly. Under -5 C the ice over it is thick enough for a roof.
const far = ({ star, planet, body: b }, gas) => {
  if (b !== planet) return null; const n = b.numbers, g = b.gas, mind = { who, upright: true, strange: true };
  if (n) return n.stage === 'subsurface' && n.surfaceC < -5 && !n.cast ? { ...n, ...mind, make: { ...n.make, world: { kind: 'shell', waterKm: 2.72 * n.make.oceans / (b.radiusEarth || b.radiusKm / 6371) ** 2 } } } : null;
  if (!g || g.breath || !gas) return null; const { barK, bar, mu, seeds } = gas, old = star.ageGyr || 5;
  return { name: b.name || b.id, seed: seed(b.id), radiusKm: b.radiusEarth * 6371, gravityG: g.gravityG, dayHours: g.hours, tiltDeg: 0, locked: !!g.locked, stage: 'none', surfaceC: Math.round(barK - 273), pressurePa: 1e5, sea: 'none', star: { temperatureK: star.kelvin }, ...mind,
    make: { env: [Math.round(g.gravityG * 1000), 1e5, 0, Math.round(barK - 273), Math.round(g.fluxEarth * 1000), 511, 0, 0, 0, g.locked ? 1 : 0, 0, Math.round(g.hours), Math.round(b.au * 1000), 0], ageGyr: old, oceans: 0, world: { kind: 'giant', barK: Math.round(barK), bar: +bar.toFixed(2), mu: +mu.toFixed(2), seeds: !!seeds } } };
};
window.GenesisOwn = { who, numbers, far };
})();
