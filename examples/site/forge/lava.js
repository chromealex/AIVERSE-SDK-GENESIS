// Why there is molten rock on a world of «Собрать свою систему», or what it lacks. Nobody switches lava on: it follows from the orbit, the age and the star.
// Only numbers and the names of the words, no page: the panel (forge.js) says and the scene (examples/planet/Melt.h) draws the same answer.
//
//   GenesisLava.of(system, p, m, reply)   the world p, or its moon m; reply: what the model answered, or nothing yet
//     => {heat     mW per m2 that come up through the ground
//         tide     heat of the tides of its planet against that of Io (moons); share: of all the heat what the tides give
//         melt     'rivers', 'day' (a sea under the star), 'all' (everywhere) or null
//         sea      where the shore of the sea lies: cosine of the angle from the point under the star; -1: everywhere; null: no sea
//         cause    'tide', 'star', 'young' of the melt, or null
//         underC   temperature under the star, C;  until: Myr after which a newborn one is set;  steam: its steam keeps it hot;  wet: water lies over what would melt}
//   GenesisLava.young(system, p, m)       Myr for which such a world stays molten after its birth, and whether steam keeps it so: [Myr, steam]
//   GenesisLava.molten(system, p, m)      is it still so
//   GenesisLava.lay(info, answer, pa)     the numbers of a planet for the scene (globe.json) with that melt on it, under air of pa pascals; also for the catalogue (tools/world/melts.mjs)
//   GenesisLava.story(answer, p, m, light)   {lines, advice} in the words of the page, light: of the star, the Sun's
//
// Heat of the depths: 87 mW/m2 on the Earth, as pull and as the age to the power -1/2 (src/ExoplanetSolvent.h, examples/planet/Heat.h). A planet's own number comes from the model,
// with the tides of its star (src/ExoplanetTide.h). A moon's tides the model does not know: 2.5 W/m2 on Io (Lainey et al. 2009, Nature 459, 957) and the law of moons.js,
// no more than a half molten mantle can carry away, 11 W/m2 at the size of Io (convection at 1800 K, src/ExoplanetTide.h). Rivers from 2 W/m2 on is a choice: Io, the hottest
// body known, has lakes and flows and no rivers over all of its face.
// The star: dry rock begins to melt at 1393 K (src/Exoplanet.h). A world that shows its star one side has T cos^(1/4) of the angle from the point under it, if nothing carries the heat round.
// Youth: Hamano, Abe & Genda 2013 (Nature 497, 607): out of the reach of the runaway greenhouse the ocean of magma of a planet like the Earth is set in about 4 Myr; within it
// the steam holds the heat in and it lasts as long as there is water, up to 100 Myr with one ocean of the Earth.
(root => {
'use strict';
const need = (name, file) => root[name] || require(file), O = need('GenesisOrbits', './orbits.js'), L = need('GenesisMoons', './moons.js');
const SOLIDUS = 1393, IO = 2500, CARRIES = 11000, RIVERS = 2000, SLEEPS = 40, IO_PULL = .183 * 3528, clamp = (x, a, b) => Math.max(a, Math.min(b, x)), value = (r, k) => r && r.derived[k] ? r.derived[k].value : null;
const about = (p, m) => { const mass = m ? O.moonMass(m.r, m.rho) : p.m, r = m ? m.r / O.RE : p.r; return { g: mass / r ** 2, r, rho: 5514 * mass / r ** 3 }; };
/// Light, the Earth's 1, from which on the steam of a sea lets no more heat out (Kopparapu et al. 2013, ApJ 765, 131).
const runaway = k => { const t = clamp(k, 2600, 7200) - 5780; return 1.0512 + 1.3242e-4 * t + 1.5418e-8 * t ** 2 - 7.9895e-12 * t ** 3 - 1.8328e-15 * t ** 4; };
const age = q => Math.min(q.star.age || 4.57, O.star(q.star).lives, 13.8) * 1e3;
function young(q, p, m) {
  const s = O.star(q.star), { g } = about(p, m), steam = s.light / p.a ** 2 > runaway(s.kelvin), water = (m || p).water || 0; return [4 * g + (steam ? 96 * Math.min(1, water) : 0), steam && water > .02];
}
const molten = (q, p, m) => O.made(p.m, p.r) === 'gas' && !m ? false : age(q) < young(q, p, m)[0];
function of(q, p, m, r) {
  const { g, r: size, rho } = about(p, m), own = 87 * g * (Math.max(age(q), 50) / 4570) ** -.5, most = CARRIES * (g * rho / IO_PULL) ** (1 / 3), tide = m ? L.kneaded(p, m) : 0;
  const heat = m ? Math.min(own + IO * tide, Math.max(most, own)) : Math.min(value(r, 'heatFluxMilliW') ?? own, Math.max(most, own)), share = m ? 1 - own / heat : clamp((value(r, 'tidalHeatMilliW') || 0) / heat, 0, 1);
  const [until, steam] = young(q, p, m), under = Math.min(value(r, 'warmestK') || 0, Math.max(value(r, 'surfaceK') || 0, 2 ** .5 * (value(r, 'equilibriumK') || 1e4))), locked = !m && !!value(r, 'locked'), wet = !!(r && r.verdict.liquidWater) || (m || p).water / size ** 2 > .02;
  const out = { heat: +heat.toPrecision(2), tide, share, melt: null, sea: null, cause: null, underC: Math.round(under - 273.15), until, steam, wet };
  if (!m && O.made(p.m, p.r) === 'gas' || r && r.verdict.surface === 'envelope') return { ...out, heat: 0 };
  if (molten(q, p, m)) return { ...out, melt: 'all', sea: -1, cause: 'young', wet: false };
  if (locked && under > SOLIDUS) return { ...out, melt: 'day', sea: +clamp((SOLIDUS / under) ** 4, .02, .995).toFixed(3), cause: 'star', wet: false };
  if (value(r, 'magmaOcean')) return { ...out, melt: 'all', sea: -1, cause: 'star', wet: false };
  if (heat >= RIVERS && !wet) return { ...out, melt: 'rivers', cause: 'tide' };
  return out;
}
const CLEAR = 3e4;      // Pa: the air over molten rock is drawn no thicker, or nobody would see it; the page says so
function lay(info, d, pa) {
  Object.assign(info, { vistas: 'melt,cone', craters: 0, plants: { canopy: null, ground: null, aquatic: null } }); if (d.sea !== null) info.meltSea = d.sea;
  const a = info.air; if (!a || pa <= 2e4) return info; info.air = { ...a, miePermille: 2500, mieTint: [1000, 640, 400] };      // ash hangs over it where there is air to carry it
  if (pa > CLEAR) { for (const k of ['densityPermille', 'rayleighPermille', 'columnPermille', 'hazeMicroPerM']) info.air[k] = Math.round(a[k] * CLEAR / pa); Object.assign(info.air, { direct: [900, 800, 475], ground: [904, 801, 621] }); info.overcast = false; }
  return info;
}
/// What stands on the panel: numbers as they are, forge.js writes them out. x: times; w: years in tens of thousands, as some languages count.
function story(d, p, m, light = 1) {
  const say = (lines, advice = null) => ({ lines, advice }), io = { x: d.tide }, myr = { n: Math.max(1, Math.round(d.until)), w: Math.max(1, Math.round(d.until)) * 100 }, near = { n: +(.08 * Math.sqrt(light)).toPrecision(1) };
  if (d.cause === 'young') return say([['Планета ещё не остыла после рождения: кругом море лавы, в нём плавают острова корки.'], [d.steam ? 'Пар держит тепло, поэтому камень застынет только через {n} млн лет после рождения.' : 'Камень застынет через {n} млн лет после рождения.', myr]]);
  if (d.cause === 'star') return say([[d.melt === 'day' ? 'Под звездой {n} °C, а камень плавится уже при 1120 °C: на дневной стороне море лавы.' : 'На поверхности до {n} °C, а камень плавится уже при 1120 °C: кругом море лавы.', { n: d.underC }]]);
  if (d.cause === 'tide') return say([[m ? 'Планета мнёт спутник приливами, и камень плавится от трения: {x} от нагрева Ио.' : 'Звезда мнёт планету приливами, и камень плавится от трения: {x} от нагрева Ио.', { x: m ? d.tide : d.heat / IO }], ['Лава течёт реками и падает с уступов.']]);
  if (d.heat >= RIVERS) return say([['Недра расплавлены, но лава застывает под водой и льдом.']], ['Уберите воду, и лава потечёт по поверхности']);
  const here = d.heat < SLEEPS ? ['Недра остыли, вулканы спят.'] : ['Лава есть только у вулканов.'];
  if (m) return say([here, ...(d.tide > .005 ? [['Приливы греют его слабо: {x} от нагрева Ио.', io]] : [])], ['Придвиньте спутник к планете или вытяните его орбиту: приливы расплавят камень']);
  return say([here], ['Море лавы бывает у самой звезды, ближе {n} а. е., и у планет моложе {m} млн лет', { ...near, m: myr.n, w: myr.w }]);
}
const out = { of, young, molten, lay, story, SOLIDUS, RIVERS, IO, CLEAR }; root.GenesisLava = out; if (typeof module !== 'undefined') module.exports = out;
})(typeof self !== 'undefined' ? self : globalThis);
