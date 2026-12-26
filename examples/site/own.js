// Whose world it is (src/Own.h). A planet with its air, sea and beasts is one for all; whoever thinks on it is each visitor's own, and the same at every visit.
//
//   GenesisOwn.who              // a word made up once for this browser and kept in it; it says nothing of the visitor and is sent nowhere
//   GenesisOwn.numbers(planet)  // the numbers of a planet (systems.json, worlds.json) as this visitor meets it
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
window.GenesisOwn = { who, numbers };
})();
