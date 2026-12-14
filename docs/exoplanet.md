# Real planets: `exoplanet`

The other GENESIS models take surface conditions (gravity, air, temperature,
light, rain). Astronomers measure something else: the star's temperature and
luminosity, the orbit, the planet's mass and radius. The `exoplanet` method
derives the surface conditions from those measurements with textbook planetary
physics, says for every number whether it was **observed**, **derived** or
**assumed**, decides how far life can get there, and hands the result to the
plant, animal and biome models.

```json
{"planet":"trappist-1e"}
{"planet":"trappist-1e","atmosphere":"retained","photosynthesisEdgeNm":1000}
{"name":"My world","starTemperatureK":4800,"starLuminositySun":0.3,"semiMajorAU":0.55,"radiusEarth":1.2}
```

Model: `src/Exoplanet.h`. Measured planets: `src/ExoplanetCatalog.h`. Reply:
`src/ExoplanetReply.h`. Test: `tests/Exoplanet.cpp` (both numeric modes,
byte-identical replies). Command line: `genesis_exoplanet '<request>'`,
`genesis_exoplanet --list`.

Nothing is looked up by planet name. Every output moves smoothly with every
input, except where nature itself has an edge (runaway greenhouse, maximum
greenhouse, a gas envelope, tidal locking). **Earth's astronomy alone (Sun,
1 AU, 1 Earth mass and radius, 24 h) gives 15.0 °C, 1 atm, 21 % O2, 420 ppm
CO2, 71 % ocean, and the same deer, wolf, bird, beetle and fish as the
`bodyplan` reference.**

## Request

