// The history of a made planet from the disc it was born in to the death of its star, as examples/evolution.py works it out for the atlas, but on the page and for
// numbers somebody has just chosen (docs/own-system.md). The slider of ages (epochs.js) and the scene (world/age.js) take it as any other story of atlas/time.js.
//
//   const story = await GenesisPast(o)      null: nothing to follow. Asks the model at some thirty ages, a few seconds of work
//     o.ask(request)      the answer of the model            o.request   of today, docs/exoplanet.md
//     o.plates(numbers)   GenesisDrift.make() in a worker, null: nothing moves    o.paint({t, level, request}) -> {info, pixels}   the ground of an age on that relief
//     o.info, o.files     today's globe.json and where its files lie       o.high {v, w, h}: today's heights, m         o.id, o.seed, o.radiusKm, o.gravityG
//   story.made            what the scene draws an age with: the numbers of the ground, the map of every age, made when asked for and kept
//   story.made.ahead()    makes the maps of all ages one after another, from the coarse to the fine
//
// The climate, the air, the plants and whether animals can live come from the model at that age. Where the continents were, nobody can compute: drift.js assumes it.
'use strict';
const GenesisPast = (() => {
const W = 512, H = 256, LAST = 20, TIP = 1.217, STAGES = ['none', 'subsurface', 'microbial', 'plants', 'animals'];
const CITE = { disc: { cite: 'Mamajek 2009, AIP Conf. Proc. 1158, 3', url: 'https://arxiv.org/abs/0906.5011' }, melt: { cite: 'Hamano, Abe & Genda 2013, Nature 497, 607', url: 'https://www.nature.com/articles/nature12163' }, giant: { cite: 'Schroeder & Smith 2008, MNRAS 386, 155', url: 'https://arxiv.org/abs/0801.4031' } };
const clamp = (x, a, b) => Math.max(a, Math.min(b, x)), smooth = (a, b, x) => { x = clamp((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }, round = (x, n) => +x.toFixed(n), sig = x => +x.toPrecision(4);

/// The request of another age. Oxygen and methane somebody has mixed in stand for today: before it the model has them by its own life.
function asked(request, t, now) { if (t === now) return request; const q = { ...request, atAgeGyr: round(t, 5) }; if (t < now) { delete q.oxygenPpm; delete q.methanePpm; } return q; }
function numbers(reply) {
  const d = {}; for (const [k, v] of Object.entries(reply.derived)) d[k] = v && v.value !== undefined ? v.value : v; const v = reply.verdict; Object.assign(d, { climate: v.climate, stage: v.stage, liquid: !!v.liquidWater, surface: v.surface });
  d.green = STAGES.indexOf(v.stage) >= 3 && (d.oxygenPermille >= 2 || d.uvbEarthTop < .1); return d;      // land plants of src/Exoplanet.h: under ozone, or a star with little ultraviolet
}
const kind = d => [d.climate, d.liquid, d.oceanPermille > 0, Math.max(1, STAGES.indexOf(d.stage)), d.green].join();
/// below(z)(share): the height under which that share of the ball lies.
function below(z) {
  const area = i => Math.sin(((i / W | 0) + .5) / H * Math.PI), order = Array.from(z.keys()).sort((a, b) => z[a] - z[b]); let all = 0; for (let i = 0; i < z.length; i++) all += area(i); const sums = new Float64Array(z.length); let s = 0; order.forEach((i, k) => { s += area(i); sums[k] = s / all; });
  return share => { if (share <= 0) return -1e5; let a = 0, b = z.length - 1; while (a < b) { const m = a + b >> 1; if (sums[m] < share) a = m + 1; else b = m; } return z[order[a]]; };
}
/// Light over the end of the star's even life and the share of its cooling, at x lifetimes, 1..TIP (examples/evolution.py).
function giant(x) { const soft = .000065, p = .9, f = Math.log(((TIP - 1 + soft) / (TIP - x + soft)) ** p) / Math.log(((TIP - 1 + soft) / soft) ** p); return [Math.exp(f * Math.log(2730 / 1.84)), f]; }

return async function past(o) {
  const kept = new Map(), at = async t => { const k = round(t, 5); if (!kept.has(k)) kept.set(k, o.ask(asked(o.request, t, now)).then(numbers)); return kept.get(k); };
  let now = NaN; const today = numbers(await o.ask(o.request)); now = today.ageGyr; kept.set(round(now, 5), Promise.resolve(today));
  if (today.surface === 'envelope' || !(now > 0) || o.request.temperatureC != null) return null; const life = today.mainSequenceGyr, end = Math.min(LAST, life), a = today.semiMajorAU, info = o.info;

  // ---- ages: a grid, today, and both sides of every change ----
  let grid = [.01, .05, .2, 1.5]; for (let t = .5; t <= end; t += t < 8 ? .5 : 1) grid.push(round(t, 3)); grid.push(round(end - 1e-3, 3)); grid = [...new Set(grid)].filter(t => Math.abs(t - now) > .06 && t < end - 5e-4 && t > 0).sort((a, b) => a - b);
  const seen = [...grid, now].sort((a, b) => a - b), states = new Map(); await Promise.all(seen.map(async t => states.set(t, await at(t))));
  await Promise.all(seen.slice(1).map(async (hi, i) => { let lo = seen[i]; const A = kind(states.get(lo)); if (A === kind(states.get(hi))) return; while (hi - lo > .01) { const m = round((lo + hi) / 2, 5), d = await at(m); if (kind(d) === kind(await at(lo))) lo = m; else hi = m; } for (const t of [lo, hi]) states.set(t, await at(t)); }));
  const ages = [...states.keys()].filter(t => t === now || Math.abs(t - now) > .004).sort((a, b) => a - b);

  // ---- relief: the sea lies where the model's share of ocean puts it ----
  const small = new Float32Array(W * H), k = o.high.w / W; for (let y = 0, i = 0; y < H; y++) for (let x = 0; x < W; x++, i++) { let s = 0; for (let b = 0; b < k; b++) for (let c = 0; c < k; c++) s += o.high.v[(y * k + b) * o.high.w + x * k + c]; small[i] = s / (k * k); }
  const under = below(small), wet = d => d.liquid || d.oceanPermille >= 500, share = d => wet(d) ? d.oceanPermille / 1000 : 0, sea = d => d.liquid ? 'water' : wet(d) ? 'ice' : 'none';
  const late = ages.find(t => t > now && sea(states.get(t)) === 'none'), stop = late === undefined ? Math.min(end, LAST) : late, plates = await o.plates(info.plates && info.sea !== 'none' ? { now, from: .05, to: stop, seed: o.seed, radiusKm: o.radiusKm } : null);      // without water nothing oils the plates
  const base = under(share(today)), level = (t, d) => !share(d) ? 0 : plates ? t > now ? round(under(share(d)) - base, 0) : 0 : round(under(share(d)), 0);

  // ---- the maps: every frame has one, and where plates move there are more of them, or a wood would slide into the ice ----
  const cells = [...new Set([...ages, ...(plates ? Array.from({ length: Math.floor(stop / .25) }, (_, i) => round((i + 1) * .25, 3)).filter(t => t < stop && !ages.some(q => Math.abs(q - t) < .1)) : [])])].sort((a, b) => a - b), done = new Map(), maps = new Map();
  const near = t => { let i = 0; while (i < ages.length - 1 && Math.abs(ages[i + 1] - t) <= Math.abs(ages[i] - t)) i++; return states.get(ages[i]); }, alike = (p, d) => (p.climate === d.climate ? 0 : 8) + (sea(p) === sea(d) ? 0 : 4) + (p.green === d.green ? 0 : 2);
  /// The numbers of the ground nearest to a moment: of the same climate before all, today's at first.
  const ground = t => { const d = near(t); let best = info, far = alike(today, d) + Math.abs(t - now) / 20; for (const [i, g] of done) { const e = alike(near(cells[i]), d) + Math.abs(cells[i] - t) / 20; if (e < far) { far = e; best = g; } } return best; };

  // ---- frames ----
  const fill = f => {      // what only the ground knows: of the map of that age, or of the nearest one that is made
    const d = f.d, i = cells.indexOf(f.t), own = f.t === now ? info : done.get(i), g = own || ground(f.t), s = g.star, bright = d.luminosityAtAgeSun || d.starLuminositySun, was = near(g.t ?? now), lit = was.luminosityAtAgeSun || was.starLuminositySun, over = d.climate === 'runaway' && (own ? g.overcast : 1) ? 1 : 0, thin = own ? 1 : clamp(d.pressurePa / Math.max(g.pressurePa, 1), 0, 50);
    const p = g.plants || {}, leaf = q => q && q.leafColor || null; Object.assign(f, { sea: own ? g.sea : sea(d), warm: g.warmC && g.warmC.map(c => Math.round(c + d.surfaceK - 273.15 - g.surfaceC)), ocean: own ? round(g.shares.ocean, 3) : share(d), ice: own || sea(d) === g.sea ? round(g.shares.ice, 3) : 0, trees: d.green ? round(g.shares.trees, 3) : 0,
      starK: Math.round(s.temperatureK), starRad: own ? s.radiusRad : +(s.radiusRad * Math.sqrt(bright / lit)).toPrecision(3), light: s.color, over, air: [g.air.rayleighPermille * thin, g.air.rayleighHeightM, g.air.miePermille * Math.min(thin, 4), g.air.mieHeightM, ...g.air.mieTint], soil: g.ground.soil, rock: g.ground.rock, sand: g.ground.sand, cratered: !!g.cratered, leaf: leaf(p.canopy), herb: leaf(p.ground), steam: 0 });
    return f;
  };
  // The model keeps the water that was asked for; once the sea has boiled off, the steam leaves to space, an ocean of the Earth's in some 600 million years (assumed after Hamano et al. 2013).
  const boiled = ages.find((t, i) => t > now && i && states.get(t).climate === 'runaway' && states.get(ages[i - 1]).climate !== 'runaway'), water = (t, d) => boiled === undefined || t < boiled ? d.waterOceans : round(Math.max(0, d.waterOceans - (t - boiled) / .6), 4);
  let frames = ages.map(t => { const d = states.get(t); return { t, d, from: 'model', climate: d.climate, stage: d.stage, locked: !!d.locked, surfaceC: round(d.surfaceK - 273.15, 1), pressurePa: sig(d.pressurePa), co2: d.carbonDioxidePpm / 1e6, o2: d.oxygenPermille / 1e3, ch4: (d.methanePpm || 0) / 1e6, waterOceans: water(t, d), level: wet(d) ? level(t, d) : null, map: cells.indexOf(t), lum: sig(d.luminosityAtAgeSun || d.starLuminositySun), flux: sig(d.fluxEarth), grow: 1, disc: 0, melt: 0, steam: 0, swallow: 0 }; }).map(fill);
  const events = [], say = (id, t, from, more) => events.push({ id, t: round(t, 5), from, ...more });

  // Birth: the disc, the assembly, the magma ocean and its steam.
  const born = Math.min(today.starMassSun < .6 ? .01 : .05, now * .4), young = (today.youngRunawayMyr || 0) / 1000, hot = frames[0].climate === 'runaway', dried = hot ? (frames.find(f => f.waterOceans < .01) || { t: .1 }).t : 0, steamed = hot || young > born ? Math.max(young, Math.min(Math.max(dried, born + .01), .1)) : 0;
  const melt = born + clamp(steamed - born, .004, .1), calm = Math.min(Math.max(steamed, melt + .015), now * .8); frames = frames.filter(f => f.t > calm); const first = frames[0], pre = (t, more) => ({ ...first, t: round(t, 5), from: 'papers', climate: 'birth', stage: 'none', o2: null, co2: null, ch4: null, warm: null, pressurePa: null, surfaceC: null, waterOceans: null, ocean: 0, ice: 0, trees: 0, grow: 1, disc: 0, melt: 0, steam: 0, ...more });
  let early = [pre(0, { grow: .02, disc: 1, melt: 1 }), pre(Math.min(.003, born * .5), { grow: .42, disc: .75, melt: 1 }), pre(Math.max(Math.min(.008, born * .8), born * .5 + 1e-4), { grow: .8, disc: .12, melt: 1 }), pre(born, { melt: 1, steam: .15, climate: 'magma', surfaceC: 1700 }), pre(melt, { melt: .12, steam: .9, climate: 'magma', surfaceC: 1100 }), pre(Math.min(melt + .001, calm * .999), { steam: 1, climate: 'steam' })]; if (calm - melt > .004) early.push(pre(calm - .001, { steam: .9, climate: 'steam' }));
  if (calm > melt) { early = early.filter((f, i) => !i || f.t > early[i - 1].t); frames = [...early, { ...first, t: round(calm, 5) }, ...frames]; }
  say('disc', 0, 'papers', CITE.disc); say('born', born, 'papers', { assumed: true }); say('magma', (born + melt) / 2, 'papers', { long: steamed > born + .02, ...CITE.melt }); if (first.sea === 'water') say('rain', calm, 'papers', CITE.melt);

  // What the model finds on the way: another climate, and who could live there.
  const model = frames.filter(f => f.from === 'model'), stage = f => STAGES.indexOf(f.stage);
  model.forEach((q, i) => { const p = model[i - 1]; if (!p || q.t <= calm) return;
    if (p.climate !== q.climate) say({ runaway: 'runaway', frozen: 'frozen', airless: 'airless', temperate: 'thaw' }[q.climate] || 'climate', q.t, 'model', { climate: q.climate });
    if (!events.some(e => e.id === 'microbes') && stage(p) < 2 && stage(q) >= 2) say('microbes', q.t, 'model'); if (!events.some(e => e.id === 'green') && !p.d.green && q.d.green) say('green', q.t, 'model'); if (!events.some(e => e.id === 'beasts') && stage(p) < 4 && stage(q) >= 4) say('beasts', q.t, 'model'); });

  // The star leaves its even life.
  const last = frames[frames.length - 1]; let eaten = false;
  if (life <= LAST / TIP) {
    const radius = Math.sqrt(last.lum) * (5772 / last.starK) ** 2;
    for (const x of [1, 1.04, 1.1, 1.15, 1.185, 1.2, 1.208, 1.2125, 1.215, 1.2162, 1.2167, TIP]) {
      const [up, f] = giant(x), lum = last.lum * up, starK = last.starK * (2602 / 5751) ** f, r = radius * Math.sqrt(up) * (last.starK / starK) ** 2, hot = Math.max((last.surfaceC + 273.15) * up ** .25, 278.3 * (lum / a ** 2) ** .25), red = f ** .7, dry = hot > 278 + 95 * smooth(1e3, 1e5, last.pressurePa); eaten = eaten || r * .00465 >= a;
      frames.push({ ...last, ...(dry && { sea: 'none', ocean: 0, level: null }), t: round(life * x, 5), from: 'papers', climate: 'giant-star', stage: 'none', o2: null, co2: null, ch4: null, warm: null, pressurePa: null, surfaceC: Math.round(hot - 273.15), waterOceans: 0, lum: sig(lum), flux: sig(lum / a ** 2), starK: Math.round(starK), starRad: +Math.min(r * .00465 / a, 1).toPrecision(3), light: [1, round(1 - .38 * red, 3), round(1 - .68 * red, 3)],
        over: round(last.over * (1 - smooth(500, 900, hot - 273.15)), 2), melt: round(smooth(1350, 1750, hot), 2), swallow: eaten ? 1 : 0, trees: 0, ice: hot > 273 ? 0 : last.ice });
    }
    say('giant', life, 'papers', CITE.giant); say(eaten ? 'swallowed' : 'tip', life * TIP, 'papers', CITE.giant);
  }
  const close = frames[frames.length - 1].t; if (life > LAST / TIP) say('beyond', close, 'model', { lifetimeGyr: +life.toPrecision(3) });
  const early_ = Math.min(calm * 1.25, now * .9), scale = [[0, 0], [round(Math.min(born, early_ * .6), 5), .05], [round(early_, 5), .11], ...(life <= LAST / TIP ? [[round(life, 5), .87], [round(life * 1.2, 5), .93], [close, 1]] : [[close, 1]])];
  const data = { schema: 1, id: o.id, own: true, name: info.name, nowGyr: now, bornGyr: round(born, 5), endGyr: close, mainSequenceGyr: life, semiMajorAU: a, measured: false, radiusKm: o.radiusKm, gravityG: o.gravityG, dayHours: today.dayHours, periodDays: today.periodDays, scale, drift: plates ? { known: close, dated: close } : null, moves: !!plates, maps: cells.length, cell: [W, H], frames, events: events.sort((p, q) => p.t - q.t), chances: null, record: null };
  const story = GenesisTime.tell(data), listeners = new Set();

  // ---- the maps, one at a time in as many hands as there are ----
  const queue = [], hands = Math.max(1, o.hands || 1); let busy = 0, over = false;
  const next = () => { while (busy < hands && queue.length && !over) { const j = queue.shift(); busy++; work(j.i).then(j.ok, j.no).finally(() => { busy--; next(); }); } };
  async function work(i) {
    const t = cells[i], d = await at(t), { info: g, pixels } = await o.paint({ t, level: level(t, d), request: asked(o.request, t, now) }); g.t = t; done.set(i, g);
    for (const f of frames) if (f.from === 'model') fill(f); GenesisTime.ready(data); for (const f of listeners) f(); return pixels;
  }
  const made = {
    base: 'mine/' + o.id + '/' + o.key + '/', info, files: o.files, drift: plates, cells, ground, get done() { return done.size; },
    /// The map of an age as it was packed. soon: before all others.
    map(i, soon = true) { if (!maps.has(i)) { let j; const p = new Promise((ok, no) => { j = { i, ok, no }; }); j.p = p; maps.set(i, p); p.catch(() => maps.delete(i)); queue.push(j); } if (soon) { const n = queue.findIndex(j => j.i === i); if (n > 0) queue.unshift(...queue.splice(n, 1)); } next(); return maps.get(i); },
    has: i => done.has(i),
    /// When life of this stage or a higher one could be there: [[from, to]], billions of years after birth.
    lives(stage = 'microbial') { const out = [], least = STAGES.indexOf(stage); let since = null, end = 0; for (const f of frames) { if (f.from === 'model' && STAGES.indexOf(f.stage) >= least) { since ??= f.t; end = f.t; } else if (since !== null) { out.push([since, end]); since = null; } } if (since !== null) out.push([since, end]); return out; },
    /// The two nearest maps that are there and what lies between them, till those of the very moment are made; null: none is.
    pair(t) { let lo = -1, hi = -1; for (const i of done.keys()) { if (cells[i] <= t && (lo < 0 || cells[i] > cells[lo])) lo = i; if (cells[i] > t && (hi < 0 || cells[i] < cells[hi])) hi = i; } return lo < 0 && hi < 0 ? null : lo < 0 ? [hi, hi, 0] : hi < 0 ? [lo, lo, 0] : [lo, hi, (t - cells[lo]) / (cells[hi] - cells[lo])]; },
    /// Who lives there then: the numbers for the scene to make the animals of, another set of kinds every 600 million years. null: nobody; e: which set, 0 is today's.
    folk(t) { const s = story.at(t); if (s.stage !== 'animals') return null; let best = null; for (const [i, g] of done) if (g.stage === 'animals' && (!best || Math.abs(cells[i] - t) < Math.abs(best.t - t))) best = g; const e = Math.round((t - now) / .6); return best && { e, numbers: { ...best, seed: (o.seed + 7919 * Math.abs(e) + (e < 0 ? 31 : 0)) % 2147483647 } }; },
    ahead() { const n = cells.length, order = [cells.indexOf(now)]; for (let step = 1; order.length < n && step < 64; step *= 2) for (let k = 0; k <= step; k++) order.push(Math.round(k * (n - 1) / step)); for (let i = 0; i < n; i++) order.push(i); for (const i of new Set(order)) if (i >= 0) made.map(i, false).catch(() => {}); },
    onpaint(f) { listeners.add(f); return () => listeners.delete(f); }, stop() { over = true; queue.length = 0; listeners.clear(); }
  };
  story.made = made; return story;
};
})();
if (typeof module === 'object') module.exports = GenesisPast; else window.GenesisPast = GenesisPast;
