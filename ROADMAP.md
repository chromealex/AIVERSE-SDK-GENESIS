# GENESIS SDK roadmap

Goal: a game SDK for AIVERSE where you set planet parameters and the world grows
its own creatures. Current state is in [STATUS.md](STATUS.md). The previous
57-step plan, including the Virtual Earth and Molecular tracks, moved to the
research repository with the rest of the science.

Every task must point at an item below. New stages start only after stage 3.

## Stage 0 · Order (≈1 week)

- [x] Freeze Virtual Earth, Molecular and Core 2.0 agents; pin branch SHAs ([inventory](docs/branch-inventory.md)).
- [x] Move science out of the SDK: `research/`, Earth/ocean/chemistry docs, examples, data.
- [x] Remove `earth*`, `chemistry`, `geochemistry`, `elements`, `intelligence`, `planetHistory`, `coevolution` and diagnostic methods from the plugin.
- [x] Replace the 81 KB handoff with [STATUS.md](STATUS.md); rewrite this roadmap; simplify README in all nine languages.
- [~] Back up and prune branches. GitHub, Dec 15: 152 branches; 60 whose work is in `main` (merged PRs and ancestors) are listed for deletion, 90 kept (one open PR, the integration branch, an unmerged engine-pin attempt, 88 Codex branches of the frozen science and Morphospace tracks that were never merged). See the [inventory](docs/branch-inventory.md).
- [x] Choose a code licence: Apache-2.0 (Dec 14); since Dec 22 for the SDK only, the site and its scene are noncommercial ([LICENSE](LICENSE)).
- [x] Update the engine pin (`5c337ff1` from 5.1.0, Dec 18) and run `consumer_check.py`.
- [x] Close Core 2.0 minimally: one reproducible ECS population run through the plugin in both numeric modes, under CTest (`ecosystem`).

**Exit:** a fresh clone builds from README, CTest is green in modes 0 and 1, no science results in the repository.

## Stage 1 · Vertical slice (3–4 weeks)

One `genesis.world` call with a seed and planet parameters returns an ecosystem and
a creature set. Each creature is a rigged, skinned GLB with a walk cycle (sway for
plants). A demo scene shows creatures that walk, eat and reproduce in real time on
macOS and one more platform. World generation ≤ 2 s for 10 creatures on an
M-series Mac; ecosystem tick ≤ 1 ms per frame.

Integration results and follow-up (Dec 16, 2026)

