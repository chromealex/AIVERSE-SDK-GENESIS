# GENESIS public API · SDK 0.1.0

This page is the compatibility contract of the `genesis` plugin. The table below is checked by
CTest (`api_0`, `api_1`): it must match `src/Api.h` and the schema every method actually returns.
For a first integration read the [developer guide](guide.md); per-method details are linked below.

## Versions

- **SDK version** (`0.1.0`, semantic versioning) is in `plugin.json`, in `src/Build.h` and in the
  reply of the `api` method. While the version starts with `0.`, a minor release (`0.2.0`) may
  remove a *legacy* method; patch releases never change a reply.
- **Build** (`0.1.0+3f9c1a0b7d52`, `build` in the reply of `api`, `save::build()` in C++) is the SDK version
  with a hash of the sources in `src/`. The version changes with releases only, the build with every edit;
  [saves and network sessions](saves.md#build-ids) use it.
- **Reply schema** is per method. Each reply carries it in `"schema"` (an integer, or a tag such as
  `"morphospace/1"`). A schema is raised whenever an existing reader could notice the change:
  a field removed, renamed, retyped or given a new meaning, or a request key that becomes required.
  Adding an optional field may keep the schema.
- **Oldest** is the oldest schema whose readers still read the current reply correctly (every change
  since was additive). A caller written against any schema from *oldest* to *schema* keeps working.
- **Floor** is the oldest schema a caller may pin at all. It equals *oldest* unless a breaking change
  shipped a migration (see [Migrations](#migrations)); `api` returns it for every method.
- **Engine revision**: the SDK is built and tested against one AIVERSE commit, pinned in
  `engineRevision` of [src/Api.h](../src/Api.h) and returned by `api` as `engine`.

## Stability

| Level | Promise |
|---|---|
| stable | Changes follow the schema rules above and are listed in [CHANGELOG.md](../CHANGELOG.md). Breaking changes raise the schema; the previous layout is not served side by side. |
| experimental | May change in any release, schema still raised. Use for tools and previews, not for shipped games. |
| legacy | Frozen first-generation experiments, kept so old recipes and offline bakes keep working. `world` covers them. No new fields; may be removed in a minor release while the SDK is `0.x`, announced one release ahead in the changelog. |

## Methods

| Method | Schema | Oldest | Stability | What it returns |
|---|---|---|---|---|
| `api` | 1 | 1 | stable | SDK version, licence, engine pin and this table |
| `world` | 30 | 29 | stable | a planet, its species for a designer brief, body plans and plant plans ([world.md](world.md)) |
| `bodyplan` | 2 | 1 | stable | five animal body plans derived from the planet ([bodyplan.md](bodyplan.md)) |
| `plantplan` | 1 | 1 | stable | four plant layers derived from the planet ([plantplan.md](plantplan.md)) |
| `biomes` | 1 | 1 | stable | biomes by latitude, food webs, seasons and day/night ([biomes.md](biomes.md)) |
| `exoplanet` | 1 | 1 | experimental | a real planet from catalogue values: derived air, climate, water and what lives there, at any age, with reasons and sources ([exoplanet.md](exoplanet.md)) |
| `history` | 1 | 1 | experimental | evolution inside every biome, catastrophes and the planet's tree of life ([history.md](history.md)) |
| `atlas` | 1 | 1 | experimental | the planet's possible flora and fauna as one tree of life: every species with its plan, mesh vector and the reasons for each trait, from the planet's numbers and sources ([atlas.md](atlas.md)) |
| `voice` | 1 | 1 | experimental | calls, steps and wingbeats of the five animals from body and air, with an `audio.json` bank ([voice.md](voice.md)) |
| `symbiosis` | 1 | 1 | experimental | pollination, mutualisms and parasites of every biome ([symbiosis.md](symbiosis.md)) |
| `depths` | 1 | 1 | experimental | the sea of every marine biome by depth: zones, plankton, reefs, vents ([depths.md](depths.md)) |
| `microfauna` | 1 | 1 | experimental | background swarms of every biome for particles: insects, fireflies, sea sparkle, krill ([microfauna.md](microfauna.md)) |
| `sapience` | 1 | 1 | experimental | the late-evolution people of the planet, if any: body, tools, shelters, camp ([sapience.md](sapience.md)) |
| `coat` | 1 | 1 | experimental | coat, colour strategy, pattern, sexual dimorphism and growth of one animal ([coat.md](coat.md)) |
| `wildlife` | 1 | 1 | experimental | generated animals of the planet: up to thirty kinds with sizes and climates, any of them as a skinned, painted `.glb` ([wildlife.md](wildlife.md)) |
| `wildflora` | 1 | 1 | experimental | generated plants of the planet: trees, shrubs, herbs and plants of the shore with sizes and climates, any of them as a painted `.glb` ([wildlife.md](wildlife.md)) |
| `ecosystem` | `genesis.ecosystem/2` | 2 | stable | an evolving ECS population with per-individual genes ([ecosystem.md](ecosystem.md)) |
| `gait` | 1 | 1 | stable | procedural walk and idle clips for any legged rig ([gait.md](gait.md)) |
| `morphospace` | `morphospace/1` | 1 | experimental | the snapshot the body generator reads ([morphospace.md](morphospace.md)) |
| `simulate` | 1 | 1 | legacy | trait distributions of one lineage ([model.md](model.md)) |
| `generate` | 1 | 1 | legacy | morph target weights ([model.md](model.md)) |
| `anatomy` | 2 | 2 | legacy | morph weights plus profile stations ([morphology.md](morphology.md)) |
| `grow` | 3 | 3 | legacy | tree growth recipe ([growth.md](growth.md)) |
| `biosphere` | 4 | 4 | legacy | one tree population in a producer–grazer–predator community ([biosphere.md](biosphere.md)) |
| `fauna` | 5 | 5 | legacy | a grazer from a common ancestor ([fauna.md](fauna.md)) |
| `origins` | 6 | 6 | legacy | consumer body plan ([origins.md](origins.md)) |
| `physiology` | 7 | 7 | legacy | `origins` plus organs and movement ([physiology.md](physiology.md)) |

## Pinning a schema

Add `"schema"` to any request to say which reply layout your code reads:

```json
{"preset":"earth","seed":7,"schema":29,"creatures":[{"role":"grazer"}]}
```

If the pin is within *oldest*..*schema*, the key is removed and the call is answered exactly as
without it. Between *floor* and *oldest* the reply is migrated down to the pinned layout. Otherwise the call fails with a message naming both versions, for example
`genesis world: caller pinned schema 27, this SDK 0.1.0 replies with schema 30 (compatible from 29); see docs/api.md`.
A failed pin is always better than a reply your code silently misreads, so shipped games should pin.
Tagged schemas accept either the tag (`"morphospace/1"`) or its number (`1`).

## Migrations

A breaking change to a stable method must not strand games that pinned the old layout. The rule:

1. Raise the schema and set *oldest* to it (old readers would misread the new reply).
2. In the same pull request add a `Step` to `src/Api.h`: a function that turns a reply of the new
   schema into the old layout (drop new fields, rename back, convert units). Steps chain, so a
   pin several versions back walks down one step at a time.
3. Say in [CHANGELOG.md](../CHANGELOG.md) until which release the step is kept (at least one minor
   release). Removing it raises *floor*.

The pinned caller then gets exactly the layout it was written for, with `"schema"` set to its pin.
`tests/Api.cpp` checks chaining, gaps and pins at the floor. No step is registered in 0.1.0: every
schema change so far was additive.

## The `api` method

`api` takes `{}` and never fails:

```json
{"schema":1,"method":"api","sdk":"0.1.0","build":"0.1.0+3f9c1a0b7d52","license":"Apache-2.0",
 "engine":"457c17a8dde1e58f26870d20b3f4fac95cddc85a",
 "methods":[{"name":"api","schema":1,"oldest":1,"floor":1,"stability":"stable"},
            {"name":"ecosystem","schema":2,"oldest":2,"floor":2,"stability":"stable","tag":"genesis.ecosystem/2"}, …]}
```

Call it once at start-up to fail early with a clear message, as the [example game](../examples/game/README.md) does.

## Conventions every method follows

- **Requests** are one JSON object. Unknown keys are rejected with `Unknown or invalid parameter: <key>`;
  numbers are integers in the unit their name says (`gravityMilliG`, `oxygenPermille`, `rainMm`,
  `carbonDioxidePpm`, `temperatureC`). Size limits: 1024 bytes of planet keys, 4096 bytes for `world`
  with a brief, 256 KiB for `gait` and `morphospace`.
- **Replies** are JSON, integers in named units (`lengthMm`, `massMg`, `cycleUs`), colours as linear
  RGB floats in `[0, 1]`.
- **Errors** arrive as `Result.ok == false` with a readable `Result.error`; a call never throws into
  the host.
- **Determinism**: the same request gives a byte-identical reply on every run and machine within one
  numeric mode (deterministic Fixed, `AIVERSE_NUMERIC_FLOAT=0`, or float, `=1`). Both modes are tested;
  replies may differ between the two modes where a simulation step rounds differently.
- **Threading**: replies come through the engine plugin bridge (`plugins::call`, delivered on
  `plugins::pump()`), like every AIVERSE plugin.

## For contributors

Changing a reply: update the method, its row in `src/Api.h`, the table above and
[CHANGELOG.md](../CHANGELOG.md) (section *Unreleased*) in the same pull request. Raise `oldest` only
when the change breaks readers of the older schemas, and then add a migration step. New optional
request keys need only a changelog line. `tests/Api.cpp` fails, naming the method, when the table,
the replies and this page disagree.
