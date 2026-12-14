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
- [ ] Back up and prune local branches (fewer than 10 left).
- [ ] Choose a code licence (MIT or Apache-2.0).
- [x] Update the engine pin (`7d8b7b3c`, Dec 14) and run `consumer_check.py`.
- [x] Close Core 2.0 minimally: one reproducible ECS population run through the plugin in both numeric modes, under CTest (`ecosystem`).

**Exit:** a fresh clone builds from README, CTest is green in modes 0 and 1, no science results in the repository.

## Stage 1 · Vertical slice (3–4 weeks)

One `genesis.world` call with a seed and planet parameters returns an ecosystem and
a creature set. Each creature is a rigged, skinned GLB with a walk cycle (sway for
plants). A demo scene shows creatures that walk, eat and reproduce in real time on
macOS and one more platform. World generation ≤ 2 s for 10 creatures on an
M-series Mac; ecosystem tick ≤ 1 ms per frame.

1. **`world` API.** Seed, planet, species counts in; species with traits, food-web role, count and parent out. Versioned schema in [docs/world.md](docs/world.md). Old methods stay as thin wrappers for one release.
2. **Ecosystem runtime.** Individuals in ECS (traits sampled from the species, energy, age, position); feeding, movement, `Physiology` costs, reproduction with mutation, death. Population cap and a fixed tick separate from the frame.
2a. **Body plans from the planet.** [x] Cost model in [docs/bodyplan.md](docs/bodyplan.md): every planet parameter sets the plan of five niches; Earth's numbers give deer, wolf, bird, insect and fish plans. `bodyplan` method, `world` schema 28, planned `ecosystem` populations. Species evolve from one sea-dwelling founder by mutation and selection on the same costs ([docs/evolution.md](docs/evolution.md)): lines, niche shifts, extinction, ancestry; Earth converges on the same five plans. The demo scene bakes and draws the plans through the C++ mesher; flyers through the lofted mesher (src/MorphLoft.h: chained axes, feathers as vanes, flight clips). Still to do: food-web coupling between niches.
2b. **Plants from the planet.** [x] Cost model in [docs/plantplan.md](docs/plantplan.md): four vegetation layers (canopy, shrub, ground, aquatic) whose growth forms, sizes and leaf colours follow gravity, wind, aridity, frost, light, spectrum and radiation; Earth's numbers give broadleaf trees, bushes, grass and kelp. `plantplan` method, `world` schema 29, drawn in the demo scene from primitives. Still to do: GLB bake from the plan vector (needs item 5).
2c. **Biomes and food webs.** [x] Climate cells from tilt, orbit, rotation, air, ocean and relief give each planet its biomes ([docs/biomes.md](docs/biomes.md)): vegetation-named kinds, their own plant and animal plans, food webs with densities, seasonal migrations, shore hunting, day/night activity; `biomes` method; the demo scene's sun follows its biome's day and year. The demo scene lays the atlas on its terrain (`src/Landscape.h`, [docs/landscape.md](docs/landscape.md)): latitude, exaggerated relief and the rain shadow give a mosaic with ecotones; ground colour and snow follow the month; plants per biome; the herd sleeps and the hunters keep their own hours; the herd and the flock migrate to their lean-season biome on the map or off its edge and come back. Each biome evolves its own lines ([docs/history.md](docs/history.md)): `history` method, long runs with extinctions and niche takeovers, droughts, eruptions and glaciations that restart evolution, the planet's tree of life; `biomes` with `evolve` draws its animals from it. Still to do: ecosystem populations per biome, the scene drawing evolved lines, `genesis_wild` on the same map.
2d. **Ties, depths and small life.** [x] Pollinators, mutualisms and parasites of every biome ([docs/symbiosis.md](docs/symbiosis.md)), `symbiosis` method; the sea by depth with plankton, reefs and vents ([docs/depths.md](docs/depths.md)), `depths` method; background swarms with a stateless particle sampler ([docs/microfauna.md](docs/microfauna.md)), `microfauna` method. Still to do: draw the swarms and the sea zones in the demo scene; parasites and pollinators inside `ecosystem` populations.
2e. **Real planets.** [~] `exoplanet` method ([docs/exoplanet.md](docs/exoplanet.md)): catalogue values of a real planet (star temperature and luminosity, orbit, mass or radius) give flux, habitable-zone position, kept atmosphere, water, CO2 thermostat, climate, oxygen from photosynthesis under that star, tidal locking and shielding, each marked observed/derived/assumed; the stage of life and the plant, animal and biome plans follow; Earth's astronomy alone gives Earth's air and animals. Still to do: the pre-main-sequence water loss of M dwarfs, flares, stellar brightening over time, a Studio panel to pick a catalogue planet, drawing the result in the demo scene.
3. **C++ mesher.** Port body surfaces from `fauna_mesh.py`/`morphospace/` to C++; match the offline reference within 1 mm on 30 specimens; build meshes at runtime through the engine's procedural geometry path; 2–3 LODs.
4. **Skeleton and gait.** [~] C++ skeleton, skin, UV, materials and GLB with gait clips from any Morphospace plan ([docs/morph-runtime.md](docs/morph-runtime.md)); waiting for the Q1 mesher. Skeleton from the body plan, leg count from `Origins`; procedural gait for 2/4/6/8 legs with foot IK and speed from `Movement`; hook into `engine/animation`. Walk and idle first; gait ladder (trot, gallop/bound, amble, run, hop by load g·M^1/3) with slip-free transitions, jump, climb, dig and legged paddling ([docs/gait.md](docs/gait.md)), flight and swim manoeuvres and Fear/Threat/Curious poses with eye scale keys ([docs/morph-runtime.md](docs/morph-runtime.md)) done; the scenes pick gait, transition, emotion and swim/flight clips by each animal's speed, turn, climb and behaviour (`src/Animate.h`, [docs/gait.md](docs/gait.md#choosing-clips-by-behaviour-srcanimateh-c-only)) in `genesis_scene` and `genesis_wild`. Still to do: wing manoeuvres on a real bird mesh, jump/climb/dig triggered by terrain.
5. **Plants.** [~] Wind, growth and seasons of the plant plans in `src/PlantLife.h` ([docs/plantlife.md](docs/plantlife.md)): sway from the planet's wind load (frequency, lean, gust fronts that travel downwind, leaf flutter) as a per-instance rotation instead of vertex work, years to maturity and self-renewing stands, leaf-out, autumn colour, leaf fall, dry grass, blossom and snow per biome month. The demo scene draws it (wood, foliage and flowers as separate meshes; season as foliage and terrain tint). Terra bridge `src/PlantLifeTerra.h`: the same wind, phenology and grass as TerraWeave's ForestWindState, CanopyPhenology and GrassSpecies. Still to do: drive `genesis_wild`'s Terra forest and meadow with it; port `grow.py` to C++ on `Growth`; size follows ecosystem biomass.
6. **Materials.** Procedural PRISMA textures from `coat`/`web` traits; palette depends on the planet. Method `coat` ([docs/coat.md](docs/coat.md)): cover sizes, colour strategy (biome camouflage, warning, breeding display), pattern, sexual dimorphism and growth with age. Coat tiles per cover and body-painted patterns in the GLB (`morph export`/`genesis_bake --coat`, src/MorphCoat.h). Still to do: scene individuals with sex and age baked with their coats.
7. **Demo scene.** First cut in [examples/scene](docs/scene.md): terrain, sea, grove, a breeding herd with per-individual genes, the solved gait and predators, presets on keys 1–6, gravity on G/H; behaviour of all five niches from their planet plans ([docs/behavior.md](docs/behavior.md)): herding and flight, pack pursuit or ambush, soaring or flapping flyers, schooling swimmers, crawlers. Plants follow the planet's plant plans (item 2b). Creatures are the C++ mesher's bodies of their niche plans with gait clips, baked per founder line and cached on disk; individuals vary by size, legs and coat from their genes without remeshing. Still to do: vegetation zones, on-screen panel, click-to-inspect. Target: terrain with water and vegetation zones; InputFlow panel (gravity, O₂, temperature, seed, “New world”); click a creature to see traits and ancestry; the six [biosphere](docs/biosphere.md) presets.
7a. **Sky and light from the planet.** [~] `src/Sky.h` ([docs/sky.md](docs/sky.md)): star colour from the spectrum, Rayleigh scattering from pressure, temperature and gas mix, scale height from gravity, water haze and orange dust, ground haze; `examples/scene/Atmosphere.h` drives PRISMA's physical sky (sky, clouds where there is water, light shafts through the crowns) and matches sun, ambient and fog to it; AO opt-in (bands on the faceted terrain). Engine side: planet radius, scale heights and dust colour in `PhysicalSky` (AIVERSE PR 591, merged; engine pin `ccb34213`). Still to do: Terra trees with leaf translucency, a frame on real GPUs.
9. **Living world at game scale.** [~] `src/Living.h` ([docs/living.md](docs/living.md)): region streaming with a per-region ledger, warm (formation on a seeded path) and hot (per-animal agent) tiers, thousands of animals around the player in well under 1 ms per tick, reactions to the player from each plan (flight distance, habituation and taming with follow/stay/guard, hunting, predators that stalk and bite), render LOD by projected size. Drawn in `genesis_wild` (examples/scene/WildScene.cpp): 128 m terrain tiles to 900 m, instanced primitive bodies with posed limbs and instanced trees, a player with walk/crouch/feed/strike/orders, drawn as a lofted humanoid with Walk/Run/Idle/Crouch clips (src/MorphHumanoid.h, examples/scene/Player.h); 6x fewer draw calls with instancing, 0.3 ms GENESIS CPU per frame at 2.6k animals. Real bodies from the shared bake cache: index-only skinned LODs (meshoptimizer 30 % / 8 %), one LOD copy per level with the engine's baked animation (baked skinned draws ignore lodLevel), instanced; 57 bodies at x3 add 8 draw calls, LOD copies cut their triangles 9x. Hunting, breeding and domestication change selection ([docs/husbandry.md](docs/husbandry.md)): companions carry genes, `breed` raises young, artificial selection programs with the breeder's equation, domestication syndrome, hunted lines lose share and hunted species grow warier. Riding, packs and draught from the plan and the planet's gravity ([docs/mount.md](docs/mount.md)): carry and pull limits, gaits slowed by load, `ride`/`pack` commands. Social life `src/Social.h` ([docs/social.md](docs/social.md)): leaders and rank, rut and sparring, young at heel and mothers defending them, territories tiling the map, all from mass and the planet's seasons. Memory `src/Memory.h` ([docs/memory.md](docs/memory.md)): herds fear a player who killed one of theirs (kept in the region ledger), forget over a span from body mass, avoid kill sites; packs stop hunting a player who killed a wolf. Ecology as gameplay `src/Ecology.h` ([docs/living-ecology.md](docs/living-ecology.md)): plants, grazers and predators balanced per 128 m cell on the planet's productivity and body masses; shoot out the predators and the grazers eat the forest down; herds and scene trees follow the cells. Plants and ground are drawn by the engine's TerraWeave from plant plans (examples/scene/Terra.h: Arbor trees and shrubs from the nearest botanical preset sized by the plan, leaf colour from the plan, forest chunk streaming thinned by the ecology cells, terrain-pbr ground materials by slope/shore/noise); far animals use a 2.5 % baked LOD instead of boxes. TerraWeave meadow grass coloured by the ground plan (engine fix AIVERSE PR 592). Still to do: non-Arbor plant forms (fronds, alien shapes), stride from the breed's gait, foot IK on terrain, shared textures across LOD copies, a GPU frame measurement on hardware.
9a. **Minds.** [x] Late in evolution the species best able to think may awaken ([docs/sapience.md](docs/sapience.md), `sapience` method): potential from hands, brain room, oxygen, food and society; an upright body with arms; culture stages from tool users to fire keepers and settlers; tools, materials and shelters from the planet; band, camp layout and attitude to the player. Game-level, not science. Still to do: draw the people and their camps in `genesis_wild`, feed back into the ecosystem.
9b. **Performance and platforms.** [~] Quality profiles mobile/low/medium/high/ultra ([docs/quality.md](docs/quality.md), `src/Quality.h`): fixed simulation half (streaming and agent radii, agent cap, density) and a presentation half (LOD thresholds, draw cap, skinned bodies, terrain, trees, shadows, post) adapted to frame time next to the engine's `render::QualityGovernor`; tier picked from the GPU name, threads and memory. Crowd tier ([docs/crowd.md](docs/crowd.md), `src/LivingCrowd.h`): warm herds inside the profile's crowd radius move member by member (grazing, spacing, alarm waves) in 32-bit integers with a GPU twin (`examples/scene/CrowdGpu.h`, Metal/Vulkan/GLES kernel) that is bit-identical to the CPU, checked by `genesis_crowd_gpu`. Mesh residency ([docs/streaming.md](docs/streaming.md), `src/Residency.h`): real bodies load when wanted on screen, largest first, under the profile's memory budget, and unload when idle. Still to do: background GLB loading, async GPU readback, Windows/Linux parity.
10. **Multiplayer.** [~] Deterministic lockstep for the living world (`src/Sync.h`, [docs/multiplayer.md](docs/multiplayer.md)): ticket, quantised inputs, digest exchange with the first diverging tick, catch-up by input log or state snapshot, rollback with input prediction, one player and own companions per peer in `Living.h`, two-process TCP demo (`examples/netplay`). Still to do: the same loop inside the genesis_wild window, a relay for more than two peers, resending inputs to a joiner.
8. **Checks.** Same seed → same world and mesh hashes in modes 0 and 1; time budget reported in CI; glTF Validator; demo builds on two platforms.
10. **Voices and sounds.** [x] `voice` method ([docs/voice.md](docs/voice.md)): calls, alarms, threats, footsteps and wingbeats from body size, anatomy, gravity and the medium (speed of sound, density, impedance, absorption); dense air lower and louder, thin air quieter and duller, vacuum silent, sea animals call in water. Integer synth layers in the engine's `audio.json` format plus WAV export (`genesis_voice`); the engine's synth renders them like the integer PCM. Still to do: hook kits into the demo scene's herd and `genesis_wild`, per-individual pitch from genes.

