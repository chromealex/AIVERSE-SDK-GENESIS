# Changelog

All notable changes to the GENESIS SDK. Versions follow [semantic versioning](https://semver.org);
reply schemas and stability levels are defined in [docs/api.md](docs/api.md).
Add new entries under **Unreleased**; released sections are frozen (0.1.0 is tag `v0.1.0`, commit `0591828`).

## Unreleased

### Added
- `exoplanet` method (experimental, schema 1, [docs/exoplanet.md](docs/exoplanet.md)): a real planet from
  catalogue values (star, orbit, mass, radius) gets its air, climate, water, oxygen and spin from
  planetary physics, each number marked observed/derived/assumed, then its stage of life, plant and
  animal plans and biomes; catalogue of 15 measured planets (`src/ExoplanetCatalog.h`); CLI
  `genesis_exoplanet`. `DetMath.h` gains portable `log` and `pow`.
- Schema migrations: `Step`s in `src/Api.h` serve pins below a method's `oldest` by converting the
  reply down; `api` rows carry `floor`, the oldest schema a caller may pin. Tagged schemas accept
  any version of their family (`"genesis.ecosystem/1"`) within the floor.
- Tutorials ([docs/tutorials](docs/tutorials/README.md)) with programs checked by CTest
  (`tutorial01_first_planet_*`, `tutorial02_another_world_*`, `tutorial03_living_population_*`).
- Second example game *Terraformer* ([examples/terraformer](examples/terraformer/README.md)),
  CTest `terraformer_0`, `terraformer_1`.
- `world` request keys `timeline`, `atEpoch`, `interventions` (#31): evolution timeline, rewind and
  designer interventions; reply `evolution.timeline`, `evolution.events`. Additive, schema 30 unchanged.
- Plant life (#34, `src/PlantLife.h`), Studio planet window, catalog and world codes (#35, #38).
- `symbiosis` method (schema 1, experimental, #32): pollination, mutualisms and parasites of every biome ([docs/symbiosis.md](docs/symbiosis.md)).
- `depths` method (schema 1, experimental): the sea of every marine biome by depth, with plankton, reefs and vents ([docs/depths.md](docs/depths.md)).
- `microfauna` method (schema 1, experimental): background swarms of every biome with a C++ particle sampler ([docs/microfauna.md](docs/microfauna.md)).
- `voice` method (schema 1, experimental): calls, alarms, threats, steps and wingbeats of the five animals from body size, anatomy, gravity and the medium; an `audio.json` bank for the AIVERSE synth and WAV export with `genesis_voice` ([docs/voice.md](docs/voice.md)).
- `sapience` method (schema 1, experimental): a sapient species late in evolution, with an upright body, tools, fire, shelters and camps from the planet ([docs/sapience.md](docs/sapience.md)).
- `history` method (schema 1, experimental): lines evolve inside every biome, disperse between neighbours, die out and take niches over; droughts, eruptions and glaciations restart evolution; the reply carries the planet's tree of life, a chronicle and a timeline ([docs/history.md](docs/history.md)).
- `biomes` takes `"evolve":true` (with `seed`, `epochs`, `events`): each biome's animals are its own evolved lines, with a new `line` field. Additive; schema stays 1.
- `genesis_export` tool (#48): species and whole worlds as GLB (and USD/USDZ with `--usdz`) for Blender, Unity and Unreal, with named bones and materials, origin on the ground, clips and a manifest; plants as static meshes ([docs/export.md](docs/export.md)).
- `coat` method (schema 1, experimental, #36): cover, camouflage/warning/display colours, pattern, sexual dimorphism and growth with age ([docs/coat.md](docs/coat.md)).
- Hunting, breeding and domestication (#33), riding and draught animals (#45), Studio world from a description (#41), seasons of plants in the demo scene (#46); see their docs and STATUS.md.
- Coats on exported bodies: `morph export --coat` and `genesis_bake --coat` paint the `coat` reply as vertex colours and add 128x128 cover tiles (fur, feathers, scales, chitin, plates, shell, skin, down); CTest `morph_coat`. `coat` fur colours now use linear melanin albedos and pattern spacing follows the pattern kind (values only, schema 1).

### Changed
- Engine pin raised to AIVERSE `e7d70775` (TerraWeave meadow blades no longer render black, AIVERSE PR 592); `genesis_wild` draws the plan-coloured meadow grass by default (`GENESIS_WILD_MEADOW=0` for the classic grass).
- Engine pin raised to AIVERSE `ccb34213` (physical sky for other planets, AIVERSE PR 591); `api` reports it as `engine`. The demo scenes now get the planet's radius, scale heights, dust colour and ground albedo in PRISMA's physical sky, and `genesis_scene` turns the sky on by default.

## 0.1.0 · 2026-12-14

First versioned release of the SDK.

### Added
- `api` method (schema 1): SDK version, licence, engine pin and every method with its schema,
  oldest compatible schema and stability.
- Schema pins: any request may carry `"schema"`; a pin outside the method's compatible range fails
  with a message naming both versions.
- Licence: Apache-2.0 (`LICENSE`, `NOTICE`); the packaged plugin adds both to the app's notices.
- Developer guide ([docs/guide.md](docs/guide.md)) and API contract ([docs/api.md](docs/api.md)).
- Example game *Field Guide* ([examples/game](examples/game/README.md)) with CTest `game_0`, `game_1`.
- GitHub Actions CI: build and the default CTest suite in both numeric modes.

### Also in 0.1.0
- `biomes` method (schema 1, #25): biomes, food webs, seasons and day/night from the planet ([docs/biomes.md](docs/biomes.md)).

### Changed
- Body plans evolve by mutation and selection (#21): `bodyplan` schema 2 adds `seed`, `epochs`,
  `origin`, `line`, `ancestry`, `evolution`; `world` schema 30 adds `evolution` and the same plan
  fields; `ecosystem` takes `evolutionSeed` / `evolve` and returns `evolution`. All additive: pins of
  `world` 29 and `bodyplan` 1 are still accepted.

### Schemas at this release
Stable: `world` 30 (readers of 29 still work), `bodyplan` 2 (readers of 1 still work), `plantplan` 1, `biomes` 1, `ecosystem` `genesis.ecosystem/2`, `gait` 1.
Experimental: `morphospace` `morphospace/1`. Legacy: `simulate` 1, `generate` 1, `anatomy` 2,
`grow` 3, `biosphere` 4, `fauna` 5, `origins` 6, `physiology` 7.
