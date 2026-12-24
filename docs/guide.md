# Developer guide · GENESIS SDK 0.1.0

GENESIS is an AIVERSE plugin that grows a planet's life from its physical parameters. You give it
gravity, temperature, light, air, ocean and a short designer brief; it answers with the species that
evolved there: body plans for each animal niche, plant layers, populations with genes, and walk
cycles. Earth parameters give recognisable Earth animals; other planets give their own fauna.

This guide takes you from an empty game project to creatures on screen. Step-by-step
[tutorials](tutorials/README.md) come with programs that the test suite runs. The contract
(versions, schemas, stability, migrations) is in [api.md](api.md); two complete small games are
[Field Guide](../examples/game/README.md) and [Terraformer](../examples/terraformer/README.md). Every
system and the page that describes it is listed in the [documentation map](README.md).

## 1. Install

**Fastest start: copy the [game template](../templates/planet-game/README.md).** It is a small
standalone C++ game (one CMake file, one source file) that asks for a planet, bakes its plants and
animals into animated bodies and lets them live around the player. Every step below is in it.

The plugin lives in your game project as a folder. A C++ game compiles its sources (`src/*.cpp`, as
`plugin.json` lists) into the executable, as the template's CMakeLists.txt does; a data-driven
project built by `aiversebuild` lists it in `game.json`. It is tested against one AIVERSE engine
commit, pinned in [src/Api.h](../src/Api.h) (`engineRevision`): check the engine out at that commit.

```sh
# 6 MB, docs/package.md
git clone --depth 1 --filter=blob:none --no-checkout https://github.com/chromealex/AIVERSE-SDK-GENESIS.git plugins/genesis
git -C plugins/genesis show HEAD:tools/package/sdk.txt | git -C plugins/genesis sparse-checkout set --no-cone --stdin
git -C plugins/genesis checkout
```

```json
{"plugins":{"genesis":{}}}
```

These commands bring the [light SDK](package.md): the code, the template and the guides, without the site and its
pictures (2 GB). The second block goes into `game.json`. The plugin has no external dependencies; its licence
(Apache-2.0) and notice are added to your app's `plugin-notices.txt` automatically. The site, its scene and their
models in the same repository are not part of the SDK and may not be used commercially ([LICENSE](../LICENSE)).

## 2. First call

All methods go through the engine plugin bridge. A call is asynchronous: the callback runs on a later
`plugins::pump()`, which the AIVERSE platform loop does every frame.

```cpp
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"

namespace json = aiverse::plugins::json;

void populate() {
    // Pin the reply layout this code reads: a future SDK that changes it fails loudly instead.
    const char* request = R"({"preset":"earth","seed":7,"schema":29,
        "creatures":[{"role":"producer"},{"role":"grazer"},{"role":"predator"}]})";
    aiverse::plugins::call("genesis", "world", request, [](const aiverse::plugins::Result& r) {
        if (!r.ok) { /* r.error says what was wrong with the request */ return; }
        const auto world = json::parseOr(r.data);
        for (const auto& plan : world["bodyPlans"].arr) {
            if (!plan["viable"].boolean()) continue;            // this niche is empty on this planet
            spawnSpecies(plan["niche"].str(),                   // grazer, predator, flyer, crawler, swimmer
                         plan["lengthMm"].i64() / 1000.0,       // body length, metres
                         plan["legPairs"].i64(),
                         plan["color"]);                        // linear RGB
        }
    });
}
```

Optionally call `api` first (it takes `{}`) and check that the `world` row's `oldest`..`schema`
range contains the schema you pin; [Expedition.h](../examples/game/Expedition.h) has a ten-line
`compatible()` you can copy.

## 3. What to read from a planet

