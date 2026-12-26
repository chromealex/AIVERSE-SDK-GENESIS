# Real planets: `exoplanet`

The other GENESIS models take surface conditions (gravity, air, temperature,
light, rain). Astronomers measure something else: the star's temperature and
luminosity, the orbit, the planet's mass and radius. The `exoplanet` method
derives the surface conditions from those measurements with textbook planetary
physics, says for every number whether it was **observed**, **derived** or
**assumed**, decides how far the conditions would let life go, and hands the result to the
plant, animal and biome models.

```json
{"planet":"trappist-1e"}
{"planet":"trappist-1e","atmosphere":"retained","photosynthesisEdgeNm":1000}
{"name":"My world","starTemperatureK":4800,"starLuminositySun":0.3,"semiMajorAU":0.55,"radiusEarth":1.2}
{"planet":"earth","atAgeGyr":2}
{"planet":"kepler-442b","timeline":true}
{"planet":"trappist-1e","levers":true}
```

Any other method takes a real planet too: `{"planet":"toi-700d"}` or
`{"exoplanet":{<exoplanet request>}}` in a `world`, `bodyplan`, `plantplan`,
`biomes`, `history`, `voice`, `sapience` (and the rest) request stands for the
planet's derived conditions; keys given explicitly win. Exoplanet keys written next to the id go
with it: `{"planet":"trappist-1e","atmosphere":"retained"}`, `{"planet":"kepler-442b","atAgeGyr":9}`. `world` simulates the
planet when it lies inside the world simulation's conditions (0.6–2 AU,
12–30 % O2, 0.65–1.5 atm, −10..40 °C: Earth) and otherwise builds the same
reply from the planet's own plans (`"simulated": false`, the community scaled
from Earth's by the planet's photosynthesis, `"estimated": true`). Both carry
`exoplanet`: the planet's name, verdict and habitats. The live scene draws
every catalogue planet that way ([below](#in-the-live-scene)).

Model: `src/Exoplanet.h`, radiation column `src/ExoplanetColumn.h`, solvents and habitats `src/ExoplanetSolvent.h`, formulas and links `src/ExoplanetSources.h`. Measured planets: `src/ExoplanetCatalog.h`. Reply:
`src/ExoplanetReply.h`. Test: `tests/Exoplanet.cpp` (both numeric modes,
byte-identical replies). Command line: `genesis_exoplanet '<request>'`,
`genesis_exoplanet --list`, `genesis_exoplanet --method world '{"planet":"k2-18b"}'` (any method).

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
| `companions` | list of up to 4 | the other stars of the system ([below](#several-stars-and-moons)) |
| `host` | object | the body is a moon of this planet ([below](#several-stars-and-moons)) |
| `massEarth`, `minimumMassEarth`, `radiusEarth` | M⊕, R⊕ | the planet (`pl_bmasse`, `pl_msinie`, `pl_rade`) |
| `rotationHours`, `tiltDeg`, `locked` | h, °, bool | spin; when absent the birth spin is a draw by the planet's name (or `spinSeed` in C++) and the braking since then is derived ([turning.md](turning.md)) |
| `pressurePa`, `carbonDioxidePpm`, `oxygenPpm`, `temperatureC`, `bondAlbedo`, `oceanPermille`, `magneticPermille` | | measured surface values (Solar System planets) |
| `hydrogenPpm` | | H2 share of the air, measured or posed (never derived): its collision-induced absorption with N2, CO2 and itself (Titan, early Mars) |
| `methanePpm` | | abiotic CH4 share at the ground, measured (Titan 57000): N2-CH4 pairs, cold-trapped aloft; biogenic methane comes on top. As a reply value it is the total |
| `hazeAbsorbedShare` | 0..1 | measured share of the absorbed sunlight a high haze takes up, clear in the infrared (Titan 0.5, Tomasko et al. 2008): half of it goes back to space (anti-greenhouse); not derived for other planets |
| `waterVapourPpm`, `acidClouds` | ppm, 0/1 | measured Venus-type air: water vapour of a dry air and Venus's sulfuric-acid deck in the longwave (`venus` has 30 and 1; [validation](validation.md#venuss-acid-deck)); not derived for other planets |
| `surfaceAlbedo` | | bare-ground reflectance under the air; clouds, ice and Rayleigh still added (model intercomparisons such as THAI) |
| `cloudCover` | 0..1 | posed share of the sky under cloud above an ocean like Earth's (Earth 0.49 by itself); a drier planet keeps less of it, one without water none |
| `starMetallicity` | -2.5..0.7 dex | iron of the star against the Sun's, [Fe/H] (archive `st_met`); decides what the planet's rock is made of ([lithos.md](lithos.md)) |
| `volcanismEarth` | 0..100 | posed outgassing against what the mass and the age give (1): more CO2 and less oxygen with more of it |
| `waterOceans`, `volatilesPermille` | Earth oceans, ‰ of Earth | starting water and gas inventory (default Earth's) |
| `atmosphere` | `derived` / `retained` | `retained` assumes the planet kept an Earth-like air and ocean (a what-if) |
| `hycean` | `true` / `false` (default) | pose a thin hydrogen layer over a water ocean instead of a deep envelope (Madhusudhan et al. 2021): 1 bar unless `pressurePa`, Earth's CO2 unless `carbonDioxidePpm`, the rest H2, all marked `assumed`. The ocean's temperature, the life and the liquid window of the layer (`hyceanLiquidMinPa`, `hyceanLiquidMaxPa`, 0.1–100 bar scanned) come out of the model; habitats are speculative, and in hydrogen O2 burns to water. K2-18 b: [validation.md](validation.md#k2-18-b-against-jwst) |
| `youngWaterLoss` | `true` / `false` (default) | take the water lost while the young star was brighter out of the oceans (`youngWaterLossOceans`, always reported) |
| `inventoryNow` | `true` / `false` (default) | `waterOceans` and `volatilesPermille` are what the planet has today: nothing more is taken off for escape, a light planet with no water stays dry, and what the body cannot hold is not taken (`volatilesHeldPermille`, `waterHeldOceans` say how much it can) |
| `photosynthesisEdgeNm` | 600..1100 | red edge of oxygenic photosynthesis, Earth 750 (chlorophyll f) |
| `atAgeGyr` | Gyr, 0.01..20 | model the planet at this age (default `ageGyr`, the age of the measurements): the star brightens, air, water, CO2, O2 and life follow; measured surface values are dropped at other ages |
| `timeline` | `true` or up to 24 ages | the planet at each age with its verdict and life; `true` = 0.5 .. 20 Gyr, stopping once the star is a giant |
| `evolve`, `seed`, `epochs`, `biomes`, `future` | | animals from evolution (default) or cheapest plans; biome summary; the future block |
| `biosphere` | `true` or `{"curves": bool, "draw": seed}` | when life would reach each stage, as probabilities under two readings of Earth's record (`src/ExoplanetBiosphere.h`, paper B); 2-7 s |
| `lifeless` | `true` or `{"profiles": bool}` | the same planet had life never started: its climate, gases by photochemistry, routes to oxygen without life, and which gases tell the two apart; `profiles` adds the gases by height ([lifeless.md](lifeless.md)); 2-4 s |
| `spectrum` | `true` or `{"bands": bool}` | transit spectra of the planet with and without life, 0.6-17 um, and how many JWST transits show its air, each gas and the difference; `bands` adds the spectra ([spectrum.md](spectrum.md)); 2-5 s |
| `distancePc` | 0.5..10000 | distance to the star, for the counts of transits and eclipses in `spectrum` and `water` (the catalogue has it) |
| `water` | `true` / `false` | is there water: what density, the day side's heat, the star's spots and the vapour's transit spectrum can tell, and which measurement would decide ([water.md](water.md)) |
| `minds` | `true` / `false` | thinking species: odds under both readings (default `hard`), land or sea, and the technology ceiling with the gate that stops it (`src/ExoplanetMinds.h`); 2-7 s |
| `odds` | `true` or 16..256 samples | the odds of life: the share of samples whose conditions allow it and, apart from it, the chance that it is there if they do, as a range (`src/ExoplanetOdds.h`; `true` = 64 samples, 5-10 s) |
| `organisms` | `true` / `false` | which groups of Earth's organisms could live on in these conditions, against their measured limits, and what rules out the rest; with the pH of the ocean where the air fixes one; not a chance of life ([organisms.md](organisms.md)) |
| `uncertainty` | `true` or 16..4096 samples | spread of every number from the catalogue errors (`true` = 256 samples, ~3 s on 4 cores) |
| `errors` | `{key: sigma}` or `{key: [minus, plus]}` | one-sigma errors of star, orbit and planet keys; `null` holds a catalogue value fixed. A request value replaces the catalogue's and drops its error unless `errors` gives one |

A request needs a star temperature (or luminosity and radius), an orbit
(semi-major axis or period) and a mass, minimum mass or radius.

## Reply

* `derived`: every quantity as `{value, source, unit}` in the order computed.
* `verdict`: `surface` (rocky, water-world, envelope), `climate` (temperate,
  frozen, dry, airless, runaway, envelope), `liquidWater`, `habitablePermille`,
  `stage` (none, subsurface, microbial, plants, animals): the furthest life the
  **conditions allow**, on Earth's clock. It does not say that life is there.
  Life needs liquid water no hotter than 122 °C; plants light as well; large
  animals 2.1 kPa of O2, at most 5 kPa of CO2 and no more than 50 °C, all at
  once (`limits` and `Allows` in `src/Exoplanet.h`). `uncertainty`, `odds`,
  `biosphere` and `organisms` use the same limits.
  `claim` tells the two apart: `conditions`, or `observed` for today's Earth
  only; `means` is the verdict as a sentence.
* `odds` (with `"odds": true`): how likely life is, in three separate numbers.
  `levels` holds `life`, `photosynthesis` and `animals`, each with what it
  `needs`; `conditions`, the share of samples of the catalogue errors that have
  it, and `conditionsLow`, the same with the water lost under the young star
  counted; `given`, the chance that the level is there now if the conditions
  hold, as `{low, high}` over both `readings` of Earth's history (`null` where
  no sample qualifies); `givenLife`, the same if life has already begun; `text`,
  the level as a sentence; `observed` on today's Earth. `hidden` is water under
  ice or rock, as conditions only. `assumption` must be shown with any of the
  chances: how often life begins is not known, and the low ends follow from the
  prior. Table and reading: [validation.md](validation.md#odds-of-life).
* `zone`: both habitable zones of the star (Kopparapu et al. 2013, 2014) and
  which one the planet is in. `in`: `conservative` (runaway greenhouse to
  maximum CO2 greenhouse, limits of climate models), `optimistic` (only between
  recent Venus and early Mars, limits read from those two planets) or
  `outside`; `side`: `hot`, `cold` or empty inside the conservative zone.
  `conservative` and `optimistic` give the edges as starlight
  (`innerFluxEarth`, `outerFluxEarth`) and distance (`innerAU`, `outerAU`).
  The zone is about starlight alone: it does not say the planet has air, water
  or a surface (`verdict` does), and a locked planet's clouds can keep an ocean
  somewhat inside the hot conservative edge (`lockedRunawayFluxEarth`).
* `why`: every conclusion as `{topic, because, sources}`: star, zone, body, air,
  water, climate, spin, methane, oxygen, life, biochemistry. `because` gives
  the numbers that decided it, `sources` the papers behind the physics.
* `biochemistry`: `solvent` (water, water-under-ice, ammonia-water,
  methane-ethane, none), `speculative` (no known life uses it),
  `alternativeSolvent` (a speculative surface liquid above a subsurface ocean),
  `temperatureClass` (psychrophile .. hyperthermophile), `beltC`,
  `pacePermille` (metabolic pace vs Earth's producers), `pigmentPeakNm` (the
  star's photon peak, which pigments tune to), `chemistry` in words.
* `biochemistry.solvents`: every liquid astrobiology discusses for life (water,
  ammonia-water, ammonia, sulfuric acid, CO2, ethane, methane, nitrogen) with
  its `phase` here (liquid, solid, gas, supercritical), its boiling point at
  this pressure, `marginK` to the nearest phase edge, `dielectric`, whether
  the planet would have it (`present`, `presence`, `presenceAssumed` when it
  depends on something the model does not track) and a heuristic
  `rankPermille`, sorted best first. `warmestBeltOnly`: liquid only in the
  tropics or on the day side.
* `biochemistry.habitats`: where life could be: `surface`, `subsurface`
  (water under `depthKm` of ice kept liquid by internal heat), `clouds` (the
  temperate layer above a hot dense air), `under-envelope` (a hycean ocean
  under hydrogen), each with solvent, temperature, pressure, energy source,
  `knownLife` (conditions Earth's life tolerates), `speculative`, `because`
  and `sources`.
* every `derived` number has `how`: the formula with its `sources` and
  `links` (DOIs), or for an observed value the catalogue reference and a
  `link` to the NASA Exoplanet Archive or fact-sheet page; `why[].links` give
  the DOIs of each conclusion; `references` lists every source cited in the
  reply with its link.
* `levers` (with `"levers": true`): what would change the verdict. For the
  distance to the star, the starting water and air, the age and the red edge
  of photosynthesis, the smallest step (×1.05 … ×100, within physical bounds)
  that moves the planet to another climate or allowed stage of life, both up and down,
  and whether keeping an Earth-like air would. `baseline` is the planet from
  physics alone (measured surface values set aside).
* `minds` (with `"minds": true`): a thinking species from the planet's data.
  `hard` and `gated` give the intelligence step of the biosphere chain (below):
  `byAge`, `ever` (before the window closes), `vsEarth` (ever against Earth's
  own, the part that does not depend on the prior) and when (`medianGyr`,
  16-84 %). `reading` is `hard`, the default (Carter 1983; Snyder-Beattie et
  al. 2021); `gated` (Mills et al. 2025) stands beside it. `habitat`: `land`
  (dry ground under an ozone shield or a star weak in ultraviolet), `sea` (a global ocean or no ozone),
  `under-ice` or `none`, with `habitatWhy`. The planet is re-derived at the
  age the minds would come (`atGyr`, the default reading's median) and the
  `ladder` is climbed there: tools; fire (land, O2 >= 16 % of the air at any
  pressure from 2.8 kPa, sure from 18 %, Balbi & Frank 2024; the share, not
  the partial pressure, decides: Harper et al. 2016; `src/Fire.h`); metal (O2 >= 18 %, rock); industry (land
  plants >= 0.3 Gyr before the minds, game-level); astronomy (air <= 10 bar,
  no haze or cloud deck); spaceflight (escape velocity <= 27 km/s, about 10
  Earth masses, Hippke 2019; `rocket.fuelVsEarth` = chemical fuel per
  kilogram in orbit against Earth's). Each rung has `because`, `basis`
  (physics, evidence, hypothesis, game) and `sources`; `ceiling` is the last
  rung reached and `stoppedBy` the reason the next one fails. Sea minds stop
  at tools: no fire or metal under water. `body` (game-level): size against an
  Earth mind (~1/g), support legs (4 above 1.5 g), the light the eyes take
  (0.8-1.4 of the star's Wien peak), the leading sense and days.
* `biosphere` (with `"biosphere": true`): when life would reach each stage,
  as probabilities instead of Earth's dates (the `stage` above keeps Earth's
  0.7 and 1.5 Gyr). The planet is run at 112 ages to get its clocks: years of
  liquid water, years with light enough for oxygenic photosynthesis, and an
  oxygen clock (productivity / sqrt(outgassing), 1 for Earth today). Life,
  oxygenic photosynthesis, complex cells, animals and intelligence are
  exponential waits on those clocks from their gates; the Great Oxidation and
  animal-grade oxygen are delays on the oxygen clock measured between Earth's
  recorded events. The window opens when the ocean has condensed and a
  contracting red dwarf has faded below the runaway flux, and closes at a
  runaway, loss of air, loss of the last water (frozen or dry with under 0.01
  oceans) or a giant star. Rates are learnt from Earth's record
  twice: `gated` (Earth's waits typical once the environment allows each step,
  Mills et al. 2025) and `hard` (conditioned on our own existence, Snyder-Beattie
  et al. 2021). The block: `atGyr`, `window` (`onsetGyr`, `endGyr`, `closedBy`,
  `liquidGyr`, `lightGyr`, `animalGyr` (years whose CO2 and heat animals stand),
  `preMainSequenceGyr`), and per hypothesis `steps`
  (`step`, `byAge` with `byAgeLow`/`byAgeHigh` over the rate posterior, `ever`
  before the window closes or 20 Gyr, `medianGyr`/`lowGyr`/`highGyr` given it
  happens); `curves` adds `[ageGyr, life, oxygenic, oxygen, complexCells,
  animalAir, animals, intelligence]` rows; `draw` gives one sampled history
  (gated) for a game, the same on every platform. Earth: gated recovers its
  Great Oxidation, eukaryotes and animals from its own clocks, P(intelligence
  by now) 0.28 gated, 0.014 hard. Paper: [paper/B](../paper/B/README.md).
* `uncertainty` (with `"uncertainty": true` or a number of samples): how sure
  the answer is given how well the planet is measured. Every value with a
  one-sigma error (the catalogue's, or `errors`) is sampled, the whole model
  runs once per sample, and every `derived` number gains `low` and `high`
  (16th and 84th percentiles). The block itself lists the sampled `inputs`
  (with `minus`, `plus`, `how`: published, propagated from the star's radius
  and temperature for a luminosity without error, or the isotropic
  `inclination` when only m sin i is measured), the measured values held
  `fixed`, `climatePermille` and `stagePermille` (share of samples per
  verdict: how sure the conditions are, not how likely life is; `stageMeans`
  says so in the reply. With `odds` in the same request both read the same
  samples, and the share of `animals` is one number in both. Lower levels can
  differ: a stage also waits for the dates of Earth's history, life from 0.7 and
  photosynthesis from 1.5 Gyr, and in `odds` that time is part of the chance),
  `liquidWaterPermille`, `organismsPermille` (share of samples inside
  each organism group's limits, [organisms.md](organisms.md)), and `quantities` with `median`, `low`,
  `high`, `low95`, `high95` for every number. Sampling is a Latin hypercube
  over split normals (asymmetric errors as published), inputs independent
  (archives give no covariances), values clipped to the request ranges (age
  to 13.8 Gyr), a fixed seed: the same bytes on every platform and thread
  count. The spread is the measurement error only, not the model's own error
  (`src/ExoplanetUncertainty.h`; table for the catalogue in
  [validation.md](validation.md#spread-from-the-catalogue-errors)).
* `notes`: the reasoning in sentences.
* `request`: the planet as `world` keys; pass it to `bodyplan`, `plantplan`,
  `biomes`, `history`, `voice`, `sapience` and the rest.
* `life`: what could live there if life began: microbes (where, energy, look); plants (`plantplan` plans) from the
  `plants` stage; biome kinds by area; animals (evolved `bodyplan` plans with a
  description) at the `animals` stage.
* `future`: for a world with plants but too little oxygen, the same planet at
  the age its air has the oxygen of animals (the star brightened to that age), with its life.
  Its verdict may still be `plants`, where CO2 or heat keeps animals out.
* `timeline`: `[{ageGyr, luminositySun, surfaceC, pressurePa, oxygenPermille, verdict, life}]`.

## Physics and sources

| Step | Model | Source |
|---|---|---|
| Star | L = R²(T/5772)⁴; main-sequence mass–luminosity L ∝ M⁴ (M > 0.43 M☉), 0.23 M^2.3 below | textbook |
| Star ageing | main sequence 10 Gyr M^−2.5; L(t) = L₀/(1 − 0.625 t/t_ms) (Sun 70 % at birth), a red giant after t_ms | Gough 1981 |
| Spectrum | Planck; red share 565–780 nm of 380–780 nm (Sun 500), photons 400 nm..edge | Planck law |
| Orbit | Kepler III; orbit-mean flux L/a²/√(1−e²) | |
| Mass from m sin i | median orientation sin i = √3/2 | |
| Body | mass-radius curves of iron, rock and water (`src/ExoplanetInterior.h`, the same for the `water` key); Earth-like rock has a 32.5 % iron core. Water only where rock without any iron is still too small (`waterMassPermille`); what an Earth-like core would leave room for is `waterMassAllowedPermille`, reported and not assumed, for less iron explains it too. Envelope beyond +30 % | Zeng, Sasselov & Jacobsen 2016; Agol et al. 2021 |
| Zone edges | S_eff(T_eff) polynomials as published, runaway edge for 0.1, 1 and 5 M⊕ (linear in log mass); checked against the column (docs/validation.md) | Kopparapu et al. 2014 |
| XUV history | saturated 10⁻³ L_bol until t_sat = 0.1 Gyr · M^−2.5 (≤ 7 Gyr, exponent fitted with the shoreline), then t^−1.23 | Ribas et al. 2005; Jackson et al. 2012; West et al. 2008 |
| XUV today | where measured (`logXrayErgS`, 12 hosts and the Sun): X-ray + EUV = L_X (1 + 460 F_X^−0.425) over L_bol, relative to the Sun's; else the history above ([validation.md](validation.md#measured-x-ray-of-the-host-stars)) | King et al. 2018; Judge et al. 2003 |
| Air kept | cosmic shoreline: retention r = 2.82 (v_esc/v⊕)^3.25 / XUV, kept share r⁴/(1+r⁴) normalised to Earth; fitted on 15 JWST rocky planets and the Solar System with leave-one-out, 18 of 20 right ([validation.md](validation.md#calibrating-the-cosmic-shoreline)) | Zahnle & Catling 2017 |
| Magma ocean | ground above the 1393 K peridotite solidus (black, heat spread round): the melt holds 400 times the air's volatiles, so r × 401 (55 Cnc e, TOI-561 b keep air) | Hirschmann 2000; Nguyen et al. 2026 |
| Air amount | Earth's inventory per unit mass: background pressure ∝ g² | |
| Water | energy-limited loss ∝ XUV R³/M², Mars keeps ~15 %; above the runaway edge the steam air's escape (as for the young star, below) up to the planet's age, or the vapour measured in the air (Venus 30 ppm: 4×10⁻⁶ oceans) | Watson et al. 1981; Luger & Barnes 2015 (qualitative) |
| Young star | a planet below the runaway edge today but above it while the star contracted: L(t) and T_eff(t) from the BHAC15 tracks (`src/ExoplanetTracks.h`, `tools/validation/write_tracks.py`) scaled to today's luminosity, this planet's runaway edge (Kopparapu et al. 2014, not locked); from 10 Myr until it leaves the runaway, hydrogen escape from the steam air after Luger & Barnes (2015): the energy-limited flux 0.15 F_XUV R / (4 G M m_H), F_XUV = 10⁻³ L(t) / 4πa² on the star's XUV track, drags oxygen along above their crossover and is slowed by it; below, the oxygen stays and caps hydrogen by diffusion through it (5.3 bar of O2 per Myr on an Earth, their 5.35). 9 kg of water per kg of hydrogen. `youngRunawayMyr`, `youngWaterLossOceans` (and `youngWaterLossCapacityOceans` without the oxygen, `youngDiffusionMyr`). Oxygen drag cuts the loss 3–6×: Proxima b 7.1 oceans (capacity 26.7; Barnes et al. up to 5), TRAPPIST-1 e 13.7 (78), above Bourrier et al.'s < 3 for e–h, whose XUV is lower than the saturated 10⁻³ L here; applied to `waterOceans` only with `youngWaterLoss` (the planet keeps the lower of the two estimates); a planet still in runaway today is left to the runaway branch | Baraffe et al. 2015; Luger & Barnes 2015; Barnes et al. 2016; Bourrier et al. 2017 |
| CO2 | silicate weathering = outgassing (∝ M, fading with age): (p/p⊕)^0.5 e^{0.09ΔT}(1+0.045ΔT)^0.65 × land; it stops at water's triple point (611 Pa), below which nothing liquid is left to weather rock | Walker, Hays & Kasting 1981; Abbot et al. 2012; Kahn 1985 |
| Frozen worlds | carbonates stay locked (~1 % free) if the planet had water; snowball edge cycles | Menou 2015 |
| Climate | radiative-convective column: 40 layers, moist adiabat (steam branch above 50 % vapour), RH 0.77(p/p_s)^¼; H2O and CO2 as correlated-k tables made from HITRAN 2016 lines (19 bands × 7 g-points, `src/ExoplanetOpacity.h`), MT_CKD 3.2 water self and foreign continuum, HITRAN CO2–CO2 collision-induced absorption, CH4 scaled to its AR6 forcing; skin stratosphere; Earth's cloud longwave share (CERES). Against line by line on the same profiles: 4 W/m² rms, 2.0 W/m² per K near 290 K, 2×CO2 3.6 W/m² (line by line 3.85); fixed-cloud climate sensitivity 2.36 K. Nothing tuned to a planet's temperature: see [validation.md](validation.md). The warm stable state is kept (a young planet starts hot) | Manabe & Wetherald 1967; Gordon et al. 2017; Mlawer et al. 2012; Karman et al. 2019; Koll & Cronin 2018; Loeb et al. 2018 |
| Albedo | 14 shortwave bands from RRTMG-SW run on the column's profiles (`src/ExoplanetShortwave.h`): Rayleigh, H2O, CO2, O2/O3 absorption and a liquid cloud deck, weighted by the star's spectrum (Kurucz Sun reshaped by Planck); ground from Earth's measured clear-sky albedo (or `surfaceAlbedo`), Earth's cloud cover × wetness (CERES), no cloud feedback; ice darker under red light. An Earth twin reflects 0.29 of sunlight, 0.17 under TRAPPIST-1. A locked water planet carries a thick day-side deck whose cover grows with the flux (fitted on cloud-permitting runs), its night-side ice stays dark, and its runaway edge moves out (`lockedRunawayFluxEarth`) | Iacono et al. 2008; Loeb et al. 2018; Shields et al. 2013; Yang et al. 2013, 2023 |
| Locked | t_lock = ω a⁶ I Q / (3 G M*² k₂ R⁵), Q = 100, k₂ = 0.3; day-night redistribution f = 2/3 − 5/12 X/(2+X), X = τ^⅓ (p/1 bar)^⅔ (T_eq/600 K)^−4/3: day side as a distant observer sees it (4f)^¼ of the mean, substellar ~10 % more. The share ε = X/(2+X) of the evenly spread heat reaches the night: night ε^¼ of the mean. `areaMeanK` averages the temperature of the same field, ε/4 + (1−ε) cos z of the starlight at zenith angle z, over the sphere, to compare with 3D models | Gladman et al. 1996; Koll 2022; Cowan & Agol 2011 |
| Methane | biogenic CH4 = productivity × 1000/(1 + 554 O2/O2⊕) ppm (Earth 1.8, anoxic ~10³), at most 0.1 × CO2 (haze), solved with the climate by bisection | Kharecha et al. 2005; Arney et al. 2016 |
| Oxygen | productivity = photons × warmth × water × thawed area; O2 rises as a steep logistic of age/τ_ox, Earth on its plateau | Lehmer et al. 2018; Covone et al. 2021 (photon limits) |
| Life timing | life from 0.7 Gyr, oxygenic photosynthesis from 1.5 Gyr (Earth's record) | Dodd et al. 2017; Planavsky et al. 2014 |
| Land | land plants need ozone (O2 ≥ 0.2 %) unless the star's UV-B (Planck 280–315 nm × flux) is < 10 % of the Sun's | Segura et al. 2003; Rugheimer et al. 2015 |
| Animals | O2 ≥ 2.1 kPa (≈10 % of today) | Catling et al. 2005 |
| Biochemistry | water life −15..122 °C; pace exp(0.65 eV/k (1/T⊕ − 1/T)); ammonia-water to 176 K, methane-ethane 91–184 K (speculative); pigments at the photon peak 3670 µm K / T (≤ 1100 nm) | Mykytczuk et al. 2013; Takai et al. 2008; Gillooly et al. 2001; NRC 2007; Bains 2004; Stevenson et al. 2015; Sandström & Rahm 2020; Kiang et al. 2007 |
| Shielding | surface dose ∝ XUV_now^¼ / (column + 0.05) | |
| Dynamo | field ∝ √M × min(1, (24 h / day)^0.2) | rough |

### Solvents and habitats (`src/ExoplanetSolvent.h`)

| Step | Model | Source |
|---|---|---|
| Phases | melting point fixed; boiling point by Clausius–Clapeyron through the normal boiling point (CO2: its triple point), capped at the critical point; supercritical above T_c and p_c up to 1.2 T_c (denser than a gas), a gas beyond; CO2 and N2 at their partial pressures | NIST Chemistry WebBook |
| Presence | water: seas or ice that did not boil off; ammonia: only in ice (UV destroys it in air within decades); sulfuric acid: clouds over a dry hot CO2 air; methane/ethane: only if the carbon stayed reduced (flagged: this model outgasses CO2); nitrogen: the air | Kuhn & Atreya 1979; McKay & Smith 2005 |
| Rank | liquid range (/100 K) × polarity (dielectric ≥ 15: 1, else 0.35) × temperature for chemistry × 0.6 if no known life uses it × 0.7 if its presence is assumed: a heuristic of the criteria in the literature, not a probability | Bains 2004; NRC 2007; Schulze-Makuch & Irwin 2008; Budisa & Schulze-Makuch 2014 |
| Ice shell | conduction, d = 2.5 W/m/K (273 K − T_s) / q, q = 87 mW/m² × M/R² × (t/4.57 Gyr)^−0.5 plus the tidal heat below (Mars ~5 km) | Davies & Davies 2010; Petrenko & Whitworth 1999 |
| Tidal heat | a locked rocky planet on an eccentric orbit (`src/ExoplanetTide.h`): E = (21/2)(−Im k₂) R⁵ ω⁵ e² / G, Maxwell mantle (rock rheology with melt weakening, B = 25, core left out) at the stable temperature where tidal heat meets parametrised convection; no stable state → none. Gives `tidalHeatMilliW` and `mantleK`, added to `heatFluxMilliW`, not to the surface climate | Barr, Dobos & Kiss 2018; Lainey et al. 2009 |
| Flares | where the star's flare frequency is measured (catalogue: Proxima Centauri, Howard et al. 2018, log ν = 30.6 − 0.98 log E; TRAPPIST-1, Glazer et al. 2020, 18.1 − 0.61 log E; ν per day of flares ≥ E erg, bolometric): `flareSuperPerYear` (≥ 10³³ erg; 6.6 and 3.4, theirs 5.2 and 4.2), `flareDoseProxima` (flare energy 10^30.5–10^34 erg per day over a², against Proxima b) and `flareOzoneLossPermille` = 1 − 0.1^dose, Howard et al.'s 90 % of an Earth-like ozone column in 5 years when flares carry proton events (Tilley et al. 2019's photochemistry; 40 % with their weaker proton scaling, given in the note). Reported, not applied to the verdict. Known tension: TRAPPIST-1 e comes out at 0.68 of Proxima b's dose (79 %), while Glazer et al. judge its rate of flares ≥ 10³⁴ erg an order below Tilley's threshold; their threshold counts only the largest flares, this dose all of them. The two published criteria disagree for Proxima too | Howard et al. 2018; Glazer et al. 2020; Tilley et al. 2019 |
| Keeping hydrogen | a posed `hydrogenPpm` escapes at the lower of the diffusion limit, 2.5×10¹³ f/(1+f) cm⁻² s⁻¹ on Earth scaled by gravity, the air's molecular mass and (T_skin/250 K)^−¼ (early Mars in CO2: 1.6×10¹³ f, as Ramirez et al. 2014), and energy-limited escape on today's XUV (ε = 0.15). `hydrogenEscape`, `hydrogenSupplyEarth` (the resupply that holds the share, in Earth's volcanic ~10¹⁰ cm⁻² s⁻¹) and `hydrogenLifetimeMyr` (without resupply). The climate still uses the posed share | Hunten 1973; Ramirez et al. 2014; Watson et al. 1981 |
| Tides in the ice | the same orbit flexes a floating ice shell (`tide::shell`): Maxwell ice (3.5 GPa, 10¹⁴ Pa s at 260 K, 60 kJ/mol) under the S21 temperature profile, thin-membrane k₂ = ξ/(1 − ξ + Λ) over the ocean, power 10.5 (nR)⁵ e² (−Im k₂)/G; the shell is the thinnest where conduction carries basal plus its own heat. Gives `shellTidalMilliW` and a thinner `iceShellKm`. Europa and Enceladus fall inside the S21 ice-dissipation ranges at 19-29 and 14-26 km, Europa's own shell 23 km; on Earth-sized planets it is small. Convecting shells not modelled | Beuthe 2015; [S21](shell.md) |
| Clouds | dry adiabat T = T_s (p/p_s)^(R/c_p), R/c_p 0.19 (CO2) … 0.286 (N2): the 300 K level (Venus ~0.9 bar, measured ~0.5–1 bar at 50–55 km); over a dry planet the droplets are concentrated H2SO4 with water activity ~0.004, below life's 0.585 | Hallsworth et al. 2021; Stevenson et al. 2017; Seager et al. 2021, 2023 |
| Hycean | under an envelope with T_eq < 500 K, an ocean under hydrogen is listed as a hypothesis, with the papers that explain the same spectra without one | Madhusudhan et al. 2021; Shorttle et al. 2024; Wogan et al. 2024 |
| Hydrogen air chemistry | envelope or `hycean`: metals 9.7 (M/M_jup)^−0.45 times solar; grey Milne-Eddington profile on the H2 adiabat with the planet's interior heat; CO–CH4 and N2–NH3 quenched where the chemistry (Zahnle & Marley 2014) is slower than mixing (K_zz = 1e8 cm²/s, assumed); CH4, CO, CO2, H2O, NH3 in JANAF equilibrium there; water above its coldest saturated level; under a hycean layer the surface equilibrium and Henry's law into a liquid ocean down to ice VI/VII. Reported as `spectrum*Ppm`, with `envelopeMetallicity`, `quenchCarbonK`, `quenchNitrogenK`, `coldTrapK`, `liquidOceanKm`. Not yet: a non-grey stratosphere, ammonium and carbonate in the ocean ([validation.md](validation.md#k2-18-b-against-jwst)) | Thorngren et al. 2016; Asplund et al. 2009; Zahnle & Marley 2014; Chase 1998 (JANAF); Guillot 2010; Sander 2015; Wagner et al. 2011 |

What it gives for the catalogue: Earth and the temperate planets have water
at the surface (Proxima b and Kepler-186 f only in their warmest belt); Mars
has water under ~5 km of ice; Venus has a 27 °C layer at ~0.9 bar but of
sulfuric acid; K2-18 b has no surface and only a hypothetical hycean ocean;
a dry Titan has lakes of methane and ethane (speculative).

**Young star check** (`tests/Exoplanet.cpp`, both numeric modes). The age at
which the TRAPPIST-1 planets leave the runaway on the BHAC15 track (0.0898 M_sun),
for Bourrier et al.'s two inner edges (1.5 and 0.84 S_earth) and the fluxes of
Luger et al. 2017, Myr, theirs in brackets: d 422 (461); e 195 (211), 449 (494);
f 96 (107), 203 (218); g 57 (65), 123 (135); h 32 (33), 68 (67); within 12 %.
Proxima b on this model's own edge: 182 Myr against Barnes et al.'s 169 ± 13
(they scale Yonsei-Yale tracks), and the escape could remove 26.7 Earth oceans,
about 1.5 per 10 Myr early on, in line with their "1 ocean in ≲ 10 Myr".

What it does to the catalogue with `youngWaterLoss: true` (default replies are
unchanged): Proxima b, TOI-700 d and TRAPPIST-1 e dry out (verdict none);
TRAPPIST-1 f and g too; Kepler-442 b keeps a quarter of an ocean; the water
world LHS 1140 b keeps an ocean measured from its radius. The capacity is an upper
estimate (no diffusion limit, efficiency 0.15); Bourrier et al., with today's
X-ray ratio and lower efficiencies, find under 3 oceans for TRAPPIST-1 e–h,
where this gives 16–78. That spread is why the term is not on by default: the
`levers` of a reply name `youngWaterLoss` where it changes the verdict.

**Tidal heat check** (`tests/Exoplanet.cpp`, both numeric modes). Barr et al.'s
Io benchmark: 1673 K and 0.372 W/m² against their 1671 K and 0.38 W/m². Their
TRAPPIST-1 table with the same inputs (Wang et al. 2017 masses, radii, periods,
eccentricities), W/m², theirs in brackets: b 3.07 (2.68), c 1.30 (1.32),
d 0.16 (0.16), e 0.20 (0.18), f 0.17 (0.14), g none (none); all within 18 %.
The core is left out of the rheology averages: with it averaged in by volume,
as their text says, Io has no stable state below the melt breakdown, so this
is the reading that reproduces their numbers. The flux is a floor: like
theirs, the model puts Io well below its observed ~2 W/m² (a soft
asthenosphere is missed), and ice layers are not modelled. The catalogue gives
TRAPPIST-1 no eccentricity (Agol et al. 2021 fit the masses with circular
orbits), so its planets get tidal heat only when `eccentricity` is passed:
TRAPPIST-1 e with e = 0.007 gets 210 mW/m² on top of 55 radiogenic. The only
locked catalogue planet with an eccentricity, TOI-700 d (e = 0.042, 37 d), has
no stable state and gets a note instead, so no catalogue number and no paper A
or B data change.

## One planet, one answer

The parts of a reply are separate models, so they can disagree. A check of all
15 catalogue planets with every key on (December 2026) found eight such places;
`agreement()` in `tests/Exoplanet.cpp` now holds each of them. Three more came
from the Studio window: the limits for animals, held by `tests/ExoplanetOdds.cpp`, and two
temperatures that were the ends of a search, not balances.

| Where | What disagreed | Now |
|---|---|---|
| Teegarden's Star b | weathering took the air to 481 Pa, where no liquid water is left to weather anything | the air stops at the triple point, 611 Pa, as Mars's does (Kahn 1985) |
| Night sides (TOI-700 d, TRAPPIST-1 e) | 0 K although a third of the even heat reached them: 2 − 4f takes the observer's f for the hemisphere's | ε^¼ of the mean (Cowan & Agol 2011): −60 °C and −160 °C |
| Ocean planets frozen on average | "plants" with no plant that can grow: water plants were tried at the mean temperature | tried in the belt where the sea is open |
| TRAPPIST-1 d-g | two mass-radius rules, two amounts of water in one reply | one set of curves; water is assumed only where the density needs it. e, f and g fit a dry rock with less iron, so f and g are no longer water worlds by default (`waterOceans` poses one) |
| TRAPPIST-1 e | nothing can live there now, yet life "by now" 0.74-0.97 | the window closes when the last water is gone |
| Venus, Mars | Venus kept 0.56 oceans; Mars lost its air only at 6.75 Gyr | Venus: the vapour measured, else the escape of its steam; Mars: a thin air measured today pins the planet's distance from the shoreline at every age |
| `atmosphere: retained` | silently ignored where the pressure is given | a note says so |
| Trace oxygen (Proxima b) | 2×10⁻⁹ from the climate, 6×10⁻⁴ from the photochemistry | both, named: `oxygenPermille` is that of photosynthesis, `oxygenChemistryPermille` (with `lifeless`) adds what starlight splits from CO2. Neither reaches an ozone layer |
| Large animals (Kepler-442 b) | the stage asked for oxygen alone, the odds also for CO2 and heat animals stand: 27 and 17 % of the same samples | one set of limits: O2 at least 2.1 kPa (Catling et al. 2005), CO2 at most 5 kPa (Schwieterman et al. 2019), 50 °C (Clarke 2014). Oxygen does not help an animal that CO2 kills. The clocks of `biosphere` count only the years that meet the last two |
| Far frozen planets (Kepler-442 b at 0.82 AU, some samples of Kepler-186 f) | 40 K, below what sunlight alone gives: 8 bar of CO2 stayed in an air colder than its frost point | CO2 above saturation freezes onto the ground (Turbet et al. 2017): 207 K. The poles and the night side would trap more; that is not modelled. Where CO2 falls under half of the air the column stops condensing it aloft, so such temperatures are good to some 10 K |
| Thin wet airs (Earth with 1/30 of its air) | 147 °C: clouds faded away with the air above them, and a search with no balance gave its upper end | clouds are water, so they keep their share of reflection below 0.3 of Earth's air (0.40 at 0.25 bar against 0.44 at 1 bar in 3D, Zhang & Yang 2020): 2 °C. No balance at all now means a runaway |

## In the live scene

`examples/scene/run.sh '{"planet":"toi-700d"}'` (or `GENESIS_SCENE_PLANET=id`)
starts the scene on a real planet; `P` steps through the catalogue. The scene
prints the planet's verdict and habitats, and draws its terrain, sea, light
and air, its plants (only water plants until it has ozone, unless the star
is weak in UV-B) and, where it has animals, its evolved animals. A planet
without animals has no herd. The living world (`genesis_wild`) runs on every
catalogue planet too (`GENESIS_SCENE_PLANET=mars`, or
`GENESIS_SCENE_EXOPLANET=<exoplanet request or file>`): its ground, seas,
life, the player's suit, fire and sky follow the planet ([surface.md](surface.md)):
Mars is rust over polar ice under a dusty sky, Venus dark basalt under an
orange overcast glow (no longer a black sky), Proxima b and TOI-700 d grow
plants but have no animals. A planet with no surface (K2-18 b) still gets
a notional ground: the scene cannot draw an envelope.

![The 15 catalogue planets in the live scene](images/exoplanet-scene.jpg)

Checks in `tests/Exoplanet.cpp`: Earth derived (within 5 K of 15 °C with nothing
tuned to it, 1 atm, 21 % O2, 1.8 ppm CH4, its plans), 2×CO2 warms Earth 1.5–4.5 K,
Mars derived (~670 Pa, cold), Venus derived (hot, tens of bar; ~550 K, too cool,
see [validation.md](validation.md)),
K2-18 b has an envelope, LHS 1140 b is a water world, a locked planet's night
side is colder than its mean, an anoxic biosphere keeps >100 ppm CH4, Mars has
water under the ice, a Titan-like world adds speculative methane lakes,
temperature falls smoothly from 0.99 to 1.29 AU, gravity rises with mass.
Earth through time: no life at 0.5 Gyr, sea algae only at 2 Gyr (no ozone),
animals today, oceans boiled away by 7 Gyr (~1.2 Gyr from now); a red dwarf
barely brightens; Kepler-452 b's star is a giant at 12 Gyr. Phase 2: water
ranks first on Earth, every derived number has a formula and observed ones a
catalogue link, Mars has water under 1–20 km of ice, Venus a sulfuric-acid
cloud layer at 0.2–3 bar and no surface habitat, K2-18 b a speculative hycean
ocean with three sources, a dry Titan methane or ethane lakes, TRAPPIST-1 e's
levers include more water and a kept air, every catalogue planet goes through
`world`, and `plantplan`/`bodyplan` take `planet` and `exoplanet`.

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
| `k2-18b` | K2-18 b | Benneke et al. 2019; Cloutier et al. 2019; age Guinan & Engle 2019; e Sarkis et al. 2018; X-ray Rukdee et al. 2026 |

Exoplanet values are NASA Exoplanet Archive parameter sets
(https://exoplanetarchive.ipac.caltech.edu), each with the one-sigma errors
of the same set (log L errors turned into L; TRAPPIST-1 e's semi-major axis
error, listed as 0.00250 AU, is taken as the 0.00025 AU it must be). Kepler-186 f's
orbit and radius errors are Quintana et al. 2014's; Proxima's age error
(0.5 Gyr) Thévenin et al. 2002's; Teegarden's Star errors Dreizler et al. 2024's
around the 2904 K of Schweitzer et al. 2019. Lower limits (LHS 1140 age, TOI-700
age) are not sampled; Solar System values carry no error. Any other planet: copy its
archive values into a request.

## Several stars and moons

`companions` adds stars. The first star stays in the usual keys, and each of
the others is an object:

```json
{"starMassSun":0.6897,"starRadiusSun":0.6489,"starTemperatureK":4450,
 "semiMajorAU":0.7048,"massEarth":105.8,"radiusEarth":8.45,
 "companions":[{"starMassSun":0.2026,"starRadiusSun":0.2262,"starTemperatureK":3311,
                "semiMajorAU":0.224,"eccentricity":0.159}]}
```

It needs an orbit (`semiMajorAU` or `periodDays`, measured against everything
inside it) and a mass, a luminosity or a temperature with a radius. What is
missing follows from the main sequence. A star closer in than the planet is
circled together with the first one. A star further out circles the planet's own.

`host` makes the body a moon. `massEarth`, `radiusEarth` and the air are then
the moon's; `semiMajorAU`, `periodDays` and `eccentricity` stay the planet's
orbit round the star; `tiltDeg` is the lean of the moon's orbit.

```json
{"starTemperatureK":5772,"starLuminositySun":1,"semiMajorAU":1,"massEarth":1,
 "host":{"massEarth":317.8,"distanceKm":1070000,"eccentricity":0.002}}
```

`host` needs `massEarth` and `distanceKm` or `periodDays`. It also takes
`radiusEarth`, `eccentricity` (of the moon's orbit), `bondAlbedo`,
`internalWm2` (the planet's own heat) and `retrograde`.

New in the reply: `stars` (each star's light on the planet), `zone.always`
(is the planet in the zone at its faintest and brightest moments too) and
`verdict.orbitStable: false` when no such orbit lasts; then `stage` is `none`.
Without the two keys the reply is what it was.

| Step | Model | Source |
|---|---|---|
| Lasting orbits | critical orbit round one star or both, for orbits in one plane (`orbitLimitAU`, `orbitRoom`); unstable when more than 10 % past it | Holman & Wiegert 1999 |
| Light | orbit means for every star, extremes over all phases (`fluxFaintestEarth`, `fluxBrightestEarth`) | Eggl et al. 2012 |
| Zone edges | each star weighted by its own edge, 1/S = Σ share_i / S_i | Haghighipour & Kaltenegger 2013 |
| Colour | the single temperature with the same share of red (`lightTemperatureK`) goes into the albedo | |
| X-rays | every star on its own history; a pair closer than 10 days is held by tides, spins fast for good and never calms down | Lurie et al. 2017; Wright et al. 2011 |
| Eccentricity | when not given, what the other star forces on a circle | Heppenheimer 1978; Moriwaki & Nakagawa 2004 |
| Lasting moons | 0.49 of the Hill radius, 0.93 backwards; outside the Roche limit; longest life under tides (`moonLifeGyr`, good to a factor of ten) | Domingos et al. 2006; Barnes & O'Brien 2002 |
| Moon's light | less the planet's shadow (`eclipsePermille`), plus its reflected light (`hostLightEarth`) | Heller & Barnes 2013 |
| Moon's heat | the planet's infrared and own glow, larger when young (`hostHeatWm2`), and tides (`tidalHeatMilliW`); both enter the climate and the runaway edge (`heatAsFluxEarth`) | Heller & Barnes 2013, 2015; Barr et al. 2018 |
| Moon's day | one face to the planet, so its day is about its month | |

Checked by the test `exoplanet_system`:

* eight known planets of two stars all fall on lasting orbits; the published
  margins of Kepler-16 b (period 14 % over the critical one) and Kepler-38
  (critical period 81 days) come out;
* the light of Kepler-16 agrees with the own three-body trajectory of
  [multiple.md](multiple.md) within 1 %;
* Kepler-1647 b stays in the conservative zone all the way round, as published,
  and Kepler-47 c gets 0.9 of Earth's sunlight that swings by 9 %;
* the large moons of the Solar System stay where they are; Io is in Jupiter's
  shadow 5.4 % of the time.

Not modelled: tilted orbits of stars (they can swing a planet's eccentricity),
resonances, eclipses between the stars, the planet's radiation belts and
magnetic field round a moon, tides of a leaning moon. Tidal heat is a floor: Io
comes out about five times weaker than measured. A strongly different second
star changes the ultraviolet chemistry, so `lifeless` and `spectrum` decline
when the other stars give over 5 % of the light, and `spectrum` declines moons.

## Limits

This is a one-column climate (one global mean plus a warmest belt and, for
locked planets, a night side), not a 3D climate model. Unknown quantities
(atmosphere, water, tilt, albedo, age) dominate the answer for real
exoplanets; the reply flags every assumption, and `atmosphere: "retained"`
shows the optimistic case. The water lost in the pre-main-sequence bright phase
is computed but taken out of the oceans only with `youngWaterLoss` (below), and
without the diffusion limit that sets in as oxygen builds up. Not modelled:
flares beyond the mean XUV,
hydrogen made by the planet itself (a measured or posed `hydrogenPpm` warms
through its N2, CO2 and H2 pairs; without one early Mars stays frozen), a non-grey stratosphere and ocean pH for hydrogen airs ([validation.md](validation.md#k2-18-b-against-jwst)), cloud feedbacks (clouds are Earth's at every temperature and star),
shortwave absorption by the air (vapour and CO2 take a red star's near
infrared), Venus's acid-cloud opacity on planets where it is not measured, SO2 opacity, N2–CH4 pairs and the haze
anti-greenhouse (Titan), the change of star temperature with age, CO2
starvation of plants as the Sun brightens, tidal heating inside an ice shell
(the rock mantle's tidal heat is modelled), tides of a planet that is not locked,
the sulfur chemistry itself (the acid clouds are inferred from a Venus-like
state), and any life chemistry beyond water and carbon: the other solvents
are ranked and their habitats listed, but no life is built for them.
