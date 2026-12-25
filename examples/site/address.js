// The address of the page is a link to what is on the screen: the world, the place, where the camera looks, the light and the age.
//
//   #mars@18.4447,77.4508,1200,64,210~1~f~s12.1,40.6
//    world@lat,lon,distance,tilt,heading ~ version ~ what the hand rules ~ more, each with a letter of its own
//
//   GenesisAddress.read(id)            {id, place}; place is null when there is none or it makes no sense: the world opens as it is
//   GenesisAddress.own(text)           mine=<a system>/p2@… of docs/own-system.md, or my-p2@…: {code, id: 'my-p2', place}; code is '' for the system that lies in this browser
//   GenesisAddress.look(scene, home)   the place on the screen now, null where a link cannot tell it: on the way, inside a hole
//   GenesisAddress.write(id, place)    the text after #
//   GenesisAddress.same(a, b)          the same place and look; the true light goes on by itself and does not count
//   await GenesisAddress.stand(scene, place, still)    there at once, without a flight; still() false: the visitor wants something else
//   await GenesisAddress.dress(scene, place, still)    the time of the year and the age, once the panels of the world stand
//
// distance: metres to the point in the middle of the picture; for a free camera its height over the ground, under water the depth.
// tilt: degrees from straight down, 90 is the horizon. Letters: f flies, w walks, u under water, i<stop> inside an icy moon (world.js),
// p<kind>,… numbers of the viewer for what has no latitude (round a craft, among the blocks of rings, the head in the air of a giant),
// s<lat>,<lon> the place under the star, y<ls> the time of the year, a<billions of years> the age. A letter nobody knows is passed over,
// so an old page opens a newer link.
(() => {
'use strict';
const VERSION = 1, RAD = Math.PI / 180, STOPS = ['water', 'ice', 'bed'], clamp = (x, a, b) => Math.max(a, Math.min(b, x)), wrap = x => ((x + 180) % 360 + 360) % 360 - 180;
const N = '-?\\d+(?:\\.\\d+)?', PLACE = new RegExp(`^(${N}),(${N}),(${N})(?:,(${N}),(${N}))?(?:~(.*))?$`), LIST = new RegExp(`^${N}(?:,${N})*$`);
const short = (x, n) => { const t = x.toFixed(n), s = t.includes('.') ? t.replace(/\.?0+$/, '') : t; return s === '-0' ? '0' : s; };      // never 1e-7
const figures = (x, n = 4) => x ? short(+x.toPrecision(n), clamp(n - 1 - Math.floor(Math.log10(Math.abs(x))), 0, 6)) : '0', round = x => { x = wrap(+x.toFixed(1)); return String(+(x < 0 ? x + 360 : x).toFixed(1)); };
const pause = ms => new Promise(ok => setTimeout(ok, ms));

function read(id) {
  const k = id.indexOf('@'); if (k < 0) return { id, place: null }; const m = PLACE.exec(id.slice(k + 1)), none = { id: id.slice(0, k), place: null }; if (!m) return none;
  const [lat, lon, distance, tilt, heading] = m.slice(1, 6).map(x => +(x || 0)); if (Math.abs(lat) > 90 || !(distance > 0) || distance > 1e23 || tilt < 0 || tilt > 180) return none;
  const place = { lat, lon: wrap(lon), distance, tilt, heading: wrap(heading), way: '' };
  for (const t of (m[6] || '').split('~').slice(1)) {
    const c = t[0], rest = t.slice(1), q = LIST.test(rest) ? rest.split(',').map(Number) : [];
    if ('fwu'.includes(c) && c && !rest) place.way = c; else if (c === 'i' && STOPS.includes(rest)) { place.way = 'i'; place.stop = rest; }
    else if (c === 'p' && q.length > 1 && q.length < 8) place.own = q; else if (c === 's' && q.length === 2 && Math.abs(q[0]) <= 90) place.sun = { lat: q[0], lon: wrap(q[1]) };
    else if (c === 'y' && q.length === 1) place.year = ((q[0] % 360) + 360) % 360; else if (c === 'a' && q.length === 1 && q[0] >= 0 && q[0] < 1e4) place.age = q[0];
  }
  return { id: none.id, place };
}

/// What is behind the slash names the body; anything else there leads to the star, and the system opens all the same.
function own(text) {
  const [, code, rest] = /^mine=([^/]*)\/?(.*)$/.exec(text) || [0, '', text.replace(/^my-/, '')], { id, place } = read(rest);
  return /^[pm]\d{1,4}$/.test(id) ? { code, id: 'my-' + id, place } : { code, id: 'my-star', place: null };
}

/// home: id of the world the page speaks of. A craft the camera looks at is told by the caller; null: there is no telling.
function look(scene, home) {
  const v = scene.view, s = v.state(), mode = v.mode; if (s.flying || mode === 'travel' || mode === 'fall' || !(mode === 'craft' && s.craft === home) && s.body !== home && !s.body.startsWith(home + '-') || !isFinite(s.lat + s.lon + s.distance) || s.distance > 1e20) return null;      // from there the picture is the Galaxy
  const p = { lat: s.lat, lon: wrap(s.lon), distance: s.distance, tilt: clamp(s.tilt, 0, 180), heading: wrap(s.heading), way: '', radius: s.radius, craft: mode === 'craft' ? s.craft : null }, u = v.under, own = v.placing && v.placing();
  if (own) p.own = own; if (mode === 'craft' && !own) return null; if (own && own[0] === 1) { [p.lat, p.lon, p.distance, p.tilt, p.heading] = own.slice(1); p.radius = p.distance; }      // of the craft: what is under it runs away
  if (v.ring) { p.way = 'r'; if (!own) return null; }
  else if (mode === 'inside') { const w = v.within, stop = w && (w.stop || w.goal); if (!STOPS.includes(stop)) return null; p.way = 'i'; p.stop = stop; }
  else if (u) { p.way = 'u'; p.distance = Math.max(u.depthM, .35); p.lat = u.lat; p.lon = wrap(u.lon); } else if (mode === 'fly') p.way = 'f'; else if (mode === 'walk') { p.way = 'w'; p.distance = 1.7; }
  if (s.sun && s.sun.real !== undefined) p.sun = { ...s.sun }; const y = v.year; if (y && !y.real) p.year = y.ls; const t = window.GenesisEpochs && GenesisEpochs.t; if (t != null) p.age = t;
  return p;
}

/// As many digits as a shift nobody sees needs.
const digits = p => clamp(Math.ceil(Math.log10((p.radius || 6.4e6) * RAD / Math.max(p.distance * 5e-4, 1e-5))), 1, 10);
const where = p => { const n = digits(p); return [short(p.lat, n), short(p.lon, n), figures(p.distance), short(p.tilt, 1), round(p.heading)].join(','); };
const ways = p => (p.way === 'i' ? '~i' + p.stop : p.way && p.way !== 'r' ? '~' + p.way : '') + (p.own ? '~p' + p.own.map((x, i) => i ? figures(x, 6) : x).join(',') : '') + (p.year != null ? '~y' + short(p.year, 1) : '') + (p.age != null ? '~a' + figures(p.age) : '');
const write = (id, p) => `${id}@${where(p)}~${VERSION}${ways(p)}${p.sun ? `~s${short(p.sun.lat, 1)},${short(p.sun.lon, 1)}` : ''}`;
const light = (a, b) => !a || !b ? !a === !b : Math.abs(wrap(a.lon - b.lon)) * Math.cos(a.lat * RAD) + Math.abs(a.lat - b.lat) < (a.real && b.real ? 2 : .1) && !!a.real === !!b.real;
const same = (a, b) => !!a && !!b && a.craft === b.craft && where(a) === where(b) && ways(a) === ways(b) && light(a.sun, b.sun);

// The head of a free camera by pixels of a caught mouse, as Dive.h and Foot.h count them.
const PIXEL = .75 * .0032 / RAD;
function face(v, p) { for (let i = 0; i < 2; i++) { const s = v.state(); v.look(wrap(p.heading - s.heading) / PIXEL, (s.tilt - p.tilt) / PIXEL); } }

async function stand(scene, p, still = () => true) {
  const v = scene.view, body = v.state().body, until = async (ok, ms) => { const t = performance.now(); while (still() && performance.now() - t < ms) { if (ok()) return true; await pause(60); } return false; };
  const base = { body, lat: p.lat, lon: p.lon, fly: false };
  // The light first: the ground, its shadows and the clouds are drawn for it at once.
  const sun = () => { const s = v.state().sun; if (!p.sun || !s || s.real === undefined) return; if (s.real && light({ ...p.sun, real: true }, { ...s, real: true })) return; v.sunOver(p.sun.lat, p.sun.lon); };
  if (p.way === 'u') { v.go({ ...base, distance: 40, tilt: 0, heading: p.heading }); sun(); v.dive({ body, lat: p.lat, lon: p.lon, depth: p.distance, heading: p.heading, look: p.tilt - 90 }); await until(() => v.under, 45e3); return; }
  if (p.way === 'i') { sun(); v.inside(p.stop); return; }
  if (p.own && p.own[0] === 2) { sun(); const there = () => v.place && v.place(p.own); if (!there()) { v.show(body + '-rings', false); await until(there, 2e4); } return; }
  if (p.way === 'f' || p.way === 'w') {
    // From straight above, for there the height is the distance; the head turns once the ground is known, all between two pictures.
    v.go({ ...base, distance: p.distance, tilt: 0, heading: p.heading }); sun(); await pause(120);
    let high = 0, since = 0; const calm = () => { const s = v.state(), t = performance.now(); if (Math.abs(s.altitude - high) > Math.max(high * .003, .01)) { high = s.altitude; since = t; } return s.share >= .95 || s.share > .1 && t - since > 1500 && Math.abs(high / p.distance - 1) < .02; };      // the ground there no longer moves
    await until(calm, 15e3); if (!still()) return;
    const free = () => { if (p.way === 'w' && v.step(0, 0)) return true; if (!v.keys(0, 0, 1e-9)) return false; v.keys(0, 0, 0); return v.mode === 'fly'; };
    if (await until(free, 8e3)) face(v, p); else if (still()) v.go({ ...base, distance: p.distance, tilt: Math.min(p.tilt, 85), heading: p.heading }); return;      // no free camera there: as near as the other one can
  }
  v.go({ ...base, distance: p.distance, tilt: Math.min(p.tilt, 89), heading: p.heading }); if (p.own && v.place) v.place(p.own); sun();
}

/// Round a craft, once the camera has come to it. scene: a function, for the page may still be starting it.
async function round_(at, p, still = () => true) { for (let i = 0; i < 600 && still(); i++) { const v = at() && at().view; if (v && (!p.own || !v.place)) return; if (v && v.mode === 'craft' && !v.state().flying) { v.place(p.own, p.distance, p.tilt, p.heading); return; } await pause(100); } }

async function dress(scene, p, still = () => true) {
  const v = scene.view, body = v.state().body, until = async (ok, ms) => { const t = performance.now(); while (still() && performance.now() - t < ms) { if (ok()) return true; await pause(150); } return false; };
  if (p.year != null && v.season && await until(() => { v.season(p.year); return v.year && !v.year.real; }, 2e4) && p.sun) v.sunOver(p.sun.lat, p.sun.lon);
  if (p.age == null) return; const ages = id => () => window.GenesisEpochs && GenesisEpochs.world && GenesisEpochs.world.id === id;
  if (!/^my-/.test(body)) { if (await until(ages(body), 2e4)) GenesisEpochs.set(p.age); return; }
  // The past of a made world is worked out on the page. The scene makes the ground of that age only under a camera that is low, and then the plates take the camera along:
  // so the age first, then a wait at the height of one radius, then the place. A world without a ground then (melt, steam: view.barred) keeps nobody waiting.
  const known = () => v.barred !== 'load' && (v.barred || v.aged === body), R = v.state().radius; if (!await until(ages(body), Infinity)) return; GenesisEpochs.set(p.age); if (!await until(known, Infinity)) return;
  if (v.barred === 'soon' && (p.way || p.distance < 1.2 * R)) { v.go({ body, lat: p.lat, lon: p.lon, distance: R, tilt: 0, heading: p.heading, fly: false }); if (!await until(() => v.barred !== 'soon', Infinity)) return; }
  await stand(scene, p, still);
}

window.GenesisAddress = { VERSION, read, own, look, write, same, stand, round: round_, dress };
})();
