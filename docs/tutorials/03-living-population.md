# 3 · A living population

Goal: run a population of one niche that breeds, mutates and is selected, and read its genes and
body vectors. Full program: [03_living_population.cpp](../../examples/tutorials/03_living_population.cpp).

```cpp
const auto eco = tutorial::call("ecosystem",
    R"({"schema":"genesis.ecosystem/2","seed":"tutorial","niche":"grazer",
        "capacity":32,"windows":2048,"renewable":true,"peak_J":160,"every":512})");
```

- `niche` starts the founders at this planet's grazer plan; add planet keys (`temperatureC`, …)
  to change the planet.
- `capacity` is the maximum population, `windows` the number of simulation steps, `peak_J` the food.
- The reply is deterministic: same request, same population.

```text
niche grazer, mean genome: size=146 armor=145 limbs=130 sensors=127 collector=154 fecundity=92 hue=113 pattern=93
  line seed 3858474047: 27 individuals
```

`form` is the mean genome and `lines` the surviving founder lines, each with `genes`, `count` and a
`vector` in the `morphospace/1` format. Hand a vector to the C++ body generator to get a skinned,
textured GLB with walk clips:

```sh
"$BUILD_ROOT/genesis/morph" export vector.json 7 - grazer.glb --gait
```

or draw it your own way. With `"individuals":true` every individual carries its own form, which is
how the [demo scene](../scene.md) gives each animal in a herd its own proportions and coat.

Next: [climate and biomes](04-climate-and-biomes.md). Also useful: [ecosystem.md](../ecosystem.md) for every key, [gait.md](../gait.md) for walk
cycles on your own rigs, [world.md](../world.md) for designer briefs.
