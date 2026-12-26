// The page's side of the viewer of worlds: it finds the files, feeds the workers of the ground, turns gestures into calls.
//
//   const view = await GenesisWorld.mount(canvas, {solar: 'solar/', globes: id => 'atlas/' + id + '/globe/', anchor: {x: .5, y: .5}});
//   view.show('titan');  view.go({lat, lon, distance, tilt, heading});  view.wheel(-.3);  view.home();  view.state();
//   view.craft('voyager-1');  view.crafts;                  // to a craft; the cards (docs/craft.md)
//   view.time(jd);  view.layout({x, y, radius});  view.loading;  view.capture();
(() => {
'use strict';
const HERE = document.currentScript.src.replace(/[^/]*$/, ''), RAD = Math.PI / 180, AU = 149597870700;
// Poles and turns of the IAU: right ascension, declination, turn at J2000, degrees a day.
const POLES = { sun: [286.13, 63.87, 84.176, 14.1844], mercury: [281.0103, 61.4155, 329.5988, 6.1385108], venus: [272.76, 67.16, 160.2, -1.4813688], earth: [0, 90, 190.46061837, 360.98564736629], moon: [269.9949, 66.5392, 38.3213, 13.17635815], mars: [317.681, 52.887, 176.63, 350.89198226],
  jupiter: [268.057, 64.495, 284.95, 870.536], saturn: [40.589, 83.537, 38.9, 810.7939024], uranus: [257.311, -15.175, 203.81, -501.1600928], neptune: [299.36, 43.46, 249.978, 541.1397757], pluto: [132.993, -6.163, 302.695, 56.3625225] };
const DECKS = ['out', 'hangar', 'duel', 'booth', 'reactor', 'prison', 'rubbish', 'chasm', 'beam', 'dock', 'bay', 'council', 'port', 'bridge', 'gunnery', 'barrel', 'lifts', 'blades', 'passage', 'cargo', 'post', 'pipes', 'old', 'feed', 'service', 'lift', ...Array.from({ length: 34 }, (_, i) => 'ship-' + i)];     // stops inside the Death Star, in the order of Deck.h, then the rooms of the warship (ShipRooms.h)
const TOWN = ['out', 'front', 'terrace', 'workshop', 'market', 'hall', 'bridge', 'moorings', 'under'];     // places of the city in the clouds, in the order of SkytownPlan.h
const CAVES = ['out', 'hall', 'nest'];     // stops in the caves under the towers of earth, in the order of Caves.h
const GROTTO = ['out', 'hall', 'water', 'nook'], GROTTOS = ['glow', 'ice', 'deep', 'crystal', 'kelp', 'garden', 'vents', 'abyss'];     // stops and kinds of the places under the ground of own planets, in the order of Grotto.h and GrottoForm.h
const CISTERN = ['out', 'shore', 'water', 'ring'];     // stops in the settlement in the rock of Arrakis, in the order of Cistern.h
const HALLS = ['out', 'tunnel', 'hall', 'lake', 'blue'];     // stops in the halls under an icefall, in the order of Hoar.h
const DEEDS = ['stand', 'walk', 'graze', 'look', 'fly', 'glide', 'run', 'forage', 'alert', 'shake', 'groom', 'spar', 'lie', 'work', 'guard', 'carry', 'dig', 'build', 'sit', 'talk', 'greet', 'threat', 'fear', 'play', 'rest'];     // what an animal does, in the order of Beast.h
const GAITS = ['feet', 'belly', 'wheel', 'gas'];     // how an animal gets about, in the order of Herd::gait
const GIANTS = ['Громада', 'Лента', 'Колокол'], GIANT = 0xf0000001, RAFT = 0xf0000002;     // of the deep sea, by plan; their numbers for follow() (World.cpp kGiant, kFloater)
const TIDE = ['out', 'station', 'eddy', 'crown', 'loops', 'columns'];     // places on the living ocean of Orthea, in the order of Orthea.h
const ROOMS = ['hold', 'hall', 'workshop', 'gears', 'furnace', 'core', 'cabins', 'bridge', 'seat', 'yonder'];     // stops in the rusty machine of the small folk, in the order of CrawlerPlan.h; 'yonder': out, over its ramp
const ICE = ['out', 'glacier', 'clouds', 'hole', 'hollow', 'brine', 'deep'];     // stops on the glacier of Mann, in the order of Rime.h
const SWARM = ['active', 'starlink', 'navigation', 'geostationary', 'retired', 'rocket', 'debris', 'inner', 'prograde', 'retrograde'];
// The unit of a in orbits.json: the host's equatorial radius, km.
const UNIT = { sun: 695700, earth: 6378.137, mars: 3396.19, jupiter: 71492, saturn: 60268, uranus: 25559, neptune: 24764, pluto: 1188.3 };
const TINT = { mercury: [.14, .13, .12], venus: [.72, .66, .52], earth: [.16, .22, .32], moon: [.12, .115, .105], mars: [.28, .15, .08], jupiter: [.50, .44, .36], saturn: [.52, .46, .33], uranus: [.33, .54, .59], neptune: [.24, .47, .59], titan: [.24, .16, .06], io: [.5, .46, .25], europa: [.55, .52, .46], enceladus: [.8, .8, .8] };
const json = async u => { const r = await fetch(u); if (!r.ok) throw new Error(u + ': ' + r.status); return r.json(); };

// One body of bodies.json or moons.json as the module reads it; at: the numbers of the bodies by their names.
function solid(b, orbits, at, host_) {      // host_: the entry of the host, whose radius is the unit of an orbit where UNIT has none
  const host = b.kind === 'star' ? null : b.parent || 'sun', row = host && (orbits.hosts[host] || []).find(r => r[0] === b.id), v = b.view || {}, R = (v.type === 'giant' && v.radiusKm || b.facts.radiusKm) * 1000;      // giants are flat: the mean radius is not their equator's
  if (host && !row) console.warn('world: no orbit for ' + b.id);
  // Far moons that were caught spin by themselves (Phoebe in nine hours), as do the small ones of Pluto: only a moon whose day is its month keeps one side to its host.
  const f = b.facts, spins = b.kind === 'moon' && row && f.dayHours && Math.abs(f.dayHours / 24 * row[5] / 360 - 1) > .15;
  const pole = v.pole ? [...v.pole, 0, 24 / v.spinHours * 360] : POLES[b.id] || (POLES[host] && b.kind === 'moon' ? [POLES[host][0], POLES[host][1], 0, spins ? 24 / f.dayHours * 360 : 0] : [270, 66.56, 0, 24 / (b.facts.dayHours || 24) * 360]);
  const q = { id: b.id, parent: host ? at[host] : -1, radius: R, look: v.type === 'star' ? 'star' : v.type === 'giant' ? 'giant' : v.type === 'globe' ? 'globe' : v.type === 'rock' ? 'rock' : 'point',
    flat: v.flattening || 0, gain: 1, pole, faces: b.kind === 'moon' && !POLES[b.id] && !v.pole && !spins, ...(v.type === 'rock' && b.facts.gravityMs2 ? { gravity: b.facts.gravityMs2 } : {}), color: TINT[b.id] || v.color || [.2, .19, .18] };
  if (v.coma) q.coma = v.coma;      // Glow.h: it wakes near the Sun
  if (row) Object.assign(q, { a: row[2] * (UNIT[host] || host_.facts.radiusKm) * 1000, e: row[3], m: row[4] * RAD, n: row[5] * RAD, p: row.slice(6, 9), q: row.slice(9, 12) });
  if (v.type === 'giant' && v.detail) Object.assign(q, { detail: v.detail, haze: v.haze || [.7, .7, .7], rim: v.air, mapGain: v.gain, ringGain: v.faintRings ? 0 : v.ringGain || 1 }, v.storm && { storm: v.storm }, v.tones && { tones: v.tones }, v.hexagon && { hexagon: v.hexagon }, v.hurricanes && { hurricanes: v.hurricanes }, v.ice && { ice: v.ice });
  if (v.faintRings) q.fit = 1;      // the overview is that of the planet alone
  if (v.rings || v.faintRings) q.rings = (v.rings || v.faintRings).map(r => r * (UNIT[b.id] || b.facts.radiusKm) * 1000);
  return q;
}

// The whole Solar System as one tree: numbers of bodies.json, orbits of orbits.json, axes of the IAU.
async function solar(o) {
  const [list, orbits] = await Promise.all([json(o.solar + 'bodies.json'), json(o.solar + 'orbits.json')]);
  const known = list.bodies.filter(b => b.facts && b.facts.radiusKm && !['craft', 'belt'].includes(b.kind)), at = {}, out = [];
  known.sort((a, b) => (a.kind === 'star' ? 0 : a.parent ? 2 : 1) - (b.kind === 'star' ? 0 : b.parent ? 2 : 1)); known.forEach((b, i) => at[b.id] = i);
  for (const b of known) out.push(solid(b, orbits, at, known.find(h => h.id === b.parent)));
  // A place in ring C, on the side of the rings that is lit until 2039, in the axes of the planet that turn with it: every tenth ray is stopped there, so the planet and
  // the stars show between the blocks; ring B is nearly closed. The viewer moves the place to the block that is there.
  if (at.saturn !== undefined) { const s = out[at.saturn], r = 1.42 * s.radius; out.push({ id: 'saturn-rings', parent: at.saturn, radius: 2, look: 'point', flat: 0, gain: 1, pole: s.pole, color: [.7, .65, .55], stand: [r * Math.cos(.7), -5, r * Math.sin(.7)] }); }
  // The same in the epsilon ring of Uranus, 80 degrees from the end of its orbit: its light side is the northern one until 2049.
  if (at.uranus !== undefined) { const u = out[at.uranus], r = 51149e3; out.push({ id: 'uranus-rings', parent: at.uranus, radius: 2, look: 'point', flat: 0, gain: 1, pole: u.pole, color: [.2, .2, .19], stand: [r * Math.cos(80 * RAD), 5, -r * Math.sin(80 * RAD)] }); }
  return { epoch: orbits.jd, orbits, bodies: out, files: Object.fromEntries(known.map(b => [b.id, b])) };
}

// A system of systems.json (tools/world/systems.py) as such a tree. Sizes and distances are the catalogue's. How the orbit is turned in the sky and where
// on it the planet stands nobody knows: the orbits lie along the line of sight, as those of planets that pass before their star do, the rest comes from the
// name. A second answer about the same planet stands a thousand astronomical units aside: out of sight, near enough for a short flight.
// What the first body will ask for is asked for at once, beside the engine and not after it: two or three seconds of a first visit. grab() is fetch() that finds it.
// The page may have asked before this file came: its answers lie in GENESIS_EARLY by whole address. Safari took a preloaded module a second time.
const EARLY = window.GENESIS_EARLY || new Map(), whole = url => new URL(url, location.href).href, hurry = url => { url = whole(url); if (!EARLY.has(url)) EARLY.set(url, fetch(url).catch(() => null)); };
const grab = async url => { url = whole(url); const p = EARLY.get(url); EARLY.delete(url); const r = p && await p; return r && r.ok ? r : fetch(url); };
// A site made by examples/site.py (lighten()) also has lighter files for a first visit and says so: the modules in brotli, a quarter less than what the
// server sends, for browsers that open it themselves (Safari from 18.4, Firefox from 147), and maps of half the size for the first picture.
const PACKED = !!window.GENESIS_PACKED, BROTLI = PACKED && (() => { try { return !!new DecompressionStream('brotli'); } catch (e) { return false; } })();
// engine.js, its module and the workers are made for each other: one of them from the cache of the browser beside a new one does not start. They are asked for
// by the mark of their build (stamp() of examples/site.py), and the page that still got a mixed pair takes a fresh one, once (GENESIS_FRESH of the page).
const PAIR = window.GENESIS_PAIR || '';
const moduleOf = f => HERE + f + (BROTLI ? '.br' : '') + PAIR;
// A module is compiled while it comes, once for the page and all its workers.
const compiled = async f => {
  if (BROTLI) try { const r = await grab(moduleOf(f)); if (!r.ok) throw new Error(r.status); return await WebAssembly.compileStreaming(new Response(r.body.pipeThrough(new DecompressionStream('brotli')), { headers: { 'content-type': 'application/wasm' } })); } catch (e) { console.warn(`world: ${f} in brotli: ${e.message}`); }
  try { return await WebAssembly.compileStreaming(grab(HERE + f + PAIR)); } catch (e) { const q = await fetch(HERE + f + PAIR); if (!q.ok) throw new Error(f + ': ' + q.status); return WebAssembly.compile(await q.arrayBuffer()); }
};
// The maps of a globe: a folder, or files made in the page, {'height.bin': address, ...}. get(): one that is not there answers 404 as a server would.
const partOf = (u, n) => typeof u === 'string' ? u + n : u[n] || 'data:text/plain;missing', get = (u, n) => typeof u === 'string' || u[n] ? grab(partOf(u, n)) : Promise.resolve({ ok: false, status: 404 });
const PC = 3.0857e16, cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], lean = (a, b, t) => a.map((v, i) => v * Math.cos(t) + b[i] * Math.sin(t));
const poleOf = v => [((Math.atan2(v[1], v[0]) / RAD) + 360) % 360, Math.asin(Math.max(-1, Math.min(1, v[2]))) / RAD], drawn = name => { let h = 2166136261; for (const c of name) h = Math.imul(h ^ c.charCodeAt(0), 16777619); h = Math.imul(h ^ h >>> 15, 2246822519); return ((h ^ h >>> 13) >>> 0) / 4294967296; };
// A planet may bring numbers of its own: tiltDeg, season (0..1, which way its pole leans), dayHours (0: one side to the star), phase and apsis (radians), lean and node of its orbit
// (degrees from the star's equator, radians), rings {inner, outer in radii, picture or seed and depth: optical depth where they are thick}, moons
// [{id, name, radiusKm, km, days, e, phase, apsis, lean, node, color, globe or numbers}] in the plane of its equator (lean: degrees off it, over 90 it goes backwards). Phases are true at the date q.jd, without it at the epoch of the scene. What it does not bring is drawn from its name, and `assumed` of the body names it.
const bodyOf = (a, e, m, n, w) => ({ a, e, m, n, p: [Math.cos(w), 0, -Math.sin(w)], q: [-Math.sin(w), 0, -Math.cos(w)] });
const linear = c => [1, 3, 5].map(i => (parseInt(c.slice(i, i + 2), 16) / 255) ** 2.2);      // '#rrggbb'
const steep = (v, lean, node) => { const t = lean * RAD, k = [Math.cos(node), 0, -Math.sin(node)], x = cross(k, v), d = (k[0] * v[0] + k[1] * v[1] + k[2] * v[2]) * (1 - Math.cos(t)); return v.map((c, i) => c * Math.cos(t) + x[i] * Math.sin(t) + k[i] * d); };
// Rings nobody has photographed: bands and gaps of rust-grey rubble, or of another `tint`, from a number; alpha is the light let through.
const rubble = (seed, depth, bright = 1, tint = [108, 95, 80]) => {
  const W = 2048, data = new Uint8Array(W * 4), rnd = i => { const x = Math.sin(i * 127.1 + seed * 311.7) * 43758.5453; return x - Math.floor(x); }, wave = (x, f) => { const i = Math.floor(x * f), t = x * f - i, u = t * t * (3 - 2 * t); return rnd(i + f * 13) * (1 - u) + rnd(i + 1 + f * 13) * u; };
  for (let i = 0; i < W; i++) { const x = i / W, thick = depth * Math.min(1, .35 + .5 * wave(x, 7) + .35 * wave(x, 41) + .2 * wave(x, 190)) * Math.min(1, x * 12, (1 - x) * 18) * (Math.abs(x - .7) < .012 ? .04 : 1), tone = bright * (.8 + .2 * wave(x, 23)); tint.forEach((v, k) => { data[i * 4 + k] = v * tone; }); data[i * 4 + 3] = 255 * Math.exp(-thick); }
  return { width: W, height: 1, data };
};
function other(q, infos, epoch = 0) {
  const late = q.jd ? q.jd - epoch : 0, since = (phase, days) => (phase - 2 * Math.PI / days * late) % (2 * Math.PI);
  const ra = q.ra * RAD, dec = q.dec * RAD, to = [Math.cos(dec) * Math.cos(ra), Math.cos(dec) * Math.sin(ra), Math.sin(dec)], east = [-Math.sin(ra), Math.cos(ra), 0], n = lean(east, cross(to, east), (q.turn ?? drawn((q.star.name || q.star.id) + ' turn')) * 2 * Math.PI), aside = cross(n, to);
  const pit = q.star.hole, S = window.GenesisStar, k = q.star.kelvin, shine = k => { const c = S.linear(k), w = S.balance(c), light = c.map((v, i) => v * w[i]), full = .2126 * light[0] + .7152 * light[1] + .0722 * light[2]; return light.map(v => v / full); };
  const out = [{ id: q.star.id, parent: -1, radius: q.star.radiusSun * 695700e3, look: 'star', flat: 0, gain: 1, pole: [...poleOf(n), 0, q.star.turns ?? 4], color: [1, 1, 1], at: to.map((v, i) => v * q.pc * PC + (q.variantOf ? n[i] * .005 * PC : 0)), crowd: q.crowd || 0, kelvin: k, gravity: 274 * q.star.massSun / q.star.radiusSun ** 2, light: shine(k) }];
  // The middle may be a black hole whose gas shines on the planets (docs/film-planets.md): hole {outer: of the gas, in GM/c2, kelvin: of its hottest ring, even: 0..1, how much is taken off the difference between the side that comes nearer and the one that goes away, leans: degrees from the gas to the orbits}.
  if (pit) { const metre = 1476.625 * q.star.massSun; Object.assign(out[0], { radius: 2 * metre, look: 'hole', lit: true, pole: [...poleOf(n), 0, 0], fit: 12, gas: 'thin', outer: pit.outer, peak: pit.kelvin, even: pit.even || 0, crowd: pit.crowd || 0, spin: pit.spin }); delete out[0].gravity; }
  // Other suns of the same planets (docs/film-planets.md): companions [{id, name, radiusSun, massSun, kelvin, au, e, phase, apsis, tilt: degrees off the plane of the planets, days,
  // host: id of the star it goes round instead of the first}]. Both the first star and the planets then go round the point between the first two; `around: 'main'` of the star, or `far` of a
  // companion, leaves the first in the middle with its planets.
  const mates = q.star.companions || []; let round = false;
  mates.forEach((m, i) => {
    const host = m.host ? mates.findIndex(o => o.id === m.host) : -1, all = q.star.massSun + mates.slice(0, i + 1).reduce((s, o) => s + o.massSun, 0), mass = host >= 0 ? mates[host].massSun + m.massSun : m.far || q.star.around === 'main' ? all : q.star.massSun + m.massSun;
    const days = m.days || 365.25 * Math.sqrt(m.au ** 3 / mass), v = bodyOf(m.au * AU, m.e || 0, m.phase != null ? since(m.phase, days) : drawn(m.id + ' phase') * 2 * Math.PI, 2 * Math.PI / days, m.apsis ?? drawn(m.id + ' apsis') * 2 * Math.PI), t = (m.tilt || 0) * RAD, tip = u => [u[0], u[1] * Math.cos(t) - u[2] * Math.sin(t), u[1] * Math.sin(t) + u[2] * Math.cos(t)];
    v.p = tip(v.p); v.q = tip(v.q);
    out.push({ id: m.id, parent: host >= 0 ? host + 1 : 0, radius: m.radiusSun * 695700e3, look: 'star', flat: 0, gain: 1, pole: [...poleOf(n), 0, 9], color: [1, 1, 1], ...v, kelvin: m.kelvin, gravity: 274 * m.massSun / m.radiusSun ** 2, light: shine(m.kelvin), more: true });
    // The first one answers it from the other side of the point between them, as much nearer to it as it is heavier.
    if (host < 0 && !m.far && q.star.around !== 'main' && !round) { round = true; Object.assign(out[0], v, { a: v.a * m.massSun / mass, p: v.p.map(x => -x), q: v.q.map(x => -x), paired: true }); }
  });
  const aslant = pit && pit.leans ? v => { const t = pit.leans * RAD; return [v[0], v[1] * Math.cos(t) - v[2] * Math.sin(t), v[1] * Math.sin(t) + v[2] * Math.cos(t)]; } : null;
  // A body with a ground is as large as its map: three kilometres between the two put the whole land of Yavin 4 over its sea.
  for (const p of q.planets) {
    const g = infos[p.id], a = drawn(p.id + ' apsis') * 2 * Math.PI, days = 360 / p.days, b = { id: p.id, parent: 0, radius: g ? g.radiusKm * 1000 : p.radiusEarth * 6371e3, look: g ? 'globe' : 'point', flat: 0, gain: 1, color: g ? [1, .95, .9].map(c => c * (p.bright || .2)) : p.radiusEarth > 1.64 ? [.34, .36, .38] : [.2, .16, .13],
      ...bodyOf(p.au * AU, p.e, p.phase != null ? since(p.phase, p.days) : drawn(p.id + ' phase') * 2 * Math.PI, 2 * Math.PI / p.days, p.apsis ?? a), info: g, assumed: ['phase', 'tiltDeg', 'dayHours', 'radiusEarth'].filter(k => p[k] == null || (p.estimated || []).includes(k)) };       // in the plane of the star's equator
    if (round) b.round = true; if (q.cinema) b.cinema = true; if (aslant) { b.p = aslant(b.p); b.q = aslant(b.q); } if (p.lean) { b.p = steep(b.p, p.lean, p.node || 0); b.q = steep(b.q, p.lean, p.node || 0); } if (p.surge) b.surge = p.surge; if (p.vortex) b.vortex = p.vortex; if (p.clock && pit) b.clock = { orbit: p.clock, spin: pit.spin }; if (p.tides) b.tides = true; if (p.camp) b.camp = p.camp; if (p.station) b.station = p.station; if (p.halls) b.halls = p.halls; if (p.cistern) b.cistern = p.cistern; if (p.sandworm) b.sandworm = p.sandworm; if (p.ridger) b.ridger = p.ridger; if (p.skytown) b.skytown = p.skytown; if (p.pillar) b.pillar = p.pillar; if (p.spires) b.spires = p.spires; if (p.sites) b.sites = p.sites; if (p.dawn) b.dawn = p.dawn; if (p.refuge) b.refuge = p.refuge; if (p.spaceport) b.spaceport = p.spaceport;
    if (g && g.basin) b.basin = g.basin;
    if (Array.isArray(p.color)) b.color = p.color; else if (p.color && !p.bright) b.color = linear(p.color); if (p.rings) { b.rings = [p.rings.inner * b.radius, p.rings.outer * b.radius]; b.ringPicture = p.rings.picture || rubble(p.rings.seed || 1, p.rings.depth || 2, p.rings.bright, p.rings.tint); }
    if (p.dayHours === 0 || p.dayHours == null && (g ? g.locked : !p.gas || p.gas.locked)) Object.assign(b, { pole: [...poleOf(n), 0, 0], faces: true });
    else b.pole = [...poleOf(lean(n, lean(to, aside, (p.season ?? drawn(p.id + ' season')) * 2 * Math.PI), (p.tiltDeg ?? (g && g.tiltDeg || 0)) * RAD)), 0, 360 / ((p.dayHours || (g ? g.dayHours || 24 : p.gas && p.gas.hours || 10)) / 24) + days];
    // A planet without a ground: its clouds, colours and map are worked out from its numbers by gas.js; until that is here it is a plain ball.
    if (p.gas && window.GenesisGas) {
      const { dayHours, map, ...look } = GenesisGas.of(p, q.star); Object.assign(b, look, { look: 'giant', sunlight: p.gas.fluxEarth, map: map && { width: map.width, height: map.height, data: map.rgba } });
      if (p.tint && b.map) { const from = b.map.data, to = b.map.data = new Uint8ClampedArray(from.length); for (let i = 0; i < from.length; i += 4) { const v = .3 * from[i] + .6 * from[i + 1] + .1 * from[i + 2]; for (let k = 0; k < 3; k++) to[i + k] = v * p.tint[k]; to[i + 3] = from[i + 3]; } }      // the colour a film gave it
      if (dayHours && !p.gas.locked && p.dayHours == null) b.pole[3] = 360 / (dayHours / 24) + days;
    }
    const host = out.push(b) - 1; b.sign = [b.look, p.gas && JSON.stringify(p.gas), g && (p.key || g.seed), g && p.radiusEarth, b.rings && p.rings.key].join();
    for (const m of p.moons || []) {
      const i = infos[m.id], by = m.round ? out.findIndex(c => c.id === m.round) : host, w = drawn(m.id + ' apsis') * 2 * Math.PI, c = { id: m.id, parent: by < 0 ? host : by, radius: (i || m).radiusKm * 1e3, look: i ? 'globe' : 'point', flat: 0, gain: 1, color: i && m.bright ? [1, .95, .9].map(c => c * m.bright) : Array.isArray(m.color) ? m.color : m.color ? linear(m.color) : [.13, .125, .12], ...bodyOf(m.km * 1e3, m.e || 0, m.phase != null ? since(m.phase, m.days) : drawn(m.id + ' phase') * 2 * Math.PI, 2 * Math.PI / m.days, m.apsis ?? w), pole: [b.pole[0], b.pole[1], 0, 0], faces: true, info: i }; if (m.station) Object.assign(c, { look: 'station', faces: false, pole: [b.pole[0], b.pole[1], m.turn || 0, days] });      // it keeps one side to the star
      if (m.ship) Object.assign(c, { look: 'ship', fit: 1.15 });      // round: goes round another moon, its bow to it
      if (m.lean) { c.p = steep(c.p, m.lean, m.node || 0); c.q = steep(c.q, m.lean, m.node || 0); }
      if (m.vortex) c.vortex = m.vortex;
      if (m.camp) c.camp = m.camp;
      if (i && p.gas) c.shone = true;      // the giant's light at night (World.cpp nightLight)
      c.sign = [c.look, i && (m.key || i.seed), i && m.radiusKm].join(); out.push(c);
    }
  }
  return out;
}
// Dust over Mars in a clear season: optical depth .45 (Lemmon et al. 2015, Icarus 251, 96: .3 to 1 away from storms), as well mixed as the gas: it
// thins e times in 11.5 km (Hoekzema et al. 2010, EPSL 294, 534: 11.5 to 14 km in Valles Marineris). That is .039 a kilometre at the ground; Curiosity
// measures .03 to .11 along the floor of Gale (Smith et al. 2019, GRL 46). A lower layer of the same dust would hide a far slope too soon.
// Its colour is the share of light a grain gives back at 680, 550 and 440 nm, .96 .83 .69 (Schneegans 2024, CGF 43), over .95 of the air's formula.
// Without the dust shadows there are black. From space it stays as it was: the map was taken through this dust already.
const DUST = { miePermille: 8890, mieHeightM: 11500, mieTint: [1010, 873, 726], dust: 1 };
// Plants made on the spot from the numbers of a planet (planet/Herbs.h): of planets whose animals are, and of any that asks for it (plants.generated in its
// numbers). Never of a real planet or of the Earth. Their models are called gen:NAME:plant:NUMBER; `herbals` has the numbers under that NAME, which changes with them.
const herbals = new Map(), hash_ = s => { let h = 2166136261; for (let i = 0; i < s.length; i++) h = Math.imul(h ^ s.charCodeAt(i), 16777619); return (h >>> 0).toString(36); };
// The woods of the living planets wait for a measurement on a real card, as in planet/Herbs.h (waits).
const woodless = n => n && n.plants && n.plants.glade ? { ...n, plants: { ...n.plants, canopy: null, generated: false } } : n;
const flowering = (p, n) => !n || !n.make || !n.plants || !n.plants.canopy || n.plants.generated !== undefined || !p.animals || n.stage !== 'animals' ? n : { ...n, plants: { ...n.plants, generated: true } };
const herbal = (b, g) => { const p = g.plants; if (!p || !(p.generated || p.undergrowth) || !p.canopy || p.canopy.agoMa || !g.make || b.id === 'earth') return; const own = JSON.stringify(g), name = b.id + '~' + hash_(own); herbals.set(name, own); b.canopy = { ...p.canopy, own, name }; };
const known = (b, g) => { b.photo = !!g.photo; b.mapped = g.color === 'measured'; b.sea = g.sea === 'water'; if (g.shallowM) b.shallow = g.shallowM; if (g.stormVeil) b.veil = g.stormVeil; b.gravity = (g.gravityG || 1) * 9.80665; b.pressure = g.pressurePa; if (g.star && g.star.fluxEarth) b.flux = g.star.fluxEarth; b.day = g.dayHours; b.locked = !!g.locked; b.middleC = g.surfaceC; if (g.warmC) { b.coldC = g.warmC[0]; b.hotC = g.warmC[1]; } if (g.make && g.make.env) b.bands = g.make.env; b.rain = g.rainMm; if (g.precipitation !== undefined) b.precipitation = g.precipitation; b.canopy = g.plants && g.plants.canopy || undefined; if (b.canopy && g.vale) b.canopy = { ...b.canopy, vale: g.vale }; herbal(b, g); b.mat = !!(g.plants && g.plants.ground && g.plants.ground.habit === 'mat'); if (g.air) b.air = { ...g.air, ozone: g.stage === 'animals', hotC: g.surfaceC }; if (g.clouds) b.clouds = g.clouds; else if (g.pressurePa > 100 && g.shares && g.shares.cloud > .02) { const k = (g.air && g.air.rayleighHeightM || 8000) / 8000; b.clouds = { baseM: 1000 * k, topM: 12000 * k, windMS: 10, cells: g.locked ? 0 : 3, ...(b.id === 'venus' ? { windMS: -100, cells: 0 } : {}) }; }      // maps made before the clouds had a thickness; the sky of Venus goes west as a whole, measured by its probes
  if (/\bmelt\b/.test(g.vistas || '')) b.melt = true, b.meltSea = g.meltSea ?? 2;      // rivers and seas of molten rock (Melts.h)
  if (g.glow) b.glow = g.glow;      // what lives there gives light at night (docs/film-planets.md)
  if (g.isles) b.isles = g.isles;      // rocks that float over a valley (Isles.h)
  if (b.tides) { b.sea = false; delete b.air; delete b.clouds; }      // the layer of the living ocean draws its haze and its water itself (OrtheaLayer.h)
  if (g.grottos && g.grottos.length) b.grottos = g.grottos.map(q => ({ ...q, kind: GROTTOS.indexOf(q.kind) }));      // places under its ground (Grotto.h)
  if (g.ground) b.soil = g.ground.soil; if (g.ground && (b.sandworm || b.ridger || b.spires)) b.sand = g.ground.sand;
  if (b.id === 'mars' && b.air) Object.assign(b.air, { mieFarPermille: b.air.miePermille * b.air.mieHeightM / DUST.mieHeightM }, DUST); };

const SKIES = [null, 'clear', 'cloudy', 'fall', 'storm', 'fog', 'dust', 'hurricane', 'tornado', 'broken'];       // planet::Wish
// What the layers of the module need besides the maps: name of the layer, file beside this script. Loaded once the picture stands.
const LAYER_FILES = { traces: 'traces.txt', grass: 'plants/grass.bin', star: 'sun/spots.bin', giants: 'giants.json' };

// The engine asks the driver "any error?", "is this target complete?" and "what was set here?" dozens of times a frame. In a page each
// question waits until the other process has done all that was sent to it: nine tenths of the time of a frame. Once the scene stands
// the answers are known, or kept here. mount(canvas, {check: true}) leaves the questions as they are.
function quiet(gl) {
  if (!gl || gl.quiet) return; gl.quiet = true;
  const kept = {}; for (const k of [gl.UNPACK_ROW_LENGTH, gl.UNPACK_IMAGE_HEIGHT, gl.UNPACK_SKIP_PIXELS, gl.UNPACK_SKIP_ROWS, gl.UNPACK_SKIP_IMAGES, gl.UNPACK_ALIGNMENT, gl.PACK_ALIGNMENT, gl.PACK_ROW_LENGTH]) kept[k] = gl.getParameter(k);
  for (const k of [gl.MAX_COLOR_ATTACHMENTS, gl.MAX_DRAW_BUFFERS, gl.MAX_SAMPLES, gl.MAX_TEXTURE_SIZE, gl.MAX_TEXTURE_IMAGE_UNITS]) kept[k] = gl.getParameter(k);
  const store = gl.pixelStorei, ask = gl.getParameter;
  gl.pixelStorei = (k, v) => { if (k in kept) { if (kept[k] === v) return; kept[k] = v; } store.call(gl, k, v); };
  gl.getParameter = k => k in kept ? kept[k] : ask.call(gl, k);
  let lost = gl.isContextLost(); gl.canvas.addEventListener('webglcontextlost', () => { lost = true; }); gl.canvas.addEventListener('webglcontextrestored', () => { lost = false; });
  gl.getError = () => lost ? gl.CONTEXT_LOST_WEBGL : 0; gl.checkFramebufferStatus = () => lost ? gl.FRAMEBUFFER_UNSUPPORTED : gl.FRAMEBUFFER_COMPLETE;
  thrift(gl);
  if (/^Apple/.test(navigator.vendor) && !navigator.maxTouchPoints && /[?&]fence=0/.test(location.search)) unfenced(gl, () => lost);
}

// For measuring only, `?fence=0`. Safari 27.3 on a Mac answers fenceSync() and every question about a fence when the card has done all it was given, and
// the page stands meanwhile. Here a fence is taken for passed two pictures later. The standing goes away, yet on the Mac (Dec 24 2026, savanna) the
// pictures came no more often and the hand was answered no sooner, 88 ms against 76: they queue before the card instead. So the true fences stay.
function unfenced(gl, lost) {
  let calls = 0, last = null; const now = () => { const t = document.timeline.currentTime; if (t !== last) { last = t; calls++; } return calls; };
  const past = (s, n) => s && now() - s.made >= n; gl.fenceSync = () => lost() ? null : { made: now() }; gl.deleteSync = () => {}; gl.isSync = s => !!s && 'made' in s;
  gl.clientWaitSync = (s, how, time) => lost() ? gl.WAIT_FAILED : past(s, 2) ? gl.ALREADY_SIGNALED : time > 0 ? gl.CONDITION_SATISFIED : gl.TIMEOUT_EXPIRED;
  gl.getSyncParameter = (s, k) => k === gl.SYNC_STATUS ? past(s, 6) ? gl.SIGNALED : gl.UNSIGNALED : k === gl.OBJECT_TYPE ? gl.SYNC_FENCE : k === gl.SYNC_CONDITION ? gl.SYNC_GPU_COMMANDS_COMPLETE : 0;
}

// By halves, the bytes as they are. Runs in the page and in the worker for pictures.
function smaller(p, most) {
  let { data, width, height } = p;
  for (; width > most && !(width & 1) && !(height & 1); width /= 2, height /= 2) {
    const w = width / 2, h = height / 2, o = new Uint8Array(w * h * 4), row = width * 4;
    for (let y = 0, k = 0; y < h; y++) for (let x = 0, a = y * 2 * row; x < w; x++, a += 8) for (let c = 0; c < 4; c++, k++) o[k] = (data[a + c] + data[a + 4 + c] + data[a + row + c] + data[a + row + 4 + c] + 2) >> 2;
    data = o;
  }
  return { data, width, height };
}
// Reads a file in a worker, to the byte: a canvas for what has no alpha (soft), a card of its own for what may have, as pixels() and opened() of the page do it.
function reads_(smaller) {
  let g = null;
  // A WebP without alpha says in its first bytes how large it is. One that is wanted smaller by a whole number comes smaller out of the browser: 4096 x 4096 whole, with its
  // copy on the card and the one read back, took a phone 300 MB for a moment.
  const less = async (blob, most) => {
    if (blob.size < 30) return {}; const v = new DataView(await blob.slice(0, 30).arrayBuffer()), w = v.getUint16(26, true) & 16383, h = v.getUint16(28, true) & 16383, k = w / most;
    return v.getUint32(8) === 0x57454250 && v.getUint32(12) === 0x56503820 && k > 1 && k % 1 === 0 && h % k === 0 ? { resizeWidth: most, resizeHeight: h / k, resizeQuality: 'high' } : {};
  };
  return async (blob, most, soft) => {
    const im = await createImageBitmap(blob, { premultiplyAlpha: 'none', colorSpaceConversion: 'none', ...await less(blob, most) });
    try {
      const flat = k => { const c = new OffscreenCanvas(im.width * k, im.height * k), q = c.getContext('2d', { willReadFrequently: true }); q.drawImage(im, 0, 0, c.width, c.height); const p = q.getImageData(0, 0, c.width, c.height), out = { data: p.data, width: c.width, height: c.height }; c.width = c.height = 1; return out; };
      if (soft) return flat(Math.min(1, most / im.width));
      if (!g || g.isContextLost()) g = new OffscreenCanvas(1, 1).getContext('webgl2'); if (!g) throw new Error('no WebGL2 beside the page');
      if (Math.max(im.width, im.height) > g.getParameter(g.MAX_TEXTURE_SIZE)) return smaller(flat(1), most);      // past.webp is 16128 high, many cards stop at 8192
      const width = im.width, height = im.height, data = new Uint8Array(width * height * 4), from = g.createTexture(), to = g.createFramebuffer();
      g.bindTexture(g.TEXTURE_2D, from); g.texImage2D(g.TEXTURE_2D, 0, g.RGBA, g.RGBA, g.UNSIGNED_BYTE, im); g.bindFramebuffer(g.FRAMEBUFFER, to); g.framebufferTexture2D(g.FRAMEBUFFER, g.COLOR_ATTACHMENT0, g.TEXTURE_2D, from, 0);
      g.readPixels(0, 0, width, height, g.RGBA, g.UNSIGNED_BYTE, data); g.deleteFramebuffer(to); g.deleteTexture(from); if (g.isContextLost()) throw new Error('the context for pictures is lost');
      return smaller({ data, width, height }, most);
    } finally { im.close(); }
  };
}
// The worker for pictures, as text: a file in, its bytes out. One at a time, so that few are held.
function opens_(read) {
  let line = Promise.resolve();
  const open = async ({ n, blob, most, soft }) => { try { const p = await read(blob, most, soft); postMessage({ n, data: p.data, width: p.width, height: p.height }, [p.data.buffer]); } catch (e) { postMessage({ n, why: String(e && e.message || e) }); } };
  onmessage = e => { line = line.then(() => open(e.data)); };
}
// The worker that packs large pictures for the card (Bc7.h through ground.wasm), as text: a file or pixels in, the levels out. The Milky Way held the page for 1.2 s, a photo of
// the Earth for a tenth and more with every square. The pixels go back only to who asks for them (keep), so the heap of the page, which never gets smaller, does not hold them.
function presses_(read, cutter, squares) {
  const S = 512; let etc = 0, line = null;
  const work = async (g, m) => {
    let p = 0, room = 0; const add = (w, h, x, y, a, b, data) => { if (!p) { p = g._world_press(w, h, etc); room = g._malloc(S * S * 4); m.width = w; m.height = h; } if (typeof data === 'function') data(room); else g.HEAPU8.set(data, room); g._world_press_add(p, x, y, a, b, room); };
    try {
      if (m.photo) await squares(cutter, new OffscreenCanvas(1, 1), m.blob, m.most, add);
      else {
        const { data, width, height } = m.blob ? await read(m.blob, m.most, m.soft) : m; if (m.keep) m.whole = data; if (width < 1024 && !(m.tall && width % 4 === 0)) return postMessage({ n: m.n, width, height, data }, [data.buffer]);      // a small one goes to the card as it is, unless it is a strip of many (tall)
        for (let y = 0; y < height; y += S) for (let x = 0; x < width; x += S) { const a = Math.min(S, width - x), b = Math.min(S, height - y); add(width, height, x, y, a, b, room => { for (let j = 0; j < b; j++) { const at = ((y + j) * width + x) * 4; g.HEAPU8.set(data.subarray(at, at + a * 4), room + j * a * 4); } }); } if (!m.whole && data.buffer.transfer) data.buffer.transfer(0);
      }
      const at = g._world_press_all(p), packed = g.HEAPU8.slice(at, at + g._world_press_size(p)), out = { n: m.n, width: m.width, height: m.height, packed }, all = [packed.buffer]; if (m.whole) { out.data = m.whole; all.push(m.whole.buffer); } postMessage(out, all);
    } catch (e) { postMessage({ n: m.n, why: String(e && e.message || e) }); } finally { if (p) { g._free(room); g._world_press_end(p); } }
  };
  onmessage = ({ data: m }) => {      // first the module, compiled by the page, and what the card wants; then pictures, one at a time
    if (line) { line = line.then(g => work(g, m).then(() => g)); return; }
    etc = m.etc; importScripts(m.at + 'ground.js' + m.pair); line = GenesisGround({ locateFile: f => m.at + f + m.pair, ...(m.wasm ? { instantiateWasm: (info, done) => { WebAssembly.instantiate(m.wasm, info).then(i => done(i, m.wasm)); return {}; } } : {}) }); line.catch(e => { setTimeout(() => { throw e; }); });      // the page hears it as an error of the worker
  };
}
// A tall JPEG opened a strip at a time. Decoded whole, a map of 8192 x 4096 takes 134 MB of a page and as much again while it is drawn; a phone has
// not got them. strips() of site.py puts a restart mark after every so many rows: each strip between two marks, with the head of the file before it and
// its own height written there, is a JPEG of its own. {wide, tall, high: rows of a strip, count}, called with a number it gives the strip. null: no marks.
async function cuts_(blob) {
  const b = new Uint8Array(await blob.arrayBuffer()), two = i => b[i] << 8 | b[i + 1]; let at = 2, every = 0, size = 0, wide = 0, tall = 0, mw = 8, mh = 8; if (two(0) !== 0xffd8) return null;
  for (; at < b.length && b[at + 1] !== 0xda; at += 2 + two(at + 2)) { const m = b[at + 1]; if (b[at] !== 0xff || m === 0xc2) return null; if (m === 0xdd) every = two(at + 4);
    if (m === 0xc0 || m === 0xc1) { size = at + 5; tall = two(size); wide = two(size + 2); for (let i = 0, p = at + 11; i < b[at + 9]; i++) { mw = Math.max(mw, 8 * (b[p + 3 * i] >> 4)); mh = Math.max(mh, 8 * (b[p + 3 * i] & 15)); } } }
  const row = Math.ceil(wide / mw); if (!every || !size || every % row) return null; const from = at + 2 + two(at + 2), high = every / row * mh, cuts = [from], head = b.slice(0, from);
  for (let i = b.indexOf(0xff, from); i >= 0 && i < b.length - 1; i = b.indexOf(0xff, i + 1)) if (b[i + 1] >= 0xd0 && b[i + 1] <= 0xd7) cuts.push(i + 2); else if (b[i + 1] === 0xd9) { cuts.push(i + 2); break; }
  const count = Math.ceil(tall / high); if (cuts.length !== count + 1) return null;
  return Object.assign(i => { const own = head.slice(), rows = Math.min(high, tall - i * high); own[size] = rows >> 8; own[size + 1] = rows & 255; return createImageBitmap(new Blob([own, blob.slice(cuts[i], cuts[i + 1] - 2), new Uint8Array([0xff, 0xd9])], { type: 'image/jpeg' }), { colorSpaceConversion: 'none' }); }, { wide, tall, high, count });
}
// A large picture twice as wide as high in squares, for a canvas of all of it is more than a phone allows. give(w, h, x, y, wide, high, bytes); what it returns is waited for.
// The bytes of a square are given back at once (transfer(0)): left to the browser, those of a whole picture lay there together, 60 MB on the way down to a place.
async function squares_(cutter, c, blob, most, give) {
  const cut = await cutter(blob), whole = cut ? null : await createImageBitmap(blob, { colorSpaceConversion: 'none' }), wide = cut ? cut.wide : whole.width, w = Math.min(wide, most), h = w / 2, k = wide / w, S = Math.min(512, h); c.width = c.height = S; const g = c.getContext('2d', { willReadFrequently: true });
  for (let n = 0, top = 0; top < h; n++) {
    const im = whole || await cut(n), tall = im.height / k;
    for (let y = 0; y < tall; y += S) for (let x = 0; x < w; x += S) { const H = Math.min(S, tall - y); g.drawImage(im, x * k, y * k, S * k, H * k, 0, 0, S, H); const b = g.getImageData(0, 0, S, H).data, rest = give(w, h, x, top + y, S, H, b); if (rest) await rest; if (b.buffer.transfer) b.buffer.transfer(0); }
    im.close(); top += tall;
  }
  c.width = c.height = 1;
}

// An iPad with a keyboard or a mouse says that it is a Mac with a fine pointer. It has the memory of a phone all the same: a page that takes more is ended.
const APPLE = /iPhone|iPad/.test(navigator.userAgent) || /Mac/.test(navigator.platform) && navigator.maxTouchPoints > 1, TOUCH = matchMedia('(pointer: coarse)').matches || APPLE;
// The last page ended before its picture had stood for half a minute, or lost its video memory: this one asks for less. On a computer only the card
// taken away counts (Direct3D 11 gives up a drawing that lasts too long): the page opens anew at the same place, with the light settings of a phone.
const SPARE = (() => {
  const key = 'genesis:start'; let died = false, lost = false; try { died = !!sessionStorage.getItem(key); lost = Date.now() - (+sessionStorage.getItem('genesis:lost') || 0) < 6e5; } catch (e) { return false; }
  window.addEventListener('pagehide', () => { try { sessionStorage.removeItem(key); } catch (e) {} }); return lost || died && TOUCH;
})();
const starts = on => { try { on ? sessionStorage.setItem('genesis:start', 1) : sessionStorage.removeItem('genesis:start'); } catch (e) {} };

// The engine's sea is written for the card of a computer. On a phone whole numbers are multiplied slowly and a texel fetched is as dear as a texture
// read, and one point of its surface asks for fifty hashes and a hundred and fifty texels. Here some of its functions are changed for plainer ones of the same meaning, by name.
// which: n the gusts and the surf from hashes of fractions, b the bed from fewer texels, s the shore from one, c no net of light on the bed.
const SLIM = {
  n: { 'float seaNoise(': `float seaNoise(vec2 q,int i,float wx,float wy,float t,uint s){ vec3 p=vec3(wAt[i].xy+q/vec2(wx,wy),t), f=floor(p), u=p-f; u*=u*(3.-2.*u); f=mod(f+vec3(vec2(wCell[i].xy&1023),float(s&127u)),289.);
  vec4 x=vec4(f.x,f.x+1.,f.x,f.x+1.); x=mod((x*34.+1.)*x,289.)+vec4(f.yy,f.yy+1.); x=mod((x*34.+1.)*x,289.)+f.z; vec4 y=x+1.; x=mod((x*34.+1.)*x,289.); y=mod((y*34.+1.)*y,289.);
  x=mix(fract(x*.0243902439),fract(y*.0243902439),u.z); x.xy=mix(x.xy,x.zw,u.y); return mix(x.x,x.y,u.x)*1.5-.75; }` },
  b: { 'vec3 bedSoft(': 'vec3 bedSoft(vec2 q,float level){ int l=min(int(floor(level+.17)),5); float c=2.*exp2(float(2*l)); vec2 u=q/c+uBed[l].xy, f=floor(u); ivec2 i=ivec2(f)+ivec2(uBed[l].zw)+128, o=ivec2(l*128,0); u-=f; float a=texelFetch(tex2,(i&127)+o,0).r, b=texelFetch(tex2,((i+ivec2(1,0))&127)+o,0).r, d=texelFetch(tex2,((i+ivec2(0,1))&127)+o,0).r, e=texelFetch(tex2,((i+ivec2(1,1))&127)+o,0).r; return vec3(mix(mix(a,b,u.x),mix(d,e,u.x),u.y),mix(b-a,e-d,u.y)/c,mix(d-a,e-b,u.x)/c); }',
    'float bedAt(': 'float bedAt(vec2 q,float level){ return bedLevel(q,int(floor(level+.17))); }' },
  s: { 'float shoreAt(': 'float shoreAt(vec2 uv){ float h=textureLod(tex6,uv,0.).a; return h>5e4?-61.:clamp(h,-60.,60.); }' },
  // w: slopes of the five sheets, their mean only where it is needed, foam from two of them; one gust. o: the way of the sea from one level of the bed. f: the far shore from one texel.
  w: { 'vec4 seaSlope(': 'vec4 seaSlope(vec2 q,float d,float pix,float open,out float foam){ vec2 s=vec2(0.), v=vec2(wState.y); foam=0.; float g=seaGust(q,pix), a, m; vec2 u; vec4 t;' + [0, 1, 2, 3, 4].map(i => `
    a=seaShoal(${i},d,open)${i > 2 ? '*g' : ''}; u=seaUv(q,${i}); t=texture(SEA_SLOPE,vec3(u,${i}.)); m=smoothstep(24.,64.,pix*wTurn[${i}].z); if(m>0.) t=mix(t,vec4(0.,0.,textureLod(SEA_SLOPE,vec3(.5,.5,${i}.),16.).zw),m); s+=t.xy*a; v+=max(t.zw-t.xy*t.xy,0.)*a*a;${i === 1 || i === 2 ? ` foam+=texture(SEA_MOVE,vec3(u,${i}.)).w*a*a*g*1.5;` : ''}`).join('') + ' return vec4(s*wState.x,v*wState.x+2e-5); }',
    'float seaGust(': 'float seaGust(vec2 q,float pix){ float b=smoothstep(130.,40.,pix); return b>0.?clamp(1.+.5*b*seaNoise(q,1,560.,330.,wEast.w*.010,402u),.5,1.5):1.; }' },
  o: { 'vec2 seaOpen(': 'vec2 seaOpen(vec2 q,float level,vec2 rise){ vec4 o=openLevel(q,min(int(floor(level+.17)),5)); return vec2(o.y,smoothstep(.35,.8,o.y)*smoothstep(-.7,.5,-dot(rise,o.zw)/(length(rise)+.004))); }' },
  f: { 'vec4 sheetFar(': 'vec4 sheetFar(vec2 uv,vec3 d,float dist,out float shore){ ivec2 z=textureSize(tex6,0); vec4 s=texelFetch(tex6,clamp(ivec2(uv*vec2(z)),ivec2(0),z-1),0); bool on=farPoint(uv,s.a,d,dist); shore=on?clamp(s.a,-60.,60.):-61.; return on?s:vec4(0.,0.,0.,6e4); }' },
  c: { 'float seaCaustic(': 'float seaCaustic(vec2 q,float dw,float foot){ return 1.; }' },
};
// p: the surface as a phone draws it. What changes from wave to wave and not from pixel to pixel (the bed under it, the open sea) is asked for at the points
// of the mesh, thirty times fewer than pixels; the bent ray to the bed, the slopes, the mirror of the sky and the surf stay as they are in the engine's
// kSurface. Left out: the walls of ice seen through the water by a walk along the ray, the light of caustics, the third texture of the foam.
const PLAIN = {
  vertex: ['void main(){ int r=gl_VertexID/33', 'out vec4 vBed; out vec2 vOpen;\nvoid main(){ vBed=vec4(4e3,4e3,0.,0.); vOpen=vec2(1.); int r=gl_VertexID/33', 'm=seaMove(q,d,dc,space,open', 'vBed=vec4(d,b4,rise); vOpen=open; m=seaMove(q,d,dc,space,open', 'dc=20.;', 'dc=20., b4=4e3;', 'dc=-b.x;', 'dc=-b.x; b4=dc;'],
  below: `vec3 fromBelow(vec3 up,vec3 V,vec3 M,float dist,float rough){ vec3 d=-V, E0=daylight(uA.w,dot(up,uSun.xyz)), r=refract(d,-M,1.333), m=reflect(d,M); m-=up*max(dot(m,up)+.02,0.); vec3 l=waterGlow(normalize(m),1e3,0.,up,E0)*1.15;
  if(dot(r,r)>.5){ float ci=max(dot(d,M),0.), ct=dot(r,M), a=(1.333*ci-ct)/(1.333*ci+ct), b=(1.333*ct-ci)/(1.333*ct+ci), F=clamp(.5*(a*a+b*b),0.,1.), cs=max(dot(r,uSun.xyz),0.); l=mix((skyAt(r,up,1.)+airSun(uA.w,dot(up,uSun.xyz))*.3183*(pow(cs,60.)*4.+pow(cs,8.)*.3))*1.07,l,F); }
  return l*exp(-uLost.rgb*dist)+waterGlow(d,dist,uKd.w,up,E0); }`,
  main: `in vec4 vBed; in vec2 vOpen;
void main(){ vec3 vP=vPos, V=-normalize(vPos), up=normalize(uUp.xyz*(uUp.w+uA.w)+vStill), L; float dist=length(vPos), pix=dist*uB.w, mu=dot(up,uSun.xyz), r=uA.w, nu=max(dot(up,V),.002); vec2 uv=gl_FragCoord.xy/uSize.xy, q=seaQ(vStill);
  float shore=-60., cov=1.; vec4 sheet=vec4(0.,0.,0.,-4e3); bool none=true;
  if(uMore.x>0.){ if(dist>2600.) sheet=sheetFar(uv,-V,dist,shore); else { sheet=sheetAt(uv); shore=shoreAt(uv); } none=sheet.a>5e4; if(none) sheet=vec4(0.,0.,0.,-4e3); }
  if(uLost.w<.5&&uMore.x>0.&&dist>500.){ float w=clamp(fwidth(shore)*.6,.02,dist>3e4?8.:30.); cov=mix(1.,smoothstep(w,-w,shore),smoothstep(500.,2600.,dist)); if(cov<=0.) discard; }
  float far=max(max(smoothstep(4e3,8e3,dist),1.-uMore.z),none?0.:smoothstep(.12,.35,dot(up,V))*smoothstep(80.,300.,dist)), dep=mix(vBed.x,-sheet.a,far), dc=mix(vBed.y,-sheet.a,far); vec2 open=mix(vOpen,vec2(1.),smoothstep(1e4,2e4,dist));
  float sand=0.; vec4 run=vec4(0.); if(uLost.w<.5&&uMore.x>0.&&uMore.z>0.&&!none&&vSand>0.&&shore>-.17){ float t=groundFar(uv,-V); vec2 g=seaQ(-V*t), slip; vec4 w=seaSwash(g,mix(shore,min(-vBed.x,2.),.8),vBed.zw,open.y,t*uB.w,slip); sand=smoothstep(-.17,.03,shore)*smoothstep(0.,.3,vSand);       // the last way of a wave, up the sand and back
    if(sand>0.) run=beach(g-slip,vBed.zw,w,t*uB.w,V,up,mu,dist); run*=smoothstep(8.5,5.,dist*dist*uB.w/max(uUp.w,.3)); if(sand>=1.){ if(run.a<=.002) discard; o=run; return; } }
  float ice=uMore.y>0.?textureLod(tex7,uv,0.).r:0., still=1.-smoothstep(0.,.35,ice), foam=0.; vec4 sl=seaSlope(q,max(dep,60.*smoothstep(20.,200.,pix)+.02),pix,open.x,foam), sf=vec4(0.);
  if(dc<14.&&dep<8.&&pix<6.){ sf=seaSurf(q,dc,dep)*open.y; float face=.12*8.98*sqrt(wNorth.w*max(dc,.02))*max(nu,.05)/pix, wide=smoothstep(1.5,4.,face);       // a front thinner than two pixels would be a dashed line
    sl.xy-=clamp(vBed.zw*sf.w,-.7,.7)*smoothstep(3.,.6,pix)*(1.-far)*wide; foam+=mix(.10*sf.z,sf.y,wide)*smoothstep(6.,1.5,pix)*(sheet.a<-3e3?1.:smoothstep(3.,1.5,-sheet.a/(max(dc,0.)+.5))); }
  sl*=still; foam*=still; vec3 M=normalize(up-wEast.xyz*sl.x-wNorth.xyz*sl.y);
  if(uLost.w>.5){ o=vec4(seaOut(fromBelow(up,V,M,dist,0.)),1.); return; }
  float var=sl.z+sl.w+1e-5, sg=sqrt(var*.5), nv=dot(M,V), sh=smoothstep(-.02,.02,mu); vec3 E=airSun(r,mu), skyE=airSky(mu)+seaLamp(vP,up);
  vec3 Vh=V-up*dot(V,up); Vh/=max(length(Vh),1e-4); vec3 W=normalize(M+Vh*(var*.5/(max(nv,0.)+sg*.8+1e-4)+max(.01-nv,0.)*1.1)); nv=clamp(dot(W,V),.004,1.);
  float fr=.02+.98*pow(1.-nv,5.*exp(-2.69*sg))/(1.+22.7*pow(sg,1.5)); vec3 R=reflect(-V,W); R=normalize(R+up*max(0.,.01-dot(R,up))*1.4); vec3 mir=skyAt(R,up,clamp(log2(1.+sg*28.),0.,4.));
  float a2=var+3e-5, ch=max(dot(M,normalize(V+uSun.xyz)),1e-3), c2=ch*ch, D=exp(-(1.-c2)/(c2*a2))/(3.14159*a2*c2*c2), ns=max(dot(M,uSun.xyz),0.), F=.02+.98*pow(1.-max(dot(V,normalize(V+uSun.xyz)),0.),5.);
  vec3 glit=E*min(F*D*step(0.,dot(M,uSun.xyz)+sg*2.)/(4.*max(nu,sg*.75)*max(mu,sg*.75)+.004)*max(ns,sg*.35),24.)*sh, Ed=E*max(mu,0.)*.95+skyE, k=vec3(.34,.055,.022), deepC=vec3(.0028,.0125,.0245)*mix(vec3(1.),vec3(1.5,1.6,.95),smoothstep(120.,8.,dep));
#ifdef SEA_MURK
  float murk=uMore.y>0.?textureLod(tex7,uv,0.).g:0.; k*=exp(vec3(.9,2.5,4.1)*murk); 
#ifdef SEA_MURK_SHEET
  deepC=mix(deepC,murkOf(sheet),murk);
#else
  deepC=mix(deepC,vec3(.108,.107,.072),murk);
#endif
#endif
  float swell=dot(vP-vStill,up), crest=clamp((swell+.25)*1.1,0.,1.6)*wState.x, back=max(dot(-V,normalize(uSun.xyz-up*mu+1e-4)),0.); vec3 thin=vec3(.004,.034,.026)*crest*(back*back*back*1.1+.12)*(1.-.6*nv);
  vec3 body=(deepC+vec3(.02,.075,.07)*clamp(foam,0.,1.)*.45)/3.14159*Ed+thin*(E+skyE)/3.14159, Lw=body; float film=1.;
  if(uMore.y>0.&&dist<6e3&&sheet.a>-3e3&&sheet.a<4.&&textureLod(tex7,uv,0.).a<.5){ float hitAt=clamp(groundFar(uv,-V)-dist,.05,70.), dv=max(swell-max(sheet.a,-80.),0.); Lw=seaBed(sheet.rgb,Ed)*.8*exp(-(k+vec3(0.,.006,.016))*(dv*1.1+hitAt)-.02*hitAt)*smoothstep(60.,8.,hitAt)+body*(1.-exp(-(k*2.+.03)*max(dv,hitAt*.5))); }
  else if(dep<90.||sheet.a>-90.){ float d1=max(dep,0.); vec3 lit=sheet.a<-3e3?vec3(.32,.27,.19)/3.14159*Ed:seaBed(sheet.rgb,Ed); Lw=lit*exp(-k*2.1*d1)+body*(1.-exp(-(k*2.+.03)*d1));
    float nearB=smoothstep(2600.,1200.,dist)*uMore.x; if(nearB>0.){ vec3 Rr=refract(-V,M,.75); float ct=max(-dot(Rr,up),.25); vec3 B=vP+Rr*min(max(d1+swell,0.)/ct,60.); vec3 b=vec3(dot(B,uX.xyz),dot(B,uY.xyz),dot(B,uZ.xyz)); vec2 u1=(b.xy/max(-b.z,1e-3)/uLens.xy+uLens.zw)*.5+.5, in1=min(u1,1.-u1);
      u1=mix(uv,clamp(seaRows(u1),.002,.998),smoothstep(.002,.05,min(in1.x,in1.y))); vec4 s=sheetAt(u1); if(s.a>swell) s=sheet;
      else if(dist<150.){ vec2 z=vec2(textureSize(tex6,0)), k=u1*z-.5, f=fract(k); k=(floor(k)+.5)/z; z=1./z;       // no caustics hide the texels of the bed here
        vec4 b=mix(mix(sheetAt(k),sheetAt(k+vec2(z.x,0.)),f.x),mix(sheetAt(k+vec2(0.,z.y)),sheetAt(k+z),f.x),f.y); if(b.a<swell&&b.a>-3e3) s=b; }
      float dv=max(swell-s.a,0.), way=dv/ct; if(s.a<-3e3) nearB=0.; float dm=max(d1+swell,0.); nearB*=smoothstep(3.,1.6,dv/(dm+.4))*max(smoothstep(.02,.2,dv/(dm+.05)),smoothstep(.6,.2,dm));
      film=mix(1.,smoothstep(0.,.03+pix*.5,dv),nearB); foam+=smoothstep(.10,.015,dv)*sf.z*.55*nearB*(1.-smoothstep(.45,.25,dep)*smoothstep(.01,.05,seaReach(length(vBed.zw),open.y))); Lw=mix(Lw,seaBed(s.rgb,Ed)*mix(1.,.62,smoothstep(0.,.05,dv))*exp(-k*dv*1.1-(k+.02)*way)+body*(1.-exp(-(k*2.+.03)*dv)),nearB); } }
  L=Lw*(1.-fr)+(mir*fr+glit)*mix(.35,1.,film);
  float fo=min(max(foam,0.),mix(.86,1.,smoothstep(.01,.2,pix))); if(fo>.004){ vec2 p=q+wAt[6].xy*12.; float t1=texture(tex4,p/3.+sl.xy*.03).r, t2=texture(tex4,p.yx/12.+.3).r, w=t1*.62+t2*.38, c=smoothstep(.95-fo,1.25-fo*.85,w+.10)*smoothstep(0.,.12,fo); c=mix(c,fo*fo*.8*(.45+t2),smoothstep(.6,3.,pix));
    float thick=mix(.85,.62+.45*w*w+.12*t1,smoothstep(.15,.03,pix)); L=mix(L,vec3(.62,.64,.65)*thick*(E*max(dot(normalize(mix(up,M,1.3)),uSun.xyz)*.72+.28,0.)*sh+skyE)/3.14159,c*.94); }
  L=mix(L,vec3(.62,.68,.72)*Ed/3.14159,ice*smoothstep(.5,4.,pix)); L+=seaLampShine(vP,M,clamp(1./var,12.,400.));
  float sag=r<5e8?(r-length(uUp.xyz*(uUp.w+r)+vStill))/max(dot(up,V),.12)*smoothstep(2e4,1e5,dist):0., t=max(dist-sag,dist*.5); vec3 hL,hT; if(uUp.w<5e3&&t<3e3) { airWalk(aEye.xyz,-V,aTo.xyz,0.,t,1,hL,hT); hL*=aOzone.w; } else airHaze(-V,t,hL,hT); L=L*hT+hL;
  o=mix(vec4(seaOut(L)*cov,cov),run,sand); }
`,
};
function plain(text) {
  if (text.includes('gl_VertexID/33')) { const w = PLAIN.vertex; for (let i = 0; i < w.length; i += 2) if (!text.includes(w[i])) { console.warn('world: the sea of the engine has changed, phones draw it whole: ' + w[i]); plain.off = true; return text; } for (let i = 0; i < w.length; i += 2) text = text.replace(w[i], () => w[i + 1]); return text; }
  const from = text.indexOf('vec3 fromBelow('), at = text.indexOf('void main(){', from); if (from < 0 || at < 0 || plain.off) return text;
  return text.slice(0, from) + PLAIN.below + '\n' + PLAIN.main;
}

function slim(text, which) {
  if (!text.includes('seaSlope(') && !text.includes('seaMove(')) return text;
  for (const k of which) for (const [head, to] of Object.entries(SLIM[k] || {})) {
    const at = text.indexOf(head); if (at < 0) continue; let i = text.indexOf('{', at), depth = 0; if (text.slice(at, i).includes(';')) continue;
    do { depth += text[i] === '{' ? 1 : text[i] === '}' ? -1 : 0; ++i; } while (depth && i < text.length); text = text.slice(0, at) + to + text.slice(i);
  }
  return which.includes('p') ? plain(text) : text;
}

// The engine tells the card the same thing many times over: of four thousand calls in a frame half change nothing, and on a phone each costs as much
// as a small draw. Here what is already so is not said again. A unit of textures is chosen only when something is done to it.
function thrift(gl) {
  const raw = {}, own = (k, f) => { raw[k] = gl[k].bind(gl); gl[k] = f; };
  let wanted = gl.getParameter(gl.ACTIVE_TEXTURE) - gl.TEXTURE0, unit = wanted; const units = Array.from({ length: 32 }, () => new Map()), samplers = new Array(32).fill(undefined);
  own('activeTexture', u => { wanted = u - gl.TEXTURE0; }); const choose = () => { if (unit !== wanted) { raw.activeTexture(gl.TEXTURE0 + wanted); unit = wanted; } };
  own('bindTexture', (t, x) => { const m = units[wanted]; if (!m) { choose(); raw.bindTexture(t, x); return; } if (m.get(t) === x) return; choose(); raw.bindTexture(t, x); m.set(t, x); });
  for (const k of ['texImage2D', 'texImage3D', 'texSubImage2D', 'texSubImage3D', 'texStorage2D', 'texStorage3D', 'compressedTexImage2D', 'compressedTexImage3D', 'compressedTexSubImage2D', 'compressedTexSubImage3D', 'copyTexImage2D', 'copyTexSubImage2D', 'copyTexSubImage3D', 'texParameteri', 'texParameterf', 'getTexParameter', 'generateMipmap'])
    own(k, (...a) => { choose(); return raw[k](...a); });
  // Metal behind ANGLE (every browser of a Mac, an iPhone) writes into a picture only when the card has done all it was given to draw with it: the page and the
  // card take turns instead of working side by side, and bones of animals, stones, tiles of the ground in packs are written while the last frame is still drawn.
  // Bytes that lie in a buffer are copied by the card itself, in its turn, and nobody waits. ?upload=0 and ?upload=1 say it by hand.
  const say = (location.search.match(/[?&]upload=([01])/) || [])[1], staged = say === '1';
  if (staged) { const pile = gl.createBuffer(), parts = { [gl.RGBA]: 4, [gl.RGBA_INTEGER]: 4, [gl.RGB]: 3, [gl.RG]: 2, [gl.RED]: 1 };
    for (const [k, many] of [['texSubImage2D', 6], ['texSubImage3D', 8]]) { const plain = gl[k]; gl[k] = (...a) => {
      const flat = k === 'texSubImage2D', src = a[a.length - 2], from = a[a.length - 1], w = a[flat ? 4 : 5], h = a[flat ? 5 : 6], d = flat ? 1 : a[7], row = gl.getParameter(gl.UNPACK_ROW_LENGTH), n = parts[a[many]];
      if (a.length !== many + 4 || !ArrayBuffer.isView(src) || typeof from !== 'number' || !n || a[many + 1] === gl.HALF_FLOAT && src.BYTES_PER_ELEMENT !== 2 || (row && row !== w) || w * n * src.BYTES_PER_ELEMENT % 4 || bound.get(gl.PIXEL_UNPACK_BUFFER)) return plain(...a);
      choose(); raw.bindBuffer(gl.PIXEL_UNPACK_BUFFER, pile); gl.bufferData(gl.PIXEL_UNPACK_BUFFER, src, gl.STREAM_DRAW, from, w * h * d * n); raw[k](...a.slice(0, -2), 0); raw.bindBuffer(gl.PIXEL_UNPACK_BUFFER, null); }; } }
  own('deleteTexture', x => { for (const m of units) for (const [t, y] of m) if (y === x) m.set(t, null); raw.deleteTexture(x); });
  own('bindSampler', (u, x) => { if (samplers[u] === x) return; samplers[u] = x; raw.bindSampler(u, x); });
  own('deleteSampler', x => { samplers.forEach((y, u) => { if (y === x) samplers[u] = null; }); raw.deleteSampler(x); });
  let into = gl.getParameter(gl.DRAW_FRAMEBUFFER_BINDING), out = gl.getParameter(gl.READ_FRAMEBUFFER_BINDING);
  own('bindFramebuffer', (t, x) => { if (x === undefined) x = null; const d = t !== gl.READ_FRAMEBUFFER, r = t !== gl.DRAW_FRAMEBUFFER; if ((!d || into === x) && (!r || out === x)) return; if (d) into = x; if (r) out = x; raw.bindFramebuffer(t, x); });
  own('deleteFramebuffer', x => { if (into === x) into = null; if (out === x) out = null; raw.deleteFramebuffer(x); });
  const on = new Map(); own('enable', k => { if (on.get(k) !== true) { on.set(k, true); raw.enable(k); } }); own('disable', k => { if (on.get(k) !== false) { on.set(k, false); raw.disable(k); } });
  // Safari 27.3 answers this only when the card has done all it was given: eight milliseconds of a frame.
  own('isEnabled', k => { if (!on.has(k)) on.set(k, raw.isEnabled(k)); return on.get(k); });
  const sides = { [gl.TEXTURE_BINDING_2D]: gl.TEXTURE_2D, [gl.TEXTURE_BINDING_3D]: gl.TEXTURE_3D, [gl.TEXTURE_BINDING_2D_ARRAY]: gl.TEXTURE_2D_ARRAY, [gl.TEXTURE_BINDING_CUBE_MAP]: gl.TEXTURE_CUBE_MAP };
  own('getParameter', k => k === gl.DRAW_FRAMEBUFFER_BINDING ? into : k === gl.READ_FRAMEBUFFER_BINDING ? out : k === gl.ACTIVE_TEXTURE ? gl.TEXTURE0 + wanted : k === gl.TEXTURE_BINDING_2D || k === gl.TEXTURE_BINDING_3D || k === gl.TEXTURE_BINDING_2D_ARRAY || k === gl.TEXTURE_BINDING_CUBE_MAP ? units[wanted] && units[wanted].has(sides[k]) ? units[wanted].get(sides[k]) : (choose(), raw.getParameter(k)) : raw.getParameter(k));
  // Which buffer of indices is bound belongs to the vertex array object, so that one is always said.
  const bound = new Map(); own('bindBuffer', (t, x) => { if (t !== gl.ELEMENT_ARRAY_BUFFER) { if (bound.get(t) === x) return; bound.set(t, x); } raw.bindBuffer(t, x); });
  own('bindBufferRange', (t, i, x, from, size) => { bound.set(t, x); raw.bindBufferRange(t, i, x, from, size); }); own('bindBufferBase', (t, i, x) => { bound.set(t, x); raw.bindBufferBase(t, i, x); });
  own('bindTransformFeedback', (t, x) => { bound.clear(); raw.bindTransformFeedback(t, x); }); own('deleteBuffer', x => { for (const [t, y] of bound) if (y === x) bound.set(t, null); raw.deleteBuffer(x); });
  // One value or a few, the same until told otherwise.
  const said = {};
  for (const k of ['colorMask', 'depthMask', 'depthFunc', 'cullFace', 'frontFace', 'viewport', 'scissor', 'polygonOffset', 'lineWidth', 'stencilMask']) { let a, b, c, d; own(k, (x, y, z, w) => { if (a === x && b === y && c === z && d === w) return; a = x; b = y; c = z; d = w; said[k] = [x, y, z, w]; raw[k](x, y, z, w); }); }
  // A square of the depth picture that is bound, emptied; all that was set before stays as it was.
  gl.wipe = (x, y, size) => {
    if (!on.get(gl.SCISSOR_TEST)) raw.enable(gl.SCISSOR_TEST); raw.scissor(x, y, size, size); raw.depthMask(true); gl.clearDepth(1); gl.clear(gl.DEPTH_BUFFER_BIT);
    if (!on.get(gl.SCISSOR_TEST)) raw.disable(gl.SCISSOR_TEST); if (said.scissor) raw.scissor(...said.scissor); if (said.depthMask) raw.depthMask(said.depthMask[0]);
  };
  // Two ways to say one thing: either forgets what the other knew.
  for (const pair of [['blendFunc', 'blendFuncSeparate'], ['blendEquation', 'blendEquationSeparate']]) { let last = ''; for (const k of pair) own(k, (...a) => { const s = k + a; if (last === s) return; last = s; raw[k](...a); }); }
  // Which arrays are on belongs to the vertex array object.
  let arrays = {}; const all = new WeakMap(), none = arrays; own('bindVertexArray', x => { if (x && !all.has(x)) all.set(x, {}); arrays = x ? all.get(x) : none; raw.bindVertexArray(x); });
  own('enableVertexAttribArray', i => { if (arrays[i] !== true) { arrays[i] = true; raw.enableVertexAttribArray(i); } }); own('disableVertexAttribArray', i => { if (arrays[i] !== false) { arrays[i] = false; raw.disableVertexAttribArray(i); } });
}

// The engine builds a program and at once asks whether it went well: over a hundred programs one after another, ten seconds of a still page.
// Here a program goes to the driver when it draws first, and what was asked about it is answered then: most of the two hundred are never drawn at the
// place one has come to, and an iPhone built them all before it showed anything. The rest follow behind the finished picture, a few at a time.
// Returns what sends the next ones, for the page to call once the scene stands. An own shader's textures are named tex0, tex1 and so on, its blocks U0, U1.
// What every start draws with, by words in the last lines of their shaders: tables of the air, waves and foam of the sea, noise and weather of the clouds, the last pass over a picture. These are
// drawn once into textures and cannot be put off, so they are built at once, side by side: one after another they held the page for two seconds.
const FIRST = /exp\(-\(aRay\.rgb\*t\.x|\(1\.-exp\(-over\)\),1\.\)|under the air of Venus|s\+=foam\(\(floor|iz=im\(z\)|turn\(texelFetch|old=texelFetch|\{ mean\(|seaSky\(vec3\(cos|\?wide\(p\):body|col \*= pfEdgeMask|mix\(r, cM, |weatherPut\(weather/;
function ahead(gl) {
  // Phones often have no way to ask whether a program is ready (Galaxy A05s): each one holds the page, for up to six seconds. There one is built in a picture, and nothing ahead.
  // While the eye moves even that is felt: then one in two and a half seconds, the rest waits until it stands (gl.calm).
  const later = gl.getExtension('KHR_parallel_shader_compile'), waits = new Map(); let built = -1, ended = -1e9; gl.blunt = later ? 0 : 1; gl.calm = 1;
  const raw = {}, texts = new WeakMap(), made = new Map(); let want = null, real = null;
  // Direct3D builds the longest programs for a minute and more (its compiler writes every call of a function out in full), and a card that is kept waiting for one is taken away from the page.
  // So there nothing is built before it is drawn, and what has a short form for phones (#ifdef LEAN) is drawn with it until the long one is ready, or for good if that is refused.
  // Of the grains under the lens two sorts are left out there: those of wrecks, whose program is built a second time at its first drawing and held the page for 40 s, and the skin of solid rock (MC_PLAIN).
  // A browser that has lost its picture while the rest were on does without them for a week. ?grains=0 and ?grains=1 say it by hand.
  const scarred = () => { try { return Date.now() - +(localStorage.getItem('genesis:no-grains') || 0) < 6048e5; } catch { return false; } };
  const card = gl.getExtension('WEBGL_debug_renderer_info'), name = String(gl.getParameter(card ? card.UNMASKED_RENDERER_WEBGL : gl.RENDERER)), slow = !!later && /Direct3D/.test(name), bare = slow && !/[?&]grains=1/.test(location.search) && (/[?&]grains=0/.test(location.search) || scarred()), spare = t => !slow ? t : bare ? t.replace(/^#define (PAVE|WRECK_NEAR|MC_GRAINS)( 1)?\n/gm, '') : t.replace(/^#define WRECK_NEAR( 1)?\n/gm, '').replace(/^#define MC_GRAINS( 1)?\n/gm, '$&#define MC_PLAIN 1\n');
  gl.grains = slow && !bare;
  // HLSL (Holes.h): the same picture written so that no long function stands in two places.
  // What was built and what is being built, for the note a page leaves when its picture is taken away.
  const built_ = [], first_ = [], beats = []; let beat = -1; const ago = t => Math.round((performance.now() - t) / 100) / 10, sign = q => (q.sign ??= q.parts.map(s => (texts.get(s) || '').length).join('+') + ' ' + (texts.get(q.parts.at(-1)) || '').slice(-60).replace(/\s+/g, ' '));
  gl.diary = () => ({ card: name, building: [...made.values()].filter(q => !q.done && q.sent).map(q => sign(q) + ' ' + Math.round((performance.now() - q.at) / 1000) + ' s'), built: built_.slice(-6).map(([w, t]) => w + ', ' + ago(t) + ' s ago'), programs: built_.length,
    first: first_.slice(-6).map(([w, t]) => w + ', ' + ago(t) + ' s ago'), frames: beats.map((t, i) => Math.round((beats[i + 1] ?? performance.now()) - t)), size: gl.canvas.width + 'x' + gl.canvas.height });      // first: drawn with for the first time; frames: ms of the last ones, the end is the wait until the loss was told
  // The browser builds with a few helpers, and the drawing itself needs one now and then: with all of them at long programs it stood for 39 s. So only some are given out at a time, and a long one after its short form.
  const room = Math.max(2, Math.min(6, (navigator.hardwareConcurrency || 4) >> 1)), full = q => slow && !q.sent && [...made.values()].filter(x => x.sent && !x.done && !raw.getProgramParameter(x.p, later.COMPLETION_STATUS_KHR) || x.twin && !x.sent && !raw.getProgramParameter(x.twin.p, later.COMPLETION_STATUS_KHR)).length >= room;
  const own = (k, f) => { raw[k] = gl[k].bind(gl); gl[k] = f; }, open = p => { const q = made.get(p); return q && !q.done ? q : null; };
  const send = (p, q) => { if (q.sent) return; q.p = p; q.at ??= performance.now(); sign(q); q.sent = true; for (const s of q.parts) raw.compileShader(s); raw.linkProgram(p); built = document.timeline.currentTime; };
  // ANGLE says of a program that Direct3D refused that it is linked, and only its log knows better. The first drawing with it takes the card away from the page.
  const linked = p => raw.getProgramParameter(p, gl.LINK_STATUS) && !(slow && /error X\d/.test(raw.getProgramInfoLog(p) || ''));
  const settle = (p, q) => {
    send(p, q); const t = performance.now(); q.done = true; const good = linked(p); for (const s of q.parts) { const w = waits.get(s); waits.delete(s); if (w && w.off && good) raw.detachShader(p, s); if (w && w.gone && good) raw.deleteShader(s); }
    if (!good) { if (!gl.isContextLost()) console.warn('world: a shader failed: ' + (raw.getProgramInfoLog(p) || '') + q.parts.map(s => gl.getShaderInfoLog(s) || '').join(' ')); q.broken = true; return; }
    raw.useProgram(p); real = p; for (const [n, v] of q.units) raw.uniform1i(raw.getUniformLocation(p, n), v);
    for (const [n, v] of q.blocks) { const i = v === null ? gl.INVALID_INDEX : raw.getUniformBlockIndex(p, n); if (i !== gl.INVALID_INDEX) raw.uniformBlockBinding(p, i, v); } q.parts = null; alone(q); built_.push([q.sign + ' ' + Math.round((performance.now() - q.at) / 1000) + ' s' + (performance.now() - t > 1000 ? ', held ' + Math.round((performance.now() - t) / 1000) : ''), performance.now()]);
  };
  const short = q => {
    if (!slow || !q.long || q.sent || q.twin) return; const all = q.parts.map(s => texts.get(s) || ''); if (all.some(t => /#define LEAN\b/.test(t)) || !all.some(t => /#ifn?def LEAN\b/.test(t))) return;
    const p = gl.createProgram(); q.twin = { p, ready: false }; q.parts.forEach((s, i) => { const kind = raw.getShaderParameter(s, gl.SHADER_TYPE), t = gl.createShader(kind); raw.shaderSource(t, kind === gl.FRAGMENT_SHADER ? all[i].replace('\n', '\n#define LEAN\n') : all[i]); raw.compileShader(t); raw.attachShader(p, t); raw.deleteShader(t); }); raw.linkProgram(p);
  };
  const instead = q => {
    const w = q.twin; if (!w || w.bad) return false; if (!w.ready) { if (!raw.getProgramParameter(w.p, later.COMPLETION_STATUS_KHR)) return false; if (!linked(w.p)) { w.bad = true; return false; } w.ready = true; raw.useProgram(w.p); real = w.p; for (const [n, v] of q.units) raw.uniform1i(raw.getUniformLocation(w.p, n), v);
      for (const [n, v] of q.blocks) { const i = v === null ? gl.INVALID_INDEX : raw.getUniformBlockIndex(w.p, n); if (i !== gl.INVALID_INDEX) raw.uniformBlockBinding(w.p, i, v); } }
    if (real !== w.p) { raw.useProgram(w.p); real = w.p; } return true;
  };
  const alone = q => { const w = q.twin; if (!w) return; q.twin = null; if (real === w.p) { raw.useProgram(null); real = null; } raw.deleteProgram(w.p); };
  // In the picture itself (gl.patient) a thing whose program is not built yet comes a moment later instead of holding everything for it.
  const use = () => { const q = made.get(want); if (q && !q.done) { if (gl.trial && !gl.patient) q.must = true; const can = gl.patient || gl.trial || slow && q.long; if (later && can && !full(q)) { short(q); if (!q.twin || q.twin.bad || instead(q)) send(want, q); } if (later ? can && (slow && !q.sent || gl.trial || !raw.getProgramParameter(want, later.COMPLETION_STATUS_KHR)) : (gl.patient || q.long) && (built === document.timeline.currentTime || !gl.calm && performance.now() - ended < 2500)) { gl.late = (gl.late || 0) + 1; return instead(q); } settle(want, q); ended = performance.now(); } if (q && q.broken) return instead(q); if (real !== want) { raw.useProgram(want); real = want; } return true; };
  // The scene has no grid of fixed lamps (StaticLightGrid.h of the engine), so its code goes: it is half of what the shader of a craft is built from, and the compiler of Direct3D
  // now and then breaks on it, "X8000 Internal Compiler Error: Index Dimension 1 out of range" (cloud Windows, Dec 25 2026: two runs of four; none of three without it).
  own('shaderSource', (s, t) => { t = spare(t).replace(/if ?\(useStaticLightGrid\(\)\)/g, 'if (false)'); if (slow) t = t.replace(/^#define HLSL 0$/m, '#define HLSL 1'); if (gl.slim) t = slim(t, gl.slim); texts.set(s, t); raw.shaderSource(s, t); });
  own('getShaderParameter', (s, k) => k === gl.COMPILE_STATUS && texts.has(s) ? true : raw.getShaderParameter(s, k));
  own('attachShader', (p, s) => { const q = made.get(p) || { names: new Set(), parts: [], units: new Map(), blocks: [], done: false }; made.set(p, q); q.parts.push(s); q.long = q.long || (texts.get(s) || '').length > 6e4; waits.set(s, {}); for (const n of (texts.get(s) || '').match(/\btex\d+\b/g) || []) q.names.add(n); raw.attachShader(p, s); });
  own('getProgramParameter', (p, k) => { const q = open(p); if (q && k === gl.LINK_STATUS) { if (!gl.demand) return true; settle(p, q); return !q.broken; }
    // Is it ready? One that was never sent has nothing to wait for, so the driver would say yes, and the next question would hold the page until it is built.
    if (q && later && k === later.COMPLETION_STATUS_KHR) { send(p, q); return raw.getProgramParameter(p, k); } if (q && k === gl.ACTIVE_UNIFORMS) return q.names.size; return raw.getProgramParameter(p, k); });
  own('getProgramInfoLog', p => raw.getProgramInfoLog(p));
  own('getActiveUniform', (p, i) => { const q = open(p); return q ? { name: [...q.names][i], size: 1, type: gl.SAMPLER_2D } : raw.getActiveUniform(p, i); });
  own('getUniformLocation', (p, n) => open(p) ? { late: p, name: n } : raw.getUniformLocation(p, n));
  own('uniform1i', (l, v) => { if (!l || !l.late) { use(); raw.uniform1i(l, v); return; } const q = open(l.late); if (q) q.units.set(l.name, v); else { use(); raw.uniform1i(raw.getUniformLocation(l.late, l.name), v); } });
  own('getUniformBlockIndex', (p, n) => { const q = open(p); if (!q) return raw.getUniformBlockIndex(p, n); q.blocks.push([n, null]); return 1e6 + q.blocks.length - 1; });
  own('uniformBlockBinding', (p, i, v) => { const q = made.get(p); if (i < 1e6) raw.uniformBlockBinding(p, i, v); else if (q && !q.done) q.blocks[i - 1e6][1] = v; });
  own('compileShader', s => { if (!texts.has(s)) raw.compileShader(s); }); own('linkProgram', p => { const q = open(p); if (!q) raw.linkProgram(p); else if (gl.eager) { if (later) send(p, q); else settle(p, q); gl.eager.push(p); } else if (later && q.parts.some(s => FIRST.test((texts.get(s) || '').slice(-400)))) { q.must = true; send(p, q); } });
  own('detachShader', (p, s) => { const w = open(p) && waits.get(s); if (w) w.off = true; else raw.detachShader(p, s); }); own('deleteShader', s => { const w = waits.get(s); if (w) w.gone = true; else raw.deleteShader(s); });
  own('useProgram', p => { want = p; });
  own('deleteProgram', p => { const q = open(p); if (made.has(p)) alone(made.get(p)); if (q) for (const s of q.parts) { const w = waits.get(s); waits.delete(s); if (w && w.gone) raw.deleteShader(s); } made.delete(p); if (real === p) { raw.useProgram(null); real = null; } if (want === p) want = null; raw.deleteProgram(p); });
  for (const k of ['drawArrays', 'drawElements', 'drawArraysInstanced', 'drawElementsInstanced', 'drawRangeElements']) own(k, (...a) => { if (!use()) return; if (gl.behind && gl.patient) { const q = made.get(real); if (q && q.done && !q.drawn && gl.fresh++) { gl.held++; gl.late = (gl.late || 0) + 1; return; } } const now = document.timeline.currentTime; if (now !== beat) { beat = now; beats.push(performance.now()); if (beats.length > 8) beats.shift(); } const q = made.get(real); if (q && q.done && !q.drawn) { q.drawn = true; first_.push([q.sign, performance.now()]); } raw[k](...a); });
  // How many of those the first picture can not do without (q.must) are not built yet. Where the driver can not tell, none: asking would be waiting.
  // gl.trial: a picture nobody sees, drawn only to learn what else it needs. What is not built is asked for and left out.
  gl.canTry = !!later;
  gl.building = () => { let n = 0; if (later) for (const [p, q] of made) if (q.must && !q.done && q.sent && !raw.getProgramParameter(p, later.COMPLETION_STATUS_KHR)) n++; return n; };
  // At most `most` are with the driver at a time. How many are left.
  return most => {
    if (!later) return 0; let busy = 0, left = 0;
    for (const [p, q] of made) if (!q.done && q.sent) { if (raw.getProgramParameter(p, later.COMPLETION_STATUS_KHR)) settle(p, q); else busy++; } if (slow) return busy;
    for (const [p, q] of made) if (!q.done) { left++; if (!q.sent && busy < most) { send(p, q); busy++; } }
    return left;
  };
}

// A black hole of holes.json (tools/world/holes.py) and the star that goes round it: what is measured and what is drawn stands there.
const heatOf = k => { const S = window.GenesisStar, c = S.linear(k), w = S.balance(c), light = c.map((v, i) => v * w[i]), full = .2126 * light[0] + .7152 * light[1] + .0722 * light[2]; return light.map(v => v / full); };
function pit(q, epoch) {
  const ra = q.ra * RAD, dec = q.dec * RAD, s = q.star, out = [{ id: q.id, parent: -1, radius: 2 * 1476.625 * q.massSun, look: 'hole', flat: 0, gain: 1, pole: q.pole, color: [.3, .3, .3], at: [Math.cos(dec) * Math.cos(ra), Math.cos(dec) * Math.sin(ra), Math.sin(dec)].map(v => v * q.pc * PC),
    fit: { thin: 12, hot: 5 }[q.gas] || 4.5, gas: q.gas, spin: q.spin, watts: q.watts || 0, outer: q.outer || 0, crowd: q.crowd || 0, ...(q.quasar ? { quasar: q.quasar } : {}) }];
  if (s) out.push({ id: s.id, parent: 0, radius: s.radiusSun * 695700e3, look: 'star', flat: 0, gain: 1, pole: [q.pole[0], q.pole[1], 0, s.days < 40 ? 0 : 4], faces: s.days < 40, color: [1, 1, 1], kelvin: s.kelvin, gravity: 274 * s.massSun / s.radiusSun ** 2, light: heatOf(s.kelvin),
    a: s.au * AU, e: s.e, m: (s.phase + 360 / s.days * (epoch - 2451545)) % 360 * RAD, n: 2 * Math.PI / s.days, p: s.p, q: s.q });
  return out;
}

// Names of the rings and gaps by the distance from the axis, km (IAU, NASA PDS Ring-Moon Systems Node); a narrow ring answers for its surroundings.
// A planet without a star, of rogues.json (tools/world/rogues.py). What is measured and what is drawn: docs/rogue-planets.md. One that is hot shines by
// itself; the numbers of its light are set beside the little light there is (q.dim), so what it shines is the same whatever that is.
function rogue(q, info) {
  const ra = q.ra * RAD, dec = q.dec * RAD, b = { id: q.id, parent: -1, radius: info ? info.radiusKm * 1000 : q.radiusEarth * 6371e3, look: info ? 'globe' : 'point', flat: 0, gain: 1, color: [.16, .15, .14], pole: q.pole, dim: q.dim, info, at: [Math.cos(dec) * Math.cos(ra), Math.cos(dec) * Math.sin(ra), Math.sin(dec)].map(v => v * q.pc * PC) };
  if (q.gas && window.GenesisGas) { const { dayHours, map, ...look } = GenesisGas.of(q, { kelvin: 5772 }); Object.assign(b, look, { look: 'giant', sunlight: q.gas.fluxEarth * q.dim, map: { width: map.width, height: map.height, data: map.rgba } }); if (look.glow) { const [r, g, h] = look.glow; b.glow = [r * .34, g * .16, h, 2.6]; } }      // sodium in the air eats the yellow and the green: what is left is deep red

  return b;
}
const RINGS = {
  saturn: [[74658, 'C'], [91975, 'B'], [117507, 'Cassini'], [122340, 'A'], [133423, 'Encke'], [133745, 'A'], [136770, '']],
  jupiter: [[100000, 'halo'], [122400, 'main'], [129100, 'Amalthea'], [181350, '']]
}, THREADS = { uranus: [[41837, '6'], [42234, '5'], [42571, '4'], [44718, 'α'], [45661, 'β'], [47176, 'η'], [47627, 'γ'], [48300, 'δ'], [50024, 'λ'], [51149, 'ε']], haumea: [[2287, '']], quaoar: [[2520, 'Q2R'], [4057.2, 'Q1R']], chariklo: [[385.9, 'C1R'], [399.8, 'C2R']], neptune: [[42000, 'Galle'], [53200, 'Le Verrier'], [55200, 'Lassell'], [57200, 'Arago'], [62932, 'Adams']] };
function ringName(planet, km) {
  let name = ''; for (const [r, n] of RINGS[planet] || []) if (km >= r) name = n;
  if (THREADS[planet]) name = THREADS[planet].reduce((a, b) => Math.abs(b[0] - km) < Math.abs(a[0] - km) ? b : a)[1];
  return name;
}

// A neutron star of neutrons.json (tools/world/neutrons.py), its companion and its planets. What is measured and what is drawn: docs/neutron-stars.md.
function pulsar(q, epoch, infos) {
  const ra = q.ra * RAD, dec = q.dec * RAD, way = b => ({ a: b.au * AU, e: b.e, m: (b.phase + 360 / b.days * (epoch - 2451545)) % 360 * RAD, n: 2 * Math.PI / b.days, p: b.p, q: b.q });
  const ball = s => ({ id: s.id, radius: s.radiusKm * 1000, look: 'neutron', flat: 0, gain: 1, color: [.3, .3, .3], kelvin: s.kelvin, gravity: 1.327e20 * s.massSun / (s.radiusKm * 1000) ** 2, light: heatOf(4e4), fit: 4, neutron: s });
  const out = [{ ...ball(q), parent: -1, pole: q.pole, at: [Math.cos(dec) * Math.cos(ra), Math.cos(dec) * Math.sin(ra), Math.sin(dec)].map(v => v * q.pc * PC) }], m = q.mate;
  if (m) out.push(m.kind === 'neutron' ? { ...ball({ lean: q.lean, spots: [], ...m }), parent: 0, pole: q.pole, ...way(m) } : { id: m.id, parent: 0, radius: m.radiusKm ? m.radiusKm * 1000 : m.radiusSun * 695700e3, look: 'star', flat: 0, gain: 1, pole: [q.pole[0], q.pole[1], 0, 4], color: [1, 1, 1], kelvin: m.kelvin, gravity: 274 * m.massSun / (m.radiusKm ? m.radiusKm / 695700 : m.radiusSun) ** 2, light: heatOf(m.kelvin), ...way(m) });
  for (const p of q.planets || []) { const g = infos[p.id]; let more = {};
    // A planet of gas as in other(). One that the pulsar's gamma rays heat shines by itself, by day; no light falls on it that an eye would see.
    if (p.gas && window.GenesisGas) { const { dayHours, map, ...look } = GenesisGas.of(p, { kelvin: 6000 }); more = { ...look, look: 'giant', sunlight: p.gas.fluxEarth, map: { width: map.width, height: map.height, data: map.rgba } }; if (p.glow) more.glow = p.glow; if (p.tint) for (let i = 0; i < map.rgba.length; i += 4) { const v = .3 * map.rgba[i] + .6 * map.rgba[i + 1] + .1 * map.rgba[i + 2]; for (let k = 0; k < 3; k++) map.rgba[i + k] = v * p.tint[k]; } }
    out.push({ id: p.id, parent: 0, radius: g ? g.radiusKm * 1000 : p.radiusEarth * 6371e3, look: g ? 'globe' : 'point', flat: 0, gain: 1, color: [.2, .18, .16], pole: [q.pole[0], q.pole[1], 0, 360 / ((g && g.dayHours || p.gas && p.gas.hours || 24) / 24)], ...(p.days < 5 && { pole: [q.pole[0], q.pole[1], 0, 0], faces: true }), info: g, ...way(p), ...more }); }
  return out;
}

// A system of suns.json (tools/world/suns.py): stars unlike the Sun, one, two or three. What is measured and what is drawn: docs/odd-stars.md.
// A body with `gas` is a planet of gas, as in other(). The systems that go round one of its stars (`guests`) come by themselves: join().
const round = (b, epoch) => ({ a: b.au * AU, e: b.e, m: (b.phase + 360 / b.days * (epoch - 2451545)) % 360 * RAD, n: 2 * Math.PI / b.days, p: b.p, q: b.q });
function sun(q, epoch) {
  const place = (ra, dec, pc) => [Math.cos(dec * RAD) * Math.cos(ra * RAD), Math.cos(dec * RAD) * Math.sin(ra * RAD), Math.sin(dec * RAD)].map(v => v * pc * PC);
  return q.bodies.map(b => {
    if (!b.gas) return star(b);
    const plain = { id: b.id, parent: b.parent, radius: b.radiusEarth * 6371e3, look: 'point', flat: 0, gain: 1, color: [.34, .36, .38], pole: b.pole, ...round(b, epoch) }; if (!window.GenesisGas) return plain;
    const { dayHours, map, ...look } = GenesisGas.of(b, q.bodies[b.parent]); return { ...plain, ...look, look: 'giant', sunlight: b.gas.fluxEarth, pole: [b.pole[0], b.pole[1], 0, 360 / ((dayHours || 24) / 24)], map: map && { width: map.width, height: map.height, data: map.rgba } };
  });
  function star(b) { return { id: b.id, parent: b.parent, radius: b.radiusSun * 695700e3, look: 'star', flat: 0, gain: 1, pole: b.pole, faces: !!b.faces, color: [1, 1, 1], kelvin: b.kelvin, gravity: 1.32712440018e20 * b.massSun / (b.radiusSun * 695700e3) ** 2, light: heatOf(b.kelvin), ...(b.odd && { odd: b.odd }), ...(b.fit && { fit: b.fit }),
    ...(b.parent < 0 ? { at: place(b.ra ?? q.ra, b.dec ?? q.dec, b.pc ?? q.pc) } : round(b, epoch)) }; }
}

// A cluster of stars of clusters.json (tools/world/clusters.py): a place one flies into. The wheel ends in its middle, the overview holds most of its stars.
function crowd(q) {
  const ra = q.ra * RAD, dec = q.dec * RAD, core = Math.min(.02, q.half / 200);
  return { id: q.id, parent: -1, radius: core * PC, look: 'place', flat: 0, gain: 1, color: [0, 0, 0], pole: [q.ra, q.dec, 0, 0], fit: q.half * (q.kind === 'open' ? .85 : 2.4) / core, at: [Math.cos(dec) * Math.cos(ra), Math.cos(dec) * Math.sin(ra), Math.sin(dec)].map(v => v * q.pc * PC) };
}

// A nebula of nebulae.json (tools/world/nebulae.py): a place one flies through. The wheel ends in its middle, the overview holds all of it.
function mist(q) {
  const ra = q.ra * RAD, dec = q.dec * RAD;
  return { id: q.id, parent: -1, radius: q.half * .01 * PC, look: 'place', flat: 0, gain: 1, color: [0, 0, 0], pole: [q.ra, q.dec, 0, 0], fit: 130, at: [Math.cos(dec) * Math.cos(ra), Math.cos(dec) * Math.sin(ra), Math.sin(dec)].map(v => v * q.pc * PC) };
}
// A galaxy of galaxies.json (tools/world/galaxies.py), a place too: the wheel leads among its stars, the overview holds all of it, or the middle of the cluster it stands for.
function island(q) {
  const ra = q.ra * RAD, dec = q.dec * RAD, core = q.kpc * .25;
  return { id: q.id, parent: -1, radius: core * 1000 * PC, look: 'place', flat: 0, gain: 1, color: [0, 0, 0], pole: [q.ra, q.dec, 0, 0], fit: (q.round ? 600 : q.kpc * .9) / core, at: [Math.cos(dec) * Math.cos(ra), Math.cos(dec) * Math.sin(ra), Math.sin(dec)].map(v => v * q.mpc * 1e6 * PC) };
}

async function mount(canvas, o) {
  o = Object.assign({ past: HERE + 'bygone/' }, o);
  o = Object.assign({ solar: 'solar/', systems: HERE + 'systems.json', worlds: HERE + 'worlds.json', holes: HERE + 'holes.json', neutrons: HERE + 'neutrons.json', suns: HERE + 'suns.json', rogues: HERE + 'rogues.json', clusters: HERE + 'clusters.json', nebulae: HERE + 'nebulae.json', mists: HERE + 'nebulae/', cities: HERE + 'cities/', peaks: null, relief: null, aircraft: 'https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/aircraft/aircraft.bin', atlas: 'atlas/', heights: HERE + 'heights/', craft: 'craft/', live: 'live/live.json', daylight: true, sky: HERE + 'sky/', galaxy: HERE + 'sky/galaxy.webp', galaxies: HERE + 'galaxies/', materials: HERE + 'materials/', stones: HERE + 'stones.bin', sea: HERE + 'sea/', animals: HERE + 'animals/', places: 'places/', wreck: HERE + 'wreck/', tracks: { moon: 'moon.tracks.bin' }, lean: TOUCH || SPARE, globes: () => null, jd: Date.now() / 864e5 + 2440587.5, start: 'earth', workers: SPARE ? 1 : Math.max(1, Math.min(TOUCH ? (navigator.deviceMemory || (APPLE ? 4 : 8)) > 4 ? 4 : 2 : navigator.hardwareConcurrency > 15 ? 10 : 6, (navigator.hardwareConcurrency || 4) - 2)) }, o);
  { const l = document.createElement('link'); l.rel = 'preload'; l.href = HERE + 'engine.js' + PAIR; l.as = 'script'; document.head.append(l); }
  // The lighter maps of the first body: they stand for the first picture, the whole ones take their place after it (refine()).
  const lighter = u => PACKED && typeof u === 'string' && !!o.infos && !!(o.infos(u) || {}).first, cloudsOf = u => partOf(u, o.lean && lighter(u) ? 'cloud-light.jpg' : 'cloud-layer.jpg'), facePhoto = o.lean && PACKED ? HERE + 'earth-small.webp' : HERE + 'earth-half.jpg';
  { const u = o.globes(o.start), k = lighter(u) ? 'first-' : ''; if (typeof u === 'string') { for (const n of ['height.bin', 'life.jpg', 'ground.jpg']) hurry(u + k + n); if (o.start === 'earth') { hurry(facePhoto); if (o.places) hurry(o.places + 'earth.json'); } } }
  const engineCode = compiled('engine.wasm'), groundCode = compiled('ground.wasm'); let groundReady = null; engineCode.catch(() => {}); groundCode.then(m => { groundReady = m; }, () => {});
  const digger = () => { const w = new Worker(HERE + 'ground-worker.js' + PAIR), give = wasm => w.postMessage({ wasm }); groundCode.then(give, () => give(null)); return w; };      // without the module it fetches its own
  const scene = await solar(o), names = scene.bodies.map(b => b.id), globes = {};
  await Promise.all(scene.bodies.map(async (b, i) => {
    if (b.look !== 'globe') return; const url = globes[i] = o.globes(b.id) || o.solar + b.id + '/globe/';
    try { known(b, b.info = o.infos && o.infos(url) || await json(url + 'globe.json')); } catch (e) { delete globes[i]; b.look = 'point'; console.warn('world: ' + e.message); }
  }));
  let unhand = () => {}, dust = 0; const pool = [], open = {}, waiting = [], packs = new Map(); let M = null, building = null, turn = 0, stones = null, layers = null, lying = false, mossy = false, hulls = null, grown = null, sunk = null, deepen = null; const came = {};      // came: how much of each wreck is here
  // Neighbours go to one worker: they stand on the same measured heights. Where those come over the net, tiles mostly wait, so more are on their way.
  const net = () => !!o.heights && ['earth', 'moon', 'mars'].some(n => open[names.indexOf(n)] === pool.length);
  const peaksOf = id => o.heights && (id === 'moon' || id === 'mars') ? new URL((o.peaks || o.solar) + id + '/heights/', location.href).href : null;
  const hand = (face, level, x, y) => { const least = pool.reduce((a, b) => b.jobs < a.jobs ? b : a), own = pool[(face * 7 + level * 5 + (x >> 2) * 3 + (y >> 2) * 11) % pool.length]; return own.jobs <= least.jobs + 2 ? own : least; };
  let others_ = null, abroad = 0, crowded = 0, misted = 0;      // names of the other galaxies, in the order of galaxies.bin, while the scene holds them
  /// Bytes nobody asks for any more go back at once: left to the browser, those of whole pictures lie there together till it cleans up, and a phone counts them.
  const spent = bytes => { const b = bytes && (bytes.buffer || bytes); if (b && b.transfer && b.byteLength) b.transfer(0); };
  const heap8 = (numbers, call) => heap(new Uint8Array(numbers.buffer), call);
  const heap = (bytes, call) => { const p = M._malloc(bytes.length); M.HEAPU8.set(bytes, p); try { return call(p); } finally { M._free(p); } };
  // Every worker costs a hundred megabytes, so from afar a few of them do. The others come when the camera goes down, and stand in the pool
  // once they hold the same bodies; they go when it has been far away for half a minute, and their heaps with them.
  const hands = () => o.lean && window.GenesisWorld.view?.cosmic ? 1 : Math.min(o.workers, o.lean ? 2 : 3);      // a phone that shows the film of the Universe gets its places ready with one: there is a minute and a half for it, and no room for two
  let few = hands(); const hired = new Set(), opens = new Map(), treads = [], dug = new Map(); let low = 0, toil = 0, rush = 0, tired = 0, least = few;
  const ices = {};      // the ice of the sea by body, kept while its maps are away
  const tell = m => { if (m.open !== undefined) { if (ices[m.open] && !m.cold) m.cold = ices[m.open]; opens.set(m.open, m); for (const w of hired) w.need++; } if (m.close !== undefined) { opens.delete(m.close); dug.delete(m.close); } if (m.dig !== undefined) dug.set(m.dig, m); if (m.tread !== undefined && treads.push(m) > 4000) treads.shift(); for (const w of pool.concat([...hired])) w.postMessage(m); };
  const joins = w => { if (w.need > 0 || !hired.delete(w)) return; for (const m of treads) w.postMessage(m); for (const m of dug.values()) w.postMessage(m); for (const [body, years] of greens) if (opens.has(body)) w.postMessage({ verdure: body, years }); pool.push(w); for (const b of opens.keys()) open[b] = (open[b] || 0) + 1; retire(); };
  // The one a fresh worker came for leaves as soon as it has nothing in hand.
  const retire = () => { for (const w of pool) if (w.old) { const i = pool.indexOf(w.old); if (i < 0) w.old = null; else if (!w.old.jobs && !packs.size && !Object.keys(open).some(b => open[b] < pool.length)) { pool.splice(i, 1); w.old.terminate(); w.old = null; for (const b in open) open[b]--; return; } } };
  const bound = { high: 1e30, until: 0 };      // a flight to a place calls the hands together while the camera is still far up
  const crew = high => {
    const now = performance.now(); few = hands(); if (high < 2e6) low = now; retire(); if (now < tired) return;
    // The film of the Universe has begun on a phone with two at work: there is no quiet minute until its end, so one gets nothing more to do and goes as soon as its hands are empty.
    const film = o.lean && !!window.GenesisWorld.view?.cosmic, off = pool.find(w => w.off);
    if (!film) { if (off) off.off = false; }
    else if (off) { if (!off.jobs && !packs.size && !Object.keys(open).some(b => open[b] < pool.length)) { pool.splice(pool.indexOf(off), 1); off.terminate(); for (const b in open) open[b]--; } }
    else if (pool.length > few && !hired.size && !pool.some(w => w.old)) pool.reduce((a, b) => (b.heap || 0) > (a.heap || 0) ? b : a).off = true;
    // The ground of another age stands and the maps of today are closed: their forty megabytes stay in the heap of the worker that held them, so a fresh one takes over.
    else if (ages.twin && opens.size === 1 && opens.has(ages.twin.now)) {
      archive.rest(); if (!hired.size && pool.length === 1 && !pool[0].young && pool[0].heap > 5e7) { const w = hire(); w.young = true; w.need = opens.size; hired.add(w); for (const m of opens.values()) w.postMessage(m); }
    }
    const load = pool.reduce((n, w) => n + w.jobs, 0), far = now - low > 30000; if (load || packs.size) toil = now; if (load < pool.length * 2) rush = now;
    const all = pool.length + hired.size, calm = !hired.size && now - toil > 12000;
    // One is left to a picture that asks for nothing from afar; the others are back on the way down and as soon as work lasts.
    if (high < 1e7 || now - rush > 800) least = few; else if (calm && now - low > 10000) least = 1;
    // More hands for work that lasts, not for a handful of tiles.
    if (few > 1 && now - low < 100 && all < o.workers && now - rush > 1000) while (pool.length + hired.size < o.workers) { const w = hire(); w.need = opens.size; hired.add(w); for (const m of opens.values()) w.postMessage(m); if (!w.need) joins(w); }
    else if (all < least) { const w = hire(); w.need = opens.size; hired.add(w); for (const m of opens.values()) w.postMessage(m); if (!w.need) joins(w); }
    else if (pool.length > least && (far || calm)) { for (const w of pool.slice().sort((a, b) => (b.heap || 0) - (a.heap || 0))) if (pool.length > least && !w.jobs && !packs.size && !Object.keys(open).some(b => open[b] < pool.length)) { pool.splice(pool.indexOf(w), 1); w.terminate(); for (const b in open) open[b]--; } }       // the most swollen first
    // A heap never gets smaller: one that has swollen over a town is let go in a quiet minute, once a fresh worker holds the same bodies.
    else if (pool.length <= few && !hired.size && !packs.size && (calm || far && load < few)) { const old = pool.find(w => w.heap > 1.4 * Math.max(w.fresh || 0, 9e7)); if (old) { const w = hire(); w.old = old; w.need = opens.size; hired.add(w); for (const m of opens.values()) w.postMessage(m); if (!w.need) joins(w); } }
  };
  const poor = new Set(), name = t => [t.body, t.face, t.level, t.x, t.y].join();      // tiles drawn from the map alone, for want of measured heights
  // What did not come is named in the log and asked for again, later each time; the line of loading speaks of it from the second failure on and falls
  // silent once it has come. What the server does not have, or what has failed eight times, is given up: `over` says what then.
  const fine = new Map();      // number of an animal's model: what brings its fine part again
  const missed = new Map(), came_ = key => { const t = missed.get(key); if (t) { clearTimeout(t.timer); missed.delete(key); } };
  const miss = (key, e, again, over) => {
    const why = String(e && e.message || e), t = missed.get(key) || { n: 0 }, end = /: 4\d\d$/.test(why) || t.n >= 8; clearTimeout(t.timer);
    console.warn(`world: ${key}: ${why}${end ? ', given up' : ''}`); if (end) { missed.delete(key); if (over) over(); return; }
    Object.assign(t, { why, n: t.n + 1, timer: setTimeout(again, Math.min(60000, 2000 * 2 ** t.n)) }); missed.set(key, t);
  };
  // Tiles of the ground come from all workers at once and each one is four uploads: a part in every picture, or a dozen of them stands before one.
  // Once the first picture stands, what is large goes to the card one thing in a picture: twenty leaves and barks in one turn were a stop of a third of a second.
  const later = [], gently = f => new Promise((ok, no) => {
    const go = () => { try { ok(f()); } catch (e) { no(e); } }; if (!shown) return go();
    later.push(go); if (later.length === 1) { const step = () => { later[0](); later.shift(); if (later.length) requestAnimationFrame(step); }; requestAnimationFrame(step); }
  });
  // The body whose workers still stand on the lighter maps, the tiles made from them, the workers that are taking the whole ones.
  let coarse = null; const rough = new Map(), refining = new Set();
  const finer = () => { if (coarse === null || [...refining].some(w => pool.includes(w))) return; const b = coarse; coarse = null; refining.clear(); relay(b); for (const [k, m] of rough) { poor.add(k); M._world_sheet_poor(m.body, m.face, m.level, m.x, m.y); } rough.clear(); };
  // Stones, trees and grass lie as high as the ground was when a worker laid them. Once it is another they are laid anew, or they hang in the sky (Venus, Dec 24 2026: 150 m up):
  // all of a body when its whole maps are here, and a tile laid on the map alone when measured heights came after all. loose: those tiles, by key.
  const loose = new Map(), relay = (body, layer = '', t = { face: 0, level: 0, x: 0, y: 0 }) => heap(new TextEncoder().encode(layer + '\0'), l => M._world_again(l, body, t.face, t.level, t.x, t.y));
  const above = (a, b) => a.level <= b.level && b.x >> b.level - a.level === a.x && b.y >> b.level - a.level === a.y;
  const measuredAfterAll = m => { for (const [k, t] of loose) if (t.body === m.body && t.face === m.face && m.level >= Math.min(t.level, 14) && (above(t, m) || above(m, t))) { loose.delete(k); without.delete(k); relay(t.body, t.grow, t); } };
  // Measured heights from the open archive. Every worker needs nearly the same tiles, so the page fetches each once and hands it to all who ask; what came
  // lately is kept for those who ask later. Few go at a time, so that the limit of time counts the net and not the queue of the browser.
  const archive = (() => {
    const SERVERS = ['https://s3.amazonaws.com/elevation-tiles-prod/', 'https://elevation-tiles-prod.s3.us-east-1.amazonaws.com/'];      // two doors of one store: its twin in Europe answers 403 to all since Dec 2026 at the latest
    const all = new Map(), queue = [], most = o.lean ? 6e6 : 24e6; let server = 0, going = 0, broad = 0, kept = 0;
    const load = async (url, t) => { const end = setTimeout(() => t.stop.abort(), t.wait); try { const r = await fetch(url, t.far ? { signal: t.stop.signal, ...(t.from === null ? {} : { headers: { Range: `bytes=${t.from}-${t.from + t.size - 1}` } }) } : { signal: t.stop.signal, cache: 'force-cache' }); if (!r.ok || (t.far && t.from !== null && r.status !== 206)) throw new Error(url + ': ' + r.status); return [await r.arrayBuffer(), r.headers.get('x-amz-meta-x-imagery-sources') || '']; } finally { clearTimeout(end); } };
    // The packed heights of the land up to zoom `top` (Relief.cpp, tools/globe/earth_relief.py): 2 KB a tile and not 85. Until their index is here, or when
    // their server is silent, the archive answers for them.
    let press = null, top = -1, tired = 0; const pressing = new Map(), small = name => { const m = /^terrarium\/(\d+)\/(\d+)\/(\d+)\.png$/.exec(name); return m && +m[1] <= top && performance.now() > tired ? m.slice(1).map(Number) : null; };
    const flatten = () => { press.terminate(); press = null; top = -1; for (const q of pressing.values()) q[1](new Error('relief')); pressing.clear(); };
    const pressed = (tile, turn) => begin().then(() => new Promise((ok, no) => { if (!press) return no(new Error('relief')); const id = ++pressed.n; pressing.set(id, [ok, no]); press.postMessage({ tile, turn, id }); })); pressed.n = 0;
    let open = !o.relief, begun = null; const begin = () => begun = begun || new Promise(ok => {
      if (!o.relief) return ok(); press = digger(); press.onerror = () => { flatten(); ok(); }; setTimeout(ok, 3000);
      press.onmessage = ({ data: m }) => { if (m.top !== undefined) { top = m.top; if (top < 0) { console.warn('world: ' + m.why); flatten(); } return ok(); } const q = pressing.get(m.relief); pressing.delete(m.relief); if (m.bytes) q[0]([m.bytes, m.by]); else { tired = performance.now() + 20000; q[1](new Error(m.why)); } };
      press.postMessage({ press: new URL(o.relief, location.href).href, stay: o.lean ? 90 : 300 });
    }), opening = begin();
    opening.then(() => { open = true; });
    const tell = (t, w, id) => { if (!w.dead) w.postMessage(t.got ? { came: id, bytes: t.got[0], by: t.got[1] } : { came: id, why: t.why }); };
    // The measured heights of the Moon and Mars lie with a server that answers many questions over one line, so more of them go at a time.
    // While the simple ground of a place is on its way, towns and forests take no more than two lines: the ground stands first.
    const may = t => t.tile || (t.many ? broad < 10 : going < (t.turn && pressing.size ? 2 : 6));
    const next = () => { for (;;) { let b = -1; for (let i = 0; i < queue.length; i++) if (may(queue[i]) && (b < 0 || (queue[i].turn - queue[b].turn || queue[i].zoom - queue[b].zoom) < 0)) b = i; if (b < 0) return; run(queue.splice(b, 1)[0]); } };      // what is in the picture before trees and stones, the coarse before the fine: a tile is drawn only once those above it stand
    const run = async t => {
      if (t.tile) ; else if (t.many) broad++; else going++; const first = server; t.runs = true;
      try { if (t.tile) try { t.got = await pressed(t.tile, t.turn); } catch (e) { t.tile = null; t.runs = false; if (t.asks.size) queue.push(t); return next(); } else if (t.far) t.got = await load(t.url, t); else try { t.got = await load(SERVERS[first] + t.name, t); } catch (e) { if (!t.asks.size) throw e; t.stop = new AbortController();
        // A refusal counts as "there is no such tile" only when both doors refuse.
        t.got = await load(SERVERS[1 - first] + t.name, t).catch(x => { throw /: 4\d\d$/.test(e.message) ? x : e; }); server = 1 - first;
      } if (all.get(t.name) === t) kept += t.got[0].byteLength; }
      catch (e) { t.why = String(e && e.message || e); if (all.get(t.name) === t) all.delete(t.name); }
      if (t.tile) t.tile = null; else if (t.many) broad--; else going--; for (const { w, id } of t.asks) tell(t, w, id); t.asks.clear(); view.fetched = (view.fetched || 0) + 1;
      for (const [n, x] of all) { if (kept <= most) break; if (x.got) { all.delete(n); kept -= x.got[0].byteLength; } } next();
    };
    return {
      opening, get top() { return top; },
      /// Its worker goes, 30 MB, and comes again with the next question.
      rest() { if (press && top >= 0 && !pressing.size) { press.terminate(); press = begun = null; } },
      /// `from`: a piece of a file by its whole address (the map of Overture for shores and towns), null: all of that file; undefined: a tile of the archive.
      ask(w, id, name, turn = 0, from, size, wait = 15000) {
        if (!open && /^terrarium\/\d\//.test(name)) return void opening.then(() => this.ask(w, id, name, turn, from, size, wait));
        const url = name, far = /^https?:/.test(url); if (far) name = `${url} ${from} ${size}`; let t = all.get(name); if (t && t.got) { all.delete(name); all.set(name, t); return tell(t, w, id); }      // the last asked for goes last
        if (!t) { t = { name, turn, zoom: far ? 0 : +name.split('/')[1], url, far, tile: far ? null : small(name), many: far && /\/heights\/\w+\.bin$/.test(url), from, size, wait, asks: new Set(), stop: new AbortController() }; all.set(name, t); queue.push(t); } t.turn = Math.min(t.turn, turn); t.asks.add({ w, id }); next();
      },
      hurry(w, id, turn) { for (const t of queue) for (const a of t.asks) if (a.w === w && a.id === id) t.turn = Math.min(t.turn, turn); },
      leave(w, id) { for (const [n, t] of all) for (const a of t.asks) if (a.w === w && (!id || a.id === id)) { t.asks.delete(a); if (!t.asks.size) { all.delete(n); if (t.runs) t.stop.abort(); else queue.splice(queue.indexOf(t), 1); } if (id) return; } },
    };
  })();
  // Tiles of the ground come from all workers at once and each one is four uploads: a part in every picture, or a dozen of them stands before one.
  // On a phone the uploads wait in the driver, where the page's clock does not see them, so there they are counted.
  const arrived = [], lay = () => {
    const t = performance.now(), most = !shown ? 30 : arrived.length > 60 ? 8 : 3; let few = o.lean && shown ? 4 : 1e9;
    while (arrived.length && few-- > 0) {
      const [m, w] = arrived.shift(), { body, face, level, x, y, rank, draft, hold, again = 0 } = m;
      if (again < 4 && M._world_sheet_old(body, face, level, x, y, m.prints || 0)) { w.postMessage({ spare: m.sheet }, [m.sheet]); give(w, { body, face, level, x, y, rank, draft, hold, again: again + 1 }); continue; }      // a foot came down here while it was made
      heap(new Uint8Array(m.sheet), p => M._world_sheet_in(m.body, m.face, m.level, m.x, m.y, p)); w.postMessage({ spare: m.sheet }, [m.sheet]);
      if (m.whole && !(m.rough && coarse !== m.body)) { poor.delete(name(m)); if (loose.size) measuredAfterAll(m); } else { poor.add(name(m)); M._world_sheet_poor(m.body, m.face, m.level, m.x, m.y); } if (m.rough && coarse === m.body) rough.set(name(m), m); if (m.draft) M._world_sheet_draft(m.body, m.face, m.level, m.x, m.y); if (performance.now() - t > most) break;
    }
  };
  const greens = new Map(), turning = new Map();      // by body: years since the landing (verdure()), and who waits for the workers to know them
  const sought = new Map();      // who waits for the places of a body
  const hire = () => {
    const w = digger(); w.jobs = 0; w.id = hire.n = (hire.n || 0) + 1;
    // One that never spoke did not come over the net: another takes its place.
    w.onerror = e => {
      console.warn('world: ground worker: ' + (e.message || 'did not load')); if (w.spoke) return; w.terminate(); w.dead = true; for (const [b, f] of packs) if (f.w === w) { packs.delete(b); f({ why: 'the worker did not load' }); }
      if (hired.delete(w)) { tired = performance.now() + 30000; return; }
      const key = 'ground worker ' + w.id; miss(key, 'did not load', () => { const i = pool.indexOf(w); came_(key); if (i < 0) return; const x = pool[i] = hire(); for (const m of treads) x.postMessage(m); for (const m of dug.values()) x.postMessage(m); for (const m of opens.values()) x.postMessage(m); });
    };
    if (light) w.postMessage({ light });
    w.onmessage = e => {
      const m = e.data; w.spoke = true; if (m.fetch) return archive.ask(w, m.fetch, m.name, m.turn, m.from, m.size, m.wait); if (m.hurry) return archive.hurry(w, m.hurry, m.turn); if (m.unfetch) return archive.leave(w, m.unfetch); if (m.packed !== undefined) { packs.get(m.packed)(m); packs.delete(m.packed); return; } if (m.refined !== undefined) { if (m.why) { console.warn('world: whole maps: ' + m.why); M._world_bare(m.refined); } refining.delete(w); finer(); return; } if (hired.has(w) && m.failed !== undefined) { console.warn('world: a further ground worker: ' + m.why); hired.delete(w); w.terminate(); tired = performance.now() + 30000; return; } if (hired.has(w) && m.opened !== undefined) { w.need--; joins(w); return; }
      if (m.verdant !== undefined) { const f = turning.get(m.verdant); if (f) f(w); return; }
      if (m.marsh !== undefined) { const f = sought.get('marsh'); sought.delete('marsh'); if (f) f(m.place); return; }
      if (m.told !== undefined) { const f = sought.get('told'); sought.delete('told'); if (f) f(m.place); return; }
      if (m.shoal !== undefined) { const f = sought.get('shoal'); sought.delete('shoal'); if (f) f(m.place); return; }
      if (m.heap && (m.housed !== undefined || m.township !== undefined)) { w.heap = m.heap; w.fresh = w.fresh || 1; }      // swollen before its first piece of ground: that is no measure of a fresh one
      if (m.housed !== undefined) { const f = sought.get('form ' + m.housed); sought.delete('form ' + m.housed); if (f) f(m); return; }
      if (m.village !== undefined) { const f = sought.get('village'); sought.delete('village'); if (f) f(m); return; }
      if (m.township !== undefined) { const f = sought.get('township'); sought.delete('township'); if (f) f(m); return; }
      if (m.census !== undefined) { const f = sought.get('census ' + m.census); sought.delete('census ' + m.census); if (f) f(m.text); return; }
      if (m.vistas !== undefined) { const f = sought.get(m.vistas); sought.delete(m.vistas); if (f) f(m.list); return; }
      if (m.opened !== undefined) { came_(`maps of ${names[m.opened]}, worker ${w.id}`); open[m.opened] = (open[m.opened] || 0) + 1; if (greens.has(m.opened)) w.postMessage({ verdure: m.opened, years: greens.get(m.opened) }); return; }
      if (m.failed !== undefined) { const b = m.failed; miss(`maps of ${names[b]}, worker ${w.id}`, m.why, () => { if (opens.has(b) && pool.includes(w)) w.postMessage(opens.get(b)); else came_(`maps of ${names[b]}, worker ${w.id}`); }, () => M._world_bare(b)); return; }
      if (m.dropped) { const t = flying.get(m.dropped); if (t) { landed(w, t.m); if (!t.off && !m.broken) give(w, t.m); } return; }      // wanted again in the meantime: once more
      if (m.grow && m.later) { landed(w, m); without.set(m.key, (without.get(m.key) || 0) + 1); return; }      // the layer asks again within twenty seconds
      if (m.grow) { landed(w, m); without.delete(m.key); if (m.whole === false) loose.set(m.key, { body: m.body, grow: m.grow, face: m.face, level: m.level, x: m.x, y: m.y }); else loose.delete(m.key); const name = new TextEncoder().encode(m.grow + '\0'), b = new Uint8Array(m.bytes); heap(name, l => heap(b, p => M._world_give(l, m.body, m.face, m.level, m.x, m.y, p, b.length))); spent(b); return; }
      landed(w, m); if (m.later) return;      // the net is silent: asked for again in a while
      w.fresh = w.fresh || m.heap; view.ms = view.ms ? view.ms * .95 + m.ms * .05 : m.ms;
      arrived.push([m, w]);
    };
    return w;
  };
  // The list of towns: no worker opens the Earth without it, and each asked for it only once it had the maps.
  if (o.start === 'earth' && o.heights) archive.ask({ dead: true }, 0, new URL(o.cities + 'index.bin', location.href).href, 0, null, 0, 45000);
  let light = 0; archive.opening.then(() => { light = Math.max(archive.top, 0); for (const w of [...pool, ...hired]) w.postMessage({ light }); });
  while (pool.length < few) pool.push(hire());
  // Craft: the cards of examples/craft and the daily feed of the working ones (sky.yml). Files go into the engine's own store.
  const veil = {}, rest = { free: 0 }, files = new Map(), shots = new Map(), GM = 6.6743e-11, crafts = [], decks = {};
  // Craft with models of their own in the Solar System's viewer; tools/craft/probes.py turns them into packed GLB files.
  const PROBES = ['iss', 'webb', 'hubble', 'lro'], packed = new Set(PROBES.map(p => `models/${p}.glb`));
  const inflate = async b => { const u = new Uint8Array(b); return u[0] === 31 && u[1] === 139 ? new Response(new Blob([b]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer() : b; };   // some servers unpack it themselves
  const file = name => {
    if (files.has(name)) return files.get(name); files.set(name, 0);
    // The site has no room for the models: `o.models` is the address where they lie, craft/ and places/ (away() of examples/site.py).
    const at = packed.has(name) ? o.craft + name + '.gz' : name.startsWith('traffic/') ? HERE + name : o.models && /^models\/[^/]*\.glb$/.test(name) ? o.models + 'craft/' + name.slice(7) : o.craft + name;
    const ask = (left = 2) => fetch(at).then(r => { if (!r.ok) throw new Error(name + ': ' + r.status); return r.arrayBuffer(); }).catch(async e => { if (!left || / 404$/.test(e.message)) throw e; await new Promise(r => setTimeout(r, left > 1 ? 1500 : 6000)); return ask(left - 1); });
    // Pictures of trains and airliners: opened beside the page, as large as they are wanted, and kept till the scene takes them (Traffic::picture).
    const wide = o.lean || name.endsWith('_f.jpg') && !name.endsWith('/far_f.jpg') ? 1024 : 2048, shoot = () => wide > 1024 ? forCard(at, wide, false) : exact(at, wide);
    (/^traffic\/.*\.jpg$/.test(name) ? shoot().catch(() => new Promise(r => setTimeout(r, 3000)).then(shoot)).then(p => { shots.set(name, p); }) : ask().then(inflate).then(b => { const dir = '/craft/' + name.replace(/[^/]*$/, ''); M.FS.mkdirTree(dir); M.FS.writeFile('/craft/' + name, new Uint8Array(b)); })).then(() => { files.set(name, 1); }).catch(e => { console.warn('world: ' + e.message); files.set(name, -1); }).then(() => M._world_traffic(moving.planes ? 1 : 0, moving.trains ? 1 : 0));      // the scene sleeps four seconds after the last arrival: a model that took longer was not drawn until a touch
    return 0;
  };
  // The forms of a settlement's houses, found by the workers of the ground (AbodeGrown.h): first the one that stands nearest to the camera, two at a time; on a phone one, always by the worker that has told the history: its memory has grown already. The browser keeps them.
  const FORMS = o.lean ? 80 : 400, asks = q => new Promise((ok, no) => { q.onsuccess = () => ok(q.result); q.onerror = () => no(q.error); });
  let shelf = null, growNo = 0; const forms = () => shelf ||= new Promise(ok => { try { const q = indexedDB.open('genesis.forms', 1); q.onupgradeneeded = () => q.result.createObjectStore('forms', { keyPath: 'key' }).createIndex('when', 'when'); q.onsuccess = () => { q.result.onversionchange = () => q.result.close(); ok(q.result); }; q.onerror = () => ok(null); setTimeout(ok, 2000, null); } catch (_) { ok(null); } });
  const formKey = async (seed, rules) => { try { return rules && rules + ' ' + [...new Uint8Array(await crypto.subtle.digest('SHA-1', seed))].map(b => b.toString(16).padStart(2, '0')).join(''); } catch (_) { return null; } };
  const formKept = async key => { const b = key && await forms(); try { return b && ((await asks(b.transaction('forms').objectStore('forms').get(key))) || {}).form; } catch (_) { return null; } };
  const formKeep = async (key, form) => { const b = await forms(); if (b) try { const s = b.transaction('forms', 'readwrite').objectStore('forms'); s.put({ key, form, when: Date.now() }); let over = await asks(s.count()) - FORMS; if (over > 0) s.index('when').openKeyCursor().onsuccess = e => { const c = e.target.result; if (c && over-- > 0) { s.delete(c.primaryKey); c.continue(); } }; } catch (_) {} };
  const grow = async (seeds, rules, still) => {
    let going = 0; const failed = new Map(), keys = seeds.map(seed => seed.length ? formKey(seed, rules) : null), one = async k => {      // the keys at once: where pictures are slow every wait costs one
      const seed = seeds[k], key = await keys[k]; let form = await formKept(key);
      if (!form && still()) {
        const all = pool.filter(w => !w.dead), w = o.lean ? all.at(-1) : all.reduce((a, b) => a && a.jobs <= b.jobs ? a : b, null); if (w) form = await new Promise(ok => { const no = ++growNo, late = setTimeout(() => sought.get('form ' + no)?.({}), 90000); w.jobs++; sought.set('form ' + no, m => { sought.delete('form ' + no); clearTimeout(late); w.jobs--; ok(m.form); }); w.postMessage({ house: no, seed }); });
        if (form && key) formKeep(key, form);
      }
      if (!still()) return void M._world_settle_form(k, 0, 0);      // the same town may have been put again meanwhile: nobody would ask for this form any more
      if (form && heap(form, a => M._world_settle_form(k, a, form.length))) return; failed.set(k, (failed.get(k) || 0) + 1); if (failed.get(k) < 3) M._world_settle_form(k, 0, 0); else console.warn('form of a house: none');
    };
    // Pictures send the forms to the card: with the page hidden there are none, and what is grown would pile up in memory, 40 MB of a city.
    while (still()) { const k = going < (o.lean ? 1 : 2) && !document.hidden ? M._world_settle_wants() : -1; if (k >= 0 && seeds[k] && seeds[k].length) { going++; one(k).catch(e => console.warn('form of a house: ' + e.message)).finally(() => { going--; }); } else await new Promise(ok => setTimeout(ok, going ? 60 : 500)); }
  };
  const heapText = (s, call) => heap(new TextEncoder().encode(s + '\0'), call);
  /// What goes round the planets as points (Swarm.h): satellites of today's feed or of the snapshot in solar/, and moons without a body of their own.
  const swarms = {};
  async function circle() {
    const put = (body, rows, epoch, j2, names, old, ids) => { if (!rows.length) return; const n = heap(new Uint8Array(new Float32Array(rows).buffer), p => M._world_swarm(names_(body), p, rows.length / 8, epoch, j2)); if (n >= 0) swarms[n] = { names, old, ids }; if (ids) ids.forEach((id, i) => { if (names_(id) >= 0) M._world_swarm_drop(n, i); }); }, names_ = id => names.indexOf(id);
    const orbits = await json(o.solar + 'orbits.json'), J2 = 1.08262668e-3, TAU = 2 * Math.PI, R = Math.PI / 180;
    for (const [host, rows] of Object.entries(orbits.hosts)) if (host !== 'sun' && names_(host) >= 0) {
      const out = [], called = [], ids = [];
      for (const [id, name, a, e, M0, n, px, py, pz, qx, qy, qz, km, kind] of rows) {
        if (kind === 'craft' || names_(id) >= 0) continue;
        const P = [pz, px, py], Q = [qz, qx, qy], W = [P[1] * Q[2] - P[2] * Q[1], P[2] * Q[0] - P[0] * Q[2], P[0] * Q[1] - P[1] * Q[0]], flat = Math.hypot(W[0], W[1]) < 1e-6;
        out.push(a, e, Math.acos(Math.max(-1, Math.min(1, W[2]))), flat ? 0 : Math.atan2(W[0], -W[1]), flat ? Math.atan2(P[1], P[0]) : Math.atan2(P[2], Q[2]), M0 * R, n * R, (kind === 'inner' || kind === 'regular' ? 7 : W[2] >= 0 ? 8 : 9) + .99 * Math.min(1, (km || 1) / 60)); called.push(name); ids.push(id);
      }
      put(host, out, orbits.jd, 0, called, false, ids);
    }
    if (names_('earth') < 0) return;
    const live = o.live ? await json(o.live).catch(() => null) : null, now = live && live.satellites && Math.abs(Date.now() / 864e5 + 2440587.5 - live.satellites.jd) < 6 ? live.satellites : null;
    const list = async (url, epoch, old, from) => {
      const [bin, text] = await Promise.all([fetch(url + 'satellites.bin'), fetch(url + 'satellites.txt')]); if (!bin.ok || !text.ok) throw new Error('satellites'); const d = new DataView(await bin.arrayBuffer()), all = (await text.text()).split('\n'), rows = [], called = [], u = (i, k) => d.getUint16(i * 16 + 4 + k * 2, true) / 65535;
      for (let i = 0; i < d.byteLength / 16; i++) { const kind = d.getUint8(i * 16 + 14), a = d.getFloat32(i * 16, true); if (kind < from || kind > 6) continue; rows.push(a, u(i, 0), u(i, 1) * Math.PI, u(i, 2) * TAU, u(i, 3) * TAU, u(i, 4) * TAU, 86400 * Math.sqrt(398600.4418 / 6378.137 ** 3) * a ** -1.5, kind + .99 * d.getUint8(i * 16 + 15) / 255); called.push(all[i]); }
      put('earth', rows, epoch, J2, called, old);
    };
    // Today's list holds what works; the dead and the debris come from the snapshot.
    if (now) await list(o.live.replace(/[^/]*$/, ''), now.jd, false, 0).then(() => list(o.solar, orbits.satellitesJd, true, 4), () => list(o.solar, orbits.satellitesJd, true, 0)); else await list(o.solar, orbits.satellitesJd, true, 0);
  }
  async function fleet() {
    const [index, live] = await Promise.all([json(o.craft + 'index.json'), o.live ? json(o.live).catch(() => null) : null]);
    await Promise.all(Object.keys(index).map(async id => {
      const body = names.indexOf(id); if (body < 0) return; const cards = await json(o.craft + id + '.json'), f = scene.files[id].facts; for (const c of cards.craft) if (!c.model && PROBES.includes(c.live)) c.model = c.live;
      if (f.gravityMs2) M._world_gravity(body, f.gravityMs2); heapText(JSON.stringify(cards), p => M._world_cards(body, (f.massKg || 0) * GM, id === 'sun' ? 1 : 0, f.pressurePa > 100 ? 0 : 1, p)); for (const c of cards.craft) crafts.push({ ...c, body: id }); decks[body] = crafts.filter(c => c.body === id);
      for (const t of live && live.craft[id] || []) if (t.els.length) { const rows = new Float64Array(t.els.flat()), g = (f.massKg || 0) * GM; heapText(t.id, n => heap(new Uint8Array(rows.buffer), p => M._world_track(body, n, g, t.from, t.step, id === 'earth' ? 1 : 0, t.els.length, p))); }
    }));
  }
  const text = s => { const b = new TextEncoder().encode(s + '\0'); return heap(b, p => M._world_scene(p)); };
  const owed = new Set(); let shown = false;      // shown: the first picture stands
  // Pictures that may have alpha go by exact(): Safari's canvas returns their colours brighter, and the slopes of a material lean.
  const soft = url => !/\.(webp|png)(\?|$)/.test(url), taken = async url => { const r = await grab(url); if (!r.ok) throw new Error(url + ': ' + r.status); return r.blob(); };
  const pixels = async (url, most = 1 << 20) => { if (!soft(url)) return exact(url, most); return drawn(await taken(url), most); };
  const drawn = async (file, most) => { if (shown) try { return await opener({ blob: file, most, soft: true }); } catch (e) { /* the page does it itself */ } const im = await createImageBitmap(file, { premultiplyAlpha: 'none', colorSpaceConversion: 'none' }), c = document.createElement('canvas'), k = Math.min(1, most / im.width); c.width = im.width * k; c.height = im.height * k; const g = c.getContext('2d', { willReadFrequently: true }); g.drawImage(im, 0, 0, c.width, c.height); const out = g.getImageData(0, 0, c.width, c.height); im.close(); c.width = c.height = 1; return out; };
  // A canvas keeps colour multiplied by alpha: the dense rings, nearly closed to light, would lose theirs. WebGL gives the bytes as they are.
  /// The bytes of a file, `tell` hears the share that has come. A line that says nothing for twenty seconds is given up.
  const fetched = async (url, tell) => {
    const stop = new AbortController(); let still = setTimeout(() => stop.abort(new Error(url + ': no answer')), 20000), got = 0; const parts = [];
    try {
      const r = await fetch(url, { signal: stop.signal }); if (!r.ok) throw new Error(url + ': ' + r.status); const all = +r.headers.get('content-length') || 0, from = r.body.getReader();
      for (;;) { const { done, value } = await from.read(); clearTimeout(still); if (done) break; still = setTimeout(() => stop.abort(new Error(url + ': no answer')), 20000); parts.push(value); got += value.length; if (tell && all) tell(Math.min(got / all, .99)); }
    } finally { clearTimeout(still); }
    const b = new Uint8Array(got); let at = 0; for (const p of parts) { b.set(p, at); at += p.length; } return b.buffer;
  };
  // A picture is opened away from the page: reading it back holds whoever asks for 20 to 50 ms, and dozens come on the way down to a world.
  // made: gives the worker; it is let go when it has had nothing to do for `rest` ms.
  const aside = (made, rest) => {
    let w = null, n = 0, dead = false, end = 0; const wait = new Map(), fail = e => { dead = true; if (w) w.terminate(); w = null; for (const [, no] of wait.values()) no(e); wait.clear(); };
    return m => new Promise((ok, no) => {
      if (dead || !window.OffscreenCanvas) return no(new Error('no worker for pictures'));
      if (!w) try {
        w = made(); w.onerror = () => fail(new Error('the worker for pictures failed'));
        w.onmessage = e => { const q = wait.get(e.data.n); wait.delete(e.data.n); if (!q) return; if (!wait.size) end = setTimeout(() => { if (w) w.terminate(); w = null; }, rest); if (e.data.why) q[1](new Error(e.data.why)); else q[0](e.data); };
      } catch (e) { return no(e), fail(e); }
      clearTimeout(end); wait.set(++n, [ok, no]); w.postMessage({ ...m, n });
    });
  };
  const written = text => { const u = URL.createObjectURL(new Blob([text], { type: 'text/javascript' })), w = new Worker(u); setTimeout(() => URL.revokeObjectURL(u), 10000); return w; };
  const opener = aside(() => written(`(${opens_})((${reads_})(${smaller}));`), 4000);
  /// A picture together with its levels packed for the card, {width, height, data, packed}, for lend(). src: an address or {data, width, height}; keep: the pixels too are wanted.
  /// Where the card knows no packing, the picture is narrower than 1024 or the worker fails, there are only the pixels and the scene does the rest.
  const presser = aside(() => { const w = written(`(${presses_})((${reads_})(${smaller}), ${cuts_}, ${squares_});`); w.postMessage({ wasm: groundReady, at: new URL(HERE, location.href).href, pair: PAIR, etc: M._world_presses() === 2 ? 1 : 0 }); return w; }, o.lean ? 300 : 4000), press = async m => { await groundCode.catch(() => {}); return presser(m); };
  const forCard = async (src, most = 1 << 20, keep = true, tall = false) => {
    if (typeof src !== 'string') { if (src.width < 1024 || !M._world_presses()) return src; try { return { ...src, packed: (await press({ data: src.data, width: src.width, height: src.height })).packed }; } catch (e) { return src; } }
    if (!M._world_presses()) return pixels(src, most); const file = await taken(src);
    try { return await press({ blob: file, most, soft: soft(src), keep, tall }); } catch (e) { return soft(src) ? drawn(file, most) : unfold(file, most); }
  };
  /// call(address of the pixels) with the packed levels lying ready for the scene (Bc7::ready). The packed ones are spent with it; `own`: so are the pixels, nobody else holds them.
  const lend = (p, call, own = false) => { try { return lent(p, call); } finally { if (p.packed) spent(p.packed); if (own && p.data) spent(p.data); } };
  const lent = (p, call) => { const run = () => p.data ? heap(p.data, call) : call(0); return p.packed ? heap(p.packed, q => { M._world_pressed(p.width, p.height, q, p.packed.length); try { return run(); } finally { M._world_pressed(0, 0, 0, 0); } }) : run(); };
  let bench = null;      // one context for all pictures: a browser allows few
  const exact = async (url, most = 1 << 20) => unfold(await taken(url), most);
  const unfold = async (file, most) => { if (shown) try { return await opener({ blob: file, most }); } catch (e) { /* the page does it itself */ } return smaller(await opened(file), most); };
  // Decoded by a card of its own beside the scene's, and fetched back without waiting for it: on a phone readPixels() held the page four seconds of a landing.
  const opened = async file => {
    const im = await createImageBitmap(file, { premultiplyAlpha: 'none', colorSpaceConversion: 'none' }); if (bench && bench.g.isContextLost()) bench = null;
    const drawn = () => { const c = Object.assign(document.createElement('canvas'), { width: im.width, height: im.height }).getContext('2d', { willReadFrequently: true }); c.drawImage(im, 0, 0); im.close(); return c.getImageData(0, 0, c.canvas.width, c.canvas.height); };
    if (!bench) { const g = document.createElement('canvas').getContext('webgl2');
      if (!g) return drawn();
      g.canvas.width = g.canvas.height = 1; bench = { g, n: 0, into: g.createFramebuffer() }; }
    if (Math.max(im.width, im.height) > bench.g.getParameter(bench.g.MAX_TEXTURE_SIZE)) return drawn();      // past.webp is 16128 high, many cards stop at 8192: the Earth of the past had no land there
    const b = bench, g = b.g, wide = im.width, high = im.height, data = new Uint8Array(wide * high * 4), t = g.createTexture(), p = g.createBuffer(); b.n++; clearTimeout(b.end);
    g.bindTexture(g.TEXTURE_2D, t); g.texImage2D(g.TEXTURE_2D, 0, g.RGBA, g.RGBA, g.UNSIGNED_BYTE, im); im.close(); g.bindFramebuffer(g.FRAMEBUFFER, b.into); g.framebufferTexture2D(g.FRAMEBUFFER, g.COLOR_ATTACHMENT0, g.TEXTURE_2D, t, 0);
    g.bindBuffer(g.PIXEL_PACK_BUFFER, p); g.bufferData(g.PIXEL_PACK_BUFFER, data.length, g.STREAM_READ); g.readPixels(0, 0, wide, high, g.RGBA, g.UNSIGNED_BYTE, 0); const s = g.fenceSync(g.SYNC_GPU_COMMANDS_COMPLETE, 0); g.flush();
    for (let i = 0; i < 400 && g.getSyncParameter(s, g.SYNC_STATUS) !== g.SIGNALED && !g.isContextLost(); i++) await new Promise(f => setTimeout(f, i < 20 ? 8 : 25));
    g.bindBuffer(g.PIXEL_PACK_BUFFER, p); g.getBufferSubData(g.PIXEL_PACK_BUFFER, 0, data); g.bindBuffer(g.PIXEL_PACK_BUFFER, null); g.deleteSync(s); g.deleteBuffer(p); g.deleteTexture(t); const lost = g.isContextLost();
    if (!--b.n) b.end = setTimeout(() => { if (b.n) return; if (bench === b) bench = null; const lose = g.getExtension('WEBGL_lose_context'); if (lose) lose.loseContext(); }, 4000);
    if (lost) throw new Error('the card is gone'); return { data, width: wide, height: high };
  };
  // A photo of a whole world: packed by the worker and handed over at once. Where that can not be it goes over in squares, half the size where memory is short.
  const photo = async (body, url, first) => {
    const file = await taken(url), most = Math.min(SPARE || o.lean && (navigator.deviceMemory || 8) < 6 ? 2048 : o.lean || (navigator.deviceMemory || 8) < 8 ? 4096 : 8192, first ? 4096 : 8192);
    if (M._world_presses()) try { const p = await press({ blob: file, most, photo: true }); await gently(() => lend(p, () => M._world_photo(body, p.width, p.height, 0, 0, p.width, p.height, 0))); return; } catch (e) { /* the page does it itself */ }
    // Until the first picture stands there is nothing to hold up, so more of it goes in one turn.
    let t = performance.now();
    await squares_(cuts_, document.createElement('canvas'), file, most, (w, h, x, y, a, b, data) => { heap(data, p => M._world_photo(body, w, h, x, y, a, b, p)); if (performance.now() - t > (shown ? 6 : 40)) return new Promise(f => setTimeout(f, 0)).then(() => { t = performance.now(); }); });
  };
  // Trees: models and pictures of plants/, each once for all planets.
  const plants = {}, once = (name, load) => plants[name] || (plants[name] = load().catch(e => { delete plants[name]; throw e; }));
  const etc = async url => { const r = await fetch(url); if (!r.ok) throw new Error(url + ': ' + r.status); return new Uint8Array(await new Response(r.body.pipeThrough(new DecompressionStream('deflate'))).arrayBuffer()); };
  // The model of a plant made here is a megabyte or two and has no file to come from again: on a phone the page keeps it packed for whoever comes near.
  const herbarium = new Map(), press_ = async (name, bin) => { herbarium.set(name, await new Response(new Blob([bin]).stream().pipeThrough(new CompressionStream('deflate'))).blob()); };
  const treeFile = name => herbarium.has(name) ? new Response(herbarium.get(name).stream().pipeThrough(new DecompressionStream('deflate'))).arrayBuffer() : fetch(HERE + 'plants/' + name + '.bin').then(r => { if (!r.ok) throw new Error(name + ': ' + r.status); return new Response(r.body.pipeThrough(new DecompressionStream('deflate'))).arrayBuffer(); });
  // On a phone the models of trees and animals are opened one after another, whatever came first: a heap never gets smaller, and nine trees and three animals unpacked side by side
  // had left it fifty megabytes larger for good (the way down to the dinosaurs, Dec 25 2026). A computer opens them all at once.
  let last = Promise.resolve(); const inTurn = f => { if (!o.lean) return f(); const p = last.then(f); last = p.catch(() => {}); return p; };
  const limbs = async name => { while (await gently(() => heapText(name, n => { const t = performance.now(); let left; do left = M._world_wood_more(n); while (left && canvas.getContext('webgl2').calm && performance.now() - t < 5); return left; }))); };
  async function woods(body) {
    const all = M.UTF8ToString(M._world_wood(body)).split(',').filter(Boolean), grown = all.filter(n => n.startsWith('gen:')), names = all.filter(n => !n.startsWith('gen:')); if (!all.length) return;
    if (!names.length) return sprout(body, grown);
    const list = await once('plants.json', () => json(HERE + 'plants/plants.json'));
    await Promise.all(names.map(name => once(name, async () => {
      const q = list[name]; if (!q) throw new Error('no tree ' + name);
      await inTurn(async () => {
      const [bin] = await Promise.all([treeFile(name),
        ...[q.leaves, q.relief, q.bark].map(p => once(p + '.webp', async () => {
          if (M._world_packs()) {      // for a phone packed by tools/world/etc.py: "ETC2", side and count, then the levels
            const b = await etc(HERE + 'plants/' + p + '.etc'), side = b[4] | b[5] << 8;
            return gently(() => heapText(p, n => heap(b.subarray(8), a => M._world_wood_packed(n, side, a, b.length - 8, p === q.bark ? 1 : 0)))).finally(() => spent(b));
          }
          const i = await pixels(HERE + 'plants/' + p + '.webp', o.lean ? 1024 : undefined);      // whole they are 22 megabytes each with their smaller copies
         await gently(() => heapText(p, n => heap(i.data, a => M._world_wood_picture(n, i.width, i.height, a, p === q.bark ? 1 : 0)))); }))]);
      await gently(() => heapText(JSON.stringify({ name, ...q }), t => heap(new Uint8Array(bin), a => M._world_wood_model(t, a, bin.byteLength))));
      await limbs(name);      // a mesh in a picture, a few milliseconds of them while the eye rests
      });
    })));
    M._world_wood_start(body); if (grown.length) await sprout(body, grown, true);      // under trees that have files: these stand already
  }
  /// Plants grown on the spot, one after another in the worker that makes the animals: the main trees first. The wood stands as soon as there are three of them,
  /// till then the ground has its colour; the others join it. One that fails is left out, but for the main tree.
  async function sprout(body, names, under = false) {
    const first = Math.min(3, names.length), ahead = nests.length + 1, sown = [];      // the next ones grow while this one goes to the card; no more of them, each is fifteen megabytes
    const sow = i => { const name = names[i]; if (sown[i] || !name || plants[name]) return; const [, of, , kind] = name.split(':'), plant = herbals.get(of); if (!plant) return; (sown[i] = breed({ plant, kind: +kind, size: o.lean ? 512 : 1024, variants: o.lean ? 2 : 3 })).catch(() => {}); };
    for (const [i, name] of names.entries()) {
      try {
        for (let k = 0; k < ahead; ++k) sow(i + k);
        await once(name, async () => {
          sow(i); if (!sown[i]) throw new Error('no such planet ' + name);
          const { bin, pictures, sides } = await sown[i], parts = ['-leaves', '-relief', '-rind', '-ridges'].map(k => name + k);
          for (const [k, p] of parts.entries()) await gently(() => heapText(p, n => heap(pictures[k], a => M._world_wood_picture(n, sides[k], sides[k], a, k > 1 ? 1 : 0))));
          await gently(() => heapText(JSON.stringify({ name, leaves: parts[0], relief: parts[1], bark: parts[2], rind: parts[3] }), t => heap(bin, a => M._world_wood_model(t, a, bin.byteLength))));
          await limbs(name); if (o.lean) await press_(name, bin);
        }); sown[i] = null;
      } catch (e) { sown[i] = null; if (!i && !under) throw e; console.warn('world: ' + name + ': ' + e.message); }
      if (i + 1 >= first && ((i + 1 - first) % 4 === 0 || i + 1 === names.length)) M._world_wood_start(body);
    }
  }
  // The maps of a body stand in every worker, tens of megabytes each: those nobody has asked about for a while go, and come again when needed.
  const used = {}, jobs = {}, coming_ = {}, big = o.lean ? 2048 : 1 << 20;
  // A rocky planet of the catalogue, made here from its numbers (worlds.json): info is its globe.json, relief and pictures go to the workers as those of
  // pack() do, clouds are RGB, the channels of cloud-layer.jpg. A worker of its own, which takes its memory along when it is done.
  const imagine = (numbers, width = o.lean ? 512 : 1024) => new Promise((ok, no) => {
    const w = digger(), end = f => x => { w.terminate(); f(x); };
    w.onmessage = e => e.data.why ? end(no)(new Error(e.data.why)) : end(ok)(e.data); w.onerror = e => end(no)(new Error(e.message)); w.postMessage({ imagine: numbers, width });
  });
  // One worker takes the files apart for all.
  const pack = (body, relief, pictures, zipped = false) => new Promise((ok, no) => { const w = pool.filter(w => !w.dead).reduce((a, b) => a && a.jobs <= b.jobs ? a : b, null); if (!w) return no(new Error('no ground worker')); packs.set(body, Object.assign(m => m.why ? no(new Error(m.why)) : ok({ relief: m.relief, pictures: m.pictures }), { w })); w.postMessage({ pack: body, relief, pictures, zipped, most: big }); });
  const again = body => { const t = setInterval(() => { if (open[body] === undefined) return clearInterval(t); if (open[body] < pool.length || deepen === body) return; clearInterval(t); for (const q of waiting.splice(0)) if (q[0] === body) page.wish(...q); else waiting.push(q); }, 30); };
  // Once: a globe made in the page opens at once, and a second opening would leave more answers than workers, so that no tile were ever asked again.
  let started; const engine = new Promise(ok => { started = ok; });
  const maps = body => open[body] !== undefined && !coming_[body] ? Promise.resolve() : coming_[body] = coming_[body] || (async () => {
    used[body] = performance.now(); tidy();
    const b = scene.bodies[body], id = names[body];
    if (b.look === 'rock') {
      const entry = scene.files[id], shape = entry.view.axes ? null : await fetch(o.solar + id + '/shape.bin'); if (shape && !shape.ok) throw new Error(id + '/shape.bin: ' + shape.status);
      const mesh = shape ? await shape.blob() : new Blob([]), r = entry.view.map === false ? null : await fetch(o.solar + id + '/color.jpg'), picture = r && r.ok ? await r.blob() : null;
      const q = await pack(body, mesh, [null, null, picture]); tell({ open: body, rock: true, json: JSON.stringify(entry), ...q });
    } else {
      const u = globes[body]; if (!u) return; if (peaksOf(id)) fetch(peaksOf(id) + 'heights.json', { cache: 'force-cache' }).then(r => r.arrayBuffer()).catch(() => {});      // the workers ask for it once the maps are here: then it lies in the browser
      if (u.ready) { tell({ open: body, deeps: null, json: JSON.stringify(b.info), relief: u.ready.relief, pictures: u.ready.pictures, tracks: null, lola: null, heights: null, cities: null }); open[body] = open[body] || 0; again(body); settled(names[body]); return; } const first = id === o.start && !shown && lighter(u), k = first ? 'first-' : ''; const file = async (n, must) => { const r = await get(u, n); if (r.ok) return r; if (must) throw new Error(n + ': ' + r.status); return null; };
      const all = await Promise.all([file(k + 'height.bin', true), file(k + 'life.jpg'), file(k + 'ground.jpg'), b.info.color === 'measured' ? file('color.jpg') : null]), [relief, ...pictures] = await Promise.all(all.map(p => p && p.blob())), q = await pack(body, relief, pictures, true);
      // The depths of the wrecks need the engine, the workers open the maps without waiting for it; no tile is asked for before they have both.
      if (id === 'earth') { deepen = body; engine.then(wrecks).then(({ deeps }) => { const m = opens.get(body); if (deeps && m) { m.deeps = deeps; tell({ sink: body, deeps }); } }).finally(() => { deepen = null; }); }
      if (first) coarse = body;
      tell({ open: body, deeps: null, json: JSON.stringify(first ? { ...b.info, width: b.info.width / 2 } : b.info), ...q, rough: first, tracks: o.tracks[id] ? new URL(o.craft + o.tracks[id], location.href).href : null, lola: peaksOf(id), heights: o.heights && id === 'earth' ? new URL(o.heights, location.href).href : null, cities: new URL(o.cities, location.href).href });
    }
    open[body] = open[body] || 0;
    again(body); settled(names[body]);
  })().finally(() => { delete coming_[body]; });
  /// The first picture stands: the whole maps come behind it, each worker changes its own, and the tiles made from the lighter ones are made anew one by one.
  const refine = async () => {
    const body = coarse, id = names[body], u = globes[body]; if (body === null) return; const key = 'whole maps of ' + id;
    try {
      const files = await Promise.all(['height.bin', 'life.jpg', 'ground.jpg'].map(async n => { const r = await fetch(u + n); if (!r.ok) throw new Error(n + ': ' + r.status); return r.blob(); })), old = () => opens.get(body);
      if (!old() || !old().rough) { came_(key); coarse = null; rough.clear(); return; }      // let go in the meantime: the next opening takes the whole ones
      const q = await pack(body, files[0], [files[1], files[2], null], true), m = old(); if (!m || !m.rough) { came_(key); coarse = null; rough.clear(); return; }
      const next = { ...m, json: JSON.stringify(scene.bodies[body].info), relief: q.relief, pictures: [q.pictures[0], q.pictures[1], m.pictures[2]], rough: false }; opens.set(body, next); came_(key);
      for (const w of [...pool, ...hired]) { refining.add(w); w.postMessage({ ...next, again: true }); } setTimeout(finer, 15000);
    } catch (e) { miss(key, e, refine, () => { coarse = null; rough.clear(); }); }
  };
  /// Places of disasters: their file, and the measured depths the workers lay the bed at.
  const wrecks = () => sunk = sunk || (async () => {
    const body = names.indexOf('earth'), none = { deeps: null }; if (body < 0 || !o.places) return none;
    try { const t = await (await grab(o.places + 'earth.json')).text(); view.places = JSON.parse(t).places; heapText(t, p => M._world_places(body, p)); } catch (e) { console.warn('world: places: ' + e.message); return none; }
    const n = M._malloc(4), p = M._world_wreck_deeps(n) >> 3, c = M.HEAP32[n >> 2]; M._free(n); return { deeps: M.HEAPF64.slice(p, p + c * 4) };
  })();
  // The workers let go of the maps of a body nobody has looked at for a while: a phone keeps none, a computer the last one.
  const tidy = () => {
    const now = performance.now(), v = window.GenesisWorld.view, here = v ? names.indexOf(v.state().body) : 0, idle = Object.keys(open).filter(b => +b !== here && open[b] === pool.length && !(jobs[b] > 0) && used[b] < now - 8000).sort((a, b) => used[a] - used[b]);
    while (idle.length > (o.lean ? 0 : 1)) { const b = +idle.shift(); delete open[b]; for (const [k, t] of loose) if (t.body === b) loose.delete(k); tell({ close: b }); }
  };
  setInterval(tidy, 4000); setInterval(() => { const v = window.GenesisWorld.view; if (v) crew(!o.lean && performance.now() < bound.until ? Math.min(v.state().altitude, bound.high) : v.state().altitude); }, 400);
  const chart = body => { const key = 'maps of ' + names[body]; return maps(body).then(() => came_(key), e => miss(key, e, () => names[body] ? chart(body) : came_(key), () => M._world_bare(body))); };
  const there = body => { used[body] = performance.now(); if (open[body] === undefined && !missed.has('maps of ' + names[body])) chart(body); return open[body] === pool.length && deepen !== body; };
  // What the workers have in hand, each thing once.
  const without = new Map();      // how often a tile of a layer came back for want of measured heights; the third time the map alone does
  const flying = new Map(), give = (w, m) => {
    if (w.off) w = pool.find(w => !w.off) || w;
    m.key = [m.grow || '', m.body, m.face, m.level, m.x, m.y].join(); const t = flying.get(m.key); if (t) { if (t.off) { t.off = false; t.w.postMessage({ keep: m.key, rank: m.rank }); } return; }
    m.rough = without.get(m.key) > 2; flying.set(m.key, { w, m, off: false }); w.jobs++; jobs[m.body] = (jobs[m.body] || 0) + 1; w.postMessage(m);
  }, landed = (w, m) => { flying.delete(m.key); w.jobs--; jobs[m.body]--; if (m.heap) w.heap = m.heap; };
  const page = {
    lean: !!o.lean, pixels: o.pixels || (SPARE ? TOUCH ? 5e5 : 1.5e6 : o.lean ? 1.2e6 : 3e6),
    room: () => pool.length * (net() ? 8 : 3) - pool.reduce((n, w) => n + w.jobs, 0),
    /// draft: only to be stepped over on the way to finer tiles, a few wide pieces of measured heights are enough for it.
    wish(body, face, level, x, y, rank = 0, draft = 0) { if (!there(body)) return waiting.push([body, face, level, x, y, rank, draft]);
      // Under a tile whose heights came one that lacks its own waits, and so does a second try of one drawn without them.
      const up = { body, face, level: level - 1, x: x >> 1, y: y >> 1 };
      give(hand(face, level, x, y), { body, face, level, x, y, rank, draft, hold: poor.has(name({ body, face, level, x, y })) || (level > 3 && !poor.has(name(up))) }); },
    grow(layer, body, face, level, x, y, rank = 0) { if (!there(body)) return false; const w = layer === 'cities' && (face > 3 && face < 6 || face === 9) ? pool[face === 5 && !level ? ((x >> 2) * 31 + (y >> 2)) % pool.length : (x * 31 + y) % pool.length] : pool.reduce((a, b) => b.jobs < a.jobs ? b : a); give(w, { grow: layer, body, face, level, x, y, rank, draft: layer === 'pack' && level < 9 ? 1 : 0 }); return true; },
    /// It has left the picture. The worker says so when it has let go; if it is wanted again before that, it stays.
    drop(layer, body, face, level, x, y) { const t = flying.get([layer, body, face, level, x, y].join()); if (t && !t.off) { t.off = true; t.w.postMessage({ drop: t.m.key }); } else if (!t) for (let i = waiting.length; i-- > 0;) if (!layer && waiting[i].slice(0, 5).join() === [body, face, level, x, y].join()) waiting.splice(i, 1); },
    /// Soles in the dust: every worker presses the same walk.
    tread(body, lat, lon, begins) { tell({ tread: body, lat, lon, begins }); },
    /// The print of a heavy foot (planet/Tracks.h paw()); size 0 takes all of them away.
    paw(body, lat, lon, heading, hind, side, size, count) { tell({ paw: body, lat, lon, heading, hind, side, size, count }); },
    /// The ice of the sea changes with the season; a worker that comes later opens the body with it.
    frozen(body, ice, wide) { const m = opens.get(body); ices[body] = { ice, wide }; if (m) m.cold = ices[body]; tell({ frozen: body, ice, wide }); },
    /// Models of the sea come one by one, long before the water is reached.
    async model(file) {
      const name = new TextEncoder().encode(file + '\0');
      try {
        if (file.startsWith('sea:')) {      // of an invented planet: made here (SeaMade.h)
          const [, id, kind] = file.split(':'), own = pools[id]; if (!own) throw new Error(file + ': no such planet'); const { parts, width, height } = await breed({ waters: own.numbers, kind: parseInt(kind), lean: !!o.lean });
          await gently(() => heap(name, n => heap(parts[0], q => heap(parts[1], a => heap(parts[2], d => M._world_model(n, q, parts[0].length, width, height, a, width, height, d)))))); return;
        }
        const [r, p, s] = await Promise.all([fetch(o.sea + file + '.bin'), pixels(o.sea + file + '.webp'), pixels(o.sea + file + '.r.webp').catch(() => ({ data: new Uint8Array(4), width: 0, height: 0 }))]); if (!r.ok) throw new Error(file + '.bin: ' + r.status);
        const b = new Uint8Array(await new Response(r.body.pipeThrough(new DecompressionStream('deflate'))).arrayBuffer());
        await gently(() => heap(name, n => heap(b, q => heap(p.data, a => heap(s.data, d => M._world_model(n, q, b.length, p.width, p.height, a, s.width, s.height, d))))));
      } catch (e) { console.warn('world: ' + e.message); heap(name, n => M._world_model(n, 0, 0, 0, 0, 0, 0, 0, 0)); }
    },
    /// What lies on the bed of the sea: the light twin of a model or the whole one. Small surfaces come with the first of them, the fine ones and
    /// the shapes of rust after it, so that there is something to look at as early as possible.
    async wreck(name, whole) {
      hulls = hulls || (async () => {
        const text = await fetched(o.wreck + 'skin.json').then(b => new TextDecoder().decode(b)), all = heapText(text, p => M.UTF8ToString(M._world_wreck_skins(p))).split(',').filter(Boolean), done = {};
        const skin = async (n, i, small) => { const [form, look] = await Promise.all(['form', 'look'].map(k => exact(o.wreck + n + '_' + k + (small ? '_small' : '') + '.webp'))); heap(form.data, f => heap(look.data, l => M._world_wreck_skin(i, f, l, form.width))); };
        return (lime, small) => done[[lime, small]] = done[[lime, small]] || Promise.all(all.map((n, i) => i > 4 === lime && skin(n, i, small))).catch(e => { delete done[[lime, small]]; throw e; });        // the last three are the lime and the rock of the Lost City
      })().catch(e => { hulls = null; throw e; });
      const lime = name.startsWith('lost-city'), at = came[name] = came[name] || {}, file = (whole ? 'models/' : 'models/light/') + name + '.glb', key = whole ? 'whole' : 'light', quiet = e => console.warn('world: wrecks: ' + e.message);
      for (let turn = 0; ; turn++) try {
        const surfaces = hulls.then(f => f(lime, !whole)).catch(quiet), b = new Uint8Array(await inflate(await fetched(whole && o.models ? o.models + 'places/' + name + '.glb' : o.places + file, k => { at[key] = k; }))); if (!whole) await surfaces;
        if (!heapText(name, n => heap(b, p => M._world_wreck_model(n, +whole, p, b.length)))) throw new Error(file + ' does not open');
        at[key] = 1; if (whole) grown = grown || fetched(o.wreck + 'rusticles.bin').then(q => heap(new Uint8Array(q), p => M._world_wreck_shapes(p, q.byteLength))).catch(e => { grown = null; quiet(e); });
        return;
      } catch (e) { console.warn('world: ' + e.message); at[key] = 0; if (turn > 1 || /does not open|: 404/.test(e.message)) return void heapText(name, n => M._world_wreck_model(n, +whole, 0, 0)); await new Promise(r => setTimeout(r, 1500 * 3 ** turn)); }
    },
    /// The scene gave the hulls and their surfaces back: the next dive brings them anew.
    wreckless() { hulls = null; for (const n of Object.keys(came)) delete came[n]; },
    felled() { for (const n of Object.keys(plants)) if (n !== 'plants.json') delete plants[n]; },
    /// Who lives in the seas: Earth has its list in the module and a measured temperature, other worlds what GENESIS computed.
    async seas(body) {
      try {
        if (names[body] === 'earth' && !view.aged) { const j = await json(o.sea + 'surface.json'), t = Uint8Array.from(atob(j.t), c => c.charCodeAt(0)); heap(t, p => M._world_surface(body, j.w, j.h, p, j.scale, j.low)); return; }
        const id = names[body]; if (typeof globes[body] !== 'string') for (let k = 0; !view.wild && k < 100; k++) await new Promise(ok => setTimeout(ok, 300));      // an invented planet: who has animals stands in the table of the beasts
        const own = !view.aged && await pond(id); if (own) { if (own.text && names[body] === id) heap(new TextEncoder().encode(own.text + '\0'), p => M._world_lives(body, p)); return; }
        const r = await get(globes[body], 'sea.json'); if (r.ok) heap(new TextEncoder().encode(seaLines(await r.json()) + '\0'), p => M._world_lives(body, p));
      } catch (e) { console.warn('world: seas: ' + e.message); }
    },
    // Somebody stands in the crown of a tree: its twigs and bark one by one, from the file the browser has.
    async crown(name) { try { const bin = new Uint8Array(await treeFile(name)); if (await gently(() => heapText(name, n => heap(bin, a => M._world_wood_crown(n, a, bin.length))))) await limbs(name + '*'); } catch (e) { console.warn('world: ' + e.message); } },
    need(body, what) { const p = this.fetch(body, what); if (what & 39 && names[body] === o.start) { owed.add(p); p.finally(() => owed.delete(p)); } return p; },      // maps and pictures of a whole ball: the first picture is not one without them
    async fetch(body, what) {
      if (what === 8) return page.seas(body); const key = `${{ 1: 'colour', 2: 'rings', 4: 'clouds and maps', 16: 'materials', 32: 'photo', 64: 'trees', 128: 'small colour', 256: 'fine photo', 512: 'seasons' }[what] || what} of ${names[body] || body}`, id = names[body];
      try { await this.bring(body, what); came_(key); } catch (e) { miss(key, e, () => body < 0 || names[body] === id ? this.fetch(body, what) : came_(key), () => { if (what === 4 && open[body] === undefined) M._world_bare(body); }); }
    },
    async bring(body, what) {
      if (what === 64) return woods(body);
      if (what === 16) {      // materials and stones, once somebody comes down
        stones = stones || (async () => { const b = new Uint8Array(await new Response((await fetch(o.stones)).body.pipeThrough(new DecompressionStream('deflate'))).arrayBuffer()); await gently(() => heap(b, p => M._world_boulders(p, b.length))); })().catch(e => { stones = null; throw e; }); stones.catch(() => {});
        if (!lying) { lying = true; fetched(o.materials + 'lying.bin').then(b => heap(b, p => M._world_lying(p, b.length))).catch(e => { lying = false; console.warn('world: stones of the ground ' + e.message); }); }      // without them the ground is a picture there, as from afar
        layers = layers || fetched(o.materials + 'layers.json').then(b => new TextDecoder().decode(b)).catch(e => { layers = null; throw e; });
        const info = scene.bodies[body].info || { ground: {} }, table = await layers, str = (s, f) => heap(new TextEncoder().encode(s + '\0'), f), names = str(JSON.stringify(info), g => str(table, t => M.UTF8ToString(M._world_materials(body, g, t))));
        // Where moss grows its shoots are needed too (Moss.h), once for all bodies.
        if (!mossy && names.split(' ').includes('moss')) { mossy = true; fetched(HERE + 'plants/moss.bin').then(b => heap(new TextEncoder().encode('moss\0'), n => heap(b, p => M._world_file(n, p, b.length)))).catch(e => { mossy = false; console.warn('world: moss ' + e.message); }); }
        await Promise.all(names.split(' ').filter(Boolean).map(async n => {
          if (M._world_packs()) { const b = await etc(o.materials + n + '.etc'); return gently(() => str(n, a => heap(b.subarray(8), p => M._world_material_packed(body, a, p, b.length - 8)))); }
          const [form, look] = await Promise.all([pixels(o.materials + n + '_form.webp'), pixels(o.materials + n + '_look.webp')]); await gently(() => str(n, a => heap(form.data, f => heap(look.data, l => M._world_material(body, a, f, l))))); }));
        await stones; return;
      }
      if (what === 4) {
        const sky = scene.bodies[body].clouds && typeof globes[body] === 'string' ? pixels(cloudsOf(globes[body]), big) : null; if (sky) sky.catch(() => {});
        await maps(body); if (scene.bodies[body].look === 'rock' || !globes[body] || !scene.bodies[body].clouds) return;
        const u = globes[body], c = u.ready && u.ready.clouds; if (u.ready) { if (!c) return; const a = new Uint8Array(c.width * c.height * 4).fill(255); for (let i = 0, j = 0; i < c.data.length; i += 3, j += 4) { a[j] = c.data[i]; a[j + 1] = c.data[i + 1]; a[j + 2] = c.data[i + 2]; } heap(a, p => M._world_picture(body, 4, c.width, c.height, p)); return; }
        const p = await (sky || pixels(cloudsOf(u), big)).catch(() => pixels(partOf(u, 'clouds.jpg'), big)); heap(p.data, a => M._world_picture(body, 4, p.width, p.height, a)); return;
      }
      if (what === 512) { const b = new Uint8Array(await new Response(new Blob([await fetched(HERE + 'seasons/earth.bin')]).stream().pipeThrough(new DecompressionStream('deflate'))).arrayBuffer()); if (!heap(b, p => M._world_years(p, b.length))) throw new Error('seasons do not open'); return; }
      if (what === 128) { const p = await pixels(partOf(globes[body], 'color.jpg'), 1024); heap(p.data, a => M._world_picture(body, 128, p.width, p.height, a)); return; }
      if (what === 32) return void await photo(body, names[body] === 'earth' && typeof globes[body] === 'string' ? shown ? HERE + 'earth-half.jpg' : facePhoto : partOf(globes[body], 'photo.jpg'), true).catch(() => photo(body, partOf(globes[body], 'photo.jpg'), true)); if (what === 256) return void await photo(body, partOf(globes[body], 'photo.jpg'));
      const p = await (what === 1 ? forCard(await scene.bodies[body].map || o.solar + names[body] + '/color.jpg', big) : scene.bodies[body].ringPicture || exact(o.solar + names[body] + '/rings.png')); await gently(() => lend(p, a => M._world_picture(body, what, p.width, p.height, a)));
    },
    /// The engine sees a kind for the first time: its model is fetched.
    async sharpen(id) { const again = fine.get(id); if (again) try { await again(); } catch (e) { console.warn('world: animal: ' + e.message); } },
    /// The small folk of Clinkers.h, in cloth of two dyes; they lie with the animals.
    /// Who lives in the settlement of folktown(): numbers of the bestiary of their planet, made here as its animals are.
    async townsman(body, who, kind, speed) { const p = view.wild && view.wild.table.planets[names[body]], own = p && p.kinds.find(k => k.clad && k.file.split(':')[2] === String(kind)); (view.townsfolk ||= {})[who] = [body, who, kind, speed]; try { M._world_townsman(who, await view.beast(own ? own.file : `gen:${names[body]}:${kind}`, '', speed)); } catch (e) { console.warn('world: townsman: ' + e.message); } },
    async clinker(coat) { try { M._world_clinker(coat, await view.beast(['clinker.ink', 'clinker.slate'][coat], view.wild ? view.wild.base : o.animals, .48)); } catch (e) { console.warn('world: clinkers: ' + e.message); } },
    async animal(body, kind) { const w = ages.twin && ages.twin.now === body ? ages.twin.wild : view.wild, own = w.table.planets[names[body]].kinds[kind % 1000], k = kind < 1000 ? own : { speed: own.speed, ...own.forms[(kind / 1000 | 0) - 1] }; try { M._world_animal(body, kind, await view.beast(k.file, w.base, k.speed)); } catch (e) { console.warn('world: ' + k.file + ': ' + e.message); } },
    // How thin the clouds are over the picture, read behind the frames.
    veiled(gl, w, h) {
      if (veil.sync) return; veil.pack ||= gl.createBuffer(); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, veil.pack); if (veil.w !== w) gl.bufferData(gl.PIXEL_PACK_BUFFER, w * h * 4, gl.STREAM_READ);
      gl.readPixels(0, 0, w, h, gl.RGBA, gl.UNSIGNED_BYTE, 0); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, null); veil.gl = gl; veil.w = w; veil.h = h; veil.sync = gl.fenceSync(gl.SYNC_GPU_COMMANDS_COMPLETE, 0);
    },
    // Reading back waits until the other process has done all it was sent, so it stands before the work of a frame, never after it.
    before() { lay(); const v = veil, gl = v.gl; if (v.sync && gl.getSyncParameter(v.sync, gl.SYNC_STATUS) === gl.SIGNALED) { gl.deleteSync(v.sync); v.sync = null; v.age = 0; v.thin ||= new Uint8Array(v.w * v.h * 4); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, v.pack); gl.getBufferSubData(gl.PIXEL_PACK_BUFFER, 0, v.thin); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, null);
      let most = 0; for (let i = 3; i < v.thin.length; i += 28) most = Math.max(most, v.thin[i]); M._world_above(v.thin[1] / 85 - 1, v.thin[2] / 255, most / 255); } },
    // A short timer that comes on time says that the page is free; while it works, or stands in a drawing call, the timer is late.
    idle() { if (!rest.on) { rest.on = setInterval(() => { const n = performance.now(); if (n - rest.at < 12) rest.free += n - rest.at; rest.at = n; }, 4); rest.at = performance.now(); } const f = rest.free; rest.free = 0; return f; },
    frame(drawn) { if (city.at && names.indexOf(city.at.id) !== city.body) city_(); if (drawn) veil.age = (veil.age || 0) + 1;
      view.drawn = !!drawn; if (o.onFrame) o.onFrame(view); },
    file,
    /// The pixels of an opened picture in memory of the scene, which frees it; asked for once more, it is fetched anew.
    take(name, size) { const p = shots.get(name); if (!p) return 0; shots.delete(name); files.delete(name); const b = p.packed || p.data, at = M._malloc(b.length); M.HEAPU8.set(b, at); M.HEAP32.set([p.width, p.height, p.packed ? b.length : 0], size >> 2); return at; },
    fail(why) { view.lost = why; console.error('world: ' + why); if (page.no) page.no(new Error(why)); },
    started() { page.ok(); }
  };
  let storm = null;
  const LED = { 'triceratops-macro': 1.077 };      // walkers that no table names: metres a second of their files
  // The pictures of what peoples build with (Matter.h), one after another, once the first of their places is known. A phone does without: 33 MB.
  let stuffed = null; const stuffs_ = () => { if (o.lean) return; stuffed = stuffed || (async () => { for (const n of M.UTF8ToString(M._world_matters()).split(' ').filter(Boolean)) { const [form, look] = await Promise.all([pixels(o.materials + n + '_form.webp'), pixels(o.materials + n + '_look.webp')]); await gently(() => heapText(n, a => heap(form.data, f => heap(look.data, l => M._world_matter(a, f, l))))); } })().catch(e => { stuffed = null; console.warn('world: stuffs of buildings ' + e.message); }); };
  const ages = { turn: 0, now: null, next: null, raf: 0, last: 0, era: null, twin: null, busy: false, late: 0, made: null, high: 0, share: 0, hidden: new Set() }, script = src => new Promise((ok, no) => { const s = document.createElement('script'); s.src = src; s.onload = ok; s.onerror = () => no(new Error(src)); document.head.append(s); });
  // The form of the ship (Destroyer.h) comes with the first body that needs it.
  let form_ = null; const shipForm = () => { form_ = form_ || fetch(HERE + 'destroyer.bin').then(async r => { if (!r.ok) throw new Error(r.status); const b = new Uint8Array(await r.arrayBuffer()), name = new TextEncoder().encode('destroyer\0'); if (!heap(name, n => heap(b, p => M._world_file(n, p, b.length)))) throw new Error('does not open'); }).catch(e => { form_ = null; console.warn('world: destroyer.bin ' + e.message); }); return 1; };
  // Systems of other stars join the scene when somebody asks for a planet of theirs, at their true distances, and stay.
  const scenery = list => text(JSON.stringify({ epoch: scene.epoch, bodies: list.map(({ info, map, ringPicture, sign, assumed, ...b }) => b) })) & (list.some(b => b.look === 'ship') ? shipForm() : 0), coming = {}; let far = null, asked = 0;
  const around = p => [p, ...p.moons || []], within = (q, id) => q.planets.flatMap(around).find(p => p.id === id);      // a planet and its moons
  const systems = () => far = far || json(o.systems).then(s => { for (const q of s.systems) for (const p of [q.star, ...q.star.companions || [], ...q.planets.flatMap(around)]) view.others[p.id] = { name: p.name && p.name.en || p.name, star: q.star.id, variantOf: q.variantOf || null, drawn: q.drawn, gas: p.gas || null }; return s.systems; }, e => { far = null; throw e; });
  let pits = null; const holes = () => pits = pits || json(o.holes).then(s => { for (const q of s.holes) { view.others[q.id] = { name: q.name, star: null, drawn: q.drawn, hole: q }; if (q.star) view.others[q.star.id] = { name: q.star.name, star: q.star.id, drawn: q.drawn, hole: q }; } return s.holes; }, e => { pits = null; throw e; });
  let dead = null; const neutrons = () => dead = dead || json(o.neutrons).then(s => { for (const q of s.neutrons) for (const b of [q, q.mate, ...q.planets || []]) if (b) view.others[b.id] = { name: b.name, star: b === q ? null : q.id, drawn: q.drawn, neutron: q }; return s.neutrons; }, e => { dead = null; throw e; });
  let odd = null; const suns = () => odd = odd || json(o.suns).then(s => { for (const q of s.suns) for (const b of q.bodies) view.others[b.id] = { name: b.name, star: q.id, drawn: q.drawn, sun: q }; return s.suns; }, e => { odd = null; throw e; });
  let lone = null; const rogues = () => lone = lone || json(o.rogues).then(s => { for (const q of s.rogues) view.others[q.id] = { name: q.name, star: null, drawn: q.drawn, gas: q.gas || null, rogue: q }; return s.rogues; }, e => { lone = null; throw e; });
  let crowds = null; const clusters = () => crowds = crowds || json(o.clusters).then(s => { for (const q of s.clusters) view.others[q.id] = { name: q.name, star: null, drawn: q.drawn, spread: true, cluster: q }; return s.clusters; }, e => { crowds = null; throw e; });
  // Any galaxy of galaxies.bin by its address: 'galaxy-m33', 'galaxy-ngc-4565'. What is known of them: galaxies/book.js.
  const book = () => once('galaxies/book.js', () => (window.GenesisGalaxyBook ? Promise.resolve() : script(HERE + 'galaxies/book.js' + PAIR)).then(() => window.GenesisGalaxyBook(o.galaxies)));
  const galaxy = q => { if (q) view.others[q.id] = { name: { ...q, ru: q.ru || q.en, en: q.en || q.ru }, star: null, drawn: [], galaxy: q }; return q; };
  let isle = { row: -1, q: null }, disc_ = -1, held_ = -1;
  const gasJs = async () => { if (!window.GenesisGas) await once('gas.js', () => new Promise((ok, no) => { const s = document.createElement('script'); s.src = HERE + 'gas.js' + PAIR; s.onload = ok; s.onerror = () => no(new Error('gas.js')); document.head.append(s); })); };
  const starJs = async () => { if (!window.GenesisStar) await once('star.js', () => new Promise((ok, no) => { const s = document.createElement('script'); s.src = HERE + 'star.js' + PAIR; s.onload = ok; s.onerror = () => no(new Error('star.js')); document.head.append(s); })); };
  // Four hundred small moons and the far dwarf planets (solar/moons.json, tools/solar/moons.py) are points until somebody goes to one: then it is a body, and stays.
  let small = null; const smalls = () => small = small || json(o.solar + 'moons.json').then(s => new Map(s.bodies.map(b => [b.id, b])), e => { small = null; throw e; });
  async function moon(id) {
    const hosts = scene.orbits.hosts, asked = id; id = id.replace(/-rings$/, ''); if (!Object.keys(hosts).some(h => hosts[h].some(r => r[0] === id))) return false;
    const all = await smalls(), b = all.get(id); if (!b) return false;
    const enter = b => {
      if (names.includes(b.id)) return; const parent = b.parent || 'sun'; if (!names.includes(parent)) enter(all.get(parent)); if (names.includes(b.id)) return;
      const host = names.indexOf(parent), q = { ...solid(b, scene.orbits, { [parent]: host }, scene.files[parent]), host };
      scene.files[b.id] = b; names.push(b.id); scenery([q]); scene.bodies.push(q);
      for (const [n, l] of Object.entries(swarms)) { const i = l.ids ? l.ids.indexOf(b.id) : -1; if (i >= 0) M._world_swarm_drop(+n, i); }
      // A place in its rings, on their lit side: view.ringAt = [km from the axis, degrees of longitude, metres over the plane].
      if (b.view.ringAt) { const [km, lon, up] = b.view.ringAt, r = km * 1000, id = b.id + '-rings', at = { id, host: names.indexOf(b.id), radius: 2, look: 'point', flat: 0, gain: 1, pole: q.pole, color: [.2, .2, .2], stand: [r * Math.cos(lon * RAD), up, -r * Math.sin(lon * RAD)] }; names.push(id); scenery([at]); scene.bodies.push(at); }
      if (parent === 'sun') for (const r of hosts[b.id] || []) if (all.has(r[0])) enter(all.get(r[0]));      // a far world comes with its moons
    };
    enter(b); return names.includes(asked);
  }
  // Globes of a system: of the atlas by name, or {info, files} made in the page.
  const looks = async q => {
    const infos = {}, urls = {};
    await Promise.all([...q.planets, ...q.planets.flatMap(p => p.moons || [])].filter(p => p.globe).map(async p => { if (p.globe.info) { infos[p.id] = p.globe.info; urls[p.id] = p.globe.files; return; } const u = urls[p.id] = o.globes(p.id) || o.atlas + p.globe + '/globe/'; infos[p.id] = await json(u + 'globe.json'); }));
    return { infos, urls };
  };
  // Rocky planets of the catalogue have no maps on the server: they are made here from their numbers when somebody goes to one, a second or two, and kept.
  let sown = null; const worlds = () => sown = sown || json(o.worlds).catch(e => { sown = null; console.warn('world: ' + e.message); return {}; }), made = {}, tried = new Set(), hinted = new Set(); let making = null;      // making: the world on the way to which the camera is while its ground is made
  const planetOf = async id => { const all = (await systems()).filter(q => within(q, id)), v = view.others[id], q = all.find(q => v && q.star.id === v.star) || all[0]; return q ? [q, within(q, id)] : [null, null]; };       // a page may bring a system that systems.json knows under another star
  /// The search for houses on the cores that can be spared, begun with the first who asks (homes-pool.js). A century builds alike: whoever turns the years does not wait for each.
  let homing = null; const homesPool = () => homing = homing || (window.GenesisHomesPool ? Promise.resolve() : script(HERE + 'homes-pool.js' + PAIR)).then(() => window.GenesisHomesPool({ at: HERE, pair: PAIR, wasm: compiled('homes.wasm'), lean: !!o.lean })).catch(e => { homing = null; throw e; });
  const readied = async id => { try { const r = /^[\w-]+$/.test(id) && await fetch(HERE + 'ready/' + id + '.houses.gz' + PAIR); return r && r.ok ? new Uint8Array(await inflate(await r.arrayBuffer())) : null; } catch (_) { return null; } };
  const manner = (p, who, year) => ({ numbers: JSON.stringify(who && window.GenesisOwn && who === window.GenesisOwn.who ? window.GenesisOwn.numbers(p.numbers) : p.numbers), who, year: Math.round(year / 100) * 100 });
  /// The ground alone, once for each: whoever asks again waits for the same one. The scene does not know of it yet.
  /// The stuffs of the walls of a settlement (Matter.h), once: they come one by one, until then the walls are plain.
  const walls = async () => { for (const n of M.UTF8ToString(M._world_settle_sheets()).split('\n').filter(Boolean)) try { const [form, look] = await Promise.all(['_form', '_look'].map(k => pixels(o.materials + n + k + '.webp'))); heap(new TextEncoder().encode(n + '\0'), a => heap(form.data, f => heap(look.data, l => M._world_settle_sheet(a, f, l)))); } catch (e) { console.warn('world: wall ' + n + ': ' + e.message); } };
  const seeds = new Map(), seed = id => { if (!seeds.has(id)) seeds.set(id, (async () => {
    const [, p] = await planetOf(id); if (!p || p.globe || p.gas) return; const numbers = p.numbers || (await worlds())[id]; if (!numbers) return;      // an invented planet brings its own numbers
    try { const { info, relief, pictures, clouds } = await imagine(flowering(p, woodless(numbers)), p.city || !o.lean ? 1024 : 512);      // a city was laid out on the wide map: on the narrow one of a phone its shore is elsewhere, some places 150 m higher or lower
      if (p.camp) info.camp = p.camp; made[id] = { info, files: { ready: { relief, pictures, clouds } } }; } catch (e) { console.warn('world: ' + id + ': ' + e.message); }
  })()); return seeds.get(id); };
  async function sow(id) {
    await seed(id); if (!made[id]) return null;
    const [now, planet] = await planetOf(id); if (!planet) return null; planet.globe = made[id]; const known = view.others[id]; if (known) known.drawn = [...(known.drawn || []).filter(d => d !== 'ground'), 'ground']; return now;
  }
  /// Is it a plain ball that may get a ground when somebody goes there?
  const bare = id => { const b = scene.bodies[names.indexOf(id)], v = view.others[id]; return !!b && b.look === 'point' && !!v && !!v.star && v.star !== id && !v.gas && !tried.has(id); };
  // The ground of another age (then.js): a body of its own that stands where the real one does, which is hidden meanwhile. REACH: how low the camera
  // goes before it is made, radii; from higher up age.js draws all.
  const REACH = 1.2, AHEAD = 3, called = i => ages.hidden.has(i) || ages.twin && i === ages.twin.now ? null : ages.twin && i === ages.twin.old ? ages.twin.id : names[i];
  const down_ = () => { const a = ages.now; if (!a) { clearInterval(ages.eye); return; } if (ages.busy || !a.solid || !a.settled) return;
    const s = view.state(), R = scene.bodies[names.indexOf(a.body)].radius; if (s.flying || s.body !== a.body) return; if (s.altitude < REACH * R) ground_(a);
    // On the way down, or sent there: ahead of time. Not while the overview is looked at and the slider drawn: that is work for nothing.
    else if (!a.failed && (s.altitude < AHEAD * R || s.altitude < ages.high * .98 || s.distance < REACH * R)) numbers_(a).catch(() => {}); ages.high = s.altitude; };
  /// down_ stops by itself once a ground stands. The ball of an age that comes back is watched anew, or whoever goes down to it hangs over its coarse maps for good.
  const watch_ = () => { clearInterval(ages.eye); ages.eye = setInterval(down_, 250); };
  const low_ = a => { const s = view.state(); return a.solid && !s.flying && s.body === a.body && s.altitude < REACH * scene.bodies[names.indexOf(a.body)].radius; };
  const again_ = () => { if (ages.era) view.era(...ages.era); };
  function bury(i) {
    if (view.state().flying) { setTimeout(() => bury(i), 500); return; }
    reshape([{ i, gone: true }]); Object.assign(scene.bodies[i], { gone: true, parent: -1, map: null }); names[i] = ''; delete globes[i]; if (open[i] !== undefined) { delete open[i]; tell({ close: i }); } ages.hidden.delete(i);
  }
  // to: where a plate has carried the one who stands on it (carry() of age.js); without it the camera stays over the same place.
  const land = (from, i, s, to = s) => { M._world_swap(from, i, s.lat, s.lon, s.distance, s.tilt, s.heading); if (to !== s) M._world_go(i, to.lat, to.lon, to.distance, to.tilt, to.heading, 0); };
  // The animals of another age (bygone.js, bygone.json): those whose time it is, where the plates had carried the places of their finds.
  let bygone = null; const bygones = () => bygone = bygone || Promise.all([json(HERE + 'bygone.json' + PAIR), window.GenesisBygone || script(HERE + 'bygone.js' + PAIR)]).then(r => bygones.list = r[0]).catch(e => { bygone = null; throw e; });
  // A planet put together on the page has kinds of its own in every age (past.js): made from the numbers of its ground then, once for each.
  const clans = {}; async function clan_(a) {
    const id = a.body, f = a.made.folk(a.t); if (!f || !f.e && view.wild && view.wild.table.planets[id]) return f && { table: view.wild.table, base: view.wild.base };
    const name = id + '~' + f.e, sign = a.base + JSON.stringify(f.numbers.make); if (clans[name] && clans[name].sign === sign) return clans[name].done;
    const own = clans[name] = { sign }; folk[name] = { numbers: f.numbers }; own.done = breed({ breed: f.numbers, id: name }).then(({ text }) => { if (!text) return null; const more = JSON.parse(text); return { table: { grounds: { ...view.wild && view.wild.table.grounds, ...more.grounds }, planets: { [id]: { real: false, invented: true, kinds: more.kinds } } }, base: '' }; });
    own.done.catch(() => { if (clans[name] === own) delete clans[name]; }); return own.done;
  }
  const folk_ = a => { if (a.made) return a.folk && a.folk.t === a.t ? a.folk.wild : null; if (!bygones.list) { bygones().catch(e => console.warn('world: ' + e.message)); return null; } if (!a.folk || a.folk.t !== a.t) { const table = GenesisBygone.table(bygones.list, a.plates); a.folk = { t: a.t, wild: table && { table, base: o.past } }; } return a.folk.wild; };
  // The film of the Universe on a phone: the maps an age was made from, 50 MB here and on the card, go once its ground stands. Another age opens them anew.
  const spare_ = (a, n) => { const w = ages.twin; if (!o.lean || !view.cosmic || !w || w.now !== n || w.maps !== a) return; w.maps = { spare: true, t: a.t, folk: a.folk || { t: a.t, wild: null } }; M._world_age_map(-1, 0, 0, 0); };
  async function settle_(a, n) { try { const t = a.t; if (a.made) { const wild = await clan_(a); if (a.t !== t) return; a.folk = { t, wild }; dispatchEvent(new CustomEvent('genesis:kinds', { detail: { body: a.body } })); } else await bygones(); if (!ages.twin || ages.twin.now !== n) return; const w = ages.twin.wild = folk_(a); if (w) heapText(JSON.stringify(a.made ? { ...w.table, planets: { [a.body]: { ...w.table.planets[a.body], past: true } } } : w.table), p => heapText(a.body, k => M._world_animals(n, p, k)));      // past: of the age whose ground this is, or the scene keeps them back (wild() of World.cpp)
    } catch (e) { console.warn('world: ' + e.message); } }
  /// Back to the body as age.js draws it, or to today's.
  function up_(today) {
    const w = ages.twin; if (!w) return; const s = view.state(), to = today && w.maps.made && s.body === w.id && s.altitude < REACH * scene.bodies[w.now].radius ? w.maps.carry(s, w.t, w.maps.plates.nowGyr) : s; clearTimeout(ages.late); ages.twin = null; names[w.old] = w.id; names[w.now] = ''; ages.hidden.add(w.now); again_(); if (s.body === w.id) land(w.now, w.old, s, to); bury(w.now);
  }
  /// Its maps and heights, seconds of work in a worker. Asked for ahead, on the way down (down_), they are ready when the camera is there; once for a moment.
  function numbers_(a) {
    const t = a.t; if (ages.made && ages.made.a === a && ages.made.t === t) return ages.made.done;
    const made = ages.made = { a, t, done: draw_(a) }; made.done.catch(() => { if (ages.made === made) ages.made = null; }); return made.done;
  }
  async function draw_(a) {
    if (a.plates && !a.made) await bygones().catch(() => {});
    const folk = a.plates && !a.made && folk_(a), lands = folk ? folk.table.planets[a.body].kinds.flatMap(k => k.lands) : [];
    const finds = [...new Map(lands.map(l => [l.join(), [(l[0] + l[1]) / 2, (l[2] + l[3]) / 2, (l[1] - l[0]) / 2]])).values()];
    const parts = { ...a.parts(), finds }, made = await new Promise((ok, no) => { const w = new Worker(HERE + 'then.js' + PAIR); w.onmessage = e => { w.terminate(); e.data.why ? no(new Error(e.data.why)) : ok(e.data); }; w.onerror = e => { w.terminate(); no(new Error(e.message)); }; w.postMessage({ parts, width: o.lean ? 1024 : 2048 }); });
    return { parts, ...made };
  }
  /// The picture as it stands, laid over the scene while another ground, sea and clouds take the place of what is seen; it fades once those are drawn.
  /// The picture of WebGL can be read only right after it was drawn, before the browser takes it: so the change is made in the same moment.
  async function still_() {
    if (document.hidden || !canvas.isConnected) return null; const frame = () => new Promise(ok => { const t = setTimeout(ok, 2000, false); requestAnimationFrame(() => { clearTimeout(t); ok(true); }); });
    let drawn = false; for (let k = 0; k < 6 && !drawn; k++) { const f = view.state().frames; M._world_touch(); if (!await frame()) return null; drawn = view.state().frames !== f; }
    if (!drawn) return null;
    const c = document.createElement('canvas'); c.width = canvas.width; c.height = canvas.height; const g = c.getContext('2d'); if (!g) return null; g.drawImage(canvas, 0, 0);
    c.style.cssText = `position:absolute;pointer-events:none;left:${canvas.offsetLeft}px;top:${canvas.offsetTop}px;width:${canvas.offsetWidth}px;height:${canvas.offsetHeight}px;transition:opacity .6s ease-in-out`; c.setAttribute('aria-hidden', 'true');
    return { lay() { canvas.after(c); }, async fade(seconds = .6) { const f = view.state().frames; for (const t = performance.now(); view.state().frames < f + 3 && performance.now() - t < 700;) { M._world_touch(); await frame(); } c.style.transitionDuration = seconds + 's'; c.style.opacity = 0; setTimeout(() => { c.remove(); c.width = c.height = 0; }, seconds * 1000 + 100); } };
  }
  async function ground_(a) {
    if (ages.busy) { clearTimeout(ages.late); ages.late = setTimeout(() => ground_(a), 200); return; } if (!ages.era || a.failed) return;
    const t = a.t, held = () => a.t === t && (ages.now === a || ages.twin && ages.twin.maps === a); ages.busy = true; let n = -1;
    try {
      const { parts, info, warm, ...ready } = await numbers_(a); ages.made = null;       // its sheets are given away below
      // A dry old surface that has not been made anew since keeps its measured colours, as in age.js.
      const colour = !parts.drift && parts.photo > .5 ? a.base + 'globe/color.jpg' : null; if (colour) { ready.pictures[2] = (await pack('then', new Blob([]), [null, null, await (await fetch(colour)).blob()])).pictures[2]; info.color = 'measured'; }
      if (!held()) return; const old = ages.twin ? ages.twin.old : names.indexOf(a.body), b = scene.bodies[old], q = { ...b, id: a.body + '-then', info, map: null }; for (const k of ['clouds', 'canopy', 'air', 'coldC', 'bands']) delete q[k]; known(q, info);
      n = names.length; globes[n] = { ready, ...(colour ? { 'color.jpg': colour } : {}) }; names.push(q.id); ages.hidden.add(n); scenery([{ ...q, host: b.parent }]); scene.bodies.push(q); again_();
      for (const from = performance.now(); !M._world_await(n) && performance.now() - from < 20000;) { await new Promise(ok => setTimeout(ok, 50)); if (!held()) return; }
      const cover = await still_().catch(() => null), s = view.state(), last = ages.twin; if (!held() || s.flying || s.body !== a.body) return;
      if (last) { names[last.now] = ''; ages.hidden.add(last.now); } names[old] = a.body + '-now'; names[n] = a.body; ages.hidden.delete(n); ages.twin = { id: a.body, base: a.base, old, now: n, t, maps: a, climate: { g: info, warm } }; { const stood = n; settle_(a, n).then(() => spare_(a, stood)); } ages.now = null; M._world_age(old, 0); again_(); land(last ? last.now : old, n, s, a.made ? a.carry(s, last ? last.t : a.plates.nowGyr, t) : s); if (last) bury(last.now); n = -1; if (cover) { cover.lay(); cover.fade(); }
    } catch (e) { a.failed = true; a.faults = (a.faults || 0) + 1; if (a.faults < 5) setTimeout(() => { a.failed = false; }, 3000 * a.faults); console.warn('world: ground of another age: ' + e.message); } finally { M._world_await(-1); if (n >= 0) bury(n); ages.busy = false; }
  }
  // The city of a people (CityShell.h): its numbers between two years of the list, the towns that stand then, and later the hearts that rise between them.
  const city = { at: null, body: -1 };
  function city_() {
    const a = city.at, body = a ? names.indexOf(a.id) : -1; city.body = body; if (body < 0) { M._world_shell(-1, 0, 0); return; }
    const clamp = (x, a, b) => Math.min(b, Math.max(a, x)), { shell: s, year: y } = a, ys = s.years; if (!ys.length || y < ys[0][0]) { M._world_shell(-1, 0, 0); city.body = body; return; }
    let i = 0; while (i < ys.length - 2 && ys[i + 1][0] <= y) i++; const p = ys[i], q = ys[Math.min(i + 1, ys.length - 1)], k = q[0] > p[0] ? clamp((y - p[0]) / (q[0] - p[0]), 0, 1) : 0, v = n => p[n] + (q[n] - p[n]) * k, soft = x => { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); };
    const rings = s.rings.map((r, i) => [r[1], r[2], r[3], r[4], soft((y - r[0]) / (i ? 160 : 260)), r[5], r[6], r[7] ? 0 : 1]).filter(r => r[4] > 0).slice(0, 4), at = new Map(), hubs = [];
    s.towns.forEach((t, n) => { if (t[3] <= y && t[4] > y) { at.set(n, hubs.length); hubs.push([t[0], t[1], t[2], t[5]]); } }); for (const h of hubs) h[3] = at.has(h[3]) ? at.get(h[3]) : -1;
    const built = v(2); s.hearts.slice(0, Math.round(s.hearts.length * soft((built - .02) / .4))).forEach(h => hubs.push([...h, -1])); hubs.length = Math.min(hubs.length, 160);
    const o = new Float32Array(12 + 32 + hubs.length * 4); o.set([{ cast: 0, grown: 1, spun: 2, built: 3 }[s.craft] ?? 1, v(1), built, v(3), v(4), v(5), v(6), v(7), rings.length, hubs.length]); rings.forEach((r, i) => o.set(r, 12 + i * 8)); hubs.forEach((h, i) => o.set(h, 44 + i * 4));
    heap8(o, p => M._world_shell(body, p, o.length));
  }
  const reshape = list => heapText(JSON.stringify(list), p => M._world_reshape(p));
  /// A system that is there already changes in place: bodies that look the same move and grow, others are taken out and put in anew under numbers of their own.
  /// The camera stays with its body. quick: while a hand holds a slider, only orbits and sizes of what has no maps.
  async function change(q, quick) {
    if (!window.GenesisGas && q.planets.some(p => p.gas) && !quick) await gasJs().catch(e => console.warn('world: ' + e.message));
    const star = names.indexOf(q.star.id), plain = quick ? { ...q, planets: q.planets.map(({ gas, globe, ...p }) => ({ ...p, moons: (p.moons || []).map(({ globe, ...m }) => m) })) } : q, { infos, urls } = quick ? { infos: {}, urls: {} } : await looks(q);
    const list = other(plain, infos, scene.epoch), at = {}, edits = [], fresh = [], s = view.state(), under = i => { while (i >= 0 && i !== star && scene.bodies[i]) i = scene.bodies[i].parent; return i === star; }, left = new Set(scene.bodies.map((b, i) => i).filter(i => i !== star && names[i] && under(i)));
    list.forEach((b, i) => {
      const n = names.indexOf(b.id), old = scene.bodies[n]; if (n < 0 || !quick && i && old.sign !== b.sign) { if (!quick) fresh.push([b, i]); return; }
      at[i] = n; left.delete(n); const { look, sign, info, map, ringPicture, ...shape } = b, maps = quick && (old.look === 'globe' || old.look === 'giant');
      if (maps) { shape.radius = old.radius; delete shape.color; if (old.look === 'giant') { shape.flat = old.flat; } if (old.rings) delete shape.rings; } if (b.at && old.at && b.at.every((v, k) => Math.abs(v - old.at[k]) < 1e9)) delete shape.at;      // to another place only when it was given one
      edits.push([n, shape, b]);
    });
    if (fresh.length) {
      const first = scene.bodies.length, was = {}; fresh.forEach(([b, i], k) => { at[i] = first + k; was[b.id] = names.indexOf(b.id); });
      scenery(fresh.map(([b, i]) => ({ ...(b.info ? (known(b, b.info), b.mapped = !!urls[b.id]['color.jpg'] || b.mapped, b) : b), host: b.parent < 0 ? -1 : at[b.parent] })));
      for (const [b] of fresh) { const n = names.length; if (was[b.id] >= 0) names[was[b.id]] = ''; if (b.info) globes[n] = urls[b.id]; names.push(b.id); scene.bodies.push({ ...b, parent: at[b.parent] }); }
      // The camera stays where it is or flies on. Where the hand has changed the size of the planet under it, it keeps its share of the way to the ground.
      const now = view.state(); for (const [k, [b]] of fresh.entries()) if (was[b.id] >= 0) {
        const f = scene.bodies[first + k].radius / scene.bodies[was[b.id]].radius; if (now.body === b.id && !now.flying && Math.abs(f - 1) > .002) M._world_go(first + k, now.lat, now.lon, now.distance * f, now.tilt, now.heading, 0); else M._world_become(was[b.id], first + k);
      }
      // A world whose numbers no longer let animals live (a page changed them) loses those they had given it.
      if (view.wild) { for (const [b] of fresh) { const had = view.wild.table.planets[b.id], p = had && within(q, b.id); if (p && !p.animals && !p.numbers && had.kinds.every(k => k.made)) { delete view.wild.table.planets[b.id]; delete folk[b.id]; } } herdsOf(fresh.map(([b]) => b.id)); }
    }
    reshape(edits.map(([n, shape, b]) => { const host = b.parent < 0 ? undefined : at[b.parent]; Object.assign(scene.bodies[n], shape, { parent: host ?? scene.bodies[n].parent }); return { i: n, ...shape, host }; }));
    if (left.size && !quick) { if (left.has(names.indexOf(s.body))) view.show(q.star.id, false); reshape([...left].map(i => ({ i, gone: true }))); for (const i of left) { names[i] = ''; delete globes[i]; if (open[i] !== undefined) { delete open[i]; for (const w of pool) w.postMessage({ close: i }); } } }
    // What was put in anew leaves its old numbers behind.
    const worn = fresh.length ? names.map((n, i) => i).filter(i => !names[i] && !scene.bodies[i].gone) : []; if (worn.length) reshape(worn.map(i => ({ i, gone: true }))); names.forEach((n, i) => { if (!n && !scene.bodies[i].gone) { scene.bodies[i].gone = true; scene.bodies[i].parent = -1; scene.bodies[i].map = null; if (globes[i]) delete globes[i]; } });
    zone(q);
  }
  /// The camera is at a system that stands in a cluster of stars (q.among).
  const crowdy = {}, dwells = () => { const id = view.state().body, host = view.others[id]; return !!crowdy[id] || !!(host && host.star && crowdy[host.star]); };
  /// The ring where water can be liquid: q.zone = [four distances, au]; without one it is worked out by the page's caller.
  const zone = q => { crowdy[q.star.id] = !!q.among; const i = names.indexOf(q.star.id), z = q.zone; if (i >= 0) M._world_zone(i, ...(z ? z.map(v => v * AU) : [0, 0, 0, 0])); };
  // Where all nebulae stand is told to the scene once, their bodies of gas come later, one at a time.
  let gases = null; const nebulae = () => gases = gases || json(o.nebulae).then(s => { for (const q of s.nebulae) view.others[q.id] = { name: q.name.ru, star: null, drawn: ['depth'], spread: true, nebula: q };
    const rows = new Float32Array(s.nebulae.flatMap(q => [...q.frame.at, q.half, ...q.frame.right, q.bright, ...q.frame.up, q.calm || 0, ...(q.heart || [0, 0, 0]), 0])); heap(new Uint8Array(rows.buffer), p => M._world_nebulae(p, s.nebulae.length)); return s.nebulae; }, e => { gases = null; throw e; });
  /// A body with all that is known of it: first its place in the scene, then its ground.
  async function join(id) { if (!names.includes(id)) await enter(id); if (bare(id)) await ripen(id); }
  /// The ground of a planet that stands in the scene as a plain ball is made, and it is put in anew. A camera on its way there flies on.
  const ripening = {}; function ripen(id) {
    return ripening[id] = ripening[id] || (async () => { const q = await sow(id); if (q) await (turns = turns.then(() => change(q)).catch(e => console.warn('world: ' + e.message))); tried.add(id); })().finally(() => { delete ripening[id]; });      // a moon of a page's own system has no numbers here: once is enough, or join() asks for ever
  }
  /// While somebody looks at one planet of a star the grounds of the others are made, one after another: a flight to them need not wait. A phone makes only what is asked for.
  let sowing = 0; const neighbours = id => { const me = ++sowing, v = view.others[id]; if (o.lean || !v || !v.star) return;
    setTimeout(async () => { const q = (await systems()).find(q => q.star.id === v.star); if (q) for (const p of q.planets.flatMap(around).slice(0, 8)) { while (me === sowing && (view.state().flying || document.hidden)) await new Promise(ok => setTimeout(ok, 500)); if (me !== sowing) return; if (bare(p.id)) await seed(p.id); } }, 1200); };
  /// The place of a body in the scene, as a plain ball where its ground has to be made.
  // The lists are asked for together and read one after another.
  async function enter(id) {
    if (await moon(id)) return; for (const list of [holes, clusters, nebulae, neutrons, suns, rogues, systems]) list().catch(() => {}); const h = (await holes()).find(q => q.id === id || q.star && q.star.id === id);
    if (h) return coming[h.id] = coming[h.id] || (async () => { await starJs(); const list = pit(h, scene.epoch), first = scene.bodies.length; for (const b of list) names.push(b.id); scenery(list); for (const b of list) scene.bodies.push(b.parent < 0 ? b : { ...b, parent: b.parent + first }); })().catch(e => { delete coming[h.id]; throw e; });
    const c = (await clusters()).find(q => q.id === id); if (c) { if (!names.includes(id)) { const b = crowd(c); names.push(id); scenery([b]); scene.bodies.push(b); } return; }
    const g = (await nebulae()).find(q => q.id === id); if (g) { if (!names.includes(id)) { const b = mist(g); names.push(id); scenery([b]); scene.bodies.push(b); } return; }
    if (id.startsWith('galaxy-')) { const g = galaxy(await (await book()).id(id)); if (g && g.kind !== 'home') { if (!names.includes(id)) { const b = island(g); names.push(id); scenery([b]); scene.bodies.push(b); } return; } }
    const n = (await neutrons()).find(q => [q, q.mate, ...q.planets || []].some(b => b && b.id === id));
    if (n) return coming[n.id] = coming[n.id] || (async () => {
      const infos = {}, urls = {}; await Promise.all([starJs(), (n.planets || []).some(p => p.gas) && !window.GenesisGas && gasJs().catch(e => console.warn('world: ' + e.message)), ...(n.planets || []).filter(p => !p.gas).map(async p => { const u = urls[p.id] = HERE + 'neutrons/' + p.id + '/'; infos[p.id] = await json(u + 'globe.json').catch(() => null); })]);
      const list = pulsar(n, scene.epoch, infos), first = scene.bodies.length; for (const b of list) { if (b.info) { known(b, b.info); globes[names.length] = urls[b.id]; } names.push(b.id); }
      scenery(list); for (const b of list) scene.bodies.push(b.parent < 0 ? b : { ...b, parent: b.parent + first });
    })().catch(e => { delete coming[n.id]; throw e; });
    const u = (await suns()).find(q => q.bodies.some(b => b.id === id));
    if (u) {
      await (coming[u.id] = coming[u.id] || (async () => { await starJs(); if (!window.GenesisGas && u.bodies.some(b => b.gas)) await gasJs(); const list = sun(u, scene.epoch), first = scene.bodies.length; for (const b of list) names.push(b.id); scenery(list); for (const b of list) scene.bodies.push(b.parent < 0 ? b : { ...b, parent: b.parent + first }); })().catch(e => { delete coming[u.id]; throw e; }));
      for (const g of u.guests || []) join(g.id).catch(e => console.warn('world: ' + e.message)); return;      // they are seen from here, but nobody has to wait for them
    }
    const w = (await rogues()).find(q => q.id === id);
    if (w) return coming[id] = coming[id] || (async () => {
      let ground = null; if (w.gas) { if (!window.GenesisGas) await gasJs(); }
      else ground = await imagine(woodless(w.numbers)).catch(e => { console.warn('world: ' + id + ': ' + e.message); return null; });
      const b = rogue(w, ground && ground.info); if (ground) { known(b, b.info); globes[names.length] = { ready: { relief: ground.relief, pictures: ground.pictures, clouds: ground.clouds } }; }
      names.push(id); scenery([b]); scene.bodies.push(b);
    })().catch(e => { delete coming[id]; throw e; });
    const has = q => q.star.id === id || (q.star.companions || []).some(s => s.id === id) || q.planets.some(p => p.id === id || (p.moons || []).some(m => m.id === id)), list = await systems(), own = view.others[id], q = list.find(q => own && q.star.id === own.star && has(q)) || list.find(has); if (!q) throw new Error('no world ' + id);
    await (coming[q.star.id] = coming[q.star.id] || (async () => {
      const script = f => once(f, () => new Promise((ok, no) => { const s = document.createElement('script'); s.src = HERE + f + PAIR; s.onload = ok; s.onerror = () => no(new Error(f)); document.head.append(s); }));
      await starJs();
      if (!window.GenesisGas && q.planets.some(p => p.gas)) await script('gas.js').catch(e => console.warn('world: ' + e.message));
      for (const p of q.planets.flatMap(around)) if (made[p.id] && !p.globe) p.globe = made[p.id];
      const { infos, urls } = await looks(q);
      const list = other(q, infos, scene.epoch), hold = (await suns()).find(u => (u.guests || []).some(g => g.id === q.star.id)); if (hold) await join(hold.id);
      for (const b of list) { if (b.info) { known(b, b.info); b.mapped ||= !!urls[b.id]['color.jpg']; globes[names.length] = urls[b.id]; } names.push(b.id); }
      // A star that goes round others stands on its orbit there, not at its own place of the catalogue: both are measured, the orbit goes better with its neighbours.
      const first = scene.bodies.length, held = hold && hold.guests.find(g => g.id === q.star.id), host = held ? names.indexOf(hold.bodies[held.parent].id) : -1; if (host >= 0) { delete list[0].at; Object.assign(list[0], round(held, scene.epoch)); }
      scenery(list.map((b, i) => i || host < 0 ? b : { ...b, host })); for (const b of list) scene.bodies.push(b.parent < 0 ? { ...b, parent: host } : { ...b, parent: b.parent + first }); zone(q); if (view.wild) herdsOf(list.map(b => b.id));
    })().catch(e => { delete coming[q.star.id]; throw e; }));
  }
  const said = {}; let turns = Promise.resolve();
  const herdsOf = ids => { let t = view.wild.table; const enc = new TextEncoder(); if (ids.length === 1 && t.planets[ids[0]]) { const p = t.planets[ids[0]]; t = { grounds: Object.fromEntries(p.kinds.map(k => [k.ground, t.grounds[k.ground]])), planets: { [ids[0]]: p } }; }      // of hundreds of kinds the others' are not read again
    heap(enc.encode(JSON.stringify(t) + '\0'), p => { for (const id of ids) if (t.planets[id]) heap(enc.encode(id + '\0'), k => M._world_animals(names.indexOf(id), p, k)); }); };
  // Animals by the numbers of an invented planet (Made.h, docs/alien-systems.md): the list comes with the ground, each body when somebody is near. One
  // worker for all, which goes when it has had nothing to do for a while. Files of such kinds are called gen:PLANET:NUMBER.
  // Two of them for plants, where the machine has the cores: a wood is sixteen species of half a second to a second each.
  const nests = Array.from({ length: !o.lean && (navigator.hardwareConcurrency || 4) >= 6 ? 2 : 1 }, () => ({ w: null, jobs: new Map(), n: 0 })), folk = {}, pools = {};      // pools: numbers by which those in the water are made
  const breed = m => new Promise((ok, no) => {
    const nest = m.plant ? nests.reduce((a, b) => b.jobs.size < a.jobs.size ? b : a) : nests[0];
    if (!nest.w) { nest.w = digger(); nest.w.onmessage = e => { const j = nest.jobs.get(e.data.job); if (!j) return; nest.jobs.delete(e.data.job); e.data.why ? j.no(new Error(e.data.why)) : j.ok(e.data); clearTimeout(nest.late); if (!nest.jobs.size) nest.late = setTimeout(() => { nest.w.terminate(); nest.w = null; }, 20000); };
      nest.w.onerror = e => { for (const j of nest.jobs.values()) j.no(new Error(e.message)); nest.jobs.clear(); nest.w.terminate(); nest.w = null; }; }
    clearTimeout(nest.late); const job = ++nest.n; nest.jobs.set(job, { ok, no }); nest.w.postMessage({ ...m, job });
  });
  /// The numbers of a planet that may have animals made by them, else nothing.
  const numbersOf = async id => {
    const had = view.wild && view.wild.table.planets[id]; if (had && !had.invented) return;
    const [, p] = await planetOf(id).catch(() => [null, null]), numbers = p && (had || p.animals || p.numbers && p.numbers.cast) && (p.numbers || (await worlds())[id]); if (numbers && (numbers.stage === 'animals' || numbers.cast) && numbers.make) return ((q) => o.grown && !q.cast ? { ...q, grown: true } : q)(window.GenesisOwn ? GenesisOwn.numbers(numbers) : numbers);      // whoever thinks there is this visitor's own (own.js); o.grown: bodies chosen by the planet (Descended.h) in place of those of the bestiary
  };
  /// Who of them all finds a place on the maps of the planet (Census.h): {land: numbers, sea: numbers, plants: how many kinds}; null: nobody could count. Waits for the maps.
  const tally = async (id, table = '', waters = '') => {
    const body = names.indexOf(id), key = 'census ' + body; if (body < 0) return null;
    for (let k = 0; !(open[body] >= 1) || sought.has(key); k++) { if (k > 6000) return null; await new Promise(ok => setTimeout(ok, 100)); }
    const w = pool.filter(w => !w.dead).reduce((a, b) => a && a.jobs <= b.jobs ? a : b, null); if (!w) return null;
    const text = await new Promise(ok => { sought.set(key, ok); setTimeout(() => { if (sought.get(key) === ok) { sought.delete(key); ok(''); } }, 60000); w.postMessage({ census: body, table, sea: waters }); }); return text ? JSON.parse(text) : null;
  };
  /// One count for both lists, land and water. A film shows whom it shows: there nobody is left out.
  const counts = {}, counted = (id, numbers) => {
    const sign = JSON.stringify(numbers), old = counts[id]; if (old && old.sign === sign) return old.done; const own = counts[id] = { sign };
    return own.done = Promise.all([lands(id, numbers).raw, waters(id, numbers).raw.catch(() => '')]).then(([table, water]) => tally(id, table, water)).then(c => { if (!c && counts[id] === own) delete counts[id]; return c; });
  };
  /// How many kinds a list has for a reader: forms of one people are one kind (`one`), and a tree they live in is nobody.
  const heads = kinds => { const had = new Set(); return kinds.filter(k => !k.grove && (!k.one || !had.has(k.one) && had.add(k.one))).length; };
  /// The most telling kinds of a list, one of each way of life: a page has room for a few. Every kind of a film is one.
  const telling = (kinds, film, most = 8) => { const had = new Set(), best = kinds.filter(k => k.rank === undefined || !had.has(k.rank) && had.add(k.rank)).sort((a, b) => a.rank - b.rank).slice(0, film ? 1e9 : most); for (const k of film ? kinds : best) k.main = true; return kinds; };
  /// Those in the water of such a planet (SeaMade.h): {numbers, text, kinds}, null for others. A planet whose numbers were changed gets others, under other names.
  const waters = (id, numbers) => {
    const sign = JSON.stringify(numbers), old = pools[id]; if (old && old.sign === sign) return old;
    const own = pools[id] = { sign, numbers, turn: old ? old.turn + 1 : 1, kinds: [] }; own.name = id + (own.turn > 1 ? '~' + own.turn : ''); pools[own.name] = own;
    own.raw = breed({ waters: numbers, id: own.name }).then(({ text }) => text); own.raw.catch(() => { if (pools[id] === own) delete pools[id]; }); return own;
  };
  const pond = async id => {
    const numbers = await numbersOf(id); if (!numbers) return null; const own = waters(id, numbers);
    return own.done = own.done || Promise.all([own.raw, numbers.cast ? null : counted(id, numbers)]).then(([text, c]) => {
      const here = c && new Set(c.sea), lines = text.split('\n').filter(l => l && (!here || here.has(parseInt(l.split(' ', 2)[1].split(':')[2])))); own.text = lines.map(l => l + '\n').join('');
      own.kinds = telling(lines.map(l => { const [, name, line, film, , rank] = l.split('|'); return { name, line, film: film === '1', rank: +rank }; }), numbers.cast, 7); return own; });
  };
  /// The kinds of a planet are in the table of the page; a planet whose numbers were changed gets others, under other names.
  const lands = (id, numbers) => {
    const sign = JSON.stringify([numbers.who, numbers.cast, numbers.seed, numbers.radiusKm, numbers.make.ageGyr, numbers.make.env, numbers.star, numbers.air, numbers.grown]), f = folk[id]; if (f && f.sign === sign) return f;
    const own = folk[id] = { sign, numbers, turn: f ? f.turn + 1 : 1 }; own.name = id + (own.turn > 1 ? '~' + own.turn : ''); folk[own.name] = own;
    own.raw = breed({ breed: numbers, id: own.name }).then(({ text }) => text); own.raw.catch(() => { if (folk[id] === own) delete folk[id]; }); return own;
  };
  const settled = async id => {
    if (!view.wild || !id) return; const had = view.wild.table.planets[id]; if (had && !had.invented) return;
    // Those with an entry in the table and those that ask (animals: true), by what the model gives or by a film (numbers.cast). Not a real planet.
    const numbers = await numbersOf(id); if (!numbers) return;
    const own = lands(id, numbers); return own.done = own.done || Promise.all([own.raw, numbers.cast ? null : counted(id, numbers), pond(id).catch(() => null)]).then(([text, c]) => {
      if (folk[id] !== own || !text) return; const t = view.wild.table, more = JSON.parse(text), now = t.planets[id] || { real: false, invented: true, kinds: [] };
      if (c) { more.kinds = c.land.map(i => more.kinds[i]); more.grounds = Object.fromEntries(more.kinds.map(k => [k.ground, more.grounds[k.ground]])); } telling(more.kinds, numbers.cast);
      view.wild = { ...view.wild, table: { grounds: { ...t.grounds, ...more.grounds }, planets: { ...t.planets, [id]: { ...now, kinds: [...now.kinds.filter(k => !k.made), ...more.kinds] } } } };
      wardrobe(id); herdsOf([id]); dispatchEvent(new CustomEvent('genesis:kinds', { detail: { body: id } }));
    }).catch(e => { delete folk[id]; console.warn('world: animals of ' + id + ': ' + e.message); });
  };
  /// What a people knows in a year of its history (learned of nationTold()) is what its clothes are cut by (src/Wares.h): bodies already in the scene are sewn for anew one after another, those not made yet are made so when they come near.
  const wiser = {}, sewn = kind => kind.clad && kind.made, wardrobe = id => {
    const at = wiser[id], p = view.wild && view.wild.table.planets[id], own = folk[id]; if (!p || !own || !own.numbers || p.kinds.every(k => !sewn(k))) return []; const name = own.name + (at ? '~w' + at.join('_') : ''), had = []; if (at) folk[name] = { numbers: { ...own.numbers, craft: at } };
    p.kinds.forEach((k, i) => { if (!sewn(k)) return; const file = 'gen:' + name + ':' + k.file.split(':')[2]; if (file !== k.file) { had.push([i, k.file]); k.file = file; } if (k.with) k.with = k.with.map(f => { const q = f.split(':'), mate = p.kinds.find(o => o.file.split(':')[2] === q[2] && o.made); return mate ? mate.file : f; }); }); return had;
  };
  const born = file => { const [, id, kind] = file.split(':'), f = folk[id]; return f ? breed({ breed: f.numbers, kind: +kind, size: (o.lean ? 512 : 1024) * (f.numbers.homes && +kind === 1 || f.numbers.small && +kind === 4 ? 2 : 1) }) : Promise.reject(new Error('no such planet')); };
  const box = () => view.satellites(window.GENESIS_SATELLITES.on);
  const moving = { planes: true, trains: true }, flightOf = p => { const s = M.UTF8ToString(p); return s ? JSON.parse(s) : null; };
  const airs = id => { const b = scene.bodies[names.indexOf(id)]; return b && b.giant || view.giants && view.giants[id]; };      // of a giant: of its own body when it is computed, else of giants.json
  const view = {
    moons: smalls,  // the small moons: a Map of their entries, {name, facts, caption: what is measured of it and what is worked out}
    others: {},     // planets of other stars and their stars: id: {name, star, variantOf, drawn: what is made up: 'place' in the Galaxy, 'orbit', 'planet', gas: numbers of a planet without a ground}. Its look is computed: pages say so
    scene, crafts, lost: null, drawn: false,
    stones: () => M._world_stones(),     // 0..1: stones closer together than in truth are in sight: tell the reader
    /// A check: sights of 960 that fall through the ground in the last frame. There must be none, whatever is loading.
    /// What the line of loading waits for, in words of the scene; empty when all is there. For a look from the console.
    waits() { return M.UTF8ToString(M._world_waits()); },
    /// For checks: [level of the ground that lies there, level that belongs to it from this distance].
    laid(body, lat, lon, distance) { const p = M._world_laid(names.indexOf(body), lat, lon, distance) >> 3; return [...M.HEAPF64.subarray(p, p + 2)]; },
    /// Whether the picture of the ground at a place is drawn: no spacecraft saw it from near (`made` of globe.json, 4 degrees a cell).
    built(lat, lon) {
      const b = scene.bodies[names.indexOf(view.state().body)], m = b && b.info && b.info.made; if (!m) return false;
      const h = m.width / 2, x = Math.floor(((lon + 180) % 360 + 360) % 360 / 360 * m.width), y = Math.min(h - 1, Math.max(0, Math.floor((90 - lat) / 180 * h))), i = y * m.width + x; return !!(atob(m.bits).charCodeAt(i >> 3) & 128 >> (i & 7));
    },
    /// A check: the highest wall between two tiles of the last frame, in pixels, and the steps of their meshes in metres, below zero for drafts.
    walls() { const p = M._malloc(16), n = M._world_walls(p), at = [...M.HEAPF64.subarray(p >> 3, (p >> 3) + 2)]; M._free(p); return { pixels: n, between: at }; },
    holes() { const p = M._malloc(16), n = M._world_holes(p), at = [...M.HEAPF64.subarray(p >> 3, (p >> 3) + 2)]; M._free(p); return { n, lat: at[0], lon: at[1] }; },
    state() { const p = M._world_state() >> 3, s = M.HEAPF64.subarray(p, p + 28); return { body: names[s[0]], craft: M.UTF8ToString(M._world_craft()) || null, lat: s[1], lon: s[2], distance: s[3], ground: ages.now && names[s[0]] === ages.now.body ? 0 : s[21], tilt: s[4], heading: s[5], altitude: s[6], share: s[7], flying: !!s[8], frames: s[9], tiles: s[10], between: s[11], galaxy: s[12],
        // For the panel of the hour (atlas/daytime.js) and the searchlight (atlas/lamp.js): the place under the star, null at the star itself; the place under the eye.
        starless: s[13] === 2, sun: s[13] === 1 ? { lat: s[14], lon: s[15], real: !!s[16] } : null, shadow: !!s[17], eye: { lat: s[18], lon: s[19] }, radius: s[20],
        // How many times faster than in truth the clouds move, null where there are none: the page has to say so.
        cloudPace: s[22] || null, orbit: s[3] > s[20] * .6, sea: !!s[23], bed: s[25] || null, near: !!s[24], town: ages.now && names[s[0]] === ages.now.body ? 0 : s[26], mire: ages.now && names[s[0]] === ages.now.body ? 0 : s[27] }; },
    /// In the air of a giant: {pressurePa, temperatureC, windMs, light, layer (its name in giants.json or null), basis: 'measured' | 'computed', altitude, end}; null elsewhere.
    get depth() {
      const p = M._world_depth() >> 3; if (!p) return null; const s = M.HEAPF64.subarray(p, p + 8), b = airs(this.state().body), l = b && (b.layers[s[4]] || b.inside && b.inside.layers[s[4] - b.layers.length]);
      return { pressurePa: s[0] * 1e5, temperatureC: s[1] - 273.15, windMs: s[2], light: s[3], layer: l ? l.name : null, basis: s[5] ? 'measured' : 'computed', altitude: s[6], end: s[7] };
    },
    /// Of a giant: its profile, clouds and what lies below them, an entry of giants.json or, for a planet nobody has seen, of gas.js; null: no giant. With its radius, m.
    strata(id = this.state().body) { const a = airs(id), b = scene.bodies[names.indexOf(id)]; if (a && b && !a.radius) a.radius = b.radius; return a || null; },
    /// Under water: 0 the surface, 1 the bed. Into a giant: to a height over its level of 1 bar, metres, below zero in the depths; look: degrees from straight down.
    sink(to, look = 82, fly = true) { if (this.under) { M._world_sink(to); return this; } const s = this.state(); return this.go({ distance: M._world_reach(names.indexOf(s.body), to, look), tilt: look, fly }); },
    /// The great storms of a body (docs/hurricanes.md): {id, name {ru, en}, kind, lat, lon, km, year, gone: true when it is no more, seen: 'eye' | 'infrared' | 'radio', basis}.
    hurricanes(body = this.state().body) { const b = scene.bodies[names.indexOf(body)]; return b && b.hurricanes || []; },
    /// To one of them: into its eye, before the wall the Sun shines on, or over it when there is no eye. Where it is dark (Saturn's north pole until 2039)
    /// the Sun is moved, state().sun.real tells; daylight: false leaves it. False when there is none of this name.
    hurricane(id, body = this.state().body, { fly = true, daylight = true } = {}) {
      const i = names.indexOf(body), h = this.hurricanes(body).find(h => h.id === id); storm = null; if (!h) return false;
      if (!this.giants) { storm = () => this.hurricane(id, body, { fly, daylight }); return true; }      // the way down opens with giants.json
      const b = scene.bodies[i], k = 1 - b.flat, dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], sum = (a, x, c, y) => a.map((v, i) => v * x + c[i] * y), unit = a => sum(a, 1 / Math.hypot(...a), a, 0);
      const at = (lat, lon) => [Math.cos(lat) * Math.cos(lon), Math.sin(lat), -Math.cos(lat) * Math.sin(lon)], place = v => ({ lat: Math.asin(Math.max(-1, Math.min(1, v[1]))) / RAD, lon: Math.atan2(-v[2], v[0]) / RAD });
      const c = at(Math.atan(Math.tan(h.lat * RAD) * k * k), h.lon * RAD), stand = h.standKm !== undefined, flight = q => !!this.go({ body, fly, ...q });
      const q = M._world_sunward(i) >> 3, sun = [...M.HEAPF64.subarray(q, q + 3)], side = dot(sun, c); let to = sum(sun, 1, c, -side);
      if (Math.hypot(...to) < 1e-3) to = Math.abs(c[1]) > .9 ? [1, 0, 0] : [0, 1, 0]; to = unit(sum(to, 1, c, -dot(to, c)));
      // From inside an eye low light shows the wall; from above half the planet is in the picture, and a spot near the evening line is lost in the night.
      const high = (stand ? 20 : 50) * RAD;
      if (daylight && side < (stand ? .2 : .35)) { const p = place(sum(c, Math.sin(high), to, Math.cos(high))); M._world_sun_of(i, p.lat, p.lon); }
      if (!stand) return flight({ ...place(c), distance: Math.max(h.km[0], h.km[1]) * 2200, tilt: 0, heading: 0 });
      const R = b.radius / Math.hypot(c[0], c[1] / k, c[2]), rim = h.eyeKm * 500, tilt = 86, distance = M._world_reach(i, h.standKm * 1000, tilt), foot = rim - Math.min(rim * .6, 4000 * ((h.wallKm || 0) + (h.depthKm || 0))) + distance * Math.sin(tilt * RAD);
      const p = unit(sum(c, R, to, -foot)), east = unit([p[2], 0, -p[0]].map(v => v || 1e-12)), north = [p[1] * east[2], p[2] * east[0] - p[0] * east[2], -p[1] * east[0]], heading = Math.atan2(-dot(to, east), -dot(to, north)) / RAD;
      return flight({ ...place(p), distance, tilt, heading });
    },
    /// What to write over the picture now: {id (null: the centre of the Galaxy), x, y in shares of the page, radius in pixels, strength, rank: the larger gives way}; a craft has its card in `craft`.
    names() { const n = M._malloc(4), S = this.state().sun, moved = S && !S.real, p = M._world_names(n) >> 2, c = M.HEAP32[n >> 2], out = []; M._free(n); for (let i = 0; i < c; i++) { const r = M.HEAPF32.subarray(p + i * 6, p + i * 6 + 6); if (moved && scene.bodies[r[0]]?.look === 'star') continue; if (r[0] <= -1000) { out.push({ id: null, star: M.UTF8ToString(M._world_star_name(r[0])), x: r[1], y: r[2], radius: r[3], strength: r[4], rank: r[5] }); continue; } const g = r[0] < -1 && others_ ? others_[-2 - r[0]] : null; if (r[0] < -1 && !g) continue; out.push({ id: r[0] < 0 ? null : names[r[0]], ...g && { id: g.id, galaxy: g }, x: r[1], y: r[2], radius: r[3], strength: r[4], rank: r[5] }); } { const [x, y, strength] = M.HEAPF32.subarray(M._world_oort() >> 2, (M._world_oort() >> 2) + 3); if (strength > .01) out.push({ id: 'oort-cloud', x, y, radius: 0, strength, rank: 3 }); }
      const m = M._malloc(4), g = M._world_marks(m) >> 2, k = M.HEAP32[m >> 2]; M._free(m);
      for (let i = 0; i < k; i++) { const r = M.HEAPF32.subarray(g + i * 6, g + i * 6 + 6), craft = decks[r[0]][r[1]]; if (this.past || this.aged && craft.body === this.aged) continue; const strength = craft.at && !craft.orbit ? r[4] * Math.min(1, Math.max(0, this.clear(r[2], r[3]) * 4 - .6)) : r[4]; if (strength > .01) out.push({ id: craft.id, craft, x: r[2], y: r[3], radius: 0, strength, rank: r[5] }); }
      if (this.places && !this.past && this.aged !== 'earth') { const q = M._malloc(4), a = M._world_place_marks(q) >> 2, l = M.HEAP32[q >> 2]; M._free(q); for (let i = 0; i < l; i++) { const [k, x, y, metres] = M.HEAPF32.subarray(a + i * 4, a + i * 4 + 4), place = this.places[k], strength = place.depthM && this.under ? 1 : Math.min(1, Math.max(0, this.clear(x, y) * 4 - .6)); if (strength > .01) out.push({ id: place.id, place, metres, x, y, radius: 0, strength, rank: 6 + (place.rank || 0) }); } }
      return out; },
    /// Share of the light, 0..1, that comes through the clouds at a place of the page: a mark on the ground under a thick one should hide.
    clear(x, y) { const v = veil; if (!v.thin || v.age > 90 || this.under || x < 0 || y < 0 || x >= 1 || y >= 1) return 1; return v.thin[(Math.floor((1 - y) * v.h) * v.w + Math.floor(x * v.w)) * 4] / 255; },
    /// The years since people landed on a planet with a camp (planet/Verdure.h): fields, crusts, lichens, mosses and grass as far as they have come by then.
    /// The ground round the camp is drawn anew in a second or two and changes piece by piece. Resolves when the workers count with the new year.
    async verdure(id, years) {
      const body = names.indexOf(id), camp = body >= 0 && scene.bodies[body].camp; if (!camp) return false; greens.set(body, years); if (turning.has(body)) return true;      // the last year asked for wins
      for (;;) {
        const now = greens.get(body), left = new Set(pool.filter(w => !w.dead));
        await new Promise(ok => { const end = setTimeout(ok, 8000), one = w => { left.delete(w); if (!left.size) { clearTimeout(end); ok(); } }; turning.set(body, one); for (const w of pool) w.postMessage({ verdure: body, years: now }); });
        for (let k = 0; arrived.length && k < 60; k++) await new Promise(ok => setTimeout(ok, 16));      // tiles of the year before are laid first, or they would pass for new ones
        M._world_verdant(body, camp.lat, camp.lon); if (greens.get(body) === now) break;
      }
      turning.delete(body); return true;
    },
    /// What the ground of a body is made of, as a word that changes with it: places of the ground before are nowhere on the new one. Empty where nothing is known of it.
    soil: id => (scene.bodies[names.indexOf(id)] || {}).sign || '',
    /// The finest places of a planet made from its numbers (planet/Vistas.h): [{kind, tall, water, lat, lon, distance, tilt, heading}], the last five for go(). Empty for worlds with a relief of their own.
    async vistas(id, count = 8) {
      const body = names.indexOf(id); if (body < 0 || !this.others[id]) return [];
      for (let k = 0; !(open[body] >= pool.length); k++) { if (k > 300 || names[body] !== id) return []; await new Promise(ok => setTimeout(ok, 100)); }      // the workers have its maps by then
      const w = pool.filter(w => !w.dead).reduce((a, b) => a && a.jobs <= b.jobs ? a : b, null); if (!w || sought.has(body)) return [];
      return new Promise(ok => { sought.set(body, ok); setTimeout(() => { if (sought.get(body) === ok) { sought.delete(body); ok([]); } }, 30000); w.postMessage({ vistas: body, count }); });
    },
    /// A settlement of the people of an invented planet in a year of their history, below zero the past; index: 0 the most peopled of that year. It stands in the scene until another is
    /// asked for or folktown(null). Answers {people, carriers, lat, lon, radius}, null where nobody lives then. The first of a planet takes seconds.
    /// who: a visitor, by the word the page keeps for them (src/Own.h), '' for nobody in particular: their people build what they have come to by themselves, and those who live up in the trees
    /// have a village of their own (Village.h). Left out: whoever the numbers of the planet speak of (site/own.js), null: nobody, houses of the plan. It is looked for in the background,
    /// ground marked out stands for a house until one is found, and a better one takes its place while nobody is near. homes: told of every step, {stage: 'plot', 'ready', 'early', 'some', 'done' or 'none', town: as answered, a village may lie a little off}.
    /// The people of a planet in the clothes of a year: levels of heat, fineness, living things, thread, reckoning and sky, as `learned` of its history has them; null: of a people whose year nobody has told.
    async dressed(id, levels = null) {
      const same = JSON.stringify(wiser[id] || null) === JSON.stringify(levels); if (same) return false; if (levels) wiser[id] = levels; else delete wiser[id]; const body = names.indexOf(id), had = wardrobe(id), now = () => JSON.stringify(wiser[id] || null) === JSON.stringify(levels); if (!had.length || body < 0) return false;
      const all = view.wild.table.planets[id].kinds; dispatchEvent(new CustomEvent('genesis:kinds', { detail: { body: id } }));
      for (const [i, old] of had) { if (!this.models || !this.models[old]) continue; if (!now()) return false; const beast = await this.beast(all[i].file, '', all[i].speed).catch(e => { console.warn('world: clothes: ' + e.message); return -1; }); if (beast >= 0 && now() && !(ages.twin && ages.twin.now === body)) M._world_animal(body, i, beast); }
      for (const who of Object.values(this.townsfolk || {})) if (now() && who[0] === body) await page.townsman(...who); return now();
    },
    async folktown(id, { year = 0, index = 0, way = -1, found = null, who, homes = null } = {}) {      // way: houses in the manner of another people (Manner of AbodePlan.h), of what lies here; found: a file of houses they came to by themselves (Found.h), as bytes
      const turn = this.towning = {}, nothing = new Uint8Array(0), whole = but => { for (const [b, m] of [...dug]) if (b !== but && m.works.length) tell({ dig: b, works: nothing }); }; if (this.seeker) { this.seeker.leave(); this.seeker = null; } if (id === null) { whole(-1); return void M._world_settle(-1, 0, 0); } const body = names.indexOf(id); if (body < 0) return null; const [, p] = await planetOf(id); if (!p || !p.numbers) return null; const met = window.GenesisOwn ? window.GenesisOwn.numbers(p.numbers) : p.numbers, theirs = JSON.stringify(met); if (who === undefined) who = met.who || '';      // the history and the bodies are this visitor's own too (own.js)
      for (let k = 0; !(open[body] >= pool.length); k++) { if (k > 600 || this.towning !== turn) return null; await new Promise(ok => setTimeout(ok, 100)); }
      const settle = async found => {      // counted among the jobs of its worker, or a quiet page would let it go in the middle
        const w = pool.filter(w => !w.dead).at(-1); if (!w) return null; for (let k = 0; sought.has('township'); k++) { if (k > 600) return null; await new Promise(ok => setTimeout(ok, 100)); }      // always the same one: it keeps the history
        const { bytes, works, seeds = [], rules } = await new Promise(ok => { w.jobs++; sought.set('township', m => { w.jobs--; ok(m); }); w.postMessage({ township: body, numbers: theirs, moons: (p.moons || []).length, index, year, way, found, lean: o.lean }); }); if (this.towning !== turn) return null;
        whole(body); if (works) tell({ dig: body, works });      // the workers have the pits before the scene asks for the ground anew
        if (!bytes || !heap(bytes, a => M._world_settle(body, a, bytes.length))) return null; this.walled ||= walls(); const mine = this.growing = {}; grow(seeds, rules, () => this.towning === turn && this.growing === mine); return this.townState();
      };
      if (who === null || found) return settle(found);
      let stands = null, next = null, town = null, first; const say = stage => { if (homes) homes({ stage, town }); }, begun = new Promise(ok => { first = ok; setTimeout(ok, 120000); }), cores = await homesPool().catch(e => { console.warn('homes: ' + e.message); return null; }); if (this.towning !== turn) return null; if (!cores) return settle(await readied(id));
      // Whether they live up in the trees nobody tells the page: their village is reckoned, and where there is none their houses go to the plots of the plan.
      const village = async () => {
        const w = pool.filter(w => !w.dead).at(-1); if (!w) return null; for (let k = 0; sought.has('village'); k++) { if (k > 600) return null; await new Promise(ok => setTimeout(ok, 100)); }
        return (await new Promise(ok => { w.jobs++; sought.set('village', m => { w.jobs--; ok(m); }); w.postMessage({ village: body, numbers: theirs, moons: (p.moons || []).length, index, year: manner(p, who, year).year }); })).land;
      };
      const w = { of: null, later: null, late: null, lights: null, folk: null, over: false, leave() { for (const a of [this.of, this.later]) if (a) a.leave(); } }; this.seeker = w;
      // The great houses of a later age (LaterYard.cpp) go behind those of the village in one file, with a mark of their own (Found.h), and the light on their ways before them: they stand in the districts round the old middle. Marked ground and a village in the trees stay as they are.
      let base = null; const loose = b => new DataView(b.buffer, b.byteOffset, 4).getUint32(0, true) << 8 === 0x53414D00, whole_ = () => {
        const l = w.late, lit = w.lights ? [w.lights] : [], joined = parts => { const o = new Uint8Array(parts.reduce((n, p) => n + p.length, 0)); let at = 0; for (const p of parts) { o.set(p, at); at += p.length; } return o; }, stage = base.stage === 'done' && !w.over ? 'some' : base.stage; if (!l || base.stage === 'plot' || !loose(base.bytes)) return { ...base, stage, bytes: lit.length ? joined([...lit, base.bytes]) : base.bytes };
        const folk = w.folk || new Uint8Array(0), from = 12 + folk.length, head = new Uint8Array(from + 32 * l.length), v = new DataView(head.buffer), parts = [...lit, base.bytes, head, ...l.map(t => t.house)]; v.setUint32(0, 0x3154414C, true); v.setUint32(4, l.length, true); v.setUint32(8, folk.length, true); head.set(folk, 12); l.forEach((t, i) => [t.heads, t.land, t.share, t.means, t.built, t.high, t.sky, Math.max(0, ['house', 'hall', 'vats', 'water', 'market', 'yard', 'among', 'work', 'rim'].indexOf(t.kind))].forEach((n, k) => v.setFloat32(from + 32 * i + 4 * k, n, true)));
        return { bytes: joined(parts), stage, late: l.length };
      };
      const hears = m => { if (m.why) console.warn('homes: ' + m.why); if (m.plot || m.houses) { base = { bytes: m.plot || m.houses, stage: m.plot ? 'plot' : m.stage }; next = whole_(); } else say(m.stage); first(); };
      // Until the first of their own is found, houses that were reckoned beforehand for this planet and a visitor who does not exist (tools/world/ready.mjs) stand where only the ground would be marked out.
      const ready = year < -2000 ? Promise.resolve(null) : readied(id), ground = async m => { if (!m.plot) return hears(m); const r = await ready; if (next || stands || this.seeker !== w) return; hears(r ? { houses: r, stage: 'ready' } : m); };
      if (!index) cores.ask({ ...manner(p, who, year), ahead: true });      // few live up in the trees: what most will need is begun while the ground for a village is looked at
      const asked = index ? cores.ask(manner(p, who, year), ground) : cores.ask({ ...manner(p, who, year), village }, m => { if (m.stage !== 'nobody' && m.stage !== 'none') return hears(m); if (this.towning === turn && this.seeker === w) w.of = cores.ask(manner(p, who, year), ground); }); w.of ||= asked;
      w.later = cores.ask({ ...manner(p, who, year), later: true, moons: (p.moons || []).length }, m => { if (m.why) console.warn('homes: ' + m.why); const homes = (m.later || []).filter(t => t.kind === 'house'), last = homes.length && homes.at(-1).from, now = (m.later || []).filter(t => t.from === last && t.land > 0); if (homes.length) w.late = now.map(t => t.kind === 'house' ? { ...t, share: 0 } : { ...t, heads: 0, share: t.count / t.quarter }); w.lights = m.lights || w.lights; w.folk = m.folk || w.folk; w.over = m.stage !== 'some'; if (base && this.seeker === w) next = whole_(); });
      await begun; if (this.towning !== turn) return null; if (!next) { const r = await ready; if (r && !next) { base = { bytes: r, stage: 'ready' }; next = whole_(); } } let rose = 0;      // 1: some of the late houses stand, 2: all that were looked for, old and late: until then the houses of a village are all alike
      const put = async () => { const n = next; next = null; if (n) rose = n.stage === 'done' ? 2 : n.late ? 1 : rose; town = await settle(n && n.bytes) || town; if (town && n) say(stands = n.stage); else if (town) stands = 'plot'; return town; }; await put(); if (!town) return null;
      const away = () => { const s = this.state(); if (s.body !== id) return true; const k = Math.PI / 180, c = Math.sin(s.lat * k) * Math.sin(town.lat * k) + Math.cos(s.lat * k) * Math.cos(town.lat * k) * Math.cos((s.lon - town.lon) * k); return s.distance > 4000 || Math.acos(Math.min(1, c)) * scene.bodies[body].radius > 4000; };
      (async () => { while (this.towning === turn && this.seeker === w) { await new Promise(ok => setTimeout(ok, 1000)); if (this.towning === turn && next && (away() || (stands === 'plot' || stands === 'early' || stands === 'ready' && next.stage !== 'early') && next.stage !== stands || next.late && !rose || next.stage === 'done' && rose < 2)) await put(); if (!next && stands === 'done' && this.seeker === w) this.seeker = null; } })();
      return town;
    },
    /// The houses of a visitor's people looked for before anybody flies there, while nothing else is; nothing is put in the scene. folktown() finds them kept.
    async homes(id, { year = 0, who = '' } = {}) { const [, p] = await planetOf(id); if (!p || !p.numbers) return false; (await homesPool()).ask({ ...manner(p, who, year), ahead: true }); return true; },
    /// What its houses are made of: {wall: {of, rock, from, drawn, mostM, years}, frame, roof, trim, paint, glaze, second}; words for it: examples/atlas/built.js. null: nobody lives there.
    townBuilt() { const s = M.UTF8ToString(M._world_settle_built()); return s ? JSON.parse(s) : null; },
    /// Whether its people keep a living cover on the ground and why, or why not (docs/mat.md): {any, why: {ru, en}, hours: {food, drag, ...} a year for each of them, net, share of their food, wet, frontM, years, reachM}; null: nobody lives there.
    townMat() { const s = M.UTF8ToString(M._world_settle_mat()); return s ? JSON.parse(s) : null; },
    townState() { const p = M._world_settled() >> 3, [people, outside, carriers, ready, lat, lon, radius, houses, carts, bodies, draws, bytes, outlook, tall] = M.HEAPF64.subarray(p, p + 14); return people ? { people, outside, carriers, ready, bodies, lat, lon, radius, triangles: { houses, carts }, draws, bytes, outlook, tall: !!tall } : null; },
    /// Who lives in the water of an invented planet: [{name, line, film, main: one of the few to name}]; empty where nobody does, and for real worlds.
    shoals: id => pools[id] && pools[id].kinds || [],
    /// How many kinds a planet has, before anybody lands: {animals, plants: both with those of the water, seaAnimals, seaPlants, stage: how far its life went, 'none', 'subsurface',
    /// 'microbial', 'plants' or 'animals'}. Only kinds that can be met there (Census.h). Null for the Earth, for stars, and where nobody has counted. Waits until the maps of the planet are here.
    async census(id = this.state().body) {
      const none = stage => ({ animals: 0, plants: 0, seaAnimals: 0, seaPlants: 0, stage }), b = scene.bodies[names.indexOf(id)]; if (id === 'earth' || !b || /^(star|hole|neutron|ship|station)$/.test(b.look)) return null;
      const [, p] = await planetOf(id).catch(() => [null, null]), numbers = p && !p.gas ? p.numbers || (await worlds())[id] : null; if (!numbers) return this.wild && this.wild.table.planets[id] ? null : none('none');
      const stage = numbers.cast ? 'animals' : numbers.stage || 'none'; if (stage !== 'animals' && stage !== 'plants') return none(stage);
      if (stage === 'plants') { const c = await tally(id); return c && { ...none(stage), plants: c.plants }; }
      const living = await numbersOf(id); if (!living) return null; if (living.cast) { const [table, pool, c] = await Promise.all([lands(id, living).raw, pond(id), tally(id)]), sea = pool ? pool.kinds.length : 0; return { ...none(stage), animals: (table ? heads(JSON.parse(table).kinds) : 0) + sea, seaAnimals: sea, plants: c ? c.plants : 0 }; }
      const [c, table] = await Promise.all([counted(id, living), lands(id, living).raw]); if (!c) return null; const all = JSON.parse(table).kinds;
      return { ...none(stage), animals: heads(c.land.map(i => all[i])) + c.sea.length, seaAnimals: c.sea.length, plants: c.plants };
    },
    /// Down into its nearest water shallow enough for daylight at the bed; false where there is none.
    wade(id = this.state().body) { return this.sound(id, false, bed => ({ depth: bed - 5, look: -6 })); },
    /// Down into its nearest open deep, where a giant comes by (docs/leviathans.md); which: 0 grazer, 1 ribbon, 2 bell, -1: whoever is next. False where none lives or no sea is so deep.
    async abyss(which = -1, id = this.state().body) {
      const p = await this.sound(id, true, bed => ({ depth: Math.min(bed - 180, 240), look: -2 })); if (!p) return false;
      for (let k = 0; k < 300; k++) { if (this.state().body === id && this.under && M._world_leviathan_call(which)) return p; await new Promise(ok => setTimeout(ok, 100)); } return false;
    },
    /// The giant that is near: {name, plan, length, metres to its skin, calls: how many times it has raised its voice, state: 'comes', 'beside', 'leaves'}; null: none. leviathans: how many kinds live in the sea at hand.
    get giant() { const p = M._world_leviathan() >> 3, s = M.HEAPF64; return s[p + 1] ? { id: GIANT, name: GIANTS[s[p + 2]], plan: s[p + 2], length: s[p + 3], metres: s[p + 4], calls: s[p + 5], state: ['', 'comes', 'beside', 'leaves'][s[p + 6]], at: [s[p + 7], s[p + 8], s[p + 9]] } : null; },
    get leviathans() { return M.HEAPF64[M._world_leviathan() >> 3]; },
    /// To the floaters, animals under a roof of stone (docs/drifters.md), over the nearest open deep of a planet; the largest dives in so many seconds, 200 at most. under: to them from below. False where none live.
    async raft(id = this.state().body, { seconds = 45, under = false } = {}) {
      let p = null; if (!await this.sound(id, true, () => null, q => p = q)) return false; const s = this.state(), at = { body: id, lat: p.lat, lon: p.lon, heading: s.heading || 0 };
      const there = () => M._world_drifter_call(names.indexOf(id), p.lat, p.lon, seconds); for (let k = 0; !there(); k++) { if (k > 100 || this.state().body !== id) return false; if (k === 0) this.go({ ...at, distance: 260, tilt: 74 }); await new Promise(ok => setTimeout(ok, 100)); }
      if (under) this.dive({ ...at, lat: p.lat - Math.cos(at.heading * Math.PI / 180) * 78 / p.metres, lon: p.lon - Math.sin(at.heading * Math.PI / 180) * 78 / p.metres / Math.max(Math.cos(p.lat * Math.PI / 180), .05), depth: 30, look: 24 }); else this.go({ ...at, distance: 260, tilt: 74 });
      return p;
    },
    /// The floater nearest to the camera: {metres, wide, down: metres of water over its stone, state: 'afloat', 'closes', 'dives', 'below', 'rises', count: how many are in the picture}; null: none. drifters: do they live in the sea at hand.
    get drifter() { const p = M._world_drifter() >> 3, s = M.HEAPF64; return s[p + 1] ? { id: RAFT, count: s[p + 1], metres: s[p + 2], wide: s[p + 3], down: s[p + 4], state: ['afloat', 'closes', 'dives', 'below', 'rises'][s[p + 5]] } : null; },
    get drifters() { return !!M.HEAPF64[M._world_drifter() >> 3]; },
    async sound(id, deep, pose, only) {
      const body = names.indexOf(id), s = this.state(); for (let k = 0; !(open[body] >= pool.length); k++) { if (k > 300) return false; await new Promise(ok => setTimeout(ok, 100)); }
      const w = pool.filter(w => !w.dead).reduce((a, b) => a && a.jobs <= b.jobs ? a : b, null); if (!w || sought.has('shoal')) return false;
      const place = await new Promise(ok => { sought.set('shoal', ok); setTimeout(() => { if (sought.get('shoal') === ok) { sought.delete('shoal'); ok(''); } }, 30000); w.postMessage({ shoal: body, deep, lat: s.lat, lon: s.lon }); });
      if (!place || this.state().body !== id) return false; const [lat, lon, bed] = place.split(' ').map(Number); if (only) { only({ lat, lon, bed, metres: scene.bodies[body].radius * Math.PI / 180 }); return true; } this.dive({ body: id, lat, lon, heading: s.heading || 0, ...pose(bed) }); return { lat, lon, bed };
    },
    /// Beside the water of the nearest bog or swamp (planet/Marsh.h): {lat, lon, warm: 0 a peat bog, 1 a swamp with trees in the water}; false where there is none. `how`: of the camera, as for go().
    async marsh(id = this.state().body, how = {}, from = this.state()) {
      const body = names.indexOf(id); for (let k = 0; !(open[body] >= pool.length); k++) { if (k > 300) return false; await new Promise(ok => setTimeout(ok, 100)); }
      const w = pool.filter(w => !w.dead).reduce((a, b) => a && a.jobs <= b.jobs ? a : b, null); if (!w || sought.has('marsh')) return false;
      const place = await new Promise(ok => { sought.set('marsh', ok); setTimeout(() => { if (sought.get('marsh') === ok) { sought.delete('marsh'); ok(''); } }, 60000); w.postMessage({ marsh: body, lat: from.lat, lon: from.lon }); });
      if (!place) return false; const [lat, lon, warm, heading] = place.split(' ').map(Number); this.go({ body: id, lat, lon, distance: 8, tilt: 80, heading, ...how }); return { lat, lon, warm, heading };
    },
    /// Named places of a body: [{lat, lon, ...}], replaced by the next call; spotted(): those in sight, {i: its number, x, y in shares of the page, strength, metres}.
    spots(id, list = []) { this.placed = list; const b = names.indexOf(id), a = new Float64Array(list.flatMap(p => [p.lat, p.lon])); heap(new Uint8Array(a.buffer), p => M._world_spots(b, p, list.length)); return this; },
    spotted() {
      const go = this.aboard; if (go && go.crawler) { if (!this.rooms) return []; const p = M._world_crawler_signs() >> 2, out = []; for (let i = 0; i < M.HEAPF32[p]; i++) { const [stop, x, y, metres] = M.HEAPF32.subarray(p + 1 + i * 4, p + 5 + i * 4), deck = ROOMS[stop]; let row = y; while (out.some(q => Math.abs(q.x - x) < .12 && Math.abs(q.y - row) < .045)) row += .05; out.push({ i: 'deck-' + deck, deck, title: this.rooms(deck, false), x, y: row, strength: 1, metres }); } return out; }
      if (go && !go.coming) { if (!this.rooms || !M._world_deck_signs) return []; const p = M._world_deck_signs() >> 2, out = []; for (let i = 0; i < M.HEAPF32[p]; i++) { const [stop, lift, x, y, metres] = M.HEAPF32.subarray(p + 1 + i * 5, p + 6 + i * 5), deck = DECKS[stop]; let row = y; while (out.some(q => Math.abs(q.x - x) < .12 && Math.abs(q.y - row) < .045)) row += .05; out.push({ i: 'deck-' + deck, deck, title: this.rooms(deck, !!lift), x, y: row, strength: 1, metres }); } return out; }      // places behind one door stand under each other
      const n = (this.placed || []).length; if (!n) return []; const p = M._world_spotted() >> 2, out = []; for (let i = 0; i < n; i++) { const [x, y, strength, metres] = M.HEAPF32.subarray(p + i * 4, p + i * 4 + 4); if (strength > .05) out.push({ i, x, y, strength, metres }); } return out; },
    /// The place {lat, lon} of a body over which another one of its system stands now: a moon in the sky is looked for from there. Null: one of them is not in the scene.
    facing(id, other) { const a = names.indexOf(id), b = names.indexOf(other); if (a < 0 || b < 0) return null; const p = M._world_facing(a, b) >> 3; return { lat: M.HEAPF64[p], lon: M.HEAPF64[p + 1] }; },
    /// The share 0..1 of the star's disc that no planet or moon of its system covers at the place `at` {lat, lon}, were the star over `sun` [lat, lon]; without `sun`, where it stands now.
    free(id, at, sun) { const i = names.indexOf(id); if (i < 0 || !M._world_free) return 1; const s = sun || (q => q ? [q.lat, q.lon] : [0, 0])(this.suns(id)[0]); return M._world_free(i, s[0], s[1], at.lat, at.lon); },
    /// Puts the star over a place of the body the camera is at: only its light and its disc move, orbits keep the true time. null: back.
    /// During a walk the Sun is the walk's own: what the page asks of it meanwhile (a chapter that glides somewhere else) is kept and comes after it.
    /// body: whose sky it is; else that of the last picture, and a camera that has just been sent to another body has none of it yet.
    sunOver(lat, lon, own = false, body = '') { if (this.strolled && !own) { this.strolled.stood = lat === null ? null : { lat, lon }; return this; } if (lat === null) M._world_season(-1); if (body && lat !== null) M._world_sun_of(names.indexOf(body), lat, lon); else M._world_sun(lat === null ? 0 : 1, lat || 0, lon || 0); return this; },
    /// The suns of a body: [{id, lat, lon: the place they stand over, gives: light against the first one's, open: share an eclipse leaves at the place under the eye}].
    suns(id) {
      const i = names.indexOf(id); if (i < 0 || !M._world_suns) return []; const p = M._world_suns(i) >> 3, s = M.HEAPF64, out = [];
      for (let k = 0; k < s[p]; k++) { const [n, x, y, z, gives, open] = s.subarray(p + 1 + k * 6, p + 7 + k * 6); out.push({ id: names[n], lat: Math.asin(Math.max(-1, Math.min(1, y))) / RAD, lon: Math.atan2(-z, x) / RAD, gives, open }); } return out;
    },
    /// A long lens on a body in the sky: the camera stands where it stands, the picture is `degrees` high (35.5 is the usual one) in about `seconds`. null, or any hand on the camera: back.
    tele(id, degrees = 6, seconds = 6) { const i = id === null ? -1 : names.indexOf(id); if (M._world_tele && (id === null || i >= 0)) M._world_tele(i, degrees * RAD, seconds); return this; },
    /// The time of the year at the body in view, or null where there are no seasons. ls: longitude of its star, degrees: 0 the northern spring, 90 summer, 180 autumn, 270 winter;
    /// real: that of the date; tilt of the axis, days in a year; snow 0..1, wither -1..1, bare and amber 0..1 (leaves) at the place under the eye.
    get year() { if (this.past || this.aged) return null; const p = M._world_year() >> 3, s = M.HEAPF64.subarray(p, p + 9); return s[0] ? { ls: s[1], real: !!s[2], tilt: s[3], days: s[4], snow: s[5], wither: s[6], bare: s[7], amber: s[8] } : null; },
    /// Another time of the year: the star stands as high as then, snow, leaves and ice follow. null: the true one, and the true hour with it.
    season(ls) { if (ls === null) return this.sunOver(null); M._world_season((ls % 360 + 360) % 360); return this; },
    /// The weather at the place under the eye, null where a body has none (docs/weather.md). kind: what this air can bring, 'water', 'methane', 'acid', 'dust', 'ammonia' or 'carbonDioxide'; chosen: what was asked for by
    /// sky(), null: it is what the clouds and the climate give; fall 0..1 and mmH: how hard something falls, snow: share of flakes; storm, fog, dust 0..1; wind, m/s; wet, white: the ground;
    /// temperatureC: at the ground there, these weeks; local: by the model's climate of the place and its hour (planet/Bands.h), the same by which snow lies and plants grow; strike: {km, ago} the last lightning; haze: how many times the usual dust of Mars; tornado: {km} to it, or null;
    /// layer: null or what falls from a layer of its own (planet/Showers.h): of 'water', 'acid', 'methane', 'ammonia' or 'carbonDioxide', km: its lower side, endKm: where the last drops dry up, 0: they reach the ground; choices: what sky() takes here.
    get weather() {
      if (this.past || this.aged || this.under) return null; const p = M._world_weather() >> 3, s = M.HEAPF64.subarray(p, p + 23), of = [null, 'water', 'acid', 'methane', 'ammonia', 'carbonDioxide'][s[18]], kind = [null, 'water', 'methane', 'acid', 'dust', of][s[0]]; if (!kind) return null;
      return { kind, chosen: SKIES[s[1]], fall: s[2], mmH: s[3], snow: s[4], storm: s[5], fog: s[6], dust: s[7], wind: s[8], wet: s[9], white: s[10], temperatureC: s[11], local: !!s[22], strike: s[13] >= 0 ? { km: s[12] / 1000, ago: s[13] } : null, haze: s[14], speed: s[15], cover: s[16], tornado: s[17] >= 0 ? { km: s[17] / 1000 } : null,
        layer: of ? { of, frozen: !!s[21], km: s[19] / 1000, endKm: s[20] / 1000 } : null,
        choices: { water: ['clear', 'cloudy', 'fall', 'storm', 'fog', 'tornado', 'hurricane'], methane: ['fall'], acid: s[20] > 0 ? [] : ['clear'], ammonia: s[20] > 0 ? [] : ['clear'], carbonDioxide: s[20] > 0 ? [] : ['clear'], dust: ['dust'] }[kind] };
    },
    /// Another weather over this place: one of weather.choices; null: the true one. It goes by itself when the camera leaves the place; a storm of dust stays in its own and is seen from outside.
    sky(kind = null) { if (kind && !this.weather?.choices.includes(kind === 'broken' ? 'cloudy' : kind)) return this; M._world_wish(Math.max(0, SKIES.indexOf(kind))); return this; },
    /// The macro lens over what is nearer than a metre and a half: 1 as it is, 0 without it, to compare.
    macroLens(share = 1) { M._world_macro_lens(share); return this; },
    /// Torn low clouds between the slopes of valleys, 0..1 whatever the weather; null: as the weather has it. Only on a planet with clouds.
    mist(share = null) { M._world_mist(share ?? -1); return this; },
    /// The searchlight: power 0..1 and where it points, shares of the picture.
    searchlight(power, x = .5, y = .5) { M._world_lamp(power, x, y); return this; },
    /// The box “Artificial satellites”: marks and orbits of what flies. Follows window.GENESIS_SATELLITES by itself.
    /// Eruptions into space that are suspected and not confirmed: Europa. Off at first; whoever turns them on says so beside the picture.
    plumes(possible) { M._world_plumes(possible ? 1 : 0); return this; },
    satellites(on) { M._world_satellites(on ? 1 : 0); return this; },
    get loading() { const s = this.state();
      // The ground of another age is on its way in: what is asked for it and what is seen take turns, the line would blink.
      if (ages.busy) { ages.share = Math.max(ages.share, s.share < 1 ? s.share : 0); return { share: ages.share, lost: false }; } ages.share = 0;
      const again = [...missed.values()].some(t => t.n > 1); return s.share >= 1 && !again ? null : { share: s.share, lost: again }; },
    /// What did not come and is being asked for again, by name: { 'photo of earth': 'why' }.
    get missed() { return Object.fromEntries([...missed].map(([k, t]) => [k, t.why])); },
    /// What a small map of a body can be drawn from, for those made in the page (site/here.js): the map of a planet of gas {map}, the maps of a globe
    /// {info, files}, or the mean colour, linear, of a ball without either {color}. `of` stays the same thing as long as the map does; nothing is copied.
    chart(id) {
      const i = names.indexOf(id), b = scene.bodies[i], u = globes[i]; if (!b) return null; if (b.map) return { of: b.map, map: b.map };
      if (u && b.info) return { of: u, info: b.info, files: u }; return Array.isArray(b.color) ? { of: b.color.join(), color: b.color } : null;
    },
    go(q) { if (q.body && !this.ready_(q.body, q.fly)) return this.fetch(q.body, () => this.go(q), !!q.fly); asked++; if (q.body) this.ripe_(q.body); const s = this.state(), n = Object.assign({ body: s.body, lat: s.lat, lon: s.lon, distance: s.distance, tilt: s.tilt, heading: s.heading, fly: false }, q); M._world_go(names.indexOf(n.body), n.lat, n.lon, n.distance, n.tilt, n.heading, n.fly ? 1 : 0); if (n.fly && n.distance > 0) { bound.high = n.distance; bound.until = performance.now() + 8000; } return this; },
    /// A planet of another star joins the scene, then `on` runs, unless the visitor has asked for something else meanwhile.
    /// One more system, in the words of systems.json, before anybody asks for a body of it: the page makes them from its catalogue.
    /// The same star again: its system changes in place, without a flight. quick: see change().
    async system(q, quick = false) {
      const list = await systems(), k = list.findIndex(s => s.star.id === q.star.id), text = quick ? '' : JSON.stringify(q, function (n, v) { return n === 'picture' || n === 'files' || n === 'globe' && v && made[this.id] === v ? undefined : v; }); if (k >= 0 && !quick && said[q.star.id] === text) return this; if (!quick) said[q.star.id] = text;
      for (const p of q.planets.flatMap(around)) if (made[p.id] && !p.globe) p.globe = made[p.id];
      if (k >= 0) list[k] = q; else list.push(q); const all = [q.star, ...q.star.companions || [], ...q.planets.flatMap(around)];
      if (names.includes(q.star.id)) await (turns = turns.then(() => change(q, quick)).catch(e => console.warn('world: ' + e.message)));
      else if (coming[q.star.id]) { await coming[q.star.id]; if (list[k] === q) await change(q, quick); }
      for (const p of all) this.others[p.id] = { name: p.name && p.name.en || p.name, star: q.star.id, variantOf: null, drawn: q.drawn, gas: p.gas || null }; return this;
    },
    /// The camera moves at once: to a body that stands in the scene, though its ground is still being made; from here outwards, while its place is not known yet.
    fetch(id, on, fly = true) {
      const n = ++asked; making = null; M._world_making(-1); if (fly) this.lift(); const drift = fly ? setInterval(() => { if (n === asked) M._world_lift(1); else clearInterval(drift); }, 350) : 0, way = this.coming = (fly ? enter(id) : join(id)).finally(() => clearInterval(drift)).then(() => { if (n !== asked) return; on(); if (this.coming !== way) return this.coming; }, e => { console.warn('world: ' + e.message); throw e; }); way.catch(() => {}); return this; },
    /// Away from here at once: somebody has chosen a world the page has yet to find.
    /// hold: a new choice, so the flight to the one before is called off; the camera goes on outwards, for half a minute at most, until it is told where.
    lift(hold = false) {
      if (hold) { const n = ++asked, t0 = performance.now(); making = null; M._world_making(-1); const drift = setInterval(() => { if (n === asked && performance.now() - t0 < 30000) M._world_lift(1); else clearInterval(drift); }, 350); }
      M._world_lift(0); return this; },
    /// The lists of the far worlds and the scripts that draw them, all at once: the first flight there asks for nothing in turn.
    prepare() { return Promise.allSettled([holes(), clusters(), nebulae(), neutrons(), suns(), rogues(), systems(), starJs(), gasJs()]).then(() => {}); },
    /// Can the camera set out for it, or stand there at once (fly: false)?
    ready_(id, fly) { return names.includes(id) && (fly || !bare(id)); },
    ripe_(id) {
      this.coming = null; making = bare(id) ? id : null; M._world_making(making ? names.indexOf(id) : -1); if (!making) return neighbours(id);
      this.coming = ripen(id).then(() => { if (making === id) { making = null; M._world_making(-1); neighbours(id); } }); },
    /// Somebody may go there next (the pointer is over its name): what takes long is begun.
    /// The pointer is over a place that may be chosen next, as for go(): its ground comes meanwhile, after everything in the picture. For six seconds; a body still to be made is left alone.
    scout(q) { const s = this.state(), id = q.body || s.body, i = names.indexOf(id); if (i >= 0 && !bare(id) && q.lat != null && q.distance > 0 && M._world_scout) M._world_scout(i, q.lat, q.lon, q.distance, q.tilt || 0, q.heading || 0); return this; },
    /// How much of the place a flight goes to is here, 0..1: its ground and what stands on it. For checks.
    get ahead() { const p = M._world_ahead() >> 3; return [M.HEAPF64[p], M.HEAPF64[p + 1]]; },
    hint(id) {
      if (!id || hinted.has(id) && !bare(id)) return this; hinted.add(id); const i = names.indexOf(id), u = globes[i];
      if (bare(id)) seed(id); else if (typeof u === 'string') { if (open[i] === undefined) for (const f of ['height.bin', 'life.jpg', 'ground.jpg']) fetch(u + f, { priority: 'low' }).then(r => r.ok && r.arrayBuffer()).catch(() => {}); }
      else if (i < 0) systems().then(async list => { const q = list.find(q => within(q, id)); if (q) { await Promise.all([starJs(), gasJs()]); await seed(id); } }).catch(() => {});
      return this;
    },
    has: id => names.includes(id),
    /// The share of the way to the chosen world that is behind the camera, 1 when it stands there; for checks.
    get progress() { return M._world_progress(); },
    /// To another body or place: out until both are in the picture, across, and in. Without a place: its overview. A planet of another star is fetched
    /// first; `coming` is done when the way there has begun.
    /// Over the rings or among their blocks: {planet, name, distance (m, to the nearest block), radiusKm (from the axis), height (m over their plane), open (share of light through), drawn (how many times denser than it is the dust is shown from afar), flow (seconds of the rings in one here)}, else null.
    get ring() { const p = M._world_ring() >> 3, [on, distance, r, height, open, flow] = M.HEAPF64.subarray(p, p + 6); if (!on) return null; const planet = this.state().body, km = r / 1000; return { planet, name: ringName(planet, km), drawn: { neptune: 10, jupiter: 4000, quaoar: km < 4000 || open > .9 ? 10 : 1 }[planet] || 1, measured: /^(saturn|uranus|neptune|jupiter|haumea|quaoar|chariklo)$/.test(planet), distance, radiusKm: km, height, open, flow }; },
    /// For links: the numbers of a look that has no latitude, the kind first (1 round a craft, 2 over the rings), else null; place() stands there at once, false while the craft or the rings are not there yet.
    placing() { const p = M._world_placing() >> 3, q = [...M.HEAPF64.subarray(p, p + 6)]; return q[0] ? q : null; },
    place(q) { return !!M._world_place(...[0, 1, 2, 3, 4, 5].map(i => +q[i] || 0)); },
    /// How fast the rings go round, and the planet, its moons and the light with them, while the camera is there: 1 is true time, 20 at first; within a metre of a block it is true anyway.
    flow(rate = 20) { M._world_flow(rate); return this; },
    /// How many times a world was asked for: tells whether somebody chose another one meanwhile.
    get asked() { return asked; }, canvas,
    show(id, fly = true) { if (!this.ready_(id, fly)) return this.fetch(id, () => this.show(id, fly), fly); asked++; this.ripe_(id); if (id.endsWith('-rings')) return this.rings(id, fly);
      const near = scene.bodies[names.indexOf(id)]; if (near && near.look === 'star' && near.faces) return this.go({ body: id, lat: 8, lon: 75, distance: near.radius * 3.3, tilt: 0, heading: 0, fly });      // from the side: the hole draws it out into a drop
      if (near && near.look === 'ship') return this.go({ body: id, lat: 14, lon: 150, distance: -1, tilt: 0, heading: 0, fly });      // over its stern: the station stands behind the bow
      if (near && near.look === 'station') return this.go({ body: id, lat: 6, lon: -28, distance: -1, tilt: 0, heading: 0, fly });      // the dish and a sickle of light, the lamps of the night side beside them
      if (near && (near.dim || near.odd?.mate != null)) { const q = M._world_aside(names.indexOf(id)) >> 3; return this.go({ body: id, lat: M.HEAPF64[q], lon: M.HEAPF64[q + 1], distance: -1, tilt: 0, heading: 0, fly }); }      // no star: with the Milky Way behind it; a close pair: from the side
      M._world_go(names.indexOf(id), 0, 0, 0, 0, 0, fly ? 1 : 0); return this; },
    /// Low over the lit face of the rings, the planet ahead. The Sun is moved around it when the planet would be dark; state().sun.real tells.
    rings(id, fly = true) {
      const planet = names.indexOf(id.slice(0, -6)), stand = scene.bodies[names.indexOf(id)].stand, up = stand[1] > 0 ? 1 : -1, out = -Math.atan2(stand[2], stand[0]) / RAD, q = M._world_sunward(planet) >> 3, [x, y, z] = M.HEAPF64.subarray(q, q + 3), lon = Math.atan2(-z, x) / RAD, off = ((lon - out) % 360 + 540) % 360 - 180;
      if (o.daylight && Math.abs(off) > 75) M._world_sun_of(planet, Math.asin(y) / RAD, out + 60 * Math.sign(off));
      return this.go({ body: id, lat: 86 * up, lon: out, distance: 45, tilt: 78, heading: up > 0 ? 20 : 200, fly }); },
    /// To a craft; false when there is none of this name or its place is not known.
    craft(id, body, fly = true) {
      const c = crafts.find(c => c.id === id && (!body || c.body === body)); if (c && o.daylight && c.at && !c.orbit) view.time(M._world_daylight(names.indexOf(c.body), c.at.lat, c.at.lon));
      return !!c && !!heapText(c.id, p => M._world_visit(names.indexOf(c.body), p, fly ? 1 : 0)); },
    /// Searched areas, strips and finds of a place of a disaster (Traces.h); no name: none. True: it has some.
    trace(id = '') { const b = new TextEncoder().encode(id + '\0'); return !!heap(b, p => M._world_trace(p)); },
    /// Airliners and trains (Traffic.h): what to draw; true, false or nothing: as it was.
    traffic(q = {}) { Object.assign(moving, q); M._world_traffic(moving.planes ? 1 : 0, moving.trains ? 1 : 0); return this; },
    /// The airliner or the train under a point, shares of the page, within `px` pixels, or null. An airliner: {icao, call, type, lat, lon, altitude, speed (m/s),
    /// course, climb, ground, age, taken}; age: seconds since a receiver heard it, the place of now is worked out from its course. A train: {train, kind, cars, length,
    /// speed, lat, lon}, all of it worked out. Both with x, y, size while they are in the picture. The page has to say so, and view.sources with it.
    plane(x, y, px = 16) { return this.aged === 'earth' || this.past ? null : flightOf(M._world_flight(x, y, 0, px / canvas.clientHeight)); },
    /// The same of one that is known by its address, of a train by its number.
    flight(icao) { return flightOf(M._world_flight(-1, 0, parseInt(icao, 16), 0)); }, train(number) { return flightOf(M._world_train(parseInt(number, 16))); },
    /// To an airliner (its address) or a train ('train-' and its number) and on beside it. False when there is none.
    /// A number (Beast of `beastAt` or `herds`): the camera goes along with that animal; 0 lets it go where it is.
    follow(id, fly = true) { if (typeof id !== 'string') return !!M._world_follow(id || 0); const t = id.startsWith('train-'); return !!(t ? this.train(id.slice(6)) : this.flight(id)) && !!heapText(t ? id : 'flight-' + id, p => M._world_visit(names.indexOf('earth'), p, fly ? 1 : 0)); },
    sources: { aircraft: 'Самолёты: adsb.lol (ODbL), место сейчас рассчитано по курсу', trains: 'Поезда: движение расчётное, пути © OpenStreetMap contributors', ice: 'Вид льда вблизи расчётный: снимков с такого расстояния нет' },
    /// On foot, on any solid ground from thirty metres down: ahead and aside -1..1, for as long as it is called. False: nobody can walk here.
    step(ahead, aside = 0, fast = false) { return !!M._world_step(ahead, aside, fast ? 1 : 0); }, jump() { M._world_jump(); return this; }, stand() { M._world_stand(); return this; }, get afoot() { return !!M._world_afoot(); },
    /// Under water: a depth in metres at a place; without one, at the place in the picture. look: degrees up from the level.
    dive(q = {}) {
      if (q.lat == null && q.body == null && M._world_descend(q.depth || 4)) return this;      // here: straight down, the eyes stay where they look
      const s = this.state(), n = Object.assign({ body: s.body, lat: s.lat, lon: s.lon, depth: 4, heading: s.heading, look: -8 }, q); M._world_dive(names.indexOf(n.body), n.lat, n.lon, n.depth, n.heading, n.look); return this;
    },
    /// Up from under water, by itself, to three metres over it. False when the camera is not there.
    surface() { return !!M._world_surface_up(); },
    /// What the hand rules now: 'orbit' | 'travel' | 'craft' | 'air' (of a giant) | 'fly' | 'swim' | 'walk' | 'fall' | 'low': near the ground, the next key flies | 'inside' an icy moon | 'escort': the camera stays with a rocket or a ship.
    get mode() { return ['orbit', 'travel', 'craft', 'air', 'fly', 'swim', 'walk', 'fall', 'low', 'inside', 'escort'][M._world_mode()]; },
    /// Held keys, the same everywhere: ahead, aside, up -1..1 and seconds since the last call; zeros once they are let go. The page's own keys do it by themselves (gestures()).
    keys(ahead, aside = 0, up = 0, fast = false, dt = 1 / 60) { return !!M._world_keys(ahead, aside, up, fast ? 1 : 0, dt); },
    /// The captured mouse: pixels to the right and down. captured: the pointer belongs to the picture until Esc.
    look(x, y) { M._world_look(x, y); return this; }, get captured() { return document.pointerLockElement === canvas; },
    /// Down to a wreck of places/earth.json, to a part of it. False: there is nothing to dive to.
    /// The trail of a meteor in the sky, while the card of its place is open; no name: none. True: it has one (Smokes.h).
    /// The whirlpool next to the eye (Whirl.h): its place, metres of its core, its pit and the water there, speed at the rim (m/s), metres to the eye. Null: none.
    get whirl() { const p = M._world_whirl() >> 3; return p ? { lat: M.HEAPF64[p], lon: M.HEAPF64[p + 1], core: M.HEAPF64[p + 2], pit: M.HEAPF64[p + 3], bed: M.HEAPF64[p + 4], speed: M.HEAPF64[p + 5], away: M.HEAPF64[p + 6], body: names[M.HEAPF64[p + 7]] } : null; },
    /// Where a wave as high as a mountain comes next to a planet that has them (Surge.h): the place so many metres before it, in so many seconds, for go(). Null: none here.
    /// The giant wave nearest to the camera: {metres: to the crest that comes, below zero it has passed, times: how much faster than in truth the waves go in this picture, spin: of the hole by which the clocks of the planet go, or null, under: metres of its water over the eye, 0: out of it}. null: no such waves here.
    get wave() { const p = M._world_wave() >> 3, i = names.indexOf(this.state().body), b = p && M.HEAPF64[p + 2] === i && scene.bodies[i]; return b ? { metres: M.HEAPF64[p], times: M.HEAPF64[p + 1], under: M.HEAPF64[p + 3], up: M.HEAPF64[p + 4], spin: b.clock ? b.clock.spin.a : null } : null; },
    surge(id, metres = 5000, seconds = 0) { const p = M._world_surge(names.indexOf(id), metres, seconds) >> 3; return p ? { body: id, lat: M.HEAPF64[p], lon: M.HEAPF64[p + 1], heading: M.HEAPF64[p + 2], speed: M.HEAPF64[p + 3] } : null; },
    /// Where the giant that swims in the sand is seen from (RidgerLayer.h): the middle of its ring and the heading for go(); it comes out in so many seconds. Null: none here.
    ridger(id, seconds = 12) { const p = M._world_ridger(names.indexOf(id), seconds) >> 3; return p ? { body: id, lat: M.HEAPF64[p], lon: M.HEAPF64[p + 1], heading: M.HEAPF64[p + 2] } : null; },
    /// Where the giant that swims in the sand is seen from (SandWormLayer.h): the middle of its ring and the heading for go(); it comes out in so many seconds. Null: none here.
    /// The flock of the towers of earth (Spires.h): how many are in the air and in the picture, and what they cost the processor. skip: as if it had been dark for so many seconds more.
    /// A dawn that comes as a wall (Daybreak.h) at a place {lat, lon}: {seconds until it is there, on the planet's own clock; in: metres behind its foot; tall}. Below zero: it has
    /// passed. Good for some hours, farther away `seconds` counts too little. Null: this body has none.
    dawn(id, at, dayHours) { const p = M._world_dawn ? M._world_dawn(names.indexOf(id), at.lat, at.lon, dayHours * 3600) >> 3 : 0; return p ? { seconds: M.HEAPF64[p], in: M.HEAPF64[p + 1], tall: M.HEAPF64[p + 2] } : null; },
    /// The rockets of a people (docs/spaceflight.md). spaceport(id, {lat, lon, turn, people, tonnes, satellites, station, moons, planets, everyDays, first}) builds a pad on a body.
    /// launch(12): lift-off in so many seconds (of a rocket that is carried or pushed at first: it is let go then, and what carries it starts rocket.lead seconds before), on the clock of the scene, which then runs by itself. False: no pad, or no rocket gets off that planet.
    /// escort('rocket' | 'station' | 'ship' | 'satellite' | 'mine' | 'yard' | 'far' | 'ferry', {which, ground}): the camera stays with it; ground: the rocket from beside the pad. escort(null) lets go.
    /// rocket: how it goes now, null where there is no pad. ship(i): of one of the ships.
    spaceport(id, spec) { const there = !!heapText(JSON.stringify(spec), p => M._world_spaceport(names.indexOf(id), p)); if (there) stuffs_(); return there; },
    /// The nearest date at which the star stands well over a place of a body.
    daylight(id, lat, lon) { const i = names.indexOf(id); return i < 0 ? null : M._world_daylight(i, lat, lon); },
    /// The nearest date at which the station or a ship of the people is in full light: sunlit('ship', 1).
    sunlit(what, which = 0) { return M._world_sunlit([null, 'rocket', 'station', 'ship', 'satellite', 'mine', 'yard', 'far', 'ferry'].indexOf(what), which); },
    launch(after = 12) { return !!M._world_launch(after); },
    /// The ship a people will send to another star, a row of numbers of alien/waves.json; escort('far') shows it.
    farship(form) { return !!heapText(JSON.stringify(form), p => M._world_farship(p)); },
    escort(what, { which = 0, ground = false } = {}) { return !!M._world_escort([null, 'rocket', 'station', 'ship', 'satellite', 'mine', 'yard', 'far', 'ferry'].indexOf(what || null), which, ground ? 1 : 0); },
    get rocket() {
      const p = M._world_rocket ? M._world_rocket() >> 3 : 0; if (!p) return null; const v = M.HEAPF64.subarray(p, p + 32);
      return { body: names[v[0]], seconds: v[1], high: v[2], speed: v[3], push: v[4], ambient: v[5], stage: v[6], stages: v[7], length: v[8], tonnes: v[9], orbit: v[10], climb: v[11], reach: ['easy', 'hard', 'barely', 'never'][v[12]], perTonne: v[13], away: v[14] < 0 ? null : v[14],
        escort: [null, 'rocket', 'station', 'ship', 'satellite', 'mine', 'yard', 'far', 'ferry'][v[15]], ground: !!v[16], satellites: v[17], station: !!v[18], ships: v[19], lat: v[20], lon: v[21], coming: !!v[22], pad: v[23] < 0 ? null : v[23], air: v[24], width: v[25], way: ['rocket', 'thread', 'river', 'beam', 'wings', 'tube'][v[26]], top: v[27], power: v[28], lead: v[29], come: v[30], flights: v[31] };
    },
    ship(i = 0) { const p = M._world_ship(i) >> 3; if (!p) return null; const v = M.HEAPF64.subarray(p, p + 7); return { to: names[v[0]], about: names[v[1]], part: v[2], share: v[3], speed: v[4], burns: v[5], from: v[6] }; },
    /// How far the gate of the refuge of a body stands open, 0..1 (Refuge.h); null: it has none.
    refuge(id) { const a = M._world_refuge ? M._world_refuge(names.indexOf(id)) : -1; return a < 0 ? null : a; },
    spires(id, skip = 0) { const p = M._world_spires(names.indexOf(id), skip) >> 3; return p ? { out: M.HEAPF64[p], drawn: M.HEAPF64[p + 1], ms: M.HEAPF64[p + 2] } : null; },
    sandworm(id, seconds = 12) { const p = M._world_sandworm(names.indexOf(id), seconds) >> 3; return p ? { body: id, lat: M.HEAPF64[p], lon: M.HEAPF64[p + 1], heading: M.HEAPF64[p + 2] } : null; },
    smoke(id = '') { return !!heapText(id, p => M._world_smoke(p)); },
    async wreck(id, part = 0) { await wrecks(); return !!heapText(id, p => M._world_wreck(p, part)); },
    /// How far a part of a place is: { step: 'lost' | 'coming' | 'light' | 'whole', share }. again: once more after a failure.
    wreckState(id, part = 0) {
      const p = (this.places || []).find(q => q.id === id), q = p && p.parts && p.parts[part]; if (!q || !q.model) return null; const at = came[q.model] || {}, s = heapText(id, n => M._world_wreck_state(n, part));
      return { step: ['lost', 'coming', 'light', 'whole'][s + 1], share: s === 1 ? at.whole || 0 : s === 2 ? 1 : at.light || 0 };
    },
    again(id, part = 0) { heapText(id, n => M._world_wreck_again(n, part)); },
    /// 1: the water of a dive is shown clear and lit, 0: as dark as it is. Pages say so beside the picture.
    thin(k) { M._world_thin(k); return this; },
    /// Keys or a stick held, ahead and aside -1..1, until the next call: over a sea and under it the camera goes where it looks. False where there is no sea.
    stroke(ahead, aside, fast) { return !!M._world_stroke(ahead, aside, fast ? 1 : 0); },
    /// A giant has no ground: ahead flies where the eyes look, into the clouds and out of them. Seconds of flight this frame; the keys do it by themselves.
    get airy() { return !!airs(this.state().body); },
    cruise(ahead, aside) { M._world_cruise(ahead, aside); return this; },
    /// null above the water. level: 0 the surface, 1 the bed.
    get under() { const p = M._world_under() >> 3, s = M.HEAPF64.subarray(p, p + 12); return s[0] ? { depthM: s[1], bedM: -s[2], pressurePa: s[3], temperatureC: s[4], light: s[5], measured: !!s[6], level: s[7], look: s[8], heading: s[9], lat: s[10], lon: s[11] } : null; },
    /// For checks: is the line of the water on the glass, and how high the eye is over the water, m.
    get waterline() { const p = M._world_under() >> 3; return M.HEAPF64[p] ? { under: true, split: false, over: -M.HEAPF64[p + 1] } : { under: false, split: !!M.HEAPF64[p + 2], over: M.HEAPF64[p + 1] }; },
    /// Who is near under water: {name, latin, distance, x, y: place in the picture, 0..1; line, film: of a made kind why it is so and whether a film shows it}.
    /// Share of the sides of the picture that is drawn: less than one while the video card is busy. sharp(.5) holds it for a measurement, sharp(0) lets go.
    sharp(fix = -1) { return M._world_scale(fix); },
    /** How much of the ground's finery a slow card is spared: 0 none, 3 all of it. */
    thrift(level = -1) { return M._world_thrift(level); },
    /// Where the time of a picture goes on the processor: the next `frames` pictures through the flight recorder of the engine, a promise of its lines
    /// (JSONL, for tools/pulse/analyze.py of the engine and tools/bench/pulse_table.py). Means only: Safari's clock steps by a millisecond.
    async pulse(frames = 300) { M._world_pulse(frames); for (;;) { await new Promise(r => setTimeout(r, 200)); const t = M.UTF8ToString(M._world_pulse_text()); if (t) return t; } },
    coarse(pixels = 5, stand = .5, rise = .41) { M._world_coarse(pixels, stand, rise); return this; },
    /// For measurements: seconds the scene stands still after a journey, so that the browser gives back what was deleted; 0: never.
    breath(seconds) { M._world_breath(seconds); return this; },
    near() { return M.UTF8ToString(M._world_near()).split('\n').filter(Boolean).map(l => { const [name, latin, d, x, y, line, film, id] = l.split('\t'); return { name, latin, distance: +d, x: +x, y: +y, ...line ? { line, film: film === '1' } : {}, ...+id ? { id: +id } : {} }; }); },
    /// Neutron stars: how many times slower than in truth the one in view is shown turning, null if it is none; beams and lines of the field, which no eye would see, drawn or not.
    get slower() { const i = names.indexOf(this.state().body); return scene.bodies[i]?.look === 'neutron' ? M._world_slower(i) : null; },
    unseen(on) { M._world_unseen(on ? 1 : 0); return this; },
    /// Nebulae as a bare eye would have them there, nearly grey; without it, as on photographs with a long exposure.
    bare(on) { M._world_nebula_eyes(on ? 1 : 0); return this; },
    /// Into the black hole in view (Fall.h): fall() goes down to the edge, stands there 17 s and falls, or lets go at once if it hangs; plunge() falls without a stop, hang() stays at the edge, gaze() gives the head back to the camera. Keys W and S, the wheel and the left stick push down and up.
    fall(what = 0) { const i = names.indexOf(this.state().body); return scene.bodies[i]?.look === 'hole' && !!M._world_fall(i, what); },
    hang() { return this.fall(1); }, plunge() { return this.fall(5); }, gazeFree() { return this.fall(2); },
    /// Inside the horizon: false (as it is) draws the sky closing into a point, true shows what the formulas give.
    knownInside(yes) { return this.fall(yes ? 4 : 3); },
    /// null, or: mode 'fall' | 'hang' | 'brake', r in GM/c2 (the horizon is rim, 2 without spin), spin 0..1, drag: radians a second of the Earth that space turns there, v of c outwards against free fall, own and earth: seconds passed for the traveller and on the Earth
    /// (stands still inside), pace: seconds of the Earth in one of his (0 inside), far and rate: the Earth's clock as a telescope shows it, sinking: on the way down to the edge, zoom of the lens, running: false on the way in, which is shown quicker, tempo times, height: m to the horizon by a ruler, wait: s until it falls by itself or null, tour: it will fall by itself in the end,
    /// tempo (seconds of the traveller in one of ours), felt m/s2, tide 1/s2, left s to the centre or null, dark 0..1, where a person and a craft are torn (r), metres in one r.
    get falling() {
      const p = M._world_falling() >> 3, s = M.HEAPF64.subarray(p, p + 25); if (!s[0]) return null;
      return { mode: ['', 'fall', 'hang', 'brake'][s[0]], r: s[1], v: s[2], own: s[3], far: s[4], rate: s[5], tempo: s[6], felt: s[7], tide: s[8], left: s[9] < 0 ? null : s[9], dark: s[10], person: s[11], craft: s[12], metres: s[13], earth: s[14], pace: s[15], sinking: !!s[16], zoom: s[17], running: !!s[18], height: s[19], wait: s[20] < 0 ? null : s[20], tour: !!s[21], spin: s[22], rim: s[23], drag: s[24], inside: s[1] <= s[23] };
    },
    /// Inside the Death Star (docs/film-planets.md): to a stop there by one movement of the camera: one of DECKS. A lift takes it from level to level. False where there are no such rooms.
    deck(stop = 'hangar', body) { return !!M._world_deck(names.indexOf(body || this.state().body), DECKS.indexOf(stop)); },
    /// Where one is in there: {stop, goal, metres from the opening, speed (m/s), middleM: metres to the middle of the station}; {coming: true} on the way to the opening, null outside.
    /// Also in the machine of the small folk of Tatooine: {crawler: true, stop, goal, metres to the hinge of its ramp (0 while still outside), room, speed, floor: metres over the sand}.
    get aboard() { if (M._world_crawls) { const p = M._world_crawls() >> 3, s = M.HEAPF64.subarray(p, p + 7); if (s[0] === 2) return { coming: true }; if (s[0]) return { crawler: true, stop: ROOMS[s[1]] || null, goal: s[2] < 0 ? null : ROOMS[s[2]], metres: s[5] < 0 ? 0 : s[3], speed: s[4], room: ROOMS[s[5]] || null, floor: s[6] }; }
      const p = M._world_aboard() >> 3, s = M.HEAPF64.subarray(p, p + 6); return !s[0] ? null : s[0] === 2 ? { coming: true } : { stop: DECKS[s[1]], goal: s[2] < 0 ? null : DECKS[s[2]], metres: s[3], speed: s[4], middleM: s[5] }; },
    /// Its lift (world/Lift.h): null away from it, else {inside: in the cabin, not in its doorway; buttons: [stop that names each, from the top], here, lit, held: numbers of buttons, null for none; door, speed: 0..1, seconds: of the ride}.
    /// Seconds one has been waiting for a room of the station or the warship that is still built; 0: none.
    get roomLate() { return M._world_room_late ? M._world_room_late() : 0; },
    get cabin() { if (!M._world_cabin) return null; const p = M._world_cabin() >> 3, s = M.HEAPF64.subarray(p, p + 9); if (!s[0]) return null; const n = i => s[i] < 0 ? null : s[i]; return { inside: s[0] === 2, buttons: Array.from({ length: s[1] }, (_, i) => DECKS[M._world_cabin_stop(i)]), here: n(2), lit: n(3), held: n(4), door: s[5], speed: s[6], seconds: s[7] }; },
    /// The button under a point of the picture, shares of it; without a point: where the camera looks. -1: none. press: the same as a finger on it.
    cabinAt(x = -1, y = 0) { return M._world_cabin_at ? M._world_cabin_at(x, y) : -1; },
    cabinHover(i = -1) { if (M._world_cabin_hover) M._world_cabin_hover(i); },
    cabinPress(i) { return !!(M._world_cabin_press && M._world_cabin_press(i)); },
    /// What stands on the buttons: 640 x 1344 bytes, white on black, 96 rows of pixels a button.
    cabinNames(bytes) { return !!(M._world_cabin_names && heap(bytes, p => M._world_cabin_names(p, bytes.length))); },
    /// Into the machine of the small folk of Tatooine and through its rooms (docs/film-planets.md), one movement of the camera: one of ROOMS. False where it is not.
    crawler(stop = 'hold', body) { return !!M._world_crawler(names.indexOf(body || this.state().body), ROOMS.indexOf(stop)); },
    /// The glacier of the planet Mann (docs/film-planets.md): to a stop there: 'glacier' (over it) | 'clouds' (under the frozen ones) | 'hole' | 'hollow' (under the ice) | 'brine' (over it) | 'deep' (in it, among the porous ice) | 'out'. False where there is none.
    glacier(stop = 'hollow', body) { return !!M._world_glacier(names.indexOf(body || this.state().body), ICE.indexOf(stop)); },
    /// null when away from it; {coming: true} on the way there; {stop, goal, metres over the ice (below zero under it), brineM: metres down to the brine, speed}.
    get descent() { const p = M._world_descent() >> 3, s = M.HEAPF64.subarray(p, p + 6); return !s[0] ? null : s[0] === 2 ? { coming: true } : { stop: ICE[s[1]], goal: s[2] < 0 ? null : ICE[s[2]], metres: s[3], brineM: s[4], speed: s[5] }; },
    /// The halls under the icefall of an icy planet of ours (docs/alien-systems.md): to a stop there: 'tunnel' | 'hall' | 'lake' | 'blue' | 'out'; without one the next. False where there are none.
    halls(stop, body) { const u = this.beneath, to = stop || (u && !u.coming ? HALLS[(HALLS.indexOf(u.goal || u.stop) % 4) + 1] : 'hall'); return !!M._world_halls(names.indexOf(body || this.state().body), HALLS.indexOf(to)); },
    /// Where one is under the ice: the stop, the one one is on the way to, metres over the lake; null outside.
    get beneath() { const p = M._world_beneath() >> 3, s = M.HEAPF64.subarray(p, p + 5); return !s[0] ? null : s[0] === 2 ? { coming: true } : { stop: HALLS[s[1]], goal: s[2] < 0 ? null : HALLS[s[2]], metres: s[3], speed: s[4] }; },
    /// The city in the clouds of Eola (docs/eola.md): the camera is led to a place of TOWN; fly false: there at once. False where there is no city.
    skytown(stop = 'terrace', fly = true, body) { asked++; return !!M._world_skytown(names.indexOf(body || this.state().body), TOWN.indexOf(stop), fly ? 1 : 0); },
    get town() { const p = M._world_town() >> 3, s = M.HEAPF64.subarray(p, p + 8); return !s[0] ? null : s[0] === 2 ? { coming: true, goal: TOWN[s[1]] } : { goal: s[1] < 0 ? null : TOWN[s[1]], walks: !!s[2], over: s[3] > 1e6 ? null : s[3], at: [s[4], s[5], s[6]], ready: s[7] }; },
    /// The living ocean of Orthea (docs/living-ocean.md): to a place there: one of TIDE, 'out' leaves it; light: 'night' | 'amber' | 'white', without it as it is. False where there is none.
    tide(stop = 'station', light, body) { if (light) this.sunOver(null);      // an hour chosen by hand would take the sun along to the new place
      return !!M._world_tide(names.indexOf(body || this.state().body), TIDE.indexOf(stop), ['night', 'amber', 'white'].indexOf(light)); },
    /// null when away from it; {coming: true} on the way there; {stop, goal, metres over the ocean, speed, grown: 0..1, how far the columns have risen}.
    get tiding() { const p = M._world_tiding() >> 3, s = M.HEAPF64.subarray(p, p + 6); return !s[0] ? null : s[0] === 2 ? { coming: true } : { stop: s[1] ? TIDE[s[1]] : null, goal: s[2] < 0 ? null : TIDE[s[2]], metres: s[3], speed: s[4], grown: s[5] }; },
    /// The caves under the towers of earth of M6-117 (docs/film-planets.md): to a stop there: 'hall' | 'nest' | 'out'; without one to the hall, and from there to the nest and back. False where there are none.
    caves(stop, body) { const h = this.hollow, to = stop || (h && !h.coming && (h.goal || h.stop) === 'hall' ? 'nest' : 'hall'); return !!M._world_caves(names.indexOf(body || this.state().body), CAVES.indexOf(to)); },
    /// null outside of them; { coming: true } on the way there; else the stop passed, the goal of the movement or null, metres over the ground (below zero under it), and of the flock how many fly and are drawn.
    get hollow() { const p = M._world_hollow() >> 3, s = M.HEAPF64.subarray(p, p + 8); return !s[0] ? null : s[0] === 2 ? { coming: true } : { stop: CAVES[s[1]], goal: s[2] < 0 ? null : CAVES[s[2]], metres: s[3], speed: s[4], flying: s[5], drawn: s[6], ms: s[7] }; },
    /// The settlement round a lake in the rock of Arrakis (docs/film-planets.md): to a stop there: 'shore' | 'water' | 'ring' | 'out'; without one the next. False where there is none.
    /// Places under the ground of an own planet: grottos lists them ({kind, lat, lon...}), grotto(which, stop) goes there: 'hall', 'water', 'nook', 'out'; without a stop to the next one.
    get grottos() { const id = this.state().body, b = scene.bodies[names.indexOf(id)]; return b && b.info && b.info.grottos && !this.past && !this.aged ? b.info.grottos : []; },
    grotto(which, stop, body) { const u = this.grotting, here = u && !u.coming, k = which ?? (u ? u.which : 0), to = stop || (here && u.which === k ? GROTTO[(GROTTO.indexOf(u.goal || u.stop) % 3) + 1] : 'hall'); return !!M._world_grotto(names.indexOf(body || this.state().body), k, GROTTO.indexOf(to)); },
    /// {coming, which} on the way there; inside {which, stop, goal, metres over the water, speed, day: 0..1, bytes on the video card}; else null.
    get grotting() { const p = M._world_grotting() >> 3, s = M.HEAPF64.subarray(p, p + 8); return !s[0] ? null : s[0] === 2 ? { coming: true, which: s[6] } : { which: s[6], stop: GROTTO[s[1]], goal: s[2] < 0 ? null : GROTTO[s[2]], metres: s[3], speed: s[4], day: s[5], bytes: s[7] }; },
    cistern(stop, body) { const u = this.seeping, to = stop || (u && !u.coming ? CISTERN[(CISTERN.indexOf(u.goal || u.stop) % 3) + 1] : 'shore'); return !!M._world_cistern(names.indexOf(body || this.state().body), CISTERN.indexOf(to)); },
    /// null when away from it; {coming: true} on the way there; {stop, goal, metres over the lake, speed, day: 0..1, how much of the sun comes through the slit}.
    get seeping() { const p = M._world_seeping() >> 3, s = M.HEAPF64.subarray(p, p + 6); return !s[0] ? null : s[0] === 2 ? { coming: true } : { stop: CISTERN[s[1]], goal: s[2] < 0 ? null : CISTERN[s[2]], metres: s[3], speed: s[4], day: s[5] }; },
    /// Inside an icy moon (docs/inside.md): to a stop there, one movement: 'out' | 'water' (in the crack) | 'ice' (its lower side) | 'bed'. False where there is no way in.
    inside(stop = 'bed', body) { return !!M._world_inside(names.indexOf(body || this.state().body), ['out', 'water', 'ice', 'bed'].indexOf(stop)); },
    /// 1: the room is lit as a whole, which the page has to call invented; 0: only the lamp.
    insideLit(k) { M._world_inside_clear(k); return this; },
    /// null, or: coming (still over the mouth), depthM, waterM over the eye, pressurePa, temperatureC, wet, stop passed, goal (null: at rest or by hand), bedM, climb m/s, iceM, oceanM, coreM, levelM of the water, known: an open crack.
    get within() { const p = M._world_within() >> 3, s = M.HEAPF64.subarray(p, p + 15), at = ['out', 'water', 'ice', 'bed']; if (!s[0]) return null; if (s[0] === 2) return { coming: true };
      return { coming: false, depthM: s[1], waterM: s[2], pressurePa: s[3], temperatureC: s[4], wet: !!s[5], stop: at[s[6]], goal: s[7] < 0 ? null : at[s[7]], bedM: s[8], climb: s[9], iceM: s[10], oceanM: s[11], coreM: s[12], levelM: s[13], known: !!s[14] }; },
    home() { M._world_rise(); return this; },
    /// Sticks for fingers (atlas/touch.js): x to the right, y ahead or up, -1..1, and seconds since the last call. Swimming up to the surface with the head up goes through it.
    get steers() { const s = this.state(); return !s.craft && !s.flying; },
    drive(x, y, dt) { M._world_drive(x, y, dt); return this; },
    gaze(x, y, dt) { M._world_gaze(x, y, dt); return this; },
    /// For checks: ms a frame for the light between a craft and its ground (0: none, -1: as usual), shade in its corners.
    bounce(ms = -1, corners = true) { M._world_bounce(ms, corners ? 1 : 0); return this; },
    /// x, y: shares of the picture; the ground there stays under the pointer.
    wheel(f, x = NaN, y = NaN) { M._world_wheel(f, x, y); return this; }, zoom(f, x = NaN, y = NaN) { M._world_zoom(f, x, y); return this; }, pan(x, y) { M._world_pan(x, y, canvas.clientHeight); return this; }, turn(x, y) { M._world_turn(x, y); return this; }, time(jd) { M._world_time(jd); return this; }, get jd() { return M._world_date(); },
    // Days of the scene in a second here: everything goes round and turns by it, the camera stays. `carried`: how far it has fallen behind the ground under it, degrees of longitude.
    // rounds(): days of the shortest and the longest way round the body in view, null where nothing goes round it.
    rush(days) { M._world_rush(days); return this; }, get carried() { return M._world_carried(); }, rounds(id = this.state().body) { const i = names.indexOf(id); if (i < 0) return null; const p = M._world_rounds(i) >> 3, a = M.HEAPF64[p], b = M.HEAPF64[p + 1]; return a ? [a, b] : null; },
    /// Where the body stands and how big it is in the overview, shares of the page (radius: of its height). The camera slides there by itself.
    /// The city of a people round their planet in a year (CityShell.h): shell of alien/nations.json, year: null is today; shell null: nothing is drawn.
    shell(id, shell, year) { city.at = shell && id ? { id, shell, year: year || 0 } : null; city_(); return this; },
    /// Another age of a body, whole, as from orbit: t is billions of years after birth, null or today's: back to the real one.
    /// story: `await GenesisTime.story(base)` of atlas/time.js, base: the folder with evolution/ and globe/. Pages say what is drawn by eye.
    /// The body that stands at another age, or null. Its craft, airliners, herds and satellites are of today and are not told of then; a page hides its own marks of it too.
    /// Why there is no way down to the ground of the age shown: 'soon' (it is being made), 'melt', 'steam', 'cloud', 'grow'; null: there is one, or it is today.
    /// 'load': its maps are on the way and the ground of today is still seen.
    get barred() { const a = ages.now; if (ages.wait && ages.wait === this.state().body) return 'load'; return !a || this.state().body !== a.body ? null : a.solid ? a.faults > 4 ? null : 'soon' : a.why; },
    get aged() { return ages.twin ? ages.twin.id : ages.now ? ages.now.body : null; },
    /// body: which one, the one the camera is at by default. Before the camera comes: ready(story, t, base, body) opens the maps and waits.
    async age(story, t, base, body = this.state().body) {
      const today = t == null || Math.abs(t - story.nowGyr) < 1e-6, b = ages.twin;
      if (b) {      // low over the ground of an age: it stays until that of the new one is ready
        const s = this.state(), a = b.maps; if (!today && b.id === body && b.base === base) { if (a.t === t && s.body === body && s.altitude < REACH * scene.bodies[b.now].radius) return this; if (!a.spare) { await a.go(t); if (a.t !== t || ages.twin !== b) return this; a.mute = true; a.step(1); a.mute = false; if (a.solid && s.body === body && s.altitude < REACH * scene.bodies[b.now].radius) { clearTimeout(ages.late); ages.late = setTimeout(() => ground_(a), 350); return this; } } }
        if (!today && b.id === body && b.base === base && !a.spare) { await a.go(t); if (a.t !== t || ages.twin !== b) return this; up_(); ages.now = a; a.begin(); a.step(1); watch_(); return this; } up_(today);
      }
      const i = names.indexOf(body); if (i < 0) return this;
      if (!today && ages.wait === body && ages.next && ages.next.base === base) { ages.want = t; return this; }
      if (t == null || Math.abs(t - story.nowGyr) < 1e-6) { ages.turn++; ages.now = ages.wait = ages.made = null; M._world_age(i, 0); return this; }
      if (!ages.now || ages.now.base !== base) {
        const turn = ++ages.turn; ages.wait = body; ages.want = t; let a; try { a = await this.ready(story, base, body); do { t = ages.want; await a.go(t); } while (t !== ages.want); } finally { if (turn === ages.turn) ages.wait = null; } if (turn !== ages.turn) return this;
        ages.now = a; a.body = names[i]; ages.next = null; a.step(1); ages.last = performance.now(); watch_();
        // Who is low by now stays there over the ground of today till that of the age is made; the ball of age.js, coarse from near, would throw the camera up.
        for (let n = 0; n < 9 && ages.now === a && !a.failed && low_(a); n++) { while (ages.busy) await new Promise(ok => setTimeout(ok, 60)); if (ages.now === a) { a.step(1); await ground_(a); } }
        if (ages.now !== a) return this; a.begin(); t = a.t;
      }
      const p = ages.now.go(t); if (p) p.catch(e => console.warn('world: ' + e.message)); const tick = now => { const a = ages.now; if (!a) { ages.raf = 0; return; } const more = a.step(Math.min(.1, (now - ages.last) / 1000)); ages.last = now; ages.raf = more ? requestAnimationFrame(tick) : 0; };
      if (!ages.raf) { ages.last = performance.now() - 16; ages.raf = requestAnimationFrame(tick); } return this;
    },
    /// The maps of a body's other ages, opened ahead: age() of the same base takes them at once.
    async ready(story, base, body = this.state().body) {
      const i = names.indexOf(body); if (ages.next && ages.next.base === base) return ages.next.made;
      const next = ages.next = { base, made: (async () => { if (!window.GenesisAge) await script(HERE + 'age.js'); const a = await GenesisAge.open(story, base, s => a && a.mute || heap(new Uint8Array(s.buffer), p => M._world_age(i, p)), (k, w, h, b) => heap(b, p => M._world_age_map(k, w, h, p)),
        (b, n) => b ? heap(b, p => M._world_age_sheets(p, n)) : M._world_age_sheets(0, 0), (b, n, fine) => heap(b, p => M._world_age_turns(p, n, fine)), cuts_); return a; })() };
      next.made.catch(() => { if (ages.next === next) ages.next = null; }); return next.made;
    },
    /// The whole system of the body the camera is at, at another age (Era.h, era.js): {size, kelvin, light, dust, hole, today, rings, mass, bodies: {id: [size, orbit]}}
    /// against today's; size 0: the body is not there. null: back to today. One body close up at that age: age().
    era(e, body = this.state().body) {
      this.past = e && !e.today ? e : null; ages.era = e ? [e, body] : null; if (!e) { M._world_era(names.indexOf(body), 0, 0); return this; }
      const w = ages.twin, rows = Object.entries({ ...(w ? { [w.id]: [1, 1] } : {}), ...e.bodies }).flatMap(([id, [s, a]]) => w && w.id === id ? [[w.old, 0, a], [w.now, s, a]] : [[names.indexOf(id), s, a]]).concat([...ages.hidden].map(i => [i, 0, 1])).filter(r => r[0] >= 0), v = new Float64Array([1, e.size, e.kelvin, ...e.light, e.dust || 0, e.hole || .05, e.today ? 1 : 0, e.rings === false ? 0 : 1, e.mass || 1, e.ago || 0, ...rows.flat()]);
      heap(new Uint8Array(v.buffer), p => M._world_era(names.indexOf(body), p, v.length)); return this;
    },
    /// The stars of a system at another moment of their lives: what GenesisLives.of(q).at(t) gives (lives.js). null: as they are today. Bodies that are
    /// not stars keep their size, their orbits widen as their star grows lighter.
    lives(s) {
      if (!s || s.today) { this.past = null; heapText('[]', p => M._world_fates(p)); return this; }
      const G = 1.32712440018e20, day = 86400, rows = [], bodies = {}, B = scene.bodies, root = i => { while (B[i].parent >= 0) i = B[i].parent; return i; }, own = new Set(Object.keys(s.stars).map(id => names.indexOf(id)).filter(i => i >= 0));
      for (const [id, v] of Object.entries(s.stars)) {
        const i = names.indexOf(id); if (i < 0) continue; const o = s.orbits[id], r = v.R * 695700e3, row = { i, radius: r, kelvin: v.K, gravity: G * v.M / (r * r), light: heatOf(v.K) }; rows.push(row);
        if (v.kind === 'gone') { Object.assign(row, { gone: true, radius: 1, gravity: 274 }); bodies[id] = [0, 1]; continue; }
        if (v.kind === 'hole') Object.assign(row, { look: 'hole', radius: 2 * 1476.625 * v.M, fit: 12 });
        if (v.kind === 'white') row.fit = 3 * Math.min(1, .012 / v.R) + 1;      // seen small beside what it was: a quarter of the disc
        if (v.kind === 'neutron') { const q = GenesisLives.ember(v.since); Object.assign(row, { look: 'neutron', fit: 4, light: heatOf(4e4), kelvin: q.kelvin, neutron: { id, radiusKm: r / 1000, massSun: v.M, kelvin: q.kelvin, ms: q.ms, gauss: 3e12, lean: 40, dim: q.ms > 700, spots: [[40, 0, 4, 2.2, 0], [140, 180, 4, 2.2, 0]], ...(q.cloud && { nebula: { kind: 'shell', pc: [q.cloud, q.cloud], ring: 0, torus: 0 } }) } }); }
        if (o && o.free) { const fast = (o.kms * 1000) ** 2, GM = G * 3, a = GM / fast; Object.assign(row, { a, e: 1 + o.au * AU / a, n: Math.sqrt(GM / a ** 3) * day, since: o.since * 365.25e9 }); }
        else if (o) { const a = o.au * AU; Object.assign(row, { a, e: o.e, n: Math.sqrt(G * o.m / a ** 3) * day }); }
      }
      if (rows.length) { const top = root(rows[0].i); B.forEach((b, i) => { if (b.parent < 0 || own.has(i) || root(i) !== top || !own.has(b.parent) || !b.a) return; const k = s.thinner; rows.push({ i, a: b.a / k, e: b.e, n: b.n * k * k }); }); }
      this.past = { bodies, lives: s }; heapText(JSON.stringify(rows), p => M._world_fates(p)); return this;
    },
    /// All bodies of the system a body belongs to, rows [id, what it goes round]; the star first, round null.
    kin(body = this.state().body) { const B = scene.bodies, root = i => { while (B[i].parent >= 0) i = B[i].parent; return i; }, i = names.indexOf(body); if (i < 0) return []; const r = root(i); return B.flatMap((b, k) => root(k) === r && called(k) ? [[called(k), b.parent >= 0 ? called(b.parent) : null]] : []); },
    /// The ground of a planet that came with its numbers alone, as the files of a globe: {info, files: {'height.bin', 'ground.jpg'}, maps: {life, ground, clouds}, each {w, h, data: RGBA}}, addresses
    /// good until free(). Made here if nobody has been there, a second or two; null: it has none, or its files lie on the server.
    async ground(id) {
      await seed(id); const g = made[id]; if (!g) return null; const { relief, pictures, clouds } = g.files.ready, wide = (rgb, w, h) => { const data = new Uint8ClampedArray(w * h * 4).fill(255); for (let i = 0, n = rgb ? w * h : 0; i < n; i++) { data[i * 4] = rgb[i * 3]; data[i * 4 + 1] = rgb[i * 3 + 1]; data[i * 4 + 2] = rgb[i * 3 + 2]; } return { w, h, data }; };
      const [life, ground] = await Promise.all(pictures.slice(0, 2).map(async p => wide(new Uint8Array(await p.blob.arrayBuffer()), p.width, p.height))), sky = clouds ? wide(clouds.data, clouds.width, clouds.height) : { w: 2, h: 1, data: new Uint8ClampedArray(8) };
      const c = new OffscreenCanvas(ground.w, ground.h); c.getContext('2d').putImageData(new ImageData(ground.data, ground.w, ground.h), 0, 0); const files = { 'height.bin': URL.createObjectURL(await new Response(relief.stream().pipeThrough(new CompressionStream('deflate'))).blob()), 'ground.jpg': URL.createObjectURL(await c.convertToBlob()) };
      return { info: g.info, files, maps: { life, ground, clouds: sky }, free: () => Object.values(files).forEach(u => URL.revokeObjectURL(u)) };
    },
    /// The history of the people of a planet by its numbers and how many moons it has (world_nation of Worker.cpp), some ten seconds in a worker of its own: an object, {no: why} where there is
    /// none. signal: of an AbortController, stops the work at once.
    nation(numbers, moons = 0, signal) {
      return new Promise((ok, no) => { if (signal && signal.aborted) return no(new Error('over')); const w = digger(), end = f => x => { w.terminate(); f(x); }; if (signal) signal.addEventListener('abort', () => end(no)(new Error('over')), { once: true });
        w.onmessage = e => { if ('told' in e.data) end(ok)(JSON.parse(e.data.told)); else if (e.data.why) end(no)(new Error(e.data.why)); }; w.onerror = e => end(no)(new Error(e.message)); w.postMessage({ nation: JSON.stringify(numbers), moons }); });
    },
    /// Is the body there at the age shown?
    there(id) { const q = this.past && this.past.bodies && this.past.bodies[id]; return !q || q[0] > 0; },
    layout(a) { const n = this.anchor = { x: .5, y: .5, radius: .37, ...this.anchor, ...a }; M._world_layout(n.x, n.y, n.radius); return this; },
    /// Animals that live on the planets by fauna.json; models from base. Below three kilometres they appear by themselves.
    async animals(table, base = '') {
      const t = typeof table === 'string' ? await json(table) : table; this.wild = { table: t, base }; herdsOf(names); for (const i of Object.keys(open)) settled(names[i]); return this;
    },
    /// Who lives on the body in the middle of the picture at the moment shown: {table, base} as animals() takes them, null: nobody that is known.
    get living() { const id = this.state().body; if (this.aged !== id) return !this.past && this.wild && this.wild.table.planets[id] ? this.wild : null; const w = ages.twin; return folk_(w && w.id === id ? w.maps : ages.now); },
    /// The climate of the ground of another age under the camera, for the thermometer: {g: its numbers as in globe.json, warm: {w, h, t: C}}; null: today's, or none yet.
    get climate() { const w = ages.twin; return w && w.id === this.state().body && this.aged === w.id ? w.climate : null; },
    /// A view of the nearest herd for go(): {body, lat, lon, distance, tilt, heading, file, name, latin, real}, null: nobody. file: this kind, else any in turn.
    async find(file, from) {      // from: {lat, lon} to look from there, not from under the eye; quiet: only where it is, nothing is made ready for a look
      if (this.aged && !(ages.twin && ages.twin.maps.made)) await bygones().catch(() => {});
      const s = { ...this.state(), ...from }; if (!this.aged) await settled(s.body); let w = this.living, p = w && w.table.planets[s.body]; if (!p) return null;
      if (p.past && !(ages.twin && ages.twin.wild === w)) {      // no ground of that age yet: it is made once the camera has come down over the land where the finds are
        const k = Math.max(0, p.kinds.findIndex(q => (q.id || q.file) === file)), l = p.kinds[k].lands[0]; await this.go({ lat: (l[0] + l[1]) / 2, lon: (l[2] + l[3]) / 2, distance: 9e5, tilt: 0, heading: 0, fly: true });
        for (const from = performance.now(); !(w = this.living, w && ages.twin && ages.twin.wild === w);) { if (this.aged !== s.body || performance.now() - from > 90000) return null; await new Promise(ok => setTimeout(ok, 100)); }      // the list is made anew when finer maps come
        p = w.table.planets[s.body]; if (!p) return null;
        s.lat = this.state().lat; s.lon = this.state().lon; }
      const n = p.kinds.length;
      for (let i = 0; i < (file ? 1 : n); i++) {
        const k = file ? p.kinds.findIndex(q => (q.id || q.file) === file) : w.turn = ((w.turn ?? -1) + 1) % n; if (k < 0) return null;
        const turn = this.sought = (this.sought || 0) + 1; M._world_seek(names.indexOf(s.body), k, s.lat, s.lon); let f = 0; for (const from = performance.now(); !(f = M._world_found());) { await new Promise(r => setTimeout(r, 30)); if (turn !== this.sought || performance.now() - from > 9e4) return null; }      // a newer search takes the place of this one
        const [kind, lat, lon, distance, tilt] = M.HEAPF64.subarray(f >> 3, (f >> 3) + 5); if (kind >= 0) { const q = p.kinds[k]; if (from && from.quiet) return { body: s.body, lat, lon }; await Promise.all([q, ...(q.forms || []).filter(f => f.file)].map(f => this.beast(f.file, w.base, f.speed || q.speed).catch(() => 0))); M._world_glade(names.indexOf(s.body), lat, lon, 0, distance + 4, Math.min(distance * .6, 60), Math.max(9, Math.min(distance * .45, 40))); return { body: s.body, lat, lon, distance: distance * (p.past ? .8 : 1), tilt: p.past ? Math.min(tilt, 74) : tilt, heading: 0, file: q.file, kind: q.id || q.file, name: q.name, latin: q.latin || null, real: p.real, ...(p.past ? { past: true, known: q.known, guess: q.guess, as: q.as || null } : {}) }; }
      }
      return null;
    },
    /// Resolves when the kinds that the numbers of the planet give stand in the table (Made.h).
    settled() { return settled(this.state().body); },
    /// One animal led along a straight line, so that its forefoot comes down at a place in `land` seconds of the scene: {file, lat, lon, heading in degrees,
    /// foot: 'left' or 'right', land (or a function that gives it once its files are here), size: 1, speed: of its file (the table knows those of the herds)}. The camera is already there. It walks on by itself; null lets it go.
    /// Resolves to true once it is on its way (its files are fetched and packed first, some ten seconds, so ask for them before with ready: true; they stay until march(null)), to false where nobody can be led.
    async march(m) {
      if (!m) { M._world_march(-1, 0, 0, 0, 0, 0, 1); return true; } const w = this.living || this.wild; if (!w) return false;
      const speed = m.speed || (Object.values(w.table.planets).flatMap(p => p.kinds).find(k => k.file === m.file) || {}).speed || LED[m.file] || 1, kind = await this.beast(m.file, w.base, speed);
      for (let i = 0; !M._world_hold(kind) && i < 1200; i++) await new Promise(ok => setTimeout(ok, 100)); if (m.ready) return true; for (let i = 0; i < 200; i++) { if (M._world_march(kind, m.lat, m.lon, m.heading || 0, m.foot === 'right' ? 0 : 1, (typeof m.land === 'function' ? m.land() : m.land) ?? 6, m.size || 1)) return true; await new Promise(ok => setTimeout(ok, 50)); } return false;
    },
    /// The one led stands still in the middle of its step, as long as the film does; null of march() does not end that.
    halt(on) { M._world_march_stands(on ? 1 : 0); return this; },
    /// A herd every step of which the caller gives, one call a picture: drove(file, [{lat, lon, heading, size, gone: metres walked, was, act, blend, look, raise, bend}, ...]); look, raise: degrees the head is turned to the right and up, bend: the body to the right; was, act: 0 stands, 1 walks, 3 looks, 6 runs, 8 all ears.
    /// Its model has to be there: await drove(file). False: it is not. Null: the herds of the place come back.
    drove(file, all) {
      if (!file) { if (this.droves) M._world_drove(-1, 0, 0); this.droves = null; return true; } const w = this.living || this.wild; if (!w) return false;
      if (!all) { const speed = (Object.values(w.table.planets).flatMap(p => p.kinds).find(k => k.file === file) || {}).speed || LED[file] || 1; return this.beast(file, w.base, speed).then(async kind => { for (let i = 0; !M._world_hold(kind) && i < 1200; i++) await new Promise(ok => setTimeout(ok, 100)); this.droves = { file, kind }; return true; }); }
      if (!this.droves || this.droves.file !== file) return false; if (!all.length) { M._world_drove(-1, 0, 0); return true; } const v = new Float64Array(all.length * 11); all.forEach((b, i) => v.set([b.lat, b.lon, b.heading, b.size, b.gone, b.was, b.act, b.blend, b.look || 0, b.raise || 0, b.bend || 0], i * 11)); let ok = false; heap8(v, p => { ok = !!M._world_drove(this.droves.kind, p, all.length); }); return ok;
    },
    /// The fall of the asteroid seen from the ground (Omen.h): {body, toward: degrees from north to the place of the blow, ago: seconds since the flash, azimuth, high, wide: of the stone, degrees, clock}; null: nothing.
    /// True once its program is built.
    omen(q) { return !!(q ? M._world_omen(names.indexOf(q.body), q.toward, q.ago, q.azimuth, q.high, q.wide, q.clock) : M._world_omen(-1, 0, -9, 0, 0, 0, 0)); },
    /// Null: nobody is led. {land: seconds until the foot stands, below zero since then, lat, lon, height over the sphere, normal: [x, y, z] in the axes of the body, down}. Before the first picture of it the place is the one asked for.
    marching() { const p = M._world_marching() >> 3; if (!p) return null; const [land, lat, lon, height, x, y, z, down] = M.HEAPF64.subarray(p, p + 8); return { land, lat, lon, height, normal: [x, y, z], down: !!down }; },
    /// Herds in the picture, the nearest first: {id: of one of them for follow(), file, name, latin, real, count, distance, x, y in shares of the page, above the heads}.
    herds() {
      const l = this.living, p = l && l.table.planets[this.state().body]; if (!p || p.past && !(ages.twin && ages.twin.wild === l)) return [];
      const n = M._malloc(4), a = M._world_herds(n) >> 2, c = M.HEAP32[n >> 2], out = []; M._free(n);
      for (let i = 0; i < c; i++) { const r = M.HEAPF32.subarray(a + i * 6, a + i * 6 + 6), k = p.kinds[r[0]]; out.push({ id: r[5], file: k.file, kind: k.id || k.file, name: k.name, latin: k.latin || null, real: p.real, past: !!p.past, count: r[1], distance: r[2], x: r[3], y: r[4] }); } return out;
    },
    /// Where the ear is and what stands round it (Hearing.h, site/space.js): {body, right, up, back: axes of the camera in those of the body, eye: metres, over: the ground, under: water, woods, snow: 0..1, roof: metres or -1, brink: metres down to the nearest water, wind: m/s along those axes,
    /// ways: eight from north to east, {wall, hill, high, water} in metres, -1 none}; null far from every ground.
    ear() {
      if (!M._world_ear) return null; const n = M._malloc(4), a = M._world_ear(n) >> 3, c = M.HEAP32[n >> 2]; M._free(n); if (c < 22) return null; const v = [...M.HEAPF64.subarray(a, a + c)], ways = [];
      for (let i = 22; i + 3 < c; i += 4) ways.push({ wall: v[i], hill: v[i + 1], high: v[i + 2], water: v[i + 3] });
      return { body: v[0], right: v.slice(1, 4), up: v.slice(4, 7), back: v.slice(7, 10), eye: v.slice(10, 13), over: v[13], under: v[14], woods: v[15], snow: v[16], roof: v[17], brink: v[18], wind: v.slice(19, 22), ways };
    },
    /// Great things that go on sounding: {what: 'plane' | 'train' | 'strike' | 'tornado' | 'rocket' | 'car' | 'streets', id, at: as in cries(), size, speed, burns}.
    sources() {
      if (!M._world_sources) return []; const n = M._malloc(4), a = M._world_sources(n) >> 3, c = M.HEAP32[n >> 2], out = []; M._free(n);
      for (let i = 0; i + 7 < c; i += 8) { const [what, id, x, y, z, size, speed, burns] = M.HEAPF64.subarray(a + i, a + i + 8); out.push({ what: ['', 'plane', 'train', 'strike', 'tornado', 'rocket', 'car', 'streets'][what], id, at: [x, y, z], size, speed, burns }); } return out;
    },
    /// What is between the ear and a place, `at` as in cries(): {over: metres the way over the hills is longer, wall: metres to a house in the way or -1}.
    muffled(at) { const p = M._world_muffled(at[0], at[1], at[2]) >> 3; return { over: M.HEAPF64[p], wall: M.HEAPF64[p + 1] }; },
    /// Animals that have begun to call since the last question: {mass in kg, length, distance in metres, side -1..1, force 0..1, seconds, mouth, kind, why: 0 its own, 1 alarm, 2 threat, 3 a child, at: metres from the eye along the axes of the body}.
    cries() { const n = M._malloc(4), a = M._world_cries(n) >> 2, c = M.HEAP32[n >> 2], out = []; M._free(n); for (let i = 0; i + 11 < c; i += 12) { const [mass, length, distance, side, force, seconds, mouth, kind, why, ...at] = M.HEAPF32.subarray(a + i, a + i + 12); out.push({ mass, length, distance, side, force, seconds, mouth: mouth > 0, kind, why, at }); }
      for (const l of M.UTF8ToString(M._world_sea_cries()).split('\n')) if (l) { const [file, length, distance, side, why, at, voice] = l.split('\t'); out.push({ sea: true, file, length: +length, distance: +distance, side: +side, why: +why, force: 1, at: at.split(',').map(Number), voice: voice ? JSON.parse(voice) : null }); }      // whom one hears under water
      return out; },
    /// What is heard of a settlement (Settlers.h): fire, wheels, engines: how loud they go on beside the camera; blows: what has begun since the last question, {sort, distance in metres, side -1..1, force, pitch 0..1, tall}.
    noises() { const n = M._malloc(4), a = M._world_noises(n) >> 2, c = M.HEAP32[n >> 2], [fire, wheels, engines, ...w] = M.HEAPF32.subarray(a, a + 12), where = [w.slice(0, 3), w.slice(3, 6), w.slice(6, 9)], blows = []; M._free(n); for (let i = 12; i + 8 < c; i += 9) { const [sort, distance, side, force, pitch, tall, ...at] = M.HEAPF32.subarray(a + i, a + i + 9); blows.push({ sort: ['hammer', 'tool', 'spade', 'word', 'knock', 'hum'][sort], distance, side, force, pitch, tall, at }); } return { fire, wheels, engines, where, blows }; },
    /// What is under a point of the page (shares of it), whatever it is but an animal: the numbers it was made from, as World::told() gives them, body: its id; null: nothing that can say so. thingOf() adds what
    /// takes a moment: of ground, water and plants what the place is like (`place`), of a plant of the herbarium its name and the reason for it (`species`), of a building what its people build of (`built`).
    thingAt(x, y) { const s = M._world_told ? M.UTF8ToString(M._world_told(x, y)) : ''; if (!s) return null; const t = JSON.parse(s); t.number = t.body; t.body = names[t.body]; return t; },
    /// One of a settlement again, by the `id` thingAt() gave: what they do now; null: gone indoors or out of sight.
    personOf(id) { const s = M._world_told_of ? M.UTF8ToString(M._world_told_of(id)) : ''; return s ? JSON.parse(s) : null; },
    /// The numbers of an invented planet, as in worlds.json; null: a real one.
    async numbersOf(id) { const [, p] = await planetOf(id).catch(() => [null, null]); return p && !p.gas ? p.numbers || (await worlds())[id] || null : null; },
    /// A star, a planet or a moon in the scene as it is seen from the camera: {radiusKm, km: from the body at hand}.
    discOf(id) { const i = names.indexOf(id), b = scene.bodies[i]; if (i < 0 || !b || !M._world_apart) return {}; const m = M._world_apart(i); return { radiusKm: b.radius / 1000, ...m > 0 ? { km: m / 1000 } : {} }; },
    /// An animal from its side for a drawing of its size: {outline, along, up}, null: its body is not here.
    sideOf(id) { const s = M._world_beast_side ? M.UTF8ToString(M._world_beast_side(id)) : ''; return s ? JSON.parse(s) : null; },
    async thingOf(t) {
      const out = { ...t }; if (t.kind === 'building') out.fabric = this.townBuilt(); if (t.kind === 'sky') out.weather = this.weather;
      if (t.kind === 'plant' && /^gen:/.test(t.model || '')) { const [, of, , n] = t.model.split(':'), own = herbals.get(of); if (own) { const s = heapText(own, p => M.UTF8ToString(M._world_species(p, +n))); if (s) out.species = JSON.parse(s); } }
      if (t.row >= 0) { const p = view.wild && view.wild.table.planets[t.body], own = p && p.kinds.find(k => k.made && k.file.split(':')[2] === String(t.row)); if (own) out.kind_ = own; }      // of whom there is a body in the bestiary: why it is so
      if (t.lat !== undefined && t.kind !== 'person' && !this.past && names[t.number] === t.body) {
        const w = pool.filter(w => !w.dead).reduce((a, b) => a && a.jobs <= b.jobs ? a : b, null), key = 'told'; if (w && open[t.number] >= pool.length) {
          const text = await new Promise(ok => { const before = sought.get(key); if (before) before(''); sought.set(key, ok); setTimeout(() => { if (sought.get(key) === ok) { sought.delete(key); ok(''); } }, 8000); w.postMessage({ told: t.number, lat: t.lat, lon: t.lon, step: Math.max(1, Math.min(200, (t.metres || 1) * .01)) }); }); if (text) out.place = JSON.parse(text); } }
      return out;
    },
    /// The animal under a point of the page (shares of it), null: none. slack: how far beside it one may press, in shares of the height. {id, file, name, latin, calf, count, act: one of DEEDS, gait: how it gets about, one of GAITS or 'water', size, body, distance: metres from the eye to its middle}; of the water: swimmerOf().
    beastAt(x, y, slack = 0) { const id = M._world_beast_at(x, y, slack) >>> 0; return id ? this.beastOf(id) : null; },
    /// The same of an animal by its number; 0: of the one the camera goes along with, with speed (m/s). {id, gone: true}, once: that one is gone and the camera stands.
    beastOf(id) {
      const f = M._world_beast_of(id) >> 3; if (!f) return null; const [n, kind, form, act, calf, count, size, distance, speed, number, gait] = M.HEAPF64.subarray(f, f + 11); if (kind === -1) return { id: n, gone: true }; if (kind === -3) return this.swimmerOf(n, distance, speed);
      const body = this.state().body, l = this.living, p = l && l.table.planets[body], k = p && p.kinds[kind]; if (kind === -2) return { id: n }; if (!k) return null;
      return { id: n, file: k.id || k.file, name: k.name, latin: k.latin || null, form, calf: !!calf, count, act: DEEDS[act], gait: GAITS[gait], size, body, distance, ...id ? {} : { speed } };
    },
    /// One of the water, as beastOf() tells of those on land; sea: true, line: why it is so, long: metres.
    swimmerOf(id, distance, speed) {
      const s = M.UTF8ToString(M._world_swimmer(id)); if (!s) return { id }; const q = JSON.parse(s), giant = q.file === 'giant', raft = q.file === 'floater', body = this.state().body;
      const words = giant ? { name: GIANTS[q.plan], line: 'Гигант больших глубин. Облик нарисован нами, размер выведен моделью из холода и тяжести этой планеты' } : raft ? { name: 'Поплавок', line: 'Живой остров: сверху камень, под ним колокол, как у медузы. Кормится светом и планктоном. Облик нарисован нами, размер тоже выбран нами: в холодном море такие крупнее' } : { name: q.name, line: q.line || '' };
      return { id, sea: true, file: q.file, ...words, latin: q.latin || null, film: !!q.film, long: q.size, count: q.count || 1, act: raft ? ['drift', 'drift', 'dive', 'under', 'rise'][q.state] : ['swim', 'float', 'stand', 'bed', 'hop', 'graze'][q.state || 0], gait: 'water', body, distance, speed };
    },
    get following() { return this.beastOf(0); },
    /// Models of animals in memory: {all, fine}. Out of the picture a model keeps only its far copies and small pictures, and comes whole again when it is seen.
    beasts_() { const n = M._malloc(4), all = M._world_beasts(n), fine = M.HEAP32[n >> 2]; M._free(n); return { all, fine }; },
    /// The engine's number of an animal, its file fetched once for as long as the scene keeps it.
    async beast(file, base, speed) {
      const all = this.models = this.models || {}, rest = () => new Promise(r => setTimeout(r, 0)), had = all[file];
      if (had) { const id = await had; if (M._world_beast_here(id)) return id; if (all[file] === had) delete all[file]; }
      return all[file] = all[file] || (async () => {      // the browser takes the pictures apart beside the page, and each goes over in a frame of its own
        const got = async (n, w) => { const r = await fetch(base + file + n); if (!r.ok) throw new Error(r.status); return r[w](); };
        const bring = async put => {
          if (file.startsWith('gen:')) { const { glb, pictures, size } = await born(file), id = put(glb); for (let i = 0; i < 3 && id >= 0; i++) { await rest(); heap(pictures[i], p => M._world_beast_picture(id, i, size, size, p)); } return id; }
          // On a phone its pictures are unpacked one after another and go at once: three of 2048 x 2048 side by side took the page 150 MB.
          const files = ['.webp', '.n.webp', '.m.webp'].map(n => o.lean ? taken(base + file + n) : pixels(base + file + n)); files.forEach(f => f.catch(() => {}));
          const b = new Uint8Array(await inflate(await got('.glb.gz', 'arrayBuffer'))); if (!o.lean) await Promise.all(files); const id = put(b); spent(b);
          for (let i = 0; i < 3 && id >= 0; i++) { const q = await files[i], pic = o.lean ? await unfold(q, 1024) : q; await rest(); heap(pic.data, p => M._world_beast_picture(id, i, pic.width, pic.height, p)); spent(pic.data); } return id;
        };
        // Its pictures wait unpacked in the engine; the next one comes once they are done, a minute at most, or some seconds after the last frame: behind the film of the Universe nothing may be drawn for a while.
        const id = await inTurn(async () => { const id = await bring(b => heap(new TextEncoder().encode(file + '\0'), n => heap(b, p => M._world_beast(n, p, b.length, speed)))); let drawn = this.state().frames; for (let i = 1; o.lean && M._world_packing() > 1 && i < 1200; i++) { await new Promise(r => setTimeout(r, 50)); if (i % 80) continue; const n = this.state().frames; if (n === drawn) break; drawn = n; } return id; }); if (id < 0) throw new Error('does not open');
        fine.set(id, () => bring(b => heap(b, p => M._world_beast_sharpen(id, p, b.length)) ? id : -1)); return id;
      })().catch(e => { delete all[file]; throw e; });
    },
    /// The body of a kind that was made here (`made` in the table, file gen:...), for a picture of it: {glb, pictures: [colour, normals, roughness]}, all ArrayBuffers, the pictures as files.
    async bodyOf(file) {
      const { glb, pictures, size } = await born(file), packed = async a => { const c = new OffscreenCanvas(size, size); c.getContext('2d').putImageData(new ImageData(new Uint8ClampedArray(a.buffer), size, size), 0, 0); return (await c.convertToBlob({ type: 'image/webp', quality: .92 })).arrayBuffer(); };
      return { glb: glb.buffer, pictures: await Promise.all(pictures.map(packed)) };
    },
    /// The walk among animals, as in walk/amboseli.json. w: {body, lat, lon, distance, tilt, heading, hour (by the sun), without: [layers], herds: [{file, speed, count, east, north, heading, spread, pace, young, grazes}]}, files from base. null: over.
    async walk(w, base = HERE + 'walk/') {
      const turn = this.walking = {}, over = () => this.walking !== turn;      // a walk that was closed or replaced while its files were on their way moves nobody any more
      for (const l of this.hidden || []) this.layer(l, true); this.hidden = w && w.without || [];      // layers that have no place there
      if (this.strolled) { const q = this.strolled; this.strolled = null; if (q.sun) this.sunOver(null); if (q.jd) this.time(q.jd); if (q.stood) this.sunOver(q.stood.lat, q.stood.lon); if (q.clear && this.weather?.chosen === 'clear') this.sky(null); }      // the sun goes on from where it was
      if (!w) { M._world_walk(-1, 0, 0); return this; } if (!names.includes(w.body)) await join(w.body); if (over()) return this; for (const l of this.hidden) this.layer(l, false);
      const kinds = this.beasts = this.beasts || {}, files = [...new Set(w.herds.map(h => h.file))];
      await Promise.all(files.filter(f => kinds[f] === undefined || !M._world_beast_here(kinds[f])).map(async f => { const whole = () => fetch(base + f + '.glb').then(r => r.arrayBuffer()).then(inflate), [glb, about] = await Promise.all([whole(), json(base + f + '.json')]), name = new TextEncoder().encode(f + '\0'), b = new Uint8Array(glb); kinds[f] = heap(name, n => heap(b, p => M._world_beast(n, p, b.length, about.speed))); kinds[f + '.speed'] = about.speed; if (kinds[f] >= 0) fine.set(kinds[f], async () => { const b = new Uint8Array(await whole()); heap(b, p => M._world_beast_sharpen(kinds[f], p, b.length)); }); }));
      if (over()) return this;
      if (w.hour != null) {      // by the sun of the place; other worlds have their own day, there the sun is put by hand
        const s = this.state().sun, mine = this.strolled = { ...(w.body === 'earth' ? { jd: this.jd || o.jd } : { sun: true }), stood: s && s.real === false ? { lat: s.lat, lon: s.lon } : null };
        // Somebody may have moved the Sun by hand or stand under a storm: the walk has its own morning, and a clear one.
        if (w.body === 'earth') { this.sunOver(null, 0, true); this.time(Math.floor((this.jd || o.jd) - .5) + .5 + (w.hour - w.lon / 15) / 24); }
        (async () => { for (let i = 0; i < 900 && this.strolled === mine; i++) { const q = this.state(); if (q.body === w.body && q.altitude < 60 && this.weather) { if (this.weather.choices.includes('clear')) { mine.clear = true; this.sky('clear'); } return; } await new Promise(r => setTimeout(r, 100)); } })();
      }
      const body = names.indexOf(w.body), away = (w.distance || 30) * Math.sin((w.tilt || 86) * Math.PI / 180); M._world_walk(body, w.lat, w.lon); M._world_glade(body, w.lat, w.lon, w.heading || 0, away + 4, w.open || 110, w.room || 30);
      for (const h of w.herds) if (kinds[h.file] >= 0) M._world_walkers(kinds[h.file], h.count || 1, h.east || 0, h.north || 0, h.heading || 0, h.spread || 6, h.pace || kinds[h.file + '.speed'], h.young || 0, h.grazes === false ? 0 : 1);
      M._world_go(body, w.lat, w.lon, w.distance || 30, w.tilt || 86, w.heading || 0, w.fly ? 1 : 0);
      if (this.strolled && this.strolled.sun) { for (let i = 0; i < 600 && !over() && this.state().body !== w.body; i++) await new Promise(r => setTimeout(r, 50)); await new Promise(r => setTimeout(r, 50)); if (over()) return this; if (this.strolled) this.sunOver(w.sunLat || 0, w.lon + (12 - w.hour) * 15, true); }
      return this;
    },
    /// Animals of the walk in the picture: {file, id, distance, x, y in shares of the page, above the head}.
    walkers() {
      const kinds = this.beasts || {}, n = M._malloc(4), a = M._world_walkers_seen(n) >> 2, c = M.HEAP32[n >> 2], out = []; M._free(n);
      for (let i = 0; i < c; i++) { const r = M.HEAPF32.subarray(a + i * 5, a + i * 5 + 5); out.push({ file: Object.keys(kinds).find(k => !k.endsWith('.speed') && kinds[k] === r[0]), id: r[1], distance: r[2], x: r[3], y: r[4] }); } return out;
    },
    /// Out of the window: no frames, the last picture stays.
    /// What is at a place of the page, shares of it: a row of names(), the nearest mark within `px` pixels or the body whose disc is there; null: nothing.
    pick(x, y, px = 24) {
      const w = canvas.clientWidth, h = canvas.clientHeight; let best = null, least = Infinity;
      for (const n of this.names()) { const d = Math.hypot((n.x - x) * w, (n.y - y) * h), r = n.radius * w / canvas.width; if (n.strength <= .05 || d > Math.max(px, r)) continue; const q = d <= px ? d : px + r; if (q < least) { least = q; best = n; } }
      return best;
    },
    /// Other galaxies: the one drawn at a place of the page, a row of galaxies.bin (-1: none); what is known of a row; the one the camera is in now, null in ours and between them.
    galaxyAt(x, y, px = 10) { return others_ ? M._world_galaxy_at(x, y, px * canvas.width / Math.max(canvas.clientWidth, 1)) : -1; },
    async galaxy(row) { return galaxy(await (await book()).row(row)); },
    get island() { return isle.q; },
    /// The look in infrared of what stands at a star, colours by warmth (src/HeatScale.h).
    infrared(on) { M._world_infrared(on ? 1 : 0); },
    /// Satellites, debris and nameless moons, a point each: which kinds of SWARM are drawn (numbers; null: all) ...
    /// What a people has hung about a star that is in the scene (docs/star-work.md), the numbers of a Design of src/StarWork.h: {bears: 0 falls | 1 on a stream | 2 hangs on light, way: 0 makes current | 1 throws light | 2 bends it, stuff: of Weigh.h, grams: of a m2, au, piece: metres of a sheet,
    /// cold: m2 of cold plates for one of light, coldK, push, cover: share of the light 0..1, seed, kelvin: warmth of the sheets, most: the share they will come to, home: id of their own planet, it keeps its light}; null: none. Its radius in au, 0: nothing.
    collectors(id, c) { const i = names.indexOf(id); return i < 0 ? 0 : c ? M._world_collectors(i, c.bears || 0, c.way || 0, c.stuff ?? 4, c.grams || 1, c.au || 0, c.piece || 5e7, c.cold || 0, c.coldK || 0, c.push || 0, c.cover || 0, c.seed || 1, c.kelvin || 0, c.most || 0, names.indexOf(c.home)) : M._world_collectors(i, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, -1); },
    kinds(list) { M._world_swarm_kinds(list ? list.reduce((a, k) => a | 1 << k, 0) : -1); return this; },
    /// ... and the one within `px` pixels of a place: {id (of a moon: show(id) goes there), name, kind, altitudeKm, periodMin, inclinationDeg, x, y, old}; null: none. old: the elements are of a snapshot.
    circling(x, y, px = 9) {
      if (this.aged === 'earth') return null; const p = M._world_swarm_pick(x, y, px / canvas.clientHeight) >> 3, s = M.HEAPF64.subarray(p, p + 8), l = swarms[s[0]]; if (!l) return null;
      return { id: l.ids ? l.ids[s[1]] : null, name: l.names[s[1]] || '', kind: SWARM[s[7]], altitudeKm: s[2], periodMin: s[3], inclinationDeg: s[4], x: s[5], y: s[6], old: l.old };
    },
    /// The whole of a belt around the Sun: 'asteroids', 'kuiper', 'oort' or 'dust' (the zodiacal light).
    /// The Oort cloud is seen from its outside, towards the pole of the Galaxy: the Milky Way does not stand behind it.
    belt(which, fly = true) { if (which === 'oort') { const p = M._world_toward(names.indexOf('sun'), 12.86, -27.13) >> 3, [lat, lon] = M.HEAPF64.subarray(p, p + 2); return this.go({ body: 'sun', lat, lon, distance: 2.3e16, tilt: 0, heading: 0, fly }); } if (which === 'dust') return this.go({ body: 'sun', lat: 14, lon: 0, distance: 3.3e11, tilt: 0, heading: 0, fly }); return this.go({ body: 'sun', lat: 28, lon: 0, distance: which === 'kuiper' ? 1.1e13 : 1.5e12, tilt: 0, heading: 0, fly }); },
    /// For checks, bytes: the engine's heap, those of the workers, the bodies whose maps they hold.
    memory() { return { engine: M.HEAPU8.length, workers: pool.map(w => w.heap || 0), fresh: pool.map(w => w.fresh || 0), jobs: pool.map(w => w.jobs), rest: M._world_rest(0), breaths: M._world_rest(1), hired: hired.size, packs: packs.size, quiet: Math.round((performance.now() - toil) / 1000), high: Math.round((performance.now() - low) / 1000), held: Object.keys(open).map(b => names[b]) }; },
    /// The history of the Universe instead of the common scene (Cosmos.h; the moments are those of cosmos.js): true once it stands, the web of matter comes a little later (`webbed`).
    /// cosmos(false) gives everything back, and the scene goes on where it was.
    async cosmos(on = true) {
      if (!on) { this.webbed = this.cosmic = null; M._world_cosmos(0); return true; } if (this.cosmic) return true; const mine = this.cosmic = {};
      const web = fetched(HERE + 'cosmos/web.bin'), gl = canvas.getContext('webgl2'), ready = gl.getExtension('KHR_parallel_shader_compile'); web.catch(() => {});
      // The planets are two minutes ahead: their pictures come while the film goes.
      // A phone keeps them packed, a quarter of the memory: 43 MB less all through the film. What lies there as pixels alone (5) is a solid of heights.
      const get = (f, most, packs) => o.lean && packs ? forCard(f, most, false, true) : pixels(f, most), lay = (what, p) => lend(p, a => M._world_cosmos_file(what, a, 0, p.width, p.height), true);
      const later = async (what, f, most) => { const p = await get(HERE + f, most, what !== 5); if (this.cosmic === mine) lay(what, p); };
      // Its programs go to the driver at once and side by side, before those of the common scene that still wait; the page's veil stands until they are built.
      const sent = gl.eager = [], made = M._world_cosmos(1); gl.eager = null; if (!made) { this.cosmic = null; throw new Error('history of the Universe'); }
      try { const [relic, disc] = await Promise.all([get(HERE + 'cosmos/relic.webp', 2048, true), get(o.galaxy, 1536, true)]); for (const p of [later(3, 'cosmos/worlds.webp', o.lean ? 512 : 1024), later(4, PACKED && o.lean ? 'earth-small.webp' : 'earth-half.jpg', o.lean ? 2048 : 4096), later(5, 'cosmos/past.webp')]) p.catch(e => console.warn('world: ' + e.message)); if (this.cosmic !== mine) return false; for (const [i, p] of [[1, relic], [2, disc]]) lay(i, p); }
      catch (e) { if (this.cosmic === mine) this.cosmos(false); throw e; }
      this.webbed = web.then(async web => {
        const b = new Uint8Array(await new Response(new Blob([web]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer()); if (this.cosmic !== mine) return false;
        if (!heap(b, p => M._world_cosmos_file(0, p, b.length, 0, 0))) throw new Error('cosmos: a file does not open'); return true;
      }); this.webbed.catch(e => console.warn('world: ' + e.message));
      for (const t = performance.now(); this.cosmic === mine && ready && performance.now() - t < 20000 && !sent.every(p => gl.getProgramParameter(p, ready.COMPLETION_STATUS_KHR));) await new Promise(ok => setTimeout(ok, 30)); mine.stands = true; if (this.cosmic === mine) M._world_cosmos_warm(); return this.cosmic === mine;
    },
    lean: !!o.lean,
    /// Beside the film: 0 the film alone, 1 the common scene gets ready behind it (a third of the pictures is drawn twice, in a quarter of the points), 3 the same in all points, 2 the common scene is seen.
    aside(k) { M._world_cosmos_aside(k); if (k !== 1 && k !== 3) { const g = canvas.getContext('webgl2'); if (g) g.held = 0; } return this; },
    /// The film stands or waits: a late picture is not seen, and the place behind it may have more of the card.
    stands(on) { M._world_cosmos_stands(on ? 1 : 0); return this; },
    /// The words before the film are read on a black screen: there the longest programs of the ground draw for the first time.
    /// k: 0..1, how much of the film lies over the scene that is seen (aside(2)): the two are one picture on the way from one into the other.
    veil(k) { M._world_cosmos_veil(k); return this; },
    titles(on) { M._world_cosmos_titles(on ? 1 : 0); return this; },
    /// The picture as it stands, laid over the scene: { fade() } lets it go once what is under it has been drawn. null: there is none.
    async melt() { const c = await still_(); if (c) c.lay(); return c; },
    /// No clouds over a place and `km` round it, whatever the age: { body, lat, lon, km }; null: the sky as it is.
    fair(q) { const w = q || this.fair_; if (w) M._world_fair(names.indexOf(w.body), w.lat, w.lon, q ? (q.km || 190) * 1e3 : 0); this.fair_ = q; return this; },
    /// How many programs the card is still building or has built and not drawn with yet: what they draw is not seen yet.
    get building() { const g = canvas.getContext('webgl2'); return g && g.diary ? g.diary().building.length + (g.held || 0) : 0; },
    /// The camera of a film over the common scene: a place for each picture, without the cut that go() makes.
    /// The same through the clouds of a giant and its rings, where no place of the ground is looked at: eye in radii of the equator from the middle, look and up, all in the axes of the planet (y its pole). sun: the Sun stands so many degrees north over longitude 0.
    /// False: that body is not there. It holds till ride(), go() or place().
    rail(q) { const i = names.indexOf(q.body); if (i < 0) return false; if (q.sun !== undefined) M._world_sun_of(i, q.sun, 0); return !!M._world_rail(i, ...q.eye, ...q.look, ...q.up); },
    /// The picture lies lower by a share of its height, near the ground too, where layout() has no say: 0 as usual.
    lower(share = 0) { M._world_lower(share); return this; },
    ride(q) { M._world_ride(names.indexOf(q.body), q.lat, q.lon, q.distance, q.tilt, q.heading); return this; },
    /// The share k of the way from one ride to another, past everything between the two bodies: the camera of a film that never cuts.
    between(a, b, k) { const of = q => [names.indexOf(q.body), q.lat, q.lon, q.distance, q.tilt || 0, q.heading || 0]; M._world_cross(...of(a), ...of(b), k); return this; },
    /// m: GenesisCosmos.moment(); spin: how fast the camera goes round by itself, radians a second.
    moment(m, spin = .02) { heap8(new Float64Array([m.years / 1e9, m.drawn ?? m.a, m.kelvin, m.growth, m.fog, m.relic, m.web, m.galaxy, m.cloud, m.early, m.far, m.farGalaxy, spin, m.bang, m.slide, m.near, m.stars, m.sky, m.lead, m.solar, ...(m.system || [])]), (p, n) => M._world_cosmos_set(p, m.system ? 1 : 0)); return this; },
    /// The hand in it: shares of the height, zoom as a factor of the distance; nothing: back to how the film shows it.
    /// x, y: shares of the picture under the pointer, zoom leads there.
    roam(dx, dy, zoom = 1, x = .5, y = .5) { dx === undefined ? M._world_cosmos_hand(0, 0, 0, .5, .5) : M._world_cosmos_hand(dx, dy, zoom, x, y); return this; },
    /// {across: what fits into the height, kpc, box: Mpc, sun: {x, y, strength}}
    get cosmoState() { const p = M._world_cosmos_state() >> 3, s = M.HEAPF64.subarray(p, p + 5); return { across: s[0], box: s[1], sun: { x: s[2], y: s[3], strength: s[4] } }; },
    sleep(on) { M._world_sleep(on ? 1 : 0); return this; },
    /// For checks: 'clouds', 'sea' and the other layers by name.
    layer(name, on) { heap(new TextEncoder().encode(name + '\0'), p => M._world_layer(p, on ? 1 : 0)); return this; },
    dispose() { unhand(); if (homing) homing.then(h => h.close(), () => {}); building = null; clearInterval(dust); clearInterval(abroad); clearInterval(crowded); clearInterval(misted); removeEventListener('genesis:satellites', box); for (const w of [...pool, ...hired]) w.terminate(); }
  };
  // Apple's cards keep the corners of all triangles of a pass until its end, and Safari holds that room: up to three gigabytes over Paris.
  // A pass cut into slices needs a quarter of it, draws the same picture and is no slower.
  const slices = (g, most) => {
    if (g.sliced) return; g.sliced = true;
    let sum = 0; const cut = n => { if (sum && sum + n > most) { sum = 0; g.flush(); } sum += n; }, bind = g.bindFramebuffer, one = g.drawElements, many = g.drawElementsInstanced, plain = g.drawArrays, rows = g.drawArraysInstanced;
    // One list longer than a slice goes in parts; copies that show through one another keep their order and go whole.
    const part = (m, n, t, at, times, draw) => { const step = m === 4 ? Math.max(1, Math.floor(most / times)) * 3 : n, wide = t === 5125 ? 4 : t === 5123 ? 2 : 1; for (let i = 0; i < n; i += step) { const k = Math.min(step, n - i); cut(k / 3 * times); draw(k, at + i * wide); } };
    g.bindFramebuffer = function (t, f) { sum = 0; bind.call(g, t, f); };
    g.drawElements = function (m, n, t, at) { part(m, n, t, at, 1, (k, p) => one.call(g, m, k, t, p)); };
    g.drawElementsInstanced = function (m, n, t, at, times) { if (times <= 0) return; if (n / 3 * times > most && g.isEnabled(g.BLEND)) { cut(n / 3 * times); many.call(g, m, n, t, at, times); } else part(m, n, t, at, times, (k, p) => many.call(g, m, k, t, p, times)); };
    g.drawArrays = function (m, at, n) { cut(n / 3); plain.call(g, m, at, n); }; g.drawArraysInstanced = function (m, at, n, k) { cut(n * k / 3); rows.call(g, m, at, n, k); };
  };
  // The first body: its maps are unpacked and opened in the workers while the engine is still on its way.
  { const n = names.indexOf(o.start); if (typeof globes[n] === 'string') { if (scene.bodies[n].clouds) hurry(cloudsOf(globes[n])); maps(n).catch(() => {}); } }
  await new Promise((ok, no) => {
    page.ok = ok; page.no = no; canvas.id = 'canvas';
    // `flat` takes the first corner of a triangle, as Metal does. For the last one, the rule of WebGL, Safari writes every list of triangles anew
    // into buffers of its own and never gives them back: two gigabytes after a flight over Paris. All three corners carry the same flat values here.
    const get = canvas.getContext.bind(canvas); canvas.getContext = (...a) => {
      const g = get(...a); if (!g || a[0] !== 'webgl2') return g;
      const first = g.getExtension('WEBGL_provoking_vertex'); if (first) first.provokingVertexWEBGL(first.FIRST_VERTEX_CONVENTION_WEBGL);
      if (o.slice !== 0 && /Mac|iPhone|iPad/.test(navigator.platform)) slices(g, o.slice || 5e5);
      if (o.lean) g.slim = (/[?&]slim=(\w*)/.exec(location.search) || [0, 'nbscwop'])[1]; if (!o.check && !building) building = ahead(g); return g;
    };
    // The engine asks for the size of the canvas in every picture, and each asking makes the browser lay out the page anew if anything on it was written.
    // The answer is kept for a quarter of a second at most, and thrown away at once when the canvas changes or the hand does anything.
    { const ask = canvas.getBoundingClientRect.bind(canvas); let box = null, at = 0; canvas.getBoundingClientRect = () => { const now = performance.now(); if (!box || now - at > 250) { box = ask(); at = now; } return box; };
      const drop = () => { box = null; }; if (window.ResizeObserver) new ResizeObserver(drop).observe(canvas); for (const n of ['pointerdown', 'pointermove', 'mousedown', 'mousemove', 'touchstart', 'wheel', 'scroll', 'resize', 'transitionend']) addEventListener(n, drop, { capture: true, passive: true }); }
    starts(true);
    const begin = (info, ok) => { engineCode.then(m => WebAssembly.instantiate(m, info).then(i => ok(i, m))).catch(async e => { if (!(window.GENESIS_FRESH && await GENESIS_FRESH(true))) page.fail('engine.wasm: ' + e.message); }); return {}; };
    window.Module = M = { canvas, world: page, preRun: [() => { if (/[?&]packs=1/.test(location.search)) ENV.GROUND_PACKS = '1'; }], instantiateWasm: begin, locateFile: f => HERE + f + PAIR, printErr: s => console.warn(s), onAbort: w => page.fail('engine: ' + w) };
    const s = document.createElement('script'); s.src = HERE + 'world.js'.replace('world', 'engine') + PAIR; s.onerror = () => no(new Error('engine.js')); document.head.append(s);
  });
  started();
  // The device took the video memory away. A page that starts anew gives everything back; twice in a row it would not help.
  // What was going on is written down first (localStorage, 'genesis:lost-note'): the page after it is often refused a picture at all, and would only say that.
  canvas.addEventListener('webglcontextlost', e => {
    view.lost = 'context'; try { const q = view.state(), g = canvas.getContext('webgl2'); localStorage.setItem('genesis:lost-note', JSON.stringify({ at: new Date().toISOString(), after: Math.round(performance.now() / 1000), says: e.statusMessage || '', body: q.body, altitude: Math.round(q.altitude), deep: view.under ? Math.round(view.under.depthM) : 0, light: SPARE, ...(g && g.diary ? g.diary() : {}) })); if (g && g.grains) localStorage.setItem('genesis:no-grains', String(Date.now())); } catch (x) { console.warn(x); }
    if (o.onLost) return o.onLost(); let last = 0; try { last = +sessionStorage.getItem('genesis:lost') || 0; sessionStorage.setItem('genesis:lost', Date.now()); } catch (x) { return; }
    if (Date.now() - last > 120000) setTimeout(() => location.reload(), 300);
  });
  scenery(scene.bodies);
  view.time(o.jd); view.layout(o.anchor || {}); if (!names.includes(o.start)) await join(o.start).catch(e => { console.warn('world: ' + e.message); o.start = 'earth'; }); view.show(o.start, false); for (const f of [systems, holes, neutrons, suns, clusters, nebulae]) f().catch(e => console.warn('world: ' + e.message));
  // The first picture that may take the place of a still one: the ground of the body, its maps and all programs it is drawn with. A page waits for it,
  // 20 s at most, and while there is no ground at all a minute. It gives false if the wait ran out.
  view.first = new Promise(ok => {
    const t = performance.now(), gl = canvas.getContext('webgl2'); let late = -1, frames = 0, calm = 0, still = t;
    const look = () => {
      const q = view.state(), n = names.indexOf(o.start), now = gl && gl.late || 0, time = performance.now(), has = !globes[n] || !!M._world_has(n), whole = !owed.size && has;
      if (q.frames !== frames) { calm = whole && now === late ? calm + 1 : 0; late = now; frames = q.frames; still = time; }
      const good = whole && (calm > 2 || frames > 0 && time - still > 500);      // a picture that has come to rest is drawn no more
      if (good || time - t > (has ? 20000 : 60000)) { shown = true; M._world_shown(); performance.mark('genesis:first'); ok(good); } else requestAnimationFrame(look);
    };
    requestAnimationFrame(look);
  });
  view.first.then(async () => { const n = names.indexOf(o.start); await refine(); if (facePhoto.endsWith('.webp') && o.start === 'earth') await photo(n, HERE + 'earth-half.jpg', true); }).catch(e => console.warn('world: ' + e.message));
  // What the first picture does without comes after it, or as soon as somebody goes down to the ground: four megabytes, and the work on them.
  const stood = new Promise(ok => { const t = performance.now(), look = setInterval(() => { const q = view.state(); if (q.share > .98 && q.frames > 20 || q.altitude < 1e6 && !q.flying && q.frames > 20 || performance.now() - t > 15000) { clearInterval(look); ok(); } }, 200); });
  stood.then(() => setTimeout(starts, 30000, false)); stood.then(() => { const next = () => { if (!building) return; const left = building(document.hidden || view.cosmic && !view.cosmic.stands ? 0 : 3); setTimeout(next, left ? 100 : 400); }; next(); });      // things made on the way down bring programs of their own: it never ends
  (async () => {      // the sky behind everything
    await stood; try {
      const b = new Uint8Array(await (await fetch(o.sky + 'stars.bin')).arrayBuffer()); heap(b, p => M._world_stars(p, b.length));
      for (const [i, u] of [[0, o.sky + 'milkyway.jpg'], [1, o.galaxy]]) { const p = await forCard(u, big, i === 1); await gently(() => lend(p, a => M._world_picture(-1, i, p.width, p.height, a), true)); }
      { await nebulae(); const p = await forCard(o.mists + 'far.webp'); await gently(() => lend(p, a => M._world_nebulae_far(p.width, p.height, a), true)); }      // the nebulae of the distant sky
    } catch (e) { console.warn('world: sky ' + e.message); }
    // Stars of clusters: brought when somebody flies to one, given back half a minute after nobody is there.
    let here = false, idle = 0, busy = false; crowded = setInterval(async () => {
      if (busy || document.hidden) return; const at = M._world_airy(), want = at === -2 || at >= 0 && !!view.others[names[at]]?.cluster || dwells(); if (want) idle = 0;
      if (!want) { if (here && ++idle > 120) { here = false; idle = 0; M._world_clusters(0, 0); } return; }
      if (here) return; busy = true;
      try { const b = new Uint8Array(await fetched(HERE + 'clusters/clusters.bin')); heap(b, p => M._world_clusters(p, b.length)); here = true; }
      catch (e) { clearInterval(crowded); console.warn('world: clusters ' + e.message); }
      busy = false;
    }, 250);
    // A nebula: brought at the start of the flight to it, given back a minute after nobody is there.
    let inside = -1, gone = 0, asks = false; misted = setInterval(async () => {
      if (asks || document.hidden || !gases) return; const want = M._world_nebula_wanted(); if (want >= 0) gone = 0;
      if (want < 0) { if (inside >= 0 && ++gone > 240) { inside = -1; gone = 0; M._world_nebula(0, 0, 0, 0, 0, 0, 0, 0); } return; }
      if (want === inside) return; asks = true;
      try {
        const q = (await gases)[want], at = o.mists + q.id, [bin, gas, dust, fine] = await Promise.all([fetched(at + '.bin'), pixels(at + '-gas.webp'), pixels(at + '-dust.webp'), forCard(at + '.webp', TOUCH ? 512 : 1024)]), b = new Uint8Array(bin);
        heap(b, p => heap(gas.data, g => heap(dust.data, d => lend(fine, f => M._world_nebula(want, p, b.length, g, d, f, fine.width, fine.height))))); inside = want;
      } catch (e) { clearInterval(misted); console.warn('world: nebula ' + e.message); }
      asks = false;
    }, 250);
    // The other galaxies: brought when a flight leaves ours, given back a minute after nobody is out there.
    let left = 0, asked = false; abroad = setInterval(async () => {
      const at = others_ ? M._world_galaxy_in() : -1; if (at !== isle.row) { const now = isle = { row: at, q: null }; if (at >= 0) book().then(b => b.row(at)).then(q => { now.q = galaxy(q); }).catch(e => console.warn('world: ' + e.message)); }
      // The famous ones have a disc from a photograph of their own: only that of the galaxy one flies to or is at.
      const goal = others_ ? M._world_galaxy_goal() : -1; if (goal !== disc_) {
        disc_ = goal; if (goal >= 0) book().then(b => b.row(goal)).then(async q => { if (!q || !q.disc || disc_ !== goal || held_ === goal) return; const p = await forCard(q.disc, TOUCH ? 384 : 640); if (disc_ === goal && others_ && held_ !== goal) lend(p, a => M._world_galaxy_own(held_ = goal, p.width, p.height, a), true); }).catch(e => console.warn('world: ' + e.message)); }
      if (asked || document.hidden) return; const want = M._world_abroad(); if (want) left = 0;
      if (!want) { if (others_ && ++left > 240) { others_ = null; left = 0; held_ = -1; M._world_galaxies(0, 0, 0, 0, 0); } return; }
      if (others_) return; asked = true;
      try {
        const [bin, disc, list] = await Promise.all([fetched(o.galaxies + 'galaxies.bin'), forCard(o.galaxies + 'galaxies.webp', TOUCH ? 1024 : 2048, false), book().then(async b => { const all = await b.named(); return (await b.keys()).map(k => all.find(q => q.key === k) || null); })]), b = new Uint8Array(bin);
        others_ = list.map(q => q && { id: q.id, name: q }); heap(b, p => lend(disc, a => M._world_galaxies(p, b.length, disc.width, disc.height, a), true));
      } catch (e) { others_ = null; clearInterval(abroad); console.warn('world: galaxies ' + e.message); }
      asked = false;
    }, 250);
    try { await circle(); } catch (e) { console.warn('world: satellites ' + e.message); }
    // The belts: every known asteroid, the brightest first; a phone takes three pieces. o.small: false leaves them out.
    if (o.small !== false) try {
      const u = o.small || o.solar + 'small/', m = await json(u + 'small.json'), phone = TOUCH || (navigator.deviceMemory || 8) < 4, chunks = m.chunks.slice(0, phone ? 3 : 99);
      // They come when they are to be seen, and the viewer drops them half a minute after: 50 MB of orbits.
      let busy = false; M._world_belts(chunks.reduce((a, b) => a + b, 0));
      dust = setInterval(async () => {
        const have = M._world_belt_have(); if (busy || document.hidden || M._world_belt_want() <= have) return;
        let i = 0; for (let n = 0; i < chunks.length && n < have; i++) n += chunks[i];
        if (i >= chunks.length) return;
        busy = true;
        try { const r = await fetch(u + `orbits-${i}.bin`); if (!r.ok) throw new Error(r.status); const b = new Uint8Array(await new Response(r.body.pipeThrough(new DecompressionStream('gzip'))).arrayBuffer()); if (M._world_belt_have() === have) heap(b, p => M._world_belt(p, b.length, m.low, m.step, m.jd)); }
        catch (e) { clearInterval(dust); console.warn('world: belts ' + e.message); }
        busy = false;
      }, 250);
    } catch (e) { console.warn('world: belts ' + e.message); }
  })();
  for (const [layer, f] of [...Object.entries(LAYER_FILES).map(([l, f]) => [l, HERE + f]), ['cities', o.cities + 'index.bin']]) stood.then(() => fetch(f)).then(async r => {
    if (!r.ok) throw new Error(r.status); const b = new Uint8Array(await r.arrayBuffer()), name = new TextEncoder().encode(layer + '\0'); let open = 0; await gently(() => { open = heap(name, n => heap(b, p => M._world_file(n, p, b.length))); }); if (!open) throw new Error('does not open');
    if (layer === 'giants') { view.giants = JSON.parse(new TextDecoder().decode(b)); if (storm) storm(); }
  }).catch(e => console.warn(`world: ${f} ${e.message}`));
  if (o.aircraft) {     // a new snapshot comes every quarter of an hour; a page that nobody looks at does not ask
    const name = new TextEncoder().encode('traffic\0'); let asked = 0;
    const look = async () => { if (document.hidden || Date.now() - asked < 290e3) return; asked = Date.now(); try { const r = await fetch(o.aircraft); if (!r.ok) throw new Error(r.status); const b = new Uint8Array(await r.arrayBuffer()); if (!heap(name, n => heap(b, p => M._world_file(n, p, b.length)))) throw new Error('does not open'); } catch (e) { console.warn('world: aircraft ' + e.message); } };
    stood.then(look); setInterval(look, 300e3); document.addEventListener('visibilitychange', look);
  }
  if (o.animals) stood.then(() => view.animals(o.animals + 'fauna.json', o.animals)).catch(e => console.warn('world: animals ' + e.message));
  if (o.gestures !== false) unhand = gestures(canvas, view); if (window.GENESIS_SATELLITES) box(); addEventListener('genesis:satellites', box); view.fleet = stood.then(fleet).catch(e => console.warn('world: ' + e.message)); if (!o.check) quiet(canvas.getContext('webgl2')); return window.GenesisWorld.view = view;
}

// sea.json in the lines SeaKinds.h reads; tools/world/undersea.py writes the same.
function seaLines(s) {
  return [...s.biomes.map(b => ['sea', b.id, b.kind, b.lat]), ...s.life.map(b => { const h = b.height || 1; return ['body', b.plan, b.id, b.share, b.length || h, h, b.width || h, ...b.colors[0], ...b.colors[1], ...b.biomes]; })].map(l => l.join(' ')).join('\n') + '\n';
}

function gestures(c, view) {
  const held = new Map(); let gap = 0, angle = 0, mid = 0, twist = 0, rise = 0; c.style.touchAction = 'none';
  c.addEventListener('pointerdown', e => { held.set(e.pointerId, [e.clientX, e.clientY]); try { c.setPointerCapture(e.pointerId); } catch (_) {} gap = twist = rise = 0; });
  const up = e => { held.delete(e.pointerId); gap = twist = rise = 0; }; for (const n of ['pointerup', 'pointercancel', 'lostpointercapture']) c.addEventListener(n, up);      // a finger that is gone must not be left in the pair of a pinch
  c.addEventListener('pointermove', e => {
    const p = held.get(e.pointerId); if (!p) return; const dx = e.clientX - p[0], dy = e.clientY - p[1]; held.set(e.pointerId, [e.clientX, e.clientY]);
    if (held.size === 1) { if (e.buttons & 2 || e.shiftKey) view.turn(dx, dy); else view.pan(dx, dy); return; }
    const [a, b] = [...held.values()], d = Math.hypot(a[0] - b[0], a[1] - b[1]), t = Math.atan2(b[1] - a[1], b[0] - a[0]); if (gap) { const r = c.getBoundingClientRect(); if (!(view.lead && view.lead(gap / d - 1, ((a[0] + b[0]) / 2 - r.left) / r.width, ((a[1] + b[1]) / 2 - r.top) / r.height, true))) view.zoom(gap / d, ((a[0] + b[0]) / 2 - r.left) / r.width, ((a[1] + b[1]) / 2 - r.top) / r.height); const w = Math.atan2(Math.sin(angle - t), Math.cos(angle - t)), up = (a[1] + b[1]) / 2 - mid, turns = Math.abs(twist) > .15, tilts = Math.abs(rise) > 24; twist += w; rise += up;
      if ((turns || tilts) && !view.state().orbit) view.turn(turns ? w * 200 : 0, tilts ? up : 0); }      // fingers that only close or open always turn a little too: that is no wish to turn
    gap = d; angle = t; mid = (a[1] + b[1]) / 2;
  });
  c.addEventListener('wheel', e => { e.preventDefault(); const r = c.getBoundingClientRect(), k = e.deltaY * (e.deltaMode ? .05 : e.ctrlKey ? .012 : .0016); if (view.lead && !view.captured && view.lead(k, (e.clientX - r.left) / r.width, (e.clientY - r.top) / r.height)) return; view.captured ? view.wheel(k) : view.wheel(k, (e.clientX - r.left) / r.width, (e.clientY - r.top) / r.height); }, { passive: false });
  c.addEventListener('contextmenu', e => e.preventDefault());
  // Words over the picture: a press on one is a click, a drag or the wheel that begins on one belongs to the picture under it.
  view.over = el => {
    let from = null; el.style.touchAction = 'none'; el.style.userSelect = el.style.webkitUserSelect = 'none';
    el.addEventListener('pointerdown', e => { from = e; }); for (const n of ['pointerup', 'pointercancel']) el.addEventListener(n, () => { from = null; });
    el.addEventListener('pointermove', e => { if (!from || e.pointerId !== from.pointerId || Math.hypot(e.clientX - from.clientX, e.clientY - from.clientY) <= 6) return; const at = from; from = null; c.dispatchEvent(new PointerEvent('pointerdown', at)); });
    el.addEventListener('wheel', e => { e.preventDefault(); c.dispatchEvent(new WheelEvent('wheel', e)); }, { passive: false }); return view;
  };
  // Keys, the same everywhere: W A S D ahead and aside, E and Q up and down, Shift faster. From orbit the body moves under the camera, near the ground
  // the camera flies where it looks, over land, into the water and out of it; on the ground it walks and Space jumps. The arrows only where nothing else needs them.
  const held_ = new Set(), way = { KeyW: [1, 0, 0], ArrowUp: [1, 0, 0], KeyS: [-1, 0, 0], ArrowDown: [-1, 0, 0], KeyD: [0, 1, 0], ArrowRight: [0, 1, 0], KeyA: [0, -1, 0], ArrowLeft: [0, -1, 0], KeyE: [0, 0, 1], Space: [0, 0, 1], KeyQ: [0, 0, -1] };
  const free = m => m === 'fly' || m === 'swim' || m === 'walk' || m === 'inside'; let last = 0, fast = false, raf = 0, freed = -1e9;
  const push = now => {
    raf = 0; const dt = Math.min(.1, Math.max(0, now - last) / 1000), sum = [0, 0, 0]; last = now; if (!held_.size) { view.keys(0, 0, 0, false, 0); return; }
    for (const k of held_) way[k].forEach((v, i) => sum[i] += v); view.keys(...sum.map(Math.sign), fast, dt); raf = requestAnimationFrame(push);
  };
  const drop = () => { if (held_.size) { held_.clear(); if (!raf) { last = performance.now(); raf = requestAnimationFrame(push); } } };
  const down = e => {
    fast = e.shiftKey; const m = view.mode;
    if (e.code === 'Escape') {
      if (performance.now() - freed < 400) { e.stopPropagation(); return; }                     // this one only gave the mouse back
      if (m === 'swim') { e.preventDefault(); e.stopPropagation(); view.surface(); } else if (m === 'walk') { e.preventDefault(); e.stopPropagation(); view.stand(); } else if (m === 'inside') { e.preventDefault(); e.stopPropagation(); view.aboard ? view.aboard.crawler ? view.crawler('yonder') : view.deck('out') : view.descent ? view.glacier('out') : view.beneath ? view.halls('out') : view.hollow ? view.caves('out') : view.grotting ? view.grotto(null, 'out') : view.seeping ? view.cistern('out') : view.inside('out'); }
      return;
    }
    if (!way[e.code] || e.ctrlKey || e.metaKey || e.altKey || /TEXTAREA|SELECT/.test(e.target.tagName) || e.target.tagName === 'INPUT' && (!/^(range|checkbox|radio|button)$/.test(e.target.type) || /^(Arrow|Space)/.test(e.code)) || e.target.isContentEditable || !c.offsetWidth) return;
    if (e.code === 'Space') { if (m === 'walk') { e.preventDefault(); if (!e.repeat) view.jump(); return; } if (!free(m) || (!view.captured && /BUTTON|SUMMARY|^A$/.test(e.target.tagName))) return; }
    if (e.code.startsWith('Arrow') && !free(m) && m !== 'fall') return;
    if (m === 'travel') return;
    e.preventDefault(); if (e.code.startsWith('Arrow')) e.stopPropagation(); if (held_.has(e.code)) return; held_.add(e.code); if (!raf) { last = performance.now(); raf = requestAnimationFrame(push); }
  };
  const lift = e => { fast = e.shiftKey; held_.delete(e.code); };
  // The board of the lift in the Death Star: a button is pressed by the mouse, by a finger, or by a click while the mouse is captured and the button is looked at.
  const under = e => { const r = c.getBoundingClientRect(); return view.captured ? view.cabinAt() : view.cabinAt((e.clientX - r.left) / r.width, (e.clientY - r.top) / r.height); };
  let tap = null, pushed = null; c.addEventListener('pointerdown', e => { tap = e.isPrimary && !e.button ? [e.clientX, e.clientY, e.timeStamp, e.pointerType] : null; });
  const finger = e => { if (!tap || view.mode !== 'inside' || !view.aboard || Math.hypot(e.clientX - tap[0], e.clientY - tap[1]) > (tap[3] === 'touch' ? 14 : 6)) return; const i = under(e); if (i >= 0 && view.cabinPress(i)) { pushed = e; point(-1); } };
  c.addEventListener('pointerup', e => { if (e.pointerType === 'touch' && e.isPrimary && tap && e.timeStamp - tap[2] < 700) finger(e); }); c.addEventListener('click', e => { if (tap && tap[3] !== 'touch') finger(e); });
  let shown = -1, last_ = null; const point = i => { if (i === shown) return; shown = i; view.cabinHover(i); c.classList.toggle('lift-button', i >= 0); };
  c.addEventListener('pointermove', e => { if (view.mode !== 'inside' || !view.aboard) { point(-1); return; } if (e.pointerType !== 'touch' && !e.buttons) point(under(last_ = e)); }); c.addEventListener('pointerleave', () => point(-1));
  // The mouse is captured by a click while the camera is free: a turn of the head needs no button then. Esc gives it back, and so does the way to orbit.
  let from = null; const mark = e => { from = e.button || e.pointerType !== 'mouse' ? null : [e.clientX, e.clientY]; };
  const catchIt = e => {
    if (e === pushed || !from || Math.hypot(e.clientX - from[0], e.clientY - from[1]) > 5 || view.captured || !free(view.mode) || !c.requestPointerLock) return;
    const r = c.getBoundingClientRect(), n = view.pick && view.pick((e.clientX - r.left) / r.width, (e.clientY - r.top) / r.height, 0); if (view.mode !== 'swim' && view.mode !== 'inside' && !view.aboard && n && n.id && (n.craft || n.id !== view.state().body)) return;      // a craft or another world was meant
    if (view.mode !== 'inside' && view.beastAt && view.beastAt((e.clientX - r.left) / r.width, (e.clientY - r.top) / r.height, .008)) return;      // or an animal
    if (view.mode !== 'inside' && view.thingAt && /^(plant|stone|building|carrier|held|mast|mouth)$/.test((view.thingAt((e.clientX - r.left) / r.width, (e.clientY - r.top) / r.height) || {}).kind)) return;      // or a thing that has a card
    try { const p = c.requestPointerLock(); if (p && p.catch) p.catch(() => {}); } catch (_) {}
  };
  let caught = 0;                     // Infinity until the first movement after a capture: the browser puts the pointer elsewhere as it captures it and reports that as a movement of the mouse
  const move = e => { if (!view.captured) return; if (!free(view.mode)) { document.exitPointerLock(); return; } if (caught === Infinity) caught = e.timeStamp; const age = e.timeStamp - caught, most = age < 500 ? 60 : 400; if (age > 60 && Math.abs(e.movementX) < most && Math.abs(e.movementY) < most) view.look(e.movementX, e.movementY); };
  const lock = () => { if (view.captured) { held.clear(); caught = Infinity; } else freed = performance.now(); };
  c.addEventListener('pointerdown', mark); c.addEventListener('click', catchIt); document.addEventListener('mousemove', move); document.addEventListener('pointerlockchange', lock);
  const watch = setInterval(() => { if (view.captured ? view.mode === 'inside' && view.aboard : shown >= 0) point(view.captured ? view.cabinAt() : under(last_)); if (view.captured && !free(view.mode)) document.exitPointerLock(); }, 200);
  addEventListener('keydown', down, true); addEventListener('keyup', lift, true); addEventListener('blur', drop);
  return () => { clearInterval(watch); cancelAnimationFrame(raf); if (view.captured) document.exitPointerLock(); removeEventListener('keydown', down, true); removeEventListener('keyup', lift, true); removeEventListener('blur', drop); document.removeEventListener('mousemove', move); document.removeEventListener('pointerlockchange', lock); };
}
window.GenesisWorld = { mount };
})();
