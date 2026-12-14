# GENESIS tutorials

Short, runnable steps from the first call to a living, evolving planet with a mind of its own. Each page has a program in
[examples/tutorials](../../examples/tutorials) that CTest builds and runs in both numeric modes
(`tutorial01_first_planet_0` …), so the code on these pages always works with this SDK version.

1. [Your first planet](01-first-planet.md): one `world` call, read body plans, plants and species.
2. [Another world](02-another-world.md): change the physics with `bodyplan` and watch the fauna follow.
3. [A living population](03-living-population.md): `ecosystem` breeds, mutates and selects a niche.
4. [Climate and biomes](04-climate-and-biomes.md): `biomes` splits a planet into places with their own life and seasons.
5. [Deep time](05-deep-time.md): `history` runs evolution in every biome, with catastrophes and a tree of life.
6. [Looks and sound](06-look-and-sound.md): `coat` and `voice` make animals fit their place and their air.
7. [Hidden life](07-hidden-life.md): `symbiosis`, `depths` and `microfauna` cover partners, parasites, the deep sea and swarms.
8. [Minds](08-minds.md): `sapience` finds who could become a people and what culture they reach.

Then: the [documentation map](../README.md) for every system, the [developer guide](../guide.md) for the full picture, [api.md](../api.md) for versions
and schema pins, and two example games, [Field Guide](../../examples/game/README.md) (explore a
planet) and [Terraformer](../../examples/terraformer/README.md) (tune a planet to get the fauna asked for).

To run a tutorial program yourself after building the SDK (developer guide, section 7):

```sh
"$BUILD_ROOT/genesis/tutorial01_first_planet_0"
```
