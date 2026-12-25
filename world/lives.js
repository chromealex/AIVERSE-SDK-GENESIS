// The lives of the stars of one system, from their birth together to what is left of them: numbers only, no picture.
//
//   const s = GenesisLives.of(q);          // q: a system of suns.json; null: a system whose stars live by other rules (odd stars, pairs that trade gas today)
//   s.now, s.end, s.events                 // Gyr after the birth; [{t, id, star, mate, ...}] in the order of time
//   s.at(t)                                // {t, today, stars: {id: {M, R, K, L, kind, since}}, orbits: {id: {au, e} | {free, since, au, kms}}}
//   s.toX(t); s.toT(x)                     // the scale of the slider, 0..1: an explosion and the years after it are stretched
//
// kind: dwarf (hydrogen burns in the core), gap, giant, clump, last, super, wolf, gives, helium, white, burst, neutron, hole, gone.
//
// Where the numbers are from. Young stars: Tout et al. 1996 (MNRAS 281, 257). How long hydrogen lasts: Hurley, Pols & Tout 2000 (MNRAS 315, 543), both
// for the make-up of the Sun. White dwarfs by the mass at birth: Cummings et al. 2018 (ApJ 866, 21). When a star overflows: Eggleton 1983 (ApJ 268, 368).
// Neutron star or black hole: Mandel & Mueller 2020 (arXiv 2006.08360); black holes from stars like the Sun in make-up weigh up to 28 Suns: Bavera et al.
// 2023 (arXiv 2311.18841). Pairs broken by the explosion, 86 of 100: Renzo et al. 2019 (arXiv 1804.09164). Giants between these points are drawn
// by simple curves: right within a factor of two. Every star passes through what is measured today.
(function () {
'use strict';
const SUN = 5772, RSUN = 1 / 215.032, YEAR = 1e-9;      // K, au, Gyr
const clamp = (x, a, b) => Math.min(b, Math.max(a, x)), lerp = (a, b, k) => a + (b - a) * k, smooth = x => { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); }, mixed = (a, b, k) => Math.exp(lerp(Math.log(a), Math.log(b), k));
const table = (rows, x) => { let i = 0; while (i < rows.length - 2 && rows[i + 1][0] <= x) i++; const a = rows[i], b = rows[i + 1]; return mixed(a[1], b[1], clamp(Math.log(x / a[0]) / Math.log(b[0] / a[0]), 0, 1)); };
const size = (L, K) => Math.sqrt(L) * (SUN / K) ** 2, heat = (L, R) => SUN * Math.pow(L / (R * R), .25);

// ---- one star -----------------------------------------------------------------------------------------------
const young = M => { const p = n => Math.pow(M, n);
  const L = (.3970417 * p(5.5) + 8.527626 * p(11)) / (.00025546 + p(3) + 5.432889 * p(5) + 5.563579 * p(7) + .7886606 * p(8) + .00586685 * p(9.5));
  const R = (1.715359 * p(2.5) + 6.597788 * p(6.5) + 10.08855 * p(11) + 1.012495 * p(19) + .07490166 * p(19.5)) / (.01077422 + 3.082234 * p(2) + 17.84778 * p(8.5) + p(18.5) + .00022582 * p(19.5)); return { L, R }; };
/// Gyr till the hydrogen of the core is gone.
const hydrogen = M => { const p = n => Math.pow(M, n), big = (1593.89 + 2706.708 * p(4) + 146.6143 * p(5.5) + p(7)) / (.0414196 * p(2) + .3426349 * p(7)); return .95 * big / 1000; };
const OLDER_L = [[.3, 1.5], [1, 3], [2, 2], [5, 2], [10, 2.2], [20, 2.1], [80, 1.4]], OLDER_R = [[.3, 1.15], [1, 1.8], [2, 2.2], [5, 2.3], [10, 2.4], [20, 2.6], [80, 1.7]];      // at the end of that time against the birth
/// What is left of a star of so many Suns at birth, Suns.
const ash = M => M < 2.85 ? .08 * M + .489 : M < 3.6 ? .187 * M + .184 : Math.min(.107 * M + .471, 1.35);
const small = M => .0115 * Math.sqrt(Math.max(Math.pow(1.44 / M, 2 / 3) - Math.pow(M / 1.44, 2 / 3), .01));      // radius of a white dwarf, Suns (Nauenberg 1972)
const COOL = [[1e-5, 100000], [.01, 45000], [.1, 20000], [1, 10000], [2, 7300], [5, 5000], [10, 4000], [100, 2500]];      // Gyr after its birth
const AFTER = M => M < 2 ? .13 : M < 8 ? .17 : .10;      // the rest of the life against the hydrogen time
const MASSIVE = 8, HEAVY = 20, WOLF = 40;      // Suns at birth: a neutron star from here; a black hole from here; from here the wind bares the star and it never becomes a red giant

/// Stretches of a life: {to, kind, f(t) -> {L, K, M[, R]}}, the first from `t0`.
function life(M, t0, tms = hydrogen(M)) {
  const y = young(M), old = { L: y.L * table(OLDER_L, M), R: y.R * table(OLDER_R, M) }, rest = tms * AFTER(M), end = t0 + tms + rest, a = t0 + tms, out = [], Kold = heat(old.L, old.R);
  out.push({ to: a, kind: 'dwarf', f: t => { const x = clamp((t - t0) / tms, 0, 1), L = mixed(y.L, old.L, Math.pow(x, 1.2)), R = mixed(y.R, old.R, Math.pow(x, 1.6)); return { L, K: heat(L, R), M: M >= WOLF ? lerp(M, M * .62, x) : M }; } });
  const run = (from, to, kind, A, B, bend = 1) => out.push({ to, kind, f: t => { const k = Math.pow(clamp((t - from) / (to - from), 0, 1), bend); return { L: mixed(A[0], B[0], k), K: mixed(A[1], B[1], k), M: lerp(A[2], B[2], Math.pow(k, 4)) }; } });
  if (M >= WOLF) { run(a, end, 'wolf', [old.L, Math.max(Kold, 35000), M * .62], [old.L * .6, 110000, M * .27], .5); }
  else if (M >= MASSIVE) { const top = [.9 * old.L * Math.pow(10 / M, .6) * 2.2, 3550, M], b = a + rest * .04; run(a, b, 'gap', [old.L, Kold, M], top, .8); run(b, end, 'super', top, [top[0] * 1.5, 3450, M * .8]); }
  else {
    const wd = ash(M), tip = Math.max(2800, 59250 * (wd - .522)), low = M < 2.2, he = 55 * Math.pow(Math.max(M, 2.2) / 2.2, 3.3), foot = [Math.max(old.L * 1.05, 2), 4900, M], bump = [low ? 2500 : he * 1.6, low ? 3200 : 4300, low ? M * .85 : M], calm = [he, 4850, bump[2]], last = [tip, 3000, lerp(wd, M, .25)];
    const t1 = a + rest * (low ? .28 : .03), t2 = a + rest * (low ? .82 : .08), t3 = t2 + rest * .003, t4 = a + rest * .965;
    run(a, t1, 'gap', [old.L, Kold, M], foot); run(t1, t2, 'giant', foot, bump, low ? 5 : 1); run(t2, t3, 'clump', bump, calm); run(t3, t4, 'clump', calm, [he * 1.8, 4600, bump[2]], 2); run(t4, end, 'last', [he * 1.8, 4600, bump[2]], last, 2); out.push(...white(wd, end, last)); }
  return { segs: out, M, t0, tms, end };
}
/// A bared core that cools for ever; `from`: the star it was, its shell leaves within half a million years.
function white(M, t, from) {
  const R0 = small(M), cool = q => { const K = table(COOL, Math.max(q - t, 1e-5)); return { K, R: R0, L: R0 * R0 * (K / SUN) ** 4, M }; }; if (!from) return [{ to: 1e9, kind: 'white', f: cool }];
  const Ra = size(from[0], from[1]); return [{ to: t + 5e-4, kind: 'white', f: q => { const k = clamp((q - t) / 5e-4, 0, 1), R = mixed(Ra, R0, smooth(k)), K = mixed(from[1], 9e4, Math.sqrt(k)); return { K, R, L: R * R * (K / SUN) ** 4, M: lerp(from[2], M, Math.min(1, k * 3)) }; } }, { to: 1e9, kind: 'white', f: q => cool(q - 4.9e-4) }];
}
const at = (segs, t) => { const s = segs.find(s => t < s.to) || segs[segs.length - 1], v = s.f(t); return { ...v, R: v.R ?? size(v.L, v.K), kind: s.kind }; };
const cut = (segs, t) => { const i = segs.findIndex(s => t < s.to); return i < 0 ? segs : [...segs.slice(0, i), { ...segs[i], to: t }]; };
/// The largest ball a star may fill beside its neighbour before gas goes over, against the distance.
const lobe = q => { const c = Math.cbrt(q); return .49 * c * c / (.6 * c * c + Math.log(1 + c)); };

// ---- a system -----------------------------------------------------------------------------------------------
// Age today, Gyr, from the papers on each system. stage: a giant whose hydrogen is gone already; dead: how long a white dwarf has been cooling.
const TODAY = {
  'alpha-centauri-a': { age: 5.3 }, procyon: { age: 1.87, dead: { 'procyon-b': 1.37 } }, sirius: { age: .242, dead: { 'sirius-b': .126 } }, '61-cygni-a': { age: 6.1 }, capella: { age: .62, stage: { capella: .5, 'capella-ab': .012 } }, castor: { age: .29 },
  mizar: { age: .41 }, 'epsilon-lyrae': { age: .8 }, albireo: { age: .095, stage: { albireo: .5 } }, spica: { age: .0125 }, mintaka: { age: .0085 }, 'wr-20a': { age: .0015 }, rigel: { age: .008, stage: { rigel: .03 } }, r136a1: { age: .001 } };
const KICK = 300;      // km/s, of a neutron star at its birth: most get between 100 and 500
const BALL = .4 * YEAR, CLOUD = 6e-5;      // Gyr: the glowing ball of the explosion; its cloud after that

function of(q) {
  const known = TODAY[q.id], now = known && known.age, B = q.bodies; if (!known || B.some(b => b.odd)) return null;
  const S = B.map((b, i) => ({ ...b, i })).filter(b => !b.gas), by = Object.fromEntries(S.map(s => [s.id, s])), events = [], add = (t, id, star, more) => { if (t >= 0 && t < 150) events.push({ t, id, star: star.id, ...more }); };
  for (const s of S) {
    s.today = { M: s.massSun, R: s.radiusSun, K: s.kelvin, L: s.radiusSun ** 2 * (s.kelvin / SUN) ** 4 }; const cold = known.dead && known.dead[s.id], stage = known.stage && known.stage[s.id];
    if (cold) {      // what it weighed at birth follows from how long it lived
      let a = .5, b = 8; for (let k = 0; k < 50; k++) { const m = (a + b) / 2; hydrogen(m) * (1 + AFTER(m)) > now - cold ? a = m : b = m; } s.born = (a + b) / 2; const l = life(s.born, 0, (now - cold) / (1 + AFTER(s.born))); s.segs = [...cut(l.segs, l.end), ...white(s.massSun, now - cold, [3000, 3000, s.massSun * 1.3])]; s.tms = l.tms; s.stop = l.end; }
    else { s.born = s.massSun; const tms = stage ? now / (1 + AFTER(s.born) * stage) : Math.max(hydrogen(s.born), now * 1.08), l = life(s.born, 0, tms); s.segs = l.segs; s.tms = tms; s.stop = l.end; }
    // Bent to pass through what is measured: fully today, not at all at the birth and at the end of the present part of its life.
    const v = at(s.segs, now), i = s.segs.findIndex(x => now < x.to), g = s.segs[i], from = i ? s.segs[i - 1].to : 0, kL = Math.log(s.today.L / v.L), kR = Math.log(s.today.R / v.R), f = g.f;
    g.f = t => { const o = f(t), w = t < now ? g.kind === 'white' ? smooth((t - from) / (now - from)) : (t - from) / (now - from) : g.to > 1e8 ? Math.pow(now / t, .5) : clamp((g.to - t) / (g.to - now), 0, 1), R = (o.R ?? size(o.L, o.K)) * Math.exp(kR * (g.kind === 'white' ? 1 : w)), L = o.L * Math.exp(kL * w); return { ...o, L, R, K: heat(L, R) }; };
  }
  // ---- orbits: a grows as the pair grows lighter; `C`: au times Suns
  const under = i => S.filter(s => s.parent === i).flatMap(s => [s.i, ...under(s.i)]), inside = s => [s.i, ...under(s.i), s.parent, ...S.filter(o => o.parent === s.parent && o.au < s.au).flatMap(o => [o.i, ...under(o.i)])];
  const mass = (list, t) => list.reduce((m, i) => { const s = S.find(o => o.i === i); return m + (s ? at(s.segs, t).M : 0); }, 0), rounds = S.filter(s => s.parent >= 0 && s.au);
  for (const s of rounds) { s.ring = inside(s); s.ways = [{ from: 0, C: s.au * mass(s.ring, now), e: s.e }]; }
  const way = (s, t) => { let w = s.ways[0]; for (const o of s.ways) if (o.from <= t) w = o; return w; }, au = (s, t) => { const w = way(s, t); return w.free ? 0 : w.C / mass(s.ring, t); };
  // ---- what happens, in the order of time
  const alone = new Set(), blown = new Set(), host = s => S.find(o => o.i === s.parent), pairs = rounds.filter(s => !S.some(o => o.parent === s.i) && !S.some(o => o !== s && o.parent === s.parent && o.au < s.au));
  const plain = s => { const k = at(s.segs, 1e8).kind; return k === 'white'; };
  const spill = (d, g, c, from) => {      // the first moment the star d fills its room beside g
    let last = from; for (const seg of d.segs) { if (seg.to <= from || /white|helium|wolf|neutron|hole|burst/.test(seg.kind)) continue; const a = Math.max(from, last), b = Math.min(seg.to, 150); for (let k = 0; k <= 400; k++) { const t = lerp(a, b, k / 400) * (k === 400 ? 1 - 1e-12 : 1), v = at(d.segs, t); if (v.kind === seg.kind && v.R * RSUN > lobe(v.M / at(g.segs, t).M) * au(c, t) * (1 - way(c, t).e)) return t; } last = seg.to; } return 1e9; };
  for (let from = now, n = 0; n < 24; n++) {
    let best = { t: 1e9 };
    for (const c of pairs) if (!alone.has(c.id)) for (const [d, g] of [[host(c), c], [c, host(c)]]) { if (at(d.segs, from).kind === 'gone' || at(g.segs, from).kind === 'gone') continue; const t = spill(d, g, c, from); if (t < best.t) best = { t, d, g, c }; }
    for (const s of S) if (s.born >= MASSIVE && !blown.has(s.id) && s.stop < best.t) best = { t: s.stop, blast: s };
    if (best.t > 149) break; const t = from = best.t;
    if (best.blast) {
      const s = best.blast, b = at(s.segs, t * (1 - 1e-12)), hole = s.born >= HEAVY, left = hole ? Math.min(b.M * .9, 28) : 1.35, own = rounds.filter(c => c.ring.includes(s.i)); blown.add(s.id);
      if (hole) s.segs = [...cut(s.segs, t), { to: 1e9, kind: 'hole', f: () => ({ L: 1e-9, K: 3000, R: left * 2.953 / 695700, M: left }) }];
      else { const wide = 1e13 / 6.957e8; s.segs = [...cut(s.segs, t), { to: t + BALL, kind: 'burst', f: q => { const k = clamp((q - t) / BALL, 0, 1), R = b.R + wide * Math.pow(k, .7); return { R, K: mixed(20000, 5200, Math.pow(k, .35)), L: 1e9, M: left }; } }, { to: 1e9, kind: 'neutron', f: () => ({ L: 1e-3, K: 1e6, R: 12 / 695700, M: left }) }]; }
      for (const c of own) { alone.add(c.id); const w = way(c, t); if (w.free) continue; if (hole) { const m1 = mass(c.ring, t), m0 = m1 + b.M - left; c.ways.push({ from: t, C: w.C / m0 * m1 / (2 - m0 / m1) * m1 / m1, e: clamp(w.e + (m0 - m1) / m1, 0, .9) }); } else c.ways.push({ from: t, free: true, start: w.C / (mass(c.ring, t) + b.M - left), kms: KICK }); }
      add(t, hole ? 'hole' : 'burst', s, { left, free: !hole && own.length ? own.map(c => c.id) : null }); if (!hole) add(t + BALL, 'neutron', s, { left }); from = t + BALL * 1.01; continue;
    }
    const { d, g, c } = best, a = at(d.segs, t), b = at(g.segs, t), sep = au(c, t), cap = lobe(a.M / b.M) * sep * (1 - way(c, t).e) / RSUN, core = Math.min(d.born >= MASSIVE ? .1 * Math.pow(d.born, 1.4) : .1 * Math.pow(d.born, 1.2) + .05, a.M * .9), tight = /white|neutron|hole/.test(b.kind);
    alone.add(c.id);
    if (a.M / b.M > 3.5 || tight || (a.M / b.M > 1.3 && /giant|clump|last|super/.test(a.kind))) {      // the neighbour cannot take it: both are inside one cloud, and friction brings them together
      const near = core * b.M / 2 / (a.M * (a.M - core) / (a.R * RSUN) + a.M * b.M / (2 * sep));
      if (b.R * RSUN > lobe(b.M / core) * near) { const s = d === host(c) ? g : d, o = s === g ? d : g, whole = life(a.M + b.M * .8, 0); s.segs = [...cut(s.segs, t), { to: 1e9, kind: 'gone', f: () => ({ L: 1e-9, K: 3000, R: 0, M: 0 }) }];
        if (s === g) { const rest = d.segs.filter(x => x.to > t); for (const x of rest) { const f = x.f; x.f = q => { const v = f(q); return q > t && x.kind !== 'white' ? { ...v, M: v.M + b.M * .8 } : v; }; } } else { o.segs = [...cut(o.segs, t), ...life(b.M + a.M * .8, t - hydrogen(b.M + a.M * .8) * .3).segs.filter(x => x.to > t)]; }
        add(t, 'merge', o, { mate: s.id }); void whole; from = t * (1 + 1e-9); continue; }
      d.segs = [...cut(d.segs, t), ...white(core, t, [a.L, a.K, a.M])]; c.ways.push({ from: t, C: near * (core + b.M), e: 0 }); add(t, 'shared', d, { mate: g.id, left: core }); from = t * (1 + 1e-9); d.stop = 1e9; continue;
    }
    // Gas goes over without a crash: the giver is bared to its core, the taker grows heavier and lives anew for a while, the pair moves apart.
    const long = d.tms * .02, gain = .7 * (a.M - core), M2 = b.M + gain, t2 = t + long, x = clamp((t - (g.t0 || 0)) / g.tms, 0, .98) * b.M / M2, C2 = sep * (a.M * b.M / (core * M2)) ** 2 * (core + M2), hot = core >= 2, heL = 160 * Math.pow(core, 3.6), heK = 45000 + 7000 * Math.min(core, 7), bare = hot ? { L: heL, K: heK } : { L: 300, K: 25000 };
    d.segs = [...cut(d.segs, t), { to: t2, kind: 'gives', f: q => { const k = clamp((q - t) / long, 0, 1), R = mixed(cap, hot ? size(heL, heK) : 1.2, smooth((k - .75) * 4)), L = mixed(a.L, bare.L, k); return { L, R, K: heat(L, R), M: lerp(a.M, core, smooth(k * 1.2)) }; } }];
    if (hot) { d.stop = t2 + d.tms * .09; d.segs.push({ to: d.stop, kind: 'helium', f: q => ({ L: heL * lerp(1, 1.6, (q - t2) / (d.stop - t2)), K: heK, M: core }) }); if (d.born < MASSIVE) d.segs.push(...white(Math.min(core, 1.2), d.stop)); } else { d.segs.push(...white(core, t2)); d.stop = 1e9; }
    const tms2 = hydrogen(M2), l2 = life(M2, t2 - x * tms2, tms2), first = at(l2.segs, t2), kL = Math.log(b.L / first.L), kR = Math.log(b.R / first.R);
    g.segs = [...cut(g.segs, t), { to: t2, kind: 'dwarf', f: q => { const k = smooth((q - t) / long), v = first, L = v.L * Math.exp(kL * (1 - k)), R = v.R * Math.exp(kR * (1 - k)); return { L, R, K: heat(L, R), M: lerp(b.M, M2, k) }; } }, ...l2.segs.filter(s => s.to > t2)]; Object.assign(g, { born: M2, tms: tms2, t0: l2.t0, stop: l2.end });
    c.ways.push({ from: t, C: sep * (a.M + b.M), C2, to: t2, e: 0 }); add(t, 'gives', d, { mate: g.id }); add(t2, 'bared', d, { mate: g.id, left: core, hot }); from = t2 * (1 + 1e-9);
  }
  // ---- the quiet turns of single lives
  for (const s of S) { let last = 0; s.segs.forEach((g, i) => { const n = s.segs[i + 1]; last = g.to; if (!n || g.to > 150) return; const k = n.kind; if (k === g.kind) return; if (k === 'giant' || k === 'super' || (k === 'wolf')) add(g.to, k, s); if (k === 'white' && !events.some(e => Math.abs(e.t - g.to) < 1e-6 && /shared|bared/.test(e.id))) add(g.to, 'white', s, { left: at(s.segs, g.to + .01).M }); }); }
  events.sort((a, b) => a.t - b.t); const over = events.length ? events[events.length - 1].t : now, end = Math.max(over * 1.06 + .02 * now, now * 1.3);
  // ---- the scale: every stretch between two events has its share, the years after an explosion are laid out by their logarithm
  const marks = [...new Set([0, now, ...events.map(e => e.t), end])].sort((a, b) => a - b), cuts = [];
  for (let i = 0; i + 1 < marks.length; i++) { const a = marks[i], b = marks[i + 1], blast = events.some(e => e.id === 'burst' && e.t === a), after = events.some(e => e.id === 'neutron' && e.t === a), dead = events.some(e => e.id === 'white' && e.t === a), mid = Math.min(a + (after ? 1e-4 : 2e-3), lerp(a, b, .5));
    if (blast) cuts.push({ a, b, w: .7, log: YEAR / 500 }); else if (after || dead) { cuts.push({ a, b: mid, w: after ? 1.5 : .35, log: after ? YEAR / 2 : 1e-6 }); cuts.push({ a: mid, b, w: .5 }); } else cuts.push({ a, b, w: a === 0 ? 1.6 : clamp(.35 + 1.2 * (b - a) / b, .3, 1.2) }); }
  let sum = 0; for (const c of cuts) sum += c.w; let x = 0; for (const c of cuts) { c.x = x; c.w /= sum; x += c.w; }
  const toX = t => { const c = cuts.find(c => t <= c.b) || cuts[cuts.length - 1], k = clamp(c.log ? Math.log1p((t - c.a) / c.log) / Math.log1p((c.b - c.a) / c.log) : (t - c.a) / (c.b - c.a), 0, 1); return c.x + c.w * k; };
  const toT = x => { const c = cuts.find(c => x <= c.x + c.w) || cuts[cuts.length - 1], k = clamp((x - c.x) / c.w, 0, 1); return c.log ? c.a + c.log * Math.expm1(k * Math.log1p((c.b - c.a) / c.log)) : lerp(c.a, c.b, k); };
  const state = t => { const stars = {}, orbits = {}, today = Math.abs(t - now) < 1e-12;
    for (const s of S) { const v = today ? { ...s.today, kind: at(s.segs, now).kind } : at(s.segs, t), burst = events.find(e => e.star === s.id && /burst|hole/.test(e.id) && e.t <= t); stars[s.id] = { ...v, since: burst ? t - burst.t : null }; }
    for (const s of rounds) { const w = way(s, t); if (w.free) orbits[s.id] = { free: true, since: t - w.from, au: w.start, kms: w.kms }; else { const m = mass(s.ring, t), C = w.C2 ? mixed(w.C, w.C2, smooth((t - w.from) / (w.to - w.from))) : w.C; orbits[s.id] = { au: C / m, e: w.e, m }; } } return { t, today, stars, orbits, thinner: mass(S.filter(s => !s.ra).map(s => s.i), t) / mass(S.filter(s => !s.ra).map(s => s.i), now) }; };
  return { id: q.id, now, end, events, at: state, toX, toT, stars: S.map(s => s.id), massive: s => by[s] && by[s].massSun >= MASSIVE };
}
/// A neutron star so long after its birth, Gyr: its heat, K, its turn, s, and the cloud of the explosion, parsecs; 0: gone.
function ember(since) {
  const yr = Math.max(since / YEAR, 1); return { kelvin: table([[1, 4e6], [300, 2e6], [1e4, 1.2e6], [1e5, 8e5], [1e6, 3e5], [1e7, 6e4], [1e9, 1e4]], yr), ms: 1000 * Math.sqrt(.02 ** 2 + (.045 ** 2) * yr / 1e3 * 1.2), cloud: since < CLOUD ? .0061 * (yr < 350 ? yr : 350 * Math.pow(yr / 350, .4)) : 0 };
}
window.GenesisLives = { of, ember, hydrogen, young, ash, lobe, small, MASSIVE, HEAVY, BALL, YEAR };
})();