| Key | Unit | Meaning |
|---|---|---|
| `planet` | id | start from a catalogue entry (below); any other key overrides it, `null` forgets a value |
| `starTemperatureK`, `starLuminositySun`, `starRadiusSun`, `starMassSun`, `ageGyr` | K, L☉, R☉, M☉, Gyr | the star (archive `st_teff`, `st_lum`, `st_rad`, `st_mass`, `st_age`) |
| `semiMajorAU`, `periodDays`, `eccentricity` | AU, d | the orbit (`pl_orbsmax`, `pl_orbper`, `pl_orbeccen`) |
| `massEarth`, `minimumMassEarth`, `radiusEarth` | M⊕, R⊕ | the planet (`pl_bmasse`, `pl_msinie`, `pl_rade`) |
| `rotationHours`, `tiltDeg`, `locked` | h, °, bool | spin; derived when absent |
| `pressurePa`, `carbonDioxidePpm`, `oxygenPpm`, `temperatureC`, `bondAlbedo`, `oceanPermille`, `magneticPermille` | | measured surface values (Solar System planets) |
| `waterOceans`, `volatilesPermille` | Earth oceans, ‰ of Earth | starting water and gas inventory (default Earth's) |
| `atmosphere` | `derived` / `retained` | `retained` assumes the planet kept an Earth-like air and ocean (a what-if) |
| `photosynthesisEdgeNm` | 600..1100 | red edge of oxygenic photosynthesis, Earth 750 (chlorophyll f) |
| `evolve`, `seed`, `epochs`, `biomes`, `future` | | animals from evolution (default) or cheapest plans; biome summary; the future block |

A request needs a star temperature (or luminosity and radius), an orbit
(semi-major axis or period) and a mass, minimum mass or radius.

## Reply

* `derived`: every quantity as `{value, source, unit}` in the order computed.
* `verdict`: `surface` (rocky, water-world, envelope), `climate` (temperate,
  frozen, dry, airless, runaway, envelope), `liquidWater`, `habitablePermille`,
  `stage` (none, subsurface, microbial, plants, animals).
* `notes`: the reasoning in sentences.
* `request`: the planet as `world` keys; pass it to `bodyplan`, `plantplan`,
  `biomes`, `history`, `voice`, `sapience` and the rest.
* `life`: microbes (where, energy, look); plants (`plantplan` plans) from the
  `plants` stage; biome kinds by area; animals (evolved `bodyplan` plans with a
  description) at the `animals` stage.
* `future`: for a world with plants but too little oxygen, the same planet at
  the age its air would carry animals (same star, same light), with its life.

## Physics and sources

| Step | Model | Source |
|---|---|---|
| Star | L = R²(T/5772)⁴; main-sequence mass–luminosity L ∝ M⁴ (M > 0.43 M☉), 0.23 M^2.3 below | textbook |
| Spectrum | Planck; red share 565–780 nm of 380–780 nm (Sun 500), photons 400 nm..edge | Planck law |
| Orbit | Kepler III; orbit-mean flux L/a²/√(1−e²) | |
| Mass from m sin i | median orientation sin i = √3/2 | |
| Body | Earth-like rock R = M^0.27; radius above it: up to 50 % water at +25 %, an envelope beyond +30 % | Zeng, Sasselov & Jacobsen 2016 |
| Zone edges | S_eff(T_eff) polynomials, runaway × M^0.044 | Kopparapu et al. 2013 (erratum values), 2014 |
| XUV history | saturated 10⁻³ L_bol until t_sat = 0.1 Gyr · M⁻² (≤ 7 Gyr), then t^−1.23 | Ribas et al. 2005; Jackson et al. 2012; West et al. 2008 |
| Air kept | cosmic shoreline: retention r = 4.2 (v_esc/v⊕)⁴ / XUV, kept share r⁴/(1+r⁴), Mars on the line | Zahnle & Catling 2017 |
| Air amount | Earth's inventory per unit mass: background pressure ∝ g² | |
| Water | energy-limited loss ∝ XUV R³/M², Mars keeps ~15 % | Watson et al. 1981; Luger & Barnes 2015 (qualitative) |
| CO2 | silicate weathering = outgassing (∝ M, fading with age): (p/p⊕)^0.5 e^{0.09ΔT}(1+0.045ΔT)^0.65 × land | Walker, Hays & Kasting 1981; Abbot et al. 2012 |
| Frozen worlds | carbonates stay locked (~1 % free) if the planet had water; snowball edge cycles | Menou 2015 |
| Climate | grey greenhouse Ts = Teq(1+τ)^¼, τ_CO2 = 0.2(p_CO2/g/42.6 Pa)^0.3 (P/P⊕)^½, τ_H2O by Clausius–Clapeyron, capped at 315 K; albedo 0.30 lower for red light, ice albedo | calibrated on Earth; Mars and Venus checks |
| Red stars | ice brightens less under red light | Shields et al. 2013 |
| Locked | t_lock = ω a⁶ I Q / (3 G M*² k₂ R⁵), Q = 100, k₂ = 0.3; substellar point 25 + 25/(1+column) K above the mean | Gladman et al. 1996; Yang et al. 2013 |
| Oxygen | productivity = photons × warmth × water × thawed area; O2 rises as a steep logistic of age/τ_ox, Earth on its plateau | Lehmer et al. 2018; Covone et al. 2021 (photon limits) |
| Animals | O2 ≥ 2.1 kPa (≈10 % of today) | Catling et al. 2005 |
| Shielding | surface dose ∝ XUV_now^¼ / (column + 0.05) | |
| Dynamo | field ∝ √M × min(1, (24 h / day)^0.2) | rough |

Checks in `tests/Exoplanet.cpp`: Earth derived (15 °C, 1 atm, 21 % O2, its
plans), Mars derived (~650 Pa, about −70 °C; measured 610 Pa, −63 °C), Venus
derived (>800 K, tens of bar), K2-18 b has an envelope, LHS 1140 b is a water
world, temperature falls smoothly from 0.99 to 1.29 AU, gravity rises with mass.

## Catalogue

| id | Planet | Values from |
|---|---|---|
| `earth`, `mars`, `venus` | Solar System | NASA planetary fact sheets |
| `trappist-1d`, `-1e`, `-1f`, `-1g` | TRAPPIST-1 | Agol et al. 2021; age Burgasser & Mamajek 2017 |
| `proxima-b` | Proxima Centauri b | Suárez Mascareño et al. 2025 |
| `kepler-442b` | Kepler-442 b | Torres et al. 2015 |
| `kepler-186f` | Kepler-186 f | Torres et al. 2015; Souto et al. 2017 |
| `kepler-452b` | Kepler-452 b | Jenkins et al. 2015 |
| `toi-700d` | TOI-700 d | Gilbert et al. 2023 |
| `lhs-1140b` | LHS 1140 b | Cadieux et al. 2024 |
| `teegarden-b` | Teegarden's Star b | Dreizler et al. 2024 |
| `k2-18b` | K2-18 b | Benneke et al. 2019; Cloutier et al. 2019 |

Exoplanet values are NASA Exoplanet Archive parameter sets
(https://exoplanetarchive.ipac.caltech.edu). Any other planet: copy its
archive values into a request.

## Limits

This is a one-zone model with calibrated grey radiation, not a climate model.
Unknown quantities (atmosphere, water, tilt, albedo, age) dominate the answer
for real exoplanets; the reply flags every assumption, and `atmosphere:
"retained"` shows the optimistic case. Not modelled: the pre-main-sequence
superluminous phase of M dwarfs (water loss is under-estimated), flares beyond
the mean XUV, hydrogen-rich (hycean) surfaces under envelopes, cloud feedbacks,
stellar brightening with age (the `future` block keeps today's light), and
biochemistry other than water and carbon.