| You want | Call | Read |
|---|---|---|
| Which animals live here and what they look like | `world` or `bodyplan` | `bodyPlans[]`: `niche`, `viable`, `description`, `skeleton`, `cover`, `legPairs`, `wingPairs`, `finPairs`, sizes in mm, `color`, `accent`, `vector` (input of the body generator) |
| Which plants grow, how tall, what colour | `world` or `plantplan` | `plantPlans[]`: `layer`, `heightMm`, `crownMm`, `leafColor`, `coverPermille` |
| Named species for a designer brief | `world` | `creatures[]`: `role`, `name`, `sizeMm`, `scaryPermille`, `traits`, `look`, `form` |
| A living population that breeds and evolves | `ecosystem` with `"niche"` | individuals with `genes` and the body `vector` of each lineage ([ecosystem.md](ecosystem.md)) |
| Walk and idle animation for your rig | `gait` | clips `Walk`, `WalkRootMotion`, `Idle` as quaternion keys ([gait.md](gait.md)) |
| Places on the planet: biomes, food webs, seasons, migrations | `biomes` | `climate`, `bands[]`, `biomes[]` with `kind`, `plants`, `animals`, `foodWeb`, `links[]` ([tutorial 4](tutorials/04-climate-and-biomes.md)) |
| A history to tell: epochs, catastrophes, the tree of life | `history` | `events[]`, `biomes[].species`, `tree[]`, `timeline` ([tutorial 5](tutorials/05-deep-time.md)) |
| What an animal's coat looks like here, by sex and age | `coat` | `coat.strategy`, `palette`, `markings`, `phenotype`, and a `vector` with the coat applied ([tutorial 6](tutorials/06-look-and-sound.md)) |
| How animals sound in this air | `voice` | `kits[]` per niche and `audio` in the engine's `audio.json` format ([tutorial 6](tutorials/06-look-and-sound.md)) |
| Partners, parasites, the deep sea, swarms | `symbiosis`, `depths`, `microfauna` | ties per biome, depth zones per sea, swarms per biome ([tutorial 7](tutorials/07-hidden-life.md)) |
| A people of this planet | `sapience` | `candidates[]` and `mind` with `culture` and `tools` ([tutorial 8](tutorials/08-minds.md)) |

Game-side systems (herds at game scale, social life, memory, hunting and domestication, mounts, quality
profiles, streaming, sky) are C++ headers you include, not plugin calls. The
[documentation map](README.md) lists every one with its page.

Planet keys are the same for every method that takes a planet: start from a `preset` (`earth`,
`superEarth`, `ocean`, `redStar`, `locked`, `alteredAir`) and override any key, e.g.
`{"preset":"earth","gravityMilliG":1800,"temperatureC":30}`. Each parameter moves the result
smoothly; there is no lookup by preset name. The full key list is in [world.md](world.md).

## 4. From plans to meshes

Four ways, from quickest to richest:

1. **Primitives** sized and coloured from the plan, as the [example game](../examples/game/README.md)
   and the [demo scene](scene.md) do. Good for prototyping and for distant LODs.
2. **Game kit** ([`src/Kit.h`](../src/Kit.h), used by the [template](../templates/planet-game/README.md)):
   `kit::read` turns a `world` reply into C++ plans, `kit::bakeAnimal` / `kit::bakePlant` build a
   skinned GLB with every clip the behaviour uses: animals as one smooth skin with filleted joins in
   0.3-1.5 s (blended mesher; `smooth=false` gives the 10-100 ms lofted tubes), trees and bushes with leaf
   clumps so their crowns read from afar. Animals come in the coat this planet gives them and with a face
   (`kit::Look`), `kit::bakePlayer` adds a human figure. `kit::species` and `kit::config` start a `living::World`,
   `kit::Animator` picks the clip for each animal; `kit::Game` ([`src/KitGame.h`](../src/KitGame.h)) adds weather, fire,
   villages, quests and riding. Bake at load time or on a worker thread.
   `kit::populate` swaps the five plans for the [generated animals](wildlife.md) of the planet, up to thirty kinds,
   and `kit::flourish` the plants, several kinds a layer.
3. **C++ body generator** (`src/Morph*.h`, CLI `morph export <vector> <seed> - out.glb --gait`):
   plan vector to skinned, UV-mapped, textured GLB with gait clips. Runtime-ready but still
   experimental: see [morph-runtime.md](morph-runtime.md) for what passes quality checks.
