# Terraformer · a puzzle game on the GENESIS SDK

Each level asks for animals with given traits: grazers on six legs, a predator with no legs, flyers
that glide on skin, a sea of armed swimmers under a dim star. You do not draw them. You set the
planet's gravity, temperature, oxygen, pressure, starlight and radiation, press **Evolve**, and
GENESIS derives the fauna that planet would grow. Meet every goal in as few presses as you can.

![Terraformer, level 4](../../docs/images/terraformer.jpg)

## Play

```sh
export AIVERSE_ROOT=…                     # AIVERSE checkout at the pin in src/Api.h
examples/terraformer/run.sh               # level 1
examples/terraformer/run.sh 4             # start at level 4
```

| Input | Action |
|---|---|
| sliders | planet parameters (Earth at start) |
| E or the Evolve button | derive the fauna for the current planet (one press) |
| N / B | next / previous level |
| R | restart the level |

Three stars at par, two up to twice par, one after that.

| Level | Goal |
|---|---|
| Six legs | grazers with three leg pairs |
| Cold blood | cold-blooded grazers at least 1.1 m long |
| Armoured herd | six-legged grazers in armour plates |
| Serpent | a limbless predator |
| Gliders | flyers on skin membranes |
| Giant birds | flyers with a trunk at least 34 cm long |
| Dark sea | cold-blooded grazers, swimmers with arms |

## How it uses the SDK

Only through the public API ([docs/api.md](../../docs/api.md)): `api` once to check that `bodyplan`
still reads as schema 1, then one `bodyplan` call per press with `"schema":1` and the six planet
keys. Goals test the reply's fields (`cover`, `thermo`, `legPairs`, `lengthMm`, `description`,
`viable`). [Tutorial 2](../../docs/tutorials/02-another-world.md) explains why the planet changes
the animals.

| File | What |
|---|---|
| [Terraformer.h](Terraformer.h) | levels, goals, scoring, the planet request; no renderer |
| [Terraformer.cpp](Terraformer.cpp) | window: Renderer3D + PRISMA, ImGui sliders, InputFlow keys |
| [../../tests/Terraformer.cpp](../../tests/Terraformer.cpp) | CTest `terraformer_0/1`: Earth solves nothing, every level has a one-press solution, grazers shrink steadily with gravity |

## Limits

Bodies are primitives from each plan's size, legs, cover and colour (not the C++ body generator);
crawlers are drawn at least 25 cm long; six of the planet's parameters are exposed, the rest stay
at Earth values; the HUD uses ImGui's built-in Latin font.
