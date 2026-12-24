# Field Guide · a small game on the GENESIS SDK

You land on a planet with one local day to fill a field guide: observe every animal species that
evolved there without getting caught by its predators. GENESIS grows a different fauna on every
planet, so every planet is a different game: heavy worlds slow you down and breed six-legged
grazers, a red star gives scaly animals, an ocean world gives a big lake full of swimmers.

![Field Guide on Earth](../../docs/images/game.jpg)

## Play

```sh
export AIVERSE_ROOT=…                 # AIVERSE checkout at the pin in src/Api.h
examples/game/run.sh                  # earth, seed 7
examples/game/run.sh redStar 3        # another planet and seed
examples/game/run.sh --capture shot.png --frames 600   # autopilot, save frame 600, exit
```

The first build compiles the engine runtime (about 7 minutes on 4 cores), later runs start at once.

| Key | Action |
|---|---|
| WASD / arrows | walk |
| 1 … 6 | planet: earth, superEarth, ocean, redStar, locked, alteredAir |
| N | new seed (same planet, another landing) |
| R | restart |
| P | autopilot on / off |

Stand near an animal, outside its flight distance, until its bar fills. The yellow ring marks the
observation radius of the nearest species still missing. Grazers flee a player who walks too close;
predators chase you within their sight radius, and each catch costs a quarter of your stamina.
Score: 100 per species, plus the daylight and stamina left when the guide is complete.

## How it uses the SDK

The game reads the plugin only through its public API ([docs/api.md](../../docs/api.md)), the way a
game outside this repository would. Nothing includes a GENESIS source header.

1. `api` at start-up: `Expedition::compatible()` checks that `world` still replies with the schema
   the game was written against, and shows the reason if not.
2. `world` with `"schema":29` and the preset: every viable entry of `bodyPlans` becomes a species
   (size, colour, legs, wariness `flightPermille`, eye size for predator sight); `plantPlans` give
   the ground colour and the trees; `planet` gives gravity (player speed) and day length.

| File | What |
|---|---|
| [Expedition.h](Expedition.h) | the whole game model (ECS animals, rules, score, autopilot), no renderer |
| [Game.cpp](Game.cpp) | window: Renderer3D + PRISMA, InputFlow controls, ImGui HUD |
| [../../tests/Game.cpp](../../tests/Game.cpp) | CTest `game_0` / `game_1`: autopilot completes Earth, runs repeat, planets differ |

## Assumptions and limits

Flat ground with one round lake; bodies are primitives from the plan sizes, not the C++ body
generator; crawlers are drawn at least 25 cm long; animals wander and react to the player but do not
eat, breed or die (the [demo scene](../../docs/scene.md) shows the living ecosystem); the HUD uses
ImGui's built-in Latin font.