4. **Offline bake** in Python (`examples/world.py`, `examples/bake.py`): photoreal GLB and PNG from
   the 30 CC0 source models ([model.md](model.md)). Run at build time, ship the assets.

## 5. Numeric modes and determinism

AIVERSE builds in a deterministic Fixed mode (`AIVERSE_NUMERIC_FLOAT=0`, lockstep multiplayer,
replays) or a float mode (`=1`). GENESIS runs in both: within one mode the same request gives the
same bytes on every machine, so a seed is a save game. The test suite runs every check in both modes.
Do not mix replies from the two modes in one networked session. For multiplayer, `src/Sync.h` runs the living world in lockstep
from player inputs alone ([multiplayer.md](multiplayer.md)); game-side code that must stay in step calls `dmath::`
(`src/DetMath.h`) instead of `std::sin`, `std::exp` and friends.

### Saving the game

`src/Save.h` writes the living world, the realm, the quests and your own structs into a file that later builds of
the SDK still read; `World::snapshot()` is for the same build only. Keep the reply of `world` in the save: another
SDK may answer the same request with other animals. Code and rules: [saves.md](saves.md).

## 6. Designer and agent tools

- **AIVERSE Studio**: the Studio plugin in `studio/` gives the Studio agent `genesis_world` and
  `genesis_world_options` ([studio.md](studio.md)); the skill [genesis-world](../skills/genesis-world/SKILL.md)
  turns a plain description into a `world` request.
- **Export**: `genesis_export` writes species and whole worlds as GLB, USD or USDZ for Blender, Unity and
  Unreal ([export.md](export.md)).
- **Demo scene**: `examples/scene/run.sh` shows a whole planet with every niche alive ([scene.md](scene.md)).

## 7. Building and testing the SDK itself

```sh
git clone https://github.com/chromealex/AIVERSE "$AIVERSE_ROOT"
git -C "$AIVERSE_ROOT" checkout "$(grep -oE '[0-9a-f]{40}' AGENTS.md | head -1)"
cmake -S . -B "$BUILD_ROOT/genesis" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT/genesis" -j
ctest --test-dir "$BUILD_ROOT/genesis"
```

Finish the changes in one branch and squash the PR into `main`. Each push to `main` starts
[one Linux CI job](../.github/workflows/ci.yml) covering both numeric modes. A newer push cancels
the previous run if it is still active. PR updates and integration branch pushes run no automatic tests.

For the cross-platform comparison, select [Platforms](../.github/workflows/platforms.yml) in GitHub Actions
and choose **Run workflow**. It checks Linux, macOS and Windows and compares deterministic outputs byte for byte.

To try any method from a shell, `specimens0` calls it and prints the reply:

```sh
"$BUILD_ROOT/genesis/specimens0" '{"preset":"locked"}' --biomes
```

## 8. Troubleshooting

| Error | Meaning |
|---|---|
| `Unknown GENESIS method` | the method name is wrong or the plugin is older than your code; call `api` |
| `genesis <method>: caller pinned schema …` | your code was written for another reply layout; see [CHANGELOG.md](../CHANGELOG.md) |
| `Unknown or invalid parameter: <key>` | a typo or a key the method does not take |
| `Expected a JSON object up to 1024 bytes` | planet keys too long, or not a JSON object |
| `Expected integer parameter` | every planet value is an integer in the unit of its name |
| a niche with `viable: false` | nothing can live in that niche on this planet; that is a result, not an error |
| a catalogue planet with no animals | many real planets are `barren` or `plants-only` at their measured age; try `"atAgeGyr"` or `"atmosphere":"retained"` next to `"planet"` |
| `kit::read`: `world reply schema N` | pin `"schema":30` (or 29) in the `world` request the kit reads |

## Limits

Listed per method in its document and in [STATUS.md](../STATUS.md). The main ones today: the C++
body generator does not yet pass every quality check (Q1), the predator species in `world.creatures`
still uses the deer recipe for its offline bake, and the plugin returns numbers only: meshes come from
one of the three paths above.