- [x] Stage 3, items 4 and 7. Restore the [stride of wide-legged grazers](docs/gait.md#speed-from-gravity-and-size) in the hot and 3 g chapters. Check each leg, body travel and playback cadence across the six original plans.

- [x] 3, 4. Audit [both decoded serpent exports](docs/morph-runtime.md#axial-sections-and-joins) at every station and midpoint, including joins, topology and material assignment.
- [x] 3, 4. Fit [both serpent exports](docs/morph-runtime.md#axial-animal-budget) within 80,000 triangles while retaining all part labels and smoothness.
- [~] 3, 4. [Both quadrupeds pass the original Q1 geometry checks](docs/morph-runtime.md#bounded-joint-and-crease-correction-macos-arm64-16-dec-2026). Resolve remaining animal seams and triangle budgets.
- [x] 3, 5. [Reduced peak memory in the C++ plant mesher](docs/plant-memory.md) with comparable builds and geometry checks. Full Q1 plant coverage remains open.
- [x] 3, 5. [Separate overlapping grass stems](docs/plant-memory.md#grass-root-clearance) and measure both reference seeds with the original geometry gates.
- [x] 2c, 7, 9. [Render distinct body models](docs/living.md#местные-формы-животных) for the same animal niche across biomes.
- [x] 9. [Three kinds of animals that roll](docs/alien-systems.md#те-кто-катится) on invented planets: a beast that closes to a wheel, a ball in the wind, a rider on two nuts.
- [~] Stage 2. [Live Studio MCP](docs/studio.md#три-вида-в-открытом-проекте-studio) verified. Check the manual designer workflow and [Unreal Editor import](docs/export.md#проверка-трёх-ролей).
- [x] Stage 3. [One lineage on six planets](docs/evolution.md#один-предок-шесть-миров) with recorded inputs, a 63-second film and a parity check.

Current checks (Dec 16, 2026)

- [~] 3, 4. Measured 28 of 28 C++ exports across two runs. Resolve remaining Q1 normal and angle failures. See [measurements](docs/morph-runtime.md#measured-coverage-on-macos-arm64-16-dec-2026).
- [x] 2c, 9. Populate neighbouring regions with existing species by biome and verify region boundaries and population totals.

Delivered scope (Dec 16, 2026)

- [x] 4, 7, 9. Maintain foot support through turning walk-to-trot links and uneven ground.
- [x] 4, 7, 9. Stabilize outside foot contact on walking turns and mirrored S-curves.
- [x] 8. Run both numeric modes in one CI job per push to `main`. Keep cross-platform checks manual.
- [x] 4, 7, 9. Extend outside steps and bank close-up quadrupeds into turns under local gravity.
- [x] 4, 7, 9. Shorten inside steps on turns and compare both sides on mirrored routes.
- [x] 4, 7, 9. Check skinned soles through turns, trot, gallop and gait transitions in genesis_wild.
- [x] 4, 7, 9. Plant close-up quadruped feet on uneven terrain and measure stance slip in genesis_wild.
- 4, 7, 9. Play native-gait world exports in the wild scene and track the same animal through moving LOD changes.

- [x] 2e. Refresh paper B and test the sensitivity of its catalogue predictions to paper A's climate and retention uncertainties ([paper B sensitivity](paper/B/figures.md#catalogue-sensitivity)).
- [x] 2c, 9. Use the local food web and seasonal growth when herds move between depleted and productive ground ([living ecology](docs/living-ecology.md#переходы-между-кормовыми-участками)).
- 3, 4, 6. Distinguish the offline predator from the grazer by silhouette and walking speed and check the animated assets at three mesh resolutions.

1. **`world` API.** Seed, planet, species counts in; species with traits, food-web role, count and parent out. Versioned schema in [docs/world.md](docs/world.md). Old methods stay as thin wrappers for one release.
2. **Ecosystem runtime.** Individuals in ECS (traits sampled from the species, energy, age, position); feeding, movement, `Physiology` costs, reproduction with mutation, death. Population cap and a fixed tick separate from the frame.
2a. **Body plans from the planet.** [x] Cost model in [docs/bodyplan.md](docs/bodyplan.md): every planet parameter sets the plan of five niches; Earth's numbers give deer, wolf, bird, insect and fish plans. `bodyplan` method, `world` schema 28, planned `ecosystem` populations. Species evolve from one sea-dwelling founder by mutation and selection on the same costs ([docs/evolution.md](docs/evolution.md)): lines, niche shifts, extinction, ancestry; Earth converges on the same five plans. The demo scene bakes and draws the plans through the C++ mesher; flyers through the lofted mesher (src/MorphLoft.h: chained axes, feathers as vanes, flight clips). Planet drivers extended (Dec 15): air molar mass, wind from flux/density/day/lock, winter swing (fat, dormancy), water depth, `burrowing` and `flippered` forms. Food-web coupling between two populations in C++ ([hunters and prey](docs/ecosystem.md#хищники-и-жертвы-srcfoodwebh), `src/FoodWeb.h`): hunters fed only by what they catch, a refuge keeps the prey. The `ecosystem` method takes `"hunters"`: a planned population is hunted by its planet's predator niche. Other niches are hunted where the planet's predators can take them and share a biome (Earth: flyers yes, crawlers too small, swimmers at sea). Each niche's waking upkeep follows its body's field metabolism per gram against the grazer's ([docs/ecosystem.md](docs/ecosystem.md#обмен-веществ-ниши)). Checked against Earth data the costs were not set from ([docs/body-validation.md](docs/body-validation.md), `src/BodyValidation.h`): 6 of 20 rows agreed on the first run, 11 after repairs (cold blood and mass, food as its square root, leg width, trunks that fit their mass). Still to do: the 9 known misses (cold climates, large cold-blooded grazers, sprint speeds kept for the balance of the games); `world` driving several linked populations.
2b. **Plants from the planet.** [x] Cost model in [docs/plantplan.md](docs/plantplan.md): four vegetation layers (canopy, shrub, ground, aquatic) whose growth forms, sizes and leaf colours follow gravity, wind, aridity, frost, light, spectrum and radiation; Earth's numbers give broadleaf trees, bushes, grass and kelp. `plantplan` method, `world` schema 29, drawn in the demo scene from primitives. Still to do: GLB bake from the plan vector (needs item 5). Leaf pigments come from the light at the leaf (star spectrum, ozone, water vapour, water above fronds, photosynthesis edge; Kiang et al. 2007), with autumn colours and camouflage following them ([docs/pigments.md](docs/pigments.md)).
2h. **Plants nobody drew.** [~] Shoots grow from genes and are chosen by light, weight, wind, water, soil and eaters ([docs/verdure.md](docs/verdure.md), `src/Sprout.h`, `Verdure.h`, `Fodder.h`): stem, orders of boughs, leaf, root, height, seed and leaf fall result. Growth is near the Earth's, forests close by themselves, with about half the Earth's wood. Still to do: eaters from the beasts of the planet, meshes and the look beside today's plants before they are replaced, pigments, soil from rock, speed in a browser.
2c. **Biomes and food webs.** [x] Climate cells from tilt, orbit, rotation, air, ocean and relief give each planet its biomes ([docs/biomes.md](docs/biomes.md)): vegetation-named kinds, their own plant and animal plans, food webs with densities, seasonal migrations, shore hunting, day/night activity; `biomes` method; the length of the day, the axial tilt, day against night and droughts come out of the planet's history ([docs/turning.md](docs/turning.md)); the demo scene's sun follows its biome's day and year. The demo scene lays the atlas on its terrain (`src/Landscape.h`, [docs/landscape.md](docs/landscape.md)): latitude, exaggerated relief and the rain shadow give a mosaic with ecotones; ground colour and snow follow the month; plants per biome; the herd sleeps and the hunters keep their own hours; the herd and the flock migrate to their lean-season biome on the map or off its edge and come back. Each biome evolves its own lines ([docs/history.md](docs/history.md)): `history` method, long runs with extinctions and niche takeovers, droughts, eruptions and glaciations that restart evolution, the planet's tree of life; `biomes` with `evolve` draws its animals from it. `ecosystem` populations per biome ([docs/ecosystem.md](docs/ecosystem.md#популяция-в-одном-биоме), `"biome"`): the biome's months set the light, its production the peak and the capacity. `"migrate"` spends the lean months in the atlas's destination biome. The road costs its travel days without food. `genesis_wild` lays the same atlas map for settlement and forage ([living ecology](docs/living-ecology.md)). `genesis_wild` [draws the bodies of the lines that evolved in each biome](docs/living.md#местные-формы-животных). Still to do: evolved lines per biome in the small `genesis_scene`, whose map holds one herd.
2d. **Ties, depths and small life.** [x] Pollinators, mutualisms and parasites of every biome ([docs/symbiosis.md](docs/symbiosis.md)), `symbiosis` method; the sea by depth with plankton, reefs and vents ([docs/depths.md](docs/depths.md)), `depths` method; background swarms with a stateless particle sampler ([docs/microfauna.md](docs/microfauna.md)), `microfauna` method. Parasites and pollinators act inside `ecosystem` populations (`"ties": true`, [ecosystem](docs/ecosystem.md#паразиты-и-опылители)). Both scenes draw the swarms ([docs/microfauna.md](docs/microfauna.md#на-карте)) and `genesis_wild` the sea zones with their swimmers, reefs and vents ([docs/depths.md](docs/depths.md#зоны-на-карте), `src/Backdrop.h`). Still to do: a moving sun in `genesis_wild`, so that its dusk and night swarms show.
2e. **Real planets.** [~] One planet from data to the living scene ([docs/showcase.md](docs/showcase.md), TOI-715 b). Signs of water ([docs/water.md](docs/water.md), key `water`). `exoplanet` method ([docs/exoplanet.md](docs/exoplanet.md)): catalogue values of a real planet (star temperature and luminosity, orbit, mass or radius) give flux, habitable-zone position, kept atmosphere, water, CO2 thermostat, climate, oxygen from photosynthesis under that star, tidal locking and shielding, each marked observed/derived/assumed; the stage of life and the plant, animal and biome plans follow; Earth's astronomy alone gives Earth's air and animals. Phase 2 (done): radiative-convective climate column, locked-planet heat transport, biogenic methane, solvent biochemistry, `why` with sources, the planet at any age (`atAgeGyr`, `timeline`). Phase 3 (done): solvents and habitats (`src/ExoplanetSolvent.h`: eight liquids ranked by phase, presence and polarity; water under ice with its depth, temperate cloud layers, hycean oceans), a formula and DOI behind every number (`src/ExoplanetSources.h`), `levers` (what would change the verdict), `planet`/`exoplanet` keys in every method, `world` built from plans for planets outside its simulation, the catalogue in the live scene (`P`). Validation (paper A, [docs/validation.md](docs/validation.md)): column from HITRAN lines and MT_CKD against line by line, Earth untuned, Mars, THAI, JWST rocky planets as SDK tests; known misses THAI Ben2 temperature (a dry 1 bar CO2 air: needs a solved radiative stratosphere), Hab1 albedo (GCMs vs cloud-permitting runs), the cosmic shoreline fitted on 15 JWST rocky planets (13 bare, the lava worlds 55 Cnc e and TOI-561 b, whose magma ocean shelters their air) and the Solar System, 19 of 20 right when held out (`genesis_shoreline`); today's XUV from the measured X-ray of 12 host stars. Shortwave in 14 RRTMG-SW bands under the star's spectrum (THAI dry albedos agree). Day-side cloud deck of locked planets fitted on cloud-permitting runs (Yang et al. 2023), locked runaway edge from the deck and the dry night side as a radiator fin (Yang & Abbot 2014): 1.59 vs CAM3 1.63 S_earth. Habitable-zone edges as published by Kopparapu et al. 2014 (no ×1.1), checked against the column: runaway within 7 % at 2600-5780 K, maximum greenhouse within 5 % around the Sun (CO2 self broadening with Perrin & Hartmann far wings, CO2 condensing aloft, frozen planets with plate tectonics building up volcanic CO2), the twin's freezing edge under a 3400 K star now agrees (BT-Settl light, ExoRT CO2 near infrared in the shortwave), the 8 bar column edge 13 % inside (known). Titan from N2-N2/H2/CH4 pairs, cold-trapped methane and its haze's anti-greenhouse (94.9 vs 93.7 K). Probabilistic biosphere timelines (`"biosphere": true`, `src/ExoplanetBiosphere.h`, paper B): life, oxygenic photosynthesis, Great Oxidation, complex cells, animals and intelligence as waits and delays on the planet's own clocks, rates learnt from Earth's record gated and with observer selection. The lifeless twin (`"lifeless": true`, `src/ExoplanetLifeless.h`, [docs/lifeless.md](docs/lifeless.md)): the same planet through an own photochemistry without life, four abiotic routes to oxygen and which gases separate the two; still to do: sulfur, chlorine and haze, CO of CO2 airs (models differ tenfold). Transit spectra of both (`"spectrum": true`, `src/ExoplanetSpectrum.h`, [docs/spectrum.md](docs/spectrum.md)): HITRAN 2012 bands from 0.6 to 17 um, JWST PRISM noise as measured, transits that tell life from no life, a dated forecast for TRAPPIST-1 e; still to do: haze and SO2, retrieval instead of a known spectrum, the star's own CO bands. Reproducible through the engine: `tools/reproduce/reproduce.sh` (pinned AIVERSE, CTest, figures of paper A), container, CITATION.cff ([docs/reproduce.md](docs/reproduce.md)). Uncertainty from the catalogue errors (`"uncertainty": true`, `src/ExoplanetUncertainty.h`): published one-sigma errors of 12 exoplanets sampled through the whole model (Latin hypercube, split normals, isotropic inclination for m sin i), a spread for every number and the share of samples per verdict; `genesis_exoplanet --uncertainty` prints the catalogue table. Limits of Earth's organisms (`"organisms": true`, `src/ExoplanetOrganisms.h`, [docs/organisms.md](docs/organisms.md)): measured limits of six groups, all 19 known places right, Apai et al. 2025's four suitabilities reproduced and their gap to this climate explained; ocean pH from CO2 and calcite (`src/ExoplanetOcean.h`: a range, no estimate over high-pressure ice; textbook waters, today's sea and early Earth agree); still to do: chaotropic salts. Tidal heat of a locked rocky planet on an eccentric orbit (`src/ExoplanetTide.h`, Barr et al. 2018 Maxwell-convection equilibrium; their Io benchmark and TRAPPIST-1 table within 18 %). Water lost in the pre-main-sequence bright phase of the star (BHAC15 tracks, Luger & Barnes 2015 escape; runaway ages within 12 % of Bourrier et al. 2017 and Barnes et al. 2016), reported and applied with `youngWaterLoss`; oxygen drag and the diffusion limit of Luger & Barnes 2015 slow it 3-6 times (Proxima b 7 oceans against Barnes et al.'s up to 5). Tides inside a floating ice shell (`tide::shell`, the S21 membrane model; Europa and Enceladus inside the S21 ranges) thin the shell (`shellTidalMilliW`). A posed hydrogen greenhouse reports how fast its H2 escapes (diffusion or XUV limited) and the volcanic supply that would hold it (`hydrogenSupplyEarth`; early Mars as Ramirez et al. 2014). The hycean hypothesis (`hycean`: a posed thin H2 layer over an ocean, its liquid window scanned) and the gases a spectrum sees above any hydrogen air (`src/ExoplanetEnvelope.h`: mass-metallicity, quenching, JANAF equilibrium, cold trap, Henry's law), checked on K2-18 b against JWST (CH4 and the envelope's CO2 agree; H2O, NH3 and the hycean CO2 missed). Flares of the catalogue's flare stars (Proxima, TRAPPIST-1) as a dose against Proxima b and its ozone loss (Howard et al. 2018), reported only. Several stars and habitable moons (`companions`, `host`, `src/ExoplanetSystem.h`): lasting orbits, mixed light, close pairs' X-rays, eclipses, the planet's light and heat, tides; checked on eight circumbinary planets and the Solar System's moons ([docs/exoplanet.md](docs/exoplanet.md#several-stars-and-moons)); still to do: tilted orbits, eclipses between stars, radiation belts, photochemistry under mixed light. Still to do: a non-grey stratosphere and ocean pH with ammonium for hydrogen airs, the climate column fed by the envelope's own CH4 and CO2, the night-side radiator inside the climate of locked planets, a solved radiative stratosphere (THAI Ben2), flares applied to surface ultraviolet and the verdict, convecting ice shells, whether to apply young water loss by default (decided: kept opt-in, Dec 18 2026), life built for other solvents. The living world (`genesis_wild`) runs on any catalogue planet (`src/Surface.h`: ground, seas, life, suit, fire; overcast glow of thick air; [docs/surface.md](docs/surface.md)); the ground is computed from its minerals (`src/Mineral.h`: crust, weathering by water, iron oxidised by oxygen or by water photolysis, hot hematite rind, space weathering, ice, organics, lava, humus; Kubelka-Munk mixing of measured reflectances into colour and albedo), and the weather has dust storms (local, regional, planet-encircling) and water and CO2 frost. Atlas of a planet's life ([docs/atlas.md](docs/atlas.md)): `atlas` method joins the exoplanet verdict, biomes and per-biome evolution into one tree of species with plans, mesh vectors and reasons for every trait (planet numbers, model formula, sources); every trait has a label (physics, pattern, hypothesis, drawn) and, with `ensemble`, its share of runs with uncertain prices against two null models, probable variants and planet sliders ([docs/evidence.md](docs/evidence.md)); `examples/atlas.py` meshes every form to GLB, renders PNGs and writes an interactive tree page. The atlas rides along with `world` for real planets: the living world, the demo scene and `src/Kit.h` games show the atlas species of their place (`src/AtlasPick.h`). Species ids are stable across model changes (`src/AtlasId.h`, id scheme 2, `resolve` finds saved ids). Odds of life ([docs/validation.md](docs/validation.md#odds-of-life)): `odds` separates how sure the conditions are from the chance of life given them, always a range with the origin of life as an assumption.
3. **C++ mesher.** Port body surfaces from `fauna_mesh.py`/`morphospace/` to C++; match the offline reference within 1 mm on 30 specimens; build meshes at runtime through the engine's procedural geometry path; 2–3 LODs. Game bodies: one smooth filleted skin per animal in 0.05-1 s (`src/MorphBlend.h`, used by `src/Kit.h`), trees with leafy, tinted clumps that read from afar (`src/MorphCrown.h`); game anatomy (thighs, necks from the chest, `src/MorphAnatomy.h`) and two index-only LODs per game GLB (`src/MorphLod.h`).
4. **Skeleton and gait.** [~] C++ skeleton, skin, UV, materials and GLB with gait clips from any Morphospace plan ([docs/morph-runtime.md](docs/morph-runtime.md)); waiting for the Q1 mesher. Skeleton from the body plan, leg count from `Origins`; procedural gait for 2/4/6/8 legs with foot IK and speed from `Movement`; hook into `engine/animation`. Walk and idle first; gait ladder (trot, gallop/bound, amble, run, hop by load g·M^1/3) with slip-free transitions, jump, climb, dig and legged paddling ([docs/gait.md](docs/gait.md)), flight and swim manoeuvres and Fear/Threat/Curious poses with eye scale keys ([docs/morph-runtime.md](docs/morph-runtime.md)) done; the scenes pick gait, transition, emotion and swim/flight clips by each animal's speed, turn, climb and behaviour (`src/Animate.h`, [docs/gait.md](docs/gait.md#choosing-clips-by-behaviour-srcanimateh-c-only)) in `genesis_scene` and `genesis_wild`. The ground triggers jump, climb and dig in the living world (`src/Traverse.h`, [living](docs/living.md#прыжки-подъёмы-и-рытьё)), and feet are planted on slopes for bodies with 2 to 8 legs. Still to do: wing manoeuvres on a real bird mesh, the same moves in `genesis_scene`.
5. **Plants.** [~] Wind, growth and seasons of the plant plans in `src/PlantLife.h` ([docs/plantlife.md](docs/plantlife.md)): sway from the planet's wind load (frequency, lean, gust fronts that travel downwind, leaf flutter) as a per-instance rotation instead of vertex work, years to maturity and self-renewing stands, leaf-out, autumn colour, leaf fall, dry grass, blossom and snow per biome month. The demo scene draws it (wood, foliage and flowers as separate meshes; season as foliage and terrain tint). Terra bridge `src/PlantLifeTerra.h`: the same wind, phenology and grass as TerraWeave's ForestWindState, CanopyPhenology and GrassSpecies. `genesis_wild` lives by it: one Terra forest per plan layer with the weather's wind, blossom, autumn, leaf fall tree by tree and snow; each plant's size from its age and its ecology cell's biomass (`plantlife::stand`: count x size^3 is the biomass); palms, cacti, rosettes, traps, pitchers and cushions with geometry from the plan (`examples/scene/Forms.h`). Still to do: port `grow.py` to C++ on `Growth`; gust fronts that travel through the Terra forest; plants of several biomes on one map.
6. **Materials.** Procedural PRISMA textures from `coat`/`web` traits; palette depends on the planet. Method `coat` ([docs/coat.md](docs/coat.md)): cover sizes, colour strategy (biome camouflage, warning, breeding display), pattern, sexual dimorphism and growth with age. Coat tiles per cover and body-painted patterns in the GLB (`morph export`/`genesis_bake --coat`, src/MorphCoat.h). Fur shells, feather cards and blendshape faces on one skin (src/MorphFur.h, src/MorphFace.h). Still to do: scene individuals with sex and age baked with their coats; fur in herds on by default (LODs for the crowd).
7. **Demo scene.** First cut in [examples/scene](docs/scene.md): terrain, sea, grove, a breeding herd with per-individual genes, the solved gait and predators, presets on keys 1–6, gravity on G/H; behaviour of all five niches from their planet plans ([docs/behavior.md](docs/behavior.md)): herding and flight, pack pursuit or ambush, soaring or flapping flyers, schooling swimmers, crawlers. Plants follow the planet's plant plans (item 2b). Creatures are the C++ mesher's bodies of their niche plans with gait clips, baked per founder line and cached on disk; individuals vary by size, legs and coat from their genes without remeshing. Still to do: vegetation zones, on-screen panel, click-to-inspect. Target: terrain with water and vegetation zones; InputFlow panel (gravity, O₂, temperature, seed, “New world”); click a creature to see traits and ancestry; the six [biosphere](docs/biosphere.md) presets.
2f. **Mechanics of finished bodies.** [x] The baked mesh with its skeleton and walk is measured and checked against its planet ([docs/mechanics.md](docs/mechanics.md), `src/Mechanics.h`, `src/MorphMeasure.h`): leg bones and muscles, neck, stance, flight power, heat, storm; the atlas drops the model of a body that cannot live there. Found and still open: meshes weigh 1.2 to 5 times their plan (trunk too stout), cold-blooded flyers stand with their feet behind them, gliders at 3 g on legs too thin. Not checked: gallop and impact, plants.
2g. **Bodies nobody drew.** [~] Tissues, growth from genes, inheritance and selection on the planet itself ([docs/descent.md](docs/descent.md), `src/Soma.h`, `Embryo.h`, `Descent.h`, `Flesh.h`): plan of the body, limbs, skeleton and symmetry result, all kinds of a planet are kin, a seed gives the same creatures. Energy, numbers and cost of a step follow the slopes of living nature. Bodies keep warm by size, coat and what they burn, and flyers last once they are there. Still open: price of sheets on running legs, a quicker way to wings, hunters that take the young first, so that care for them pays, strength of walking legs against the movement model, the constants still taken from memory, minds, those in the water in the scene, the reckoned run in place of the scene's own, the look beside today's animals before they are replaced ([docs/integument.md](docs/integument.md)), time in a browser.
7a. **Sky and light from the planet.** [~] `src/Sky.h` ([docs/sky.md](docs/sky.md)): star colour from the spectrum, Rayleigh scattering from pressure, temperature and gas mix, scale height from gravity, water haze and orange dust, ground haze; `examples/scene/Atmosphere.h` drives PRISMA's physical sky (sky, clouds where there is water, light shafts through the crowns) and matches sun, ambient and fog to it; AO opt-in (bands on the faceted terrain). Engine side: planet radius, scale heights and dust colour in `PhysicalSky` (AIVERSE PR 591, merged; in the engine pin since `ccb34213`, now `7d8b7b3c`). Still to do: Terra trees with leaf translucency, a frame on real GPUs.
9. **Living world at game scale.** [~] `src/Living.h` ([docs/living.md](docs/living.md)): region streaming with a per-region ledger, warm (formation on a seeded path) and hot (per-animal agent) tiers, thousands of animals around the player in well under 1 ms per tick, reactions to the player from each plan (flight distance, habituation and taming with follow/stay/guard, hunting, predators that stalk and bite), render LOD by projected size. Drawn in `genesis_wild` (examples/scene/WildScene.cpp): 128 m terrain tiles to 900 m, instanced primitive bodies with posed limbs and instanced trees, a player with walk/crouch/feed/strike/orders, drawn as a lofted humanoid with Walk/Run/Idle/Crouch clips (src/MorphHumanoid.h, examples/scene/Player.h); 6x fewer draw calls with instancing, 0.3 ms GENESIS CPU per frame at 2.6k animals. Real bodies from the shared bake cache: index-only skinned LODs (meshoptimizer 30 % / 8 %), one LOD copy per level with the engine's baked animation (baked skinned draws ignore lodLevel), instanced; 57 bodies at x3 add 8 draw calls, LOD copies cut their triangles 9x. Hunting, breeding and domestication change selection ([docs/husbandry.md](docs/husbandry.md)): companions carry genes, `breed` raises young, artificial selection programs with the breeder's equation, domestication syndrome, hunted lines lose share and hunted species grow warier. Riding, packs and draught from the plan and the planet's gravity ([docs/mount.md](docs/mount.md)): carry and pull limits, gaits slowed by load, `ride`/`pack` commands. Social life `src/Social.h` ([docs/social.md](docs/social.md)): leaders and rank, rut and sparring, young at heel and mothers defending them, territories tiling the map, all from mass and the planet's seasons. Memory `src/Memory.h` ([docs/memory.md](docs/memory.md)): herds fear a player who killed one of theirs (kept in the region ledger), forget over a span from body mass, avoid kill sites; packs stop hunting a player who killed a wolf. Ecology as gameplay `src/Ecology.h` ([docs/living-ecology.md](docs/living-ecology.md)): plants, grazers and predators balanced per 128 m cell on the planet's productivity and body masses; shoot out the predators and the grazers eat the forest down; herds and scene trees follow the cells. The world as a game `src/Realm.h` ([docs/realm.md](docs/realm.md)): weather spells from the biome's climate with drought, floods and the planet's catastrophes in game time (`src/Weather.h`), wildfire by fuel, dryness, wind and slope burning the ecology (`src/Wildfire.h`), villages of the planet's people that feed on the cells, grow, pass eras to herding, build, burn clearings, move from floods and remember the player (`src/Settlement.h`), with a material culture and a history between villages (`src/Culture.h`, [docs/culture.md](docs/culture.md)): techniques the planet allows, workshops, markets, walls, stone circles, roads, trade, wars, peace and tribute, the player's fire, planting and gifts, and a chronicle that names the cause of each boom, crash and lost forest; drawn in `genesis_wild`. Quests `src/Quest.h` ([docs/quest.md](docs/quest.md)): a field journal filled by watching each species, tasks villages post from their needs (amends, cull, hunt, plant, study, tame, scout) rewarded with trust, and playthrough goals. Plants and ground are drawn by the engine's TerraWeave from plant plans (examples/scene/Terra.h: Arbor trees and shrubs from the nearest botanical preset sized by the plan, leaf colour from the plan, forest chunk streaming thinned by the ecology cells, terrain-pbr ground materials by slope/shore/noise); far animals use a 2.5 % baked LOD instead of boxes. TerraWeave meadow grass coloured by the ground plan (engine fix AIVERSE PR 592). Hot walkers leap gullies and ledges, climb steep ground, go round cliffs and dig where the soil is deep (`src/Traverse.h`, [living](docs/living.md#прыжки-подъёмы-и-рытьё)); close bodies stride with their breed's gait and stand on the terrain. Forest, meadow and non-tree forms live through wind, seasons and biomass (item 5). Still to do: warm herds slowing down uphill, a GPU frame measurement on hardware.
9a. **Minds.** [x] Late in evolution the species best able to think may awaken ([docs/sapience.md](docs/sapience.md), `sapience` method): potential from hands, brain room, oxygen, food and society; an upright body with arms; culture stages from tool users to fire keepers and settlers; tools, materials and shelters from the planet; band, camp layout and attitude to the player. Game-level, not science. From real planet data (`"minds": true` of `exoplanet`, `src/ExoplanetMinds.h`): odds and date from the biosphere chain (hard steps by default, gated beside), land or sea, and the technology ceiling (fire, metal, industry, astronomy, spaceflight) with the physical gate that stops it; a `minds` node in the atlas. In the world viewer and on the site a planet with beasts has a people of its own for every visitor, body and reasons reckoned from the planet ([docs/peoples.md](docs/peoples.md)). Still to do: the history of its settlements asked with the same visitor and people (`NationLand.h`), measured time on a phone, draw the people and their camps in `genesis_wild`, feed back into the ecosystem.
9a′. **Minds in many bodies.** [~] A pack, a grown colony and two kinds in one ([docs/other-minds.md](docs/other-minds.md), `src/Wits.h`, `src/MindBand.h`). Still to do: houses, towns and history that count minds and not bodies.
9d. **Nations.** [~] A people of an invented planet picks its places, grows, learns and builds, from camps to ships between planets ([docs/nations.md](docs/nations.md), `src/Nation.h`). No two of a people are copies of each other ([docs/selves.md](docs/selves.md)). Look of the houses, forest villages and the city over a planet ([docs/folk-houses.md](docs/folk-houses.md)); open: cities seen from the street, houses out of the parts the people itself came to. Everyday life of a settlement in the scene: people, carriers, smoke, sounds ([docs/town-life.md](docs/town-life.md)). Open: life in the districts of a large city, pads. Bases on the moons of their planet ([docs/moon-bases.md](docs/moon-bases.md), `src/Lunar.h`): they stand on the moons of Vihor and Lethe; open: the year of the base following the year of the people. What it can make follows from its planet (`src/Craftwork.h`), its planet city is seen from orbit. Open: houses, roads and dwellers in the scene, pads, bases on moons, steps chosen by what pays.
9e. **Terraforming.** [~] A people with ships remakes the neighbours of its planet for its own body and leaves a mark on its own ([docs/terraforming.md](docs/terraforming.md), `src/Footprint.h`). Open: seasonal snow in other years, their towns on remade worlds.
9f. **Star swarm.** [~] Collectors round a star as a source of force for a people, up to a Dyson sphere ([docs/star-swarm.md](docs/star-swarm.md), `src/StarSwarm.h`). Its form and stuff are found ([docs/star-work.md](docs/star-work.md), `src/StarWork.h`), the light of the star goes down with it and the scene draws it (`view.collectors()`). Open: `Choice.h` calls it, the slider of years on the page, speed on a real phone.
9g. **Choice.** [~] A people weighs by itself what to build, up to collectors round its star ([docs/choice.md](docs/choice.md), `src/Choice.h`). Open: `Nation.h` and the scene read it; peoples of every user's own, reckoned in the browser ([docs/own.md](docs/own.md)); bodies that live on the sea floor, hang in the air or never move.
9h. **Phenomena.** [~] Technology out of phenomena and stuffs, not out of a list of machines ([docs/phenomena.md](docs/phenomena.md), `src/Phenomena.h`). `phenomena::with()` puts them into `Choice.h` with a pace of learning of their own. Open: ships take their engines from `src/Thrust.h` ([docs/engines.md](docs/engines.md)); the scene shows what leads the force.
9i. **Taste.** [~] What a people finds beautiful, what it gives for that and how styles change by town and generation ([docs/taste.md](docs/taste.md), `src/Taste.h`). The house itself is liked or not by its outline and colour ([docs/liking.md](docs/liking.md), `src/Liking.h`), and only what stands is offered (`src/Chosen.h`). Open: sound and scent, ornament round windows and doors, crowned houses in the scene.
9j. **Metal from small bodies.** [~] A people weighs whether to fetch metal from asteroids, and with what ([docs/skymetal.md](docs/skymetal.md), `src/Skymetal.h`). `Choice.h` can count with its metal (`skymetal::quarry`), the scene shows the works (`examples/world/MineForm.h`). Open: a rock that shrinks as the years go, the load on its way home.
9k. **Things and carriage.** [~] Tools, clothes and ways of moving over the planet out of phenomena, stuffs and bodies ([docs/goods.md](docs/goods.md), `src/Goods.h`, `src/Carriage.h`). What they ride in towns, and the craft of Verna by it: [docs/ride.md](docs/ride.md), `src/Ride.h`; the carriers of the settlements: [docs/cart.md](docs/cart.md), `src/CartOf.h`; far roads, seas, peoples under water and the words of the cards: `src/Carried.h`; open: boats at the piers still by hand, far roads and ships not in the scene. Thinking peoples of any build wear what is reckoned for them ([docs/clothes.md](docs/clothes.md)). Open: peoples who dress to differ from their neighbours, one taste for clothes and houses, towns, roads and peoples of the scene take them from there.
9l. **Devices.** [~] Tools and machines out of geometry and physics, found by trying ([docs/devise.md](docs/devise.md), `src/Devise.h`). Open: `Goods.h`, `Carriage.h` and the pace of learning in `Choice.h` take what they need from there; houses, digging and watering read `devise::numbers()`.
9m. **Lore and decline.** [~] Skills handed on, set down and lost; soil, woods, climate, hunger, towns that fall and rise again ([docs/lore.md](docs/lore.md), `src/Lore.h`, `src/Decline.h`). Dealing, illness, war and joining between lands ([docs/among.md](docs/among.md), `src/Among.h`). Open: lands from the map of the planet; `Nation.h` and the scene show towns that were left, realms and ways of trade.
9n. **Ways off a planet.** [~] Put together out of what holds, what drives and what is thrown back ([docs/upways.md](docs/upways.md), `src/Upways.h`). Open: the scene shows the road a people took; turning threads in orbit.
9r. **Living cover.** [~] A people that gains by it feeds a film on the ground round its houses ([docs/mat.md](docs/mat.md), `src/Mat.h`). Open: speed on phones, microbes out of `Microfauna.h`, walls it climbs.
9o. **Spaceflight.** [~] A people leaves its planet by the road it found itself (`src/Upways.h`): wings, steam up a mountain or a plain rocket, sized by `src/Carrier.h`, and puts its ship together in orbit; its ships grow with its power ([docs/spaceflight.md](docs/spaceflight.md), `src/Ascent.h`, `src/Liner.h`); the ship between planets is worked out from parts (`src/Shipwright.h`) and its form is grown, not drawn (`src/Shipform.h`), and so are its station and satellites (`src/Outpost.h`), its ferries and its first satellite (`src/Ferry.h`) and its ship to another star (`src/Farship.h`). The craft of a town follows from its air and weight (`src/Skiff.h`). Peoples go to other stars and galaxies slower than light; the wave of each is worked out and shown with years up to a billion, with the light of the stars it covers, visible and infrared ([docs/starfaring.md](docs/starfaring.md), `src/Starflight.h`, `src/Diaspora.h`). Open: sheets that ride a beam grown the same way, a phone, a closer look at single colonies.
9o. **Clocks, reckoning, things that mind themselves.** [~] Out of physics, with no list ([docs/automat.md](docs/automat.md), `src/Automat.h`). Open: `Choice.h` takes its reckoning, truth of work and hands from there; ships and towns show them.
9m. **Shelter.** [~] Houses and towns a people comes to by itself ([docs/shelter.md](docs/shelter.md), `src/Shelter.h`). Without parts, cell by cell: [docs/cells.md](docs/cells.md), `src/Cells.h`. Grown, frozen, settled and spun: [docs/bred.md](docs/bred.md), `src/Bred.h`; open: its hill and its walkways in `Dwell.h`. Of any outline, for any body, also in a wood: [docs/hollows.md](docs/hollows.md), `src/Hollows.h`. What stands in it, out of the same body: [docs/things.md](docs/things.md), `src/Things.h`; open: houses of `Shells.h`, tools of `Devise.h`. In rock, under ice or water, hung: [docs/deep.md](docs/deep.md), `src/Deep.h`. What a town builds together: [docs/commons.md](docs/commons.md), `src/Commons.h`. Rooms and storeys: [docs/rooms.md](docs/rooms.md), `src/Rooms.h`. What is high or wide: [docs/tall.md](docs/tall.md), `src/Tall.h`, and with a smooth outline `src/Rise.h`; the city of Verna is grown by it, other peoples need it at run time. What is laid of pieces, and their size: [docs/pieces.md](docs/pieces.md), `src/Pieces.h`. Open: no steps or ages given, neighbours and storeys, hung houses, the picture in the scene.
9b. **Performance and platforms.** [~] Quality profiles mobile/low/medium/high/ultra ([docs/quality.md](docs/quality.md), `src/Quality.h`): fixed simulation half (streaming and agent radii, agent cap, density) and a presentation half (LOD thresholds, draw cap, skinned bodies, terrain, trees, shadows, post) adapted to frame time next to the engine's `render::QualityGovernor`; tier picked from the GPU name, threads and memory. Crowd tier ([docs/crowd.md](docs/crowd.md), `src/LivingCrowd.h`): warm herds inside the profile's crowd radius move member by member (grazing, spacing, alarm waves) in 32-bit integers with a GPU twin (`examples/scene/CrowdGpu.h`, Metal/Vulkan/GLES kernel) that is bit-identical to the CPU, checked by `genesis_crowd_gpu`. Mesh residency ([docs/streaming.md](docs/streaming.md), `src/Residency.h`): real bodies load when wanted on screen, largest first, under the profile's memory budget, and unload when idle; read on a loading thread (GLB, skinned LODs, LOD copies, animation bake), the frame only uploads; LOD copies share the full model's textures and baked animation and keep only their own vertices; GPU bytes measured per body. Skinned LODs build again with blendshape faces (position-welded simplification, sloppy fallback for small closed pieces): Earth deer 18 232 / 7 180 / 1 428 / 423 triangles. Phones: per-tier triangle cap and the platform thermal state in the look governor, frame report `GENESIS_WILD_REPORT` and `tools/bench/wild_tiers.sh`, arm64 in CI (world, evolution and lockstep trace bit-identical to x86, checked under emulation). Still to do: a run on a real phone (Android/iOS app package), only-far-copy residency, async GPU readback, Windows/Linux parity.
9c. **Saved games.** [x] Worlds outlive an SDK update (`src/Save.h`, [docs/saves.md](docs/saves.md)): state by field names, the planet's own animals in the file, samples of older builds in every test run; an id for every build (`src/Build.h`). Still to do: a slot menu in the template game.
9o. **Digging.** [~] A people takes soil where it needs it: pits, heaps, houses in the ground, by what the work costs its body and what the ground bears ([docs/digging.md](docs/digging.md), `src/Dig.h`). Open: ditches, canals and tunnels, water in a pit, forms of houses in the ground found by the people itself, speed on a phone.
9p. **Watering.** [~] A people brings water to its fields where the harvest pays for it, found by a search over the ground, with no canal or machine given ([docs/watering.md](docs/watering.md), `src/Watering.h`). Ditches, their water and shafts are in the scene. Open: ponds in the scene, fields that move to the water, silt and salt.
9q. **Settlements.** [~] A whole settlement, house by house, with ways, wall and fields ([docs/dwell.md](docs/dwell.md), `src/Dwell.h`); in the wood and up in it by the body they have ([docs/grove.md](docs/grove.md), `src/Grove.h`). On the floor of the sea a town grows as a reef ([docs/reef-town.md](docs/reef-town.md), `src/ReefTown.h`). Open: common places and bridges among the trunks, the wall as a form of its own finding, water led to fields, a great city laid out in streets and houses ([docs/metro.md](docs/metro.md), `src/Metro.h` tells only squares of it), towns ([docs/city.md](docs/city.md), `src/City.h`) with a found form for what all share and with buildings grown together ([docs/spire-town.md](docs/spire-town.md), so far for fliers), blocks for common places, the page works it out for every teller.
9u. **Manners.** [~] A people greets, threatens, fears, plays, rests and looks at others with what its body has and its senses take in ([docs/manners.md](docs/manners.md), `src/Signals.h`). Swarms, colonies, two kinds in one and hives feel as one body. Open: customs of each town, words about it on the page.
10. **Multiplayer.** [x] Deterministic lockstep for the living world (`src/Sync.h`, [docs/multiplayer.md](docs/multiplayer.md)): ticket, quantised inputs, digest exchange with the first diverging tick, catch-up by input log or state snapshot, rollback with input prediction, one player and own companions per peer in `Living.h`, two-process TCP demo (`examples/netplay`). Up to 8 players in the genesis_wild window (`GENESIS_WILD_NET`, `examples/scene/WildNet.h`): host relay, rejoin from the host's snapshot, rollback, shared weather, fire and villages (realm actions in inputs, realm state in snapshots). Rejoin under rollback from the confirmed world (`Rollback::snapshot/join`). Host migration: the lowest slot takes over on its spare port, the others reconnect and swap held inputs (`resend`).
8. **Checks.** Same seed → same world and mesh hashes in modes 0 and 1; time budget reported in CI; glTF Validator; demo builds on two platforms. Damaged saves, network messages and world codes are refused, with a search for memory errors and the living world on the iPhone simulator ([docs/hostile-bytes.md](docs/hostile-bytes.md)). Still to do: import into Unreal Editor, a game on a real iPhone.
10. **Voices and sounds.** [x] `voice` method ([docs/voice.md](docs/voice.md)): calls, alarms, threats, footsteps and wingbeats from body size, anatomy, gravity and the medium (speed of sound, density, impedance, absorption); dense air lower and louder, thin air quieter and duller, vacuum silent, sea animals call in water. Integer synth layers in the engine's `audio.json` format plus WAV export (`genesis_voice`); the engine's synth renders them like the integer PCM. In `genesis_wild` the herd's alarms, fights and births play the planet's bank at each animal, pitched by its own size from its genes (`examples/scene/WildSound.h`, [docs/voice.md](docs/voice.md#голоса-в-genesis_wild)); footfalls, wingbeats and held buzz or slither loops follow the drawn gait phase ([steps and wings](docs/voice.md#шаги-и-крылья-в-такт-походке)). The demo scene's herd sounds the same way (`examples/scene/SceneSound.h`): alarms, chases, births, steps and wings.

**Exit:** all slice criteria met and a 60-second demo video recorded.

## Stage 2 · Designer control and MCP (≈2 weeks)

- [x] Check three roles through the native Studio module and five exported assets in Unity. Live Studio MCP also verified. Manual panel and Unreal import remain open.

- [x] Planet panel in Studio ([docs/studio.md](docs/studio.md)): sliders for the planet, every step re-runs `world` (cached) and redraws the five animal and four plant plans with what changed; draft 3D mesh of the selected animal on a background worker, cached by plan vector; “Populate map” (`genesis_populate`). Checked headless; live Studio check on macOS pending.
- [x] Exoplanet window in Studio ([docs/studio.md](docs/studio.md#окно-экзопланета)): pick a catalogue planet or move star, orbit, mass, radius, age, water and air; verdict and climate with the source of every number, the planet through the ages, levers, spread from catalogue errors and the atlas on a background worker (`genesis_exoplanet`, `genesis_atlas`), life with draft 3D, map population and a request file for the live scene. Checked headless.
- [~] Public site ([docs/site.md](docs/site.md)): home page, atlas and TOI-715 b on GitHub Pages beside the lunar demo. The flight between planets no longer freezes on a first visit. Animals keep clear of each other, fight with open mouths and roar. Open: photoreal planets from orbit in the headers.
- [~] 2e. Photoreal planets ([docs/globe.md](docs/globe.md)): `genesis_globe` draws relief, climate, forests, ice and clouds from the model, `examples/atlas/orbit.js` shows them from orbit to centimetres. Trees and grass stand near the eye. Earth, Mars and Venus from measurements; the Earth's heights to 30 m on land and 2 km on the sea floor. Open: sea floor finer than 2 km, a near forest that reads as a photograph, speed on phones.
- [~] 2e. Under the sea ([docs/sea.md](docs/sea.md)): through the surface to the bed on every planet with liquid water, life of the Earth by place and depth, the model's own life elsewhere. The bed of the Earth by ETOPO1 (2 km). Lakes and the rivers of invented planets can be dived in ([docs/world-viewer.md](docs/world-viewer.md#реки-и-озёра)). Open: plants from Terra, seas under ice, beds of the Earth's rivers, speed on phones.
- [~] 2g. Places of known disasters on the Earth ([docs/places.md](docs/places.md)): marks, cards, flights, wrecks on the sea floor at their measured depth. Open: speed on phones, the same layer on AIVERSE.
- [~] Planet through time ([docs/planet-time.md](docs/planet-time.md)): a slider in the atlas from the birth of a planet to the death of its star, frames from the model, rocks and papers, each marked. Open: moving continents, a warm early Mars, speed on phones. Planets people put together on the site have the slider too, worked out on the page ([docs/own-system.md](docs/own-system.md)).
- [x] Studio tools: evolution timeline with rewind, designer interventions (pin a species, introduce a mutation, move a population), planet catalog, saved worlds, shareable world codes and a world from a description (keyword draft + the Studio agent) ([docs/studio.md](docs/studio.md), [docs/evolution.md](docs/evolution.md)). Checked headless.
- [x] Agent populates a world from a text description: skill section + `genesis_populate` (population plan per niche and layer for a map area, saved into the project).
- [x] Constraints: role, size range, leg count, “not scary”; report when the planet rules them out ([`creatures` brief, `design.requests[].unmet`](docs/world.md)).
- [x] Style presets over the same genes: `natural`, `cute`, `majestic`, `alien` ([`style`](docs/world.md)).
- [x] Lock species recipes in the project with `genesis_catalog` and replay selected ids with `world.py --locked` ([example](docs/studio.md#закрепить-три-вида-для-экспорта)).
- [x] Edit one trait and see whether the species survives: a late `mutate` intervention reports the new line's `outcome` (leads, alive or extinct, cost against its rival) ([evolution](docs/evolution.md#изменить-одну-черту-и-проверить-выживет-ли-вид)).
- [x] MCP tools for the AIVERSE agent, listed in the engine skill catalog as `aiverse-genesis-world`: `genesis_world` (world and its species), `genesis_catalog` (lock recipes), `genesis_atlas`, `genesis_populate` ([docs/studio.md](docs/studio.md)).
- [~] Export a species as a plain asset (mesh, skeleton, animations, material): `genesis_export` ([docs/export.md](docs/export.md)) writes engine-ready GLB for Blender, Unity and Unreal, one species or a whole world; checked in Blender headless and the glTF Validator. USD/USDZ (`--usdz`, UsdSkel) checked by the OpenUSD validators. Unity 6 with glTFast passed the five-file GLB check. Unreal import remains open.

**Exit:** someone who does not code gets three species for given roles and style into their scene in 5 minutes.

## Stage 3 · External check (alongside stage 2)

- 60–90 s video: one population on six planets, from sliders to living creatures.
- Updated AIVERSE site page and gallery.
- Feedback from 3–5 teams making procedural-world games.
- One small game prototype on GENESIS. *Done in 0.1.0: [Field Guide](examples/game/README.md).*
- A game template a developer copies to start: *[templates/planet-game](templates/planet-game/README.md) on `src/Kit.h` (Dec 15 2026), checked from a separate project built from the public docs only. Weather, wildfire, villages, quests and riding are in it since Dec 24 2026 (`src/KitGame.h`).*
- SDK release: licence (Apache-2.0), versioned API with schema pins ([docs/api.md](docs/api.md)), developer guide ([docs/guide.md](docs/guide.md)), CI on GitHub Actions. *SDK 0.1.0 done; 1.0 once `world` and the C++ body generator are stable.*

**Exit:** 5–10 concrete requests from outside users that shape the next plan.

## Lunar demo · Global web navigation

- [x] Resolve millimetre-scale cast shadows at grazing angles on WebGPU.
- [x] Verify virtual sun shadows on supported backends and retire depth buffers on zoom.
- [x] Keep fragments stable across the metre-scale zoom transition.

- [x] Zoom anywhere on the sphere using InputFlow, stream STRATA surface detail and generate geometric grains.

## Lunar demo · Whole vehicle tracks

- [x] Draw [every vehicle track](docs/lunar-sites.md) from the lander to the last known place, visible from orbit down to the cleats, with crumbling walls.
- [ ] Replace reconstructed parts with measured positions as they are published: Lunokhod 1, Yutu-2 after March 2019, Pragyan.

## Lunar demo · Hardware modelled in Blender

- [x] Replace the procedural rovers, landers and Apollo experiments of the web demo with [Blender models](docs/lunar-craft/README.md).
- [ ] Load the same models in the native viewer and compare each one with photographs.

## Lunar demo · Bounded STRATA and web descent

- [x] Use streamed cluster selection for [prepared native terrain](docs/lunar-strata.md) on orbit and the landing ground. Verify active cuts, close material tiers, cold and warm memory.
- [x] [Open the browser at lunar orbit](docs/lunar-web/README.md), defer landing assets, reach baked MACRO 3 and improve terrain and contact shadows.
- [ ] Reduce native peak memory below 1 GB on both routes and improve continuity between independently sampled landing sites.

## Lunar demo · Complete spacecraft material coverage

- [x] Limit analytic grain rendering by the projected size at the camera target. Verify encoded tiers at landing and close range.

- [x] Cover insulation on every side, structure, struts, footpads and engine with local material detail in the browser and on Metal.

## Lunar demo · Sky and fast web entry

- [x] [Launch the Apollo 11 web demo](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/). Use the native physical sky in vacuum. Verify InputFlow movement, wheel zoom and cold and repeat visits.

## Lunar demo · One GB process budget and lighting

- [x] [Rebuild the descent-stage blankets, ground relief, sky and shadow response](docs/lunar-budget/README.md).
- [~] Target a peak process footprint of 1,000,000,000 bytes including initial load. Verify real native output at the same resolution.

## Lunar spacecraft and memory

- [x] [Revise spacecraft geometry and materials and profile native flight peak memory](docs/lunar-craft/README.md).
- [ ] Measure cold startup and GPU allocations. Check reflected light and the close shadow boundary at Apollo 11.

## Lunar landing sites · Persistent ground

- [x] Keep [landing terrain](docs/lunar-return/README.md) in place during excursions and return. Report map, cluster and material levels and restore supersampling in close downward views.

## Visual V3 · Continuous detail

- [x] [Visual V3](docs/lunar-v3/README.md) keeps common maps across the frame and displays live LOD, STRATA and MACRO ranges.
- [x] Make LOD changes continuous while zooming: [nested maps and the MACRO handoff](docs/lunar-terrain.md) cross-fade over a full octave.
- [x] [Landing sites](docs/lunar-sites.md): every lander and rover LROC has located, modelled at its position on the whole-Moon base, with astronaut paths and rover tracks.
- [ ] Local terrain at the landing sites (SLDEM2015 59 m tiles, LROC NAC DTMs) under the spacecraft.
- [ ] Mapped LRV routes for Apollo 15 and 16 and mapped Lunokhod and Yutu routes.
- [ ] Light and ground of the planets up close ([docs/world-viewer.md](docs/world-viewer.md)): light from the real ground, shade at contact, exposure, memory of the picture, hummocks and mirrors that show the land and the sky around are in. Open: their price on a real card, light between houses and trees, velocities of bodies, a mesh for hummocks, trees and houses in what is mirrored, WebGPU.

## Visual V2 · Orbit to lunar regolith

- [x] Connect V1 meshes to a [native continuous flight](docs/lunar-v2/README.md), STRATA streaming and local MACRO3 relief.

## Visual V1 · Photorealistic planets and satellites

- [x] [Render the Moon in AIVERSE](docs/lunar/README.md) from portable textured meshes. Supply lunar hemisphere references and low-Sun relief over Copernicus.

## Science · Solar System histories (optional research tools)

- [x] S1. Reproduce [solar forcing, XUV dose and water loss](docs/stellar-history.md) on Earth, Mars and Venus.
- [x] S2. Integrate [thermal budgets, ice and melt](docs/moon-history.md) on Europa, Enceladus and Titan.
- [x] S3. Run [all scenarios](docs/system-history.md) in both builds. Separate conservation checks from
  comparisons to withheld observations. Publish the entire spread and misses.
- [x] S4a. Resolve the water cold trap and a photon-limited escape ceiling.
- [x] S4b. Transfer orbital work from the Enceladus–Dione 2:1 resonance to a thermal calculation.
- [x] S4c. Test composition and layering in the three moon interiors.
- [x] S4d. Compare ice transport and phase response to the original conductive case.
- [x] S4e. Add pre-main-sequence forcing and an illustrative planet around a young M dwarf.
  [S4 scenario tables and observational comparisons](docs/coupled-history.md) retain the original S1–S3 data.

## Science S5 · Kerr orbits and CMB heating

- [x] [Reproduce the Bakala et al. (2020) and Miller controls](docs/kerr.md) on a fixed grid of masses, spins and radii. Separate stability, tides, clocks and spectral exposure. Publish both SDK modes, raw results and discrepancies without changing the engine or articles A/B.

## Science S6 · Atmospheric and underwater absorption

- [x] [Transfer the S5 spectrum and a solar control](docs/absorption.md) through static O₂ and O₃ columns and pure water. Track absorbed, reflected, transmitted and unresolved energy and PAR photons. Test angular and spectral convergence in both SDK modes.

## Science S7 · From aquatic light to maintenance ceilings

- [x] [Connect the S6 irradiance archive](docs/production.md) to primary production, available biomass and independent food and oxygen limits for aquatic animals. Compare independent depth scenarios, light schedules, nutrient supply, body mass and oxygen sinks in both SDK modes.

## Science S8 · Daily cycles and long-term persistence

- [x] [Connect daily light and oxygen minima](docs/persistence.md), C/N/P budgets, detritus recycling, UV stress and repair, competition, reproduction and a mortality pulse. Test 2000 model generations at two time steps using the archived S6 and S7 inputs.

## Science S9 · Inheritance, migration and climate feedback

- [x] [Connect two S8 patches](docs/climate-feedback.md) to inherited traits, adaptation and reproductive isolation, migration, trophic exchange and symbiosis, finite atmospheric reservoirs and climate. Test two historical selectivity hypotheses before interpreting persistence.

## Science S10 · Connected regions and independent checks

- [x] [Couple 256 water regions](docs/regions.md) to a geological atmosphere and ocean series, replay five mass extinction scenarios, calibrate modern production by group, estimate prediction intervals and diagnose held-out residuals with paired ablations.

## Science S10b · Multiple stars

- [x] [Compare S-type, P-type and triple orbits](docs/multiple.md) with the solar control, including eclipses, spectral limits, thermal storage and nonlinear PAR response.

## Science S11 · Systems, stellar weather and diversity

- [x] [Couple N-body dynamics](docs/systems.md) and tidal spin to eclipsed surface light, flares, stellar wind, magnetic pressure balance and main-sequence evolution. Drive hundreds of lineages and compare predictions with S10 observations and losses.

## Science S12 · Geological crises and adaptation

- [x] [Couple generations, mutation, drift and adaptation costs](docs/geologic.md) to circulating oceans and atmospheric erosion. Replay five paired crises over 1,000 to 1,000,000 years. Calibrate climate on independent modern ocean data and retain held-out errors.

## Science S13 · Volcanism, impact winter and marine recovery

- [x] [Couple independent carbon and dust scenarios](docs/crises.md) to carbonate chemistry, anoxia, sulfide, trophic cascades and recovery. Test predictions against previously unused Toarcian and PETM evidence.

## Science S14 · Spatial refuges and recovery

- [x] [Connect two ocean layers](docs/refugia.md), gas exchange, organic transfer and sediment to refuges, flexible diets and recolonization. Score recovery and new Antarctic evidence separately from S13.

## Science S15 · Marine ice and ecological stress

- [x] [Couple moving sea ice](docs/cryosphere.md) and under-ice production to thermal response, dormancy and scheduled dispersal. Repeat the Antarctic screen and test a new glacial SST holdout.

## Science S16 · Regional dust and ecological recovery

- [x] [Resolve patchy dust](docs/winter.md), air–sea heat, ocean transport and alternatives to synchronous awakening. Test a new Pliocene archive and repeat two prior checks.

## Science S17 · Thaw and food-web recovery

- [x] [Resolve seasonal and cloud effects](docs/thaw.md), greenhouse forcing, volcanic escape from ice, geothermal refuges, chemosynthesis and omnivory. Test a new deglacial time series and Cryogenian durations. Repeat the S16 screens.

## Science S25 · Differential migration and Dione

- [x] [Bound Dione dissipation](docs/dione/README.md) and free differential drift for each conditional Saturn fit.

## Science S24 · Orbital constraints on tidal power

- [x] [Invert the Enceladus–Dione heat budget](docs/migration/README.md) at a range of orbital migration rates and test sensitivity to dissipation in Dione.

## Science S23 · Saturn's torque under resonance locking

- [x] [Test the Enceladus–Dione excess when migration time and torque split follow resonance locking](docs/locking/README.md).

## Science S22 · Rock tides and planetary torque

- [x] [Test a deformable, dissipating rock interior and the measured spread of planetary k2/Q](docs/core/README.md) against the S21 shells.

## Science S21 · Where the tidal heat is released

- [x] [Test the response of Io and the heat required below two ice shells](docs/shell/README.md).

## Science S20 · Viscoelastic moons and pathways through ice

- [x] [Test dissipation, ice and ocean flow, saline phases, exchange and dark chemical energy](docs/mantle.md) with scenario posteriors.

## Science S19 · Dark ocean interfaces and satellite resonances

- [x] [Connect orbital energy and thermal structure](docs/abyss.md) to conditional dark-ocean resources. Check five satellites independently.

## Science S18 · Long-term climates and ecological niches

- [x] [Resolve spectral forcing and fractured ice](docs/horizons.md), silicate cycling, tidal oceans and food niche evolution. Compare four bodies with observations and report sensitivity.

## Not doing before stage 3 ends

New Virtual Earth schemas, ocean chemistry, oxygen history, abiogenesis, the chain to
intelligence (game-level minds are item 9a), new translations of science docs. Science may return later as a thin
plausibility layer with a few invariant tests (mass and energy balance, gravity
scaling, bone strength limits).

## Stage 7 · Release to 1.0

Plan items 34–36. Versions and schema rules: [docs/api.md](docs/api.md).

- Documentation, tutorials and 2–3 example games. *0.2.0: eight [tutorials](docs/tutorials/README.md) checked by CTest, a [documentation map](docs/README.md) of every system, [Field Guide](examples/game/README.md), [Terraformer](examples/terraformer/README.md).*
- Stable API and schema migrations. *0.1.x: `api` method, pins, migration steps (`src/Api.h`).*
- 0.2.0: everything merged since 0.1.0, changelog complete, each new method placed in a stability level. *Changelog and stability levels ready. Releases are paused for now: main follows the integration branch, no tags.*
- 1.0 when all of these hold:
  - `world`, `bodyplan`, `plantplan`, `biomes`, `ecosystem`, `gait` unchanged in a breaking way for one minor release;
  - the C++ body generator passes Q1 on the references and leaves *experimental*;
  - legacy methods removed or kept frozen by decision, announced one release ahead;
  - CI green on Linux and macOS (Metal), plus the merged-tree Mac gate;
  - a third example game made by someone outside the project, from the docs alone;
  - every system page in English (the [map](docs/README.md) marks the pages still in Russian);
  - each experimental method promoted to stable or left experimental by decision, with its schema frozen.

## Science S26 · [Ocean lifetime](docs/dione/evolution.md) and SDK export checks

- [x] Follow the moving ice boundary and core heat storage in the S25 Dione cases.
- [x] Finish eight plant exports and diagnose the grass topology failure (Stage 1).
- [~] Check the Unreal import workflow for a generated species (Stage 2). Compare Walk rotation axes and angles at six poses using bone offsets. Live UE import remains open.

- [x] Generate [three grain sizes and crater rims](docs/lunar-web/README.md#fine-regolith-in-macro-3) at MACRO 3.
- [x] Hold 30 fps on a 4 GB Android phone and [keep the soil pattern fixed in metres while zooming](docs/lunar-web/README.md#android-phones).
- [ ] Bring the phone soil to the desktop renderer.
- [~] [Bound Safari graphics memory](docs/lunar-web/README.md#safari-graphics-memory-at-the-horizon). The runaway peak was removed in the tested routes. The 1 GiB target remains open.

- [~] Retain regolith detail on distant slopes within the MACRO 3 view and check grazing shadows.
- [x] Replace the 2K disk albedo with a higher-resolution LROC source and preserve orbital relief at 429.6 km.
- [x] Decouple camera clearance and macro detail from orbital radius, including a 17 m grazing view.
- [~] Keep nearby rock identities and silhouettes stable across zoom reversals and tile boundaries.
- [x] Orbit the camera around a fixed Moon, render the solar disc along the light direction and illuminate night approaches with camera spotlights.
- [x] Remove polar radial streaks and verify both hemispheres.
- [x] Hold Shift to accelerate camera travel with InputFlow.
- [x] Show catalogued spacecraft sites on the lunar globe with horizon occlusion and identities.

- [x] Cull orbital tile downloads to the current camera frustum and cancel stale requests.

- [x] Resolve boot ribs on wide terrain cells away from the lunar landing origin.
- [x] Follow camera focus when refining lunar wheel and boot tread.
- [x] Stream lunar EVA and rover tracks into landing views and resolve tread detail at ground level.

- [x] Replace blocky stone silhouettes and retain stable shape through zoom.

- [x] Remove periodic ridges outside the boot perimeter.

- [x] Exclude loose stones from the entire boot contact area.

- [x] Resolve compacted dust across the gap between powder and walking views.

- [x] Drive native PRISMA tilt-shift from camera clearance.

## SDK S28 · Automated geometry checks

- [x] Validate both serpent bakes with the full Q1 geometry validator in CTest.
- [x] Run the two-seed grass and axial export checks in CTest and match the parity interpreter to the target on single-architecture macOS builds.

## SDK S27 · Follow-up to S26

- [x] Dione sensitivity to delayed heat delivery and variable tidal power.
- [x] Stage 1 items 3–5. Measure grass geometry against the original Q1 gates.
- [~] [Two-ranked grass blades](docs/plant-memory.md#two-ranked-grass-blades) clear both reference seeds. Join the roots with a connected base.
- [x] Stage 2. Strengthen Unreal import preflight and distinguish editor evidence.

- [x] Cursor-anchored zoom, approach geometry and continuous grazing transitions.
- [x] Reduce Macro 3 skyline gaps at 2 cm by retaining near-plane precision.
- [x] Keep the inspection heading through orbital zoom and LRO release.

- [x] Match granular grey material on both sides of the powder boundary.

- [x] Compare grey orbital reflectance with uniform relief and LROC imagery.

- [x] Keep local camera depth coverage stable while tilting across the horizon.

- [x] Retain regional detail through orbital descent and light the night approach early.

- [x] Remove grid-aligned slope breaks in regional height sampling.

- [x] Reduce day fill and bound powder work on fast low-altitude orbits.

- [x] Aim one round night beam through the viewport pointer.

- [ ] Reduce residual low-sun streaks, shell contrast differences and grazing stone boundaries.

- [x] Scrub lunar sunlight independently of the camera and aim with a crosshair.

- [x] Keep catalogue guidance visible down to the selected site and identify model coverage.
- [x] Reduce repeated regolith patterns at close range.

- [x] Render the existing SDK hardware families at modelled catalogue sites.

- [x] Stabilize low-sun shadow projection at dawn.

- [x] Verify spacecraft support contacts against the rendered ground.

- [ ] Verify contact beyond the core and reduce the remaining grazing texture boundary.

- [x] Ship one lunar entry with the engine WebGPU default and WebGL 2 fallback.

- [x] Navigate the lunar web view and select sites through touch InputFlow.

- [x] Stabilize aerial shadow latency and continuity during lunar descent.

- [x] Keep distant sunward terrain in the aerial shadow volume during cursor zoom.

- [x] World viewer: shadows of craft and stones start at the ground contact ([docs](docs/craft.md#на-aiverse)).
- [x] World viewer: shadows of crater rims are the same from every height ([docs](docs/world-viewer.md#тени-холмов-и-кратеров)).
- [ ] World viewer: hold 30 fps on built-in graphics. The [ground is cheaper](docs/world-viewer.md#слабая-видеокарта) and shadows, needles, relief and the sea shrink with the picture of a card that is behind; no real card of that kind has been measured yet.
- [x] Seat spacecraft supports, connect struts and preserve temporal AA and nearby spacecraft shadow coverage during ground-level camera tilt.
- [x] Reconstruct impact sites and Apollo flags and the Eagle plaque, hide occluded markers and localize the lunar web UI in English.
- [x] Match the low Sun reference with depth-tested optical rays.
- [x] Cast inspection beam shadows at night.
- [x] Astronaut mode with a suited walker, short running strides and lunar jumps.
- [x] Helmet glass and breathing during EVA, with sound control.
- [x] NASA suit materials, limited helmet motion, persistent walking and landing prints.
- [x] Soften repeating terrain detail at low viewing angles.
- [x] Scatter fragments outside rough, empty impact bowls.
- [x] Keep the session clock and solar phase stable during navigation.
- [x] Stabilize aerial shadow coverage through grazing orbit tilts.
- [x] Remove LRO toolbar shortcut and keep moving marker selection.
- [x] Improve nearby grain relief and stone reflectance.
- [ ] Verify the grazing chart transition on the original distant slope with STRATA enabled.
- [x] Stabilize the LRO transition and preserve ground tone at fixed slant range.
- [ ] Further reduce oblique polar contrast and the angular lip near 5.22690 N, 125.51516 W.
- [x] Cover grazing shadows, horizon silhouettes and polar atlas joins.
- [x] Preserve near terrain geometry and focus Macro 1 to 3 by depth.
- [x] Preserve rock midtones across macro levels.
- [x] Stream lunar relief and reflectance behind LRO.
- [x] Fly to LRO and release tracking on zoom out.
- [x] Stabilize approach frames and inspect nearby rock surfaces at Macro 3.
- [x] Focus Macro 3 on the centre ray and resolve chip flanks. Preserve full LDEM16 terrain, refine regional geometry and texture the LRO. Keep wheel impressions continuous through turns and across the full route. Scale crater decal range by diameter and inspect the LRO spacecraft from a co-moving camera with an estimated speed and orbit.
- [x] Refine horizon glare and rover coverage, boot and wheel tread, helmet breathing, Earth, Powered by AIVERSE branding, paired rover and landing sites, wheel contact and dated country cards with mission outcomes, failure causes, status colours, hardware and route audit and clock-driven JPL motion, terrain crater labels and Tranquility Base relief and local selection, collision, aim and surface materials.