**Exit:** all slice criteria met and a 60-second demo video recorded.

## Stage 2 · Designer control and MCP (≈2 weeks)

- [x] Planet panel in Studio ([docs/studio.md](docs/studio.md)): sliders for the planet, every step re-runs `world` (cached) and redraws the five animal and four plant plans with what changed; draft 3D mesh of the selected animal on a background worker, cached by plan vector; “Populate map” (`genesis_populate`). Checked headless; live Studio check on macOS pending.
- [x] Studio tools: evolution timeline with rewind, designer interventions (pin a species, introduce a mutation, move a population), planet catalog, saved worlds, shareable world codes and a world from a description (keyword draft + the Studio agent) ([docs/studio.md](docs/studio.md), [docs/evolution.md](docs/evolution.md)). Checked headless.
- [x] Agent populates a world from a text description: skill section + `genesis_populate` (population plan per niche and layer for a map area, saved into the project).
- Constraints: role, size range, leg count, “not scary”; report when the planet rules them out.
- Style presets (realistic, cartoon, alien) over the same genes.
- Lock a species into the project file so regeneration keeps it.
- Edit one trait and see whether the species survives.
- MCP tools `genesis.world`, `genesis.species`, `genesis.lock` for the AIVERSE agent, listed in the engine skill catalog.
- [~] Export a species as a plain asset (mesh, skeleton, animations, material): `genesis_export` ([docs/export.md](docs/export.md)) writes engine-ready GLB for Blender, Unity and Unreal, one species or a whole world; checked in Blender headless and the glTF Validator. USD/USDZ (`--usdz`, UsdSkel) checked by the OpenUSD validators. Still to do: import checks in Unity and Unreal.

**Exit:** someone who does not code gets three species for given roles and style into their scene in 5 minutes.

## Stage 3 · External check (alongside stage 2)

- 60–90 s video: one population on six planets, from sliders to living creatures.
- Updated AIVERSE site page and gallery.
- Feedback from 3–5 teams making procedural-world games.
- One small game prototype on GENESIS. *Done in 0.1.0: [Field Guide](examples/game/README.md).*
- SDK release: licence (Apache-2.0), versioned API with schema pins ([docs/api.md](docs/api.md)), developer guide ([docs/guide.md](docs/guide.md)), CI on GitHub Actions. *SDK 0.1.0 done; 1.0 once `world` and the C++ body generator are stable.*

**Exit:** 5–10 concrete requests from outside users that shape the next plan.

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
