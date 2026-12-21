# Planet Safari · the GENESIS game template

Start your own game here. Copy this folder out of the SDK, put GENESIS next to it as `plugins/genesis`,
build, and you walk on a planet whose plants and animals GENESIS grew from its physics: skinned and
animated bodies, herds that graze and flee, hunters that stalk, flocks, schools and swarms.

![Earth: grazers with antlers on the shore](../../docs/images/template-earth.jpg)

| Kepler-452b (catalogue) | Your own keys: 1.7 g, 31 °C |
|---|---|
| ![Kepler-452b](../../docs/images/template-kepler-452b.jpg) | ![heavy hot world](../../docs/images/template-heavy.jpg) |

## Start a game from it

```sh
cp -r templates/planet-game ~/my-planet && cd ~/my-planet
git clone https://github.com/chromealex/AIVERSE-SDK-GENESIS.git plugins/genesis
git clone https://github.com/chromealex/AIVERSE.git aiverse
git -C aiverse checkout "$(grep -oE '[0-9a-f]{40}' plugins/genesis/AGENTS.md | head -1)"   # the engine GENESIS is tested with
export AIVERSE_ROOT="$PWD/aiverse"
./run.sh                                         # Earth
./run.sh '{"planet":"kepler-452b"}'              # a real exoplanet from the catalogue
./run.sh '{"preset":"earth","gravityMilliG":1700,"temperatureC":31}' 3   # your own planet, seed 3
./run.sh --capture shot.png --frames 600         # autopilot, save a frame, exit
```

The first build compiles the engine runtime (about 7 minutes on 4 cores); later builds take seconds.
Linux needs the X11/EGL/GLES development packages (`libx11-dev libegl-dev libgles-dev`); a headless
machine renders under `xvfb-run` (run.sh does that for `--capture`). Inside the SDK checkout the
template finds GENESIS two folders up, so `templates/planet-game/run.sh` works there too.

Keys: WASD walk, 1-5 planets, N another seed, C near or far camera.

## Any planet

The argument is a `world` request ([world.md](../../docs/world.md)); `seed` and the `schema` pin are added.

| Request | Planet |
|---|---|
| `{"preset":"earth"}` | presets: `earth`, `superEarth`, `ocean`, `redStar`, `locked`, `alteredAir` |
| `{"preset":"earth","gravityMilliG":1800,"temperatureC":30}` | a preset with your own values for any key |
| `{"planet":"kepler-452b"}` | a catalogue planet: `genesis_exoplanet --list` ([exoplanet.md](../../docs/exoplanet.md)) |
| `{"planet":"kepler-442b","atAgeGyr":9}` | the same planet at another age; any exoplanet key goes next to `planet` |
| `{"planet":"trappist-1e","atmosphere":"retained"}` | what if it kept an Earth-like air |
| `{"exoplanet":{"name":"Mine","starTemperatureK":4800,"semiMajorAU":0.55,"radiusEarth":1.2}}` | a planet from star and orbit values |

Many real planets are `barren` or `plants-only` today (TRAPPIST-1e, Kepler-442b at its measured age):
the game then shows the ground and plants, no animals. That is the model's answer, not an error.

## How it works

Everything GENESIS-specific is four calls of [`src/Kit.h`](../../src/Kit.h); the rest of
[Game.cpp](Game.cpp) is an ordinary AIVERSE window (Renderer3D, PRISMA, InputFlow, ImGui).

```cpp
plugins::call("genesis","world",R"({"planet":"kepler-452b","schema":30})",[&](const plugins::Result& r) {
    kit::Planet planet;
    std::string why;
    if (!kit::read(r.data,planet,&why)) return show(why);           // reply -> C++ plans
    for (const auto& a:planet.animals) {
        kit::Body b=kit::bakeAnimal(a,planet);                      // GLB bytes + clips, 0.1-1 s
        auto model=render::loadModel(a.niche()+std::string(".glb"),[&](const std::string&,std::string& out) { out=b.glb; return true; });
        ...                                                          // uploadModel, kit::library(b, clip names, durations)
    }
    living::World world(kit::config(planet),kit::species(planet),ground,seed);   // herds, hunters, flocks
});
// each frame: world.setPlayer(you); world.step(); world.collect(view, animals);
//             kit::Animator::choose(...) -> which clip; render::sampleClip; renderer.drawModel(...)
```

| Step | What you get | Time (Linux, 1 core) |
|---|---|---|
| `world` | plans for 5 animal niches and 4 plant layers, the planet's conditions | 2-200 ms |
| `kit::bakeAnimal` | skinned GLB, one smooth skin of 10-35 k faces with 2 LODs (30 %, 10 %), gait ladder (Walk, Trot, Gallop...), Jump, Climb, Dig, Swim, Flap, Soar, Fear, Threat, Curious | 0.1-1 s |
| `kit::bakePlant` | static GLB (or `Sway` clip), 2-90 k faces with leafy crowns and 2 LODs | 2-800 ms |
| `living::World::step` | streaming herds and agents around the player, LOD | ~0.1 ms |

## Assumptions and limits

- The ground is a sine field with a lake; the living world needs only a height function and a sea
  level, so swap in your terrain (TerraWeave: `examples/scene/Terra.h`).
- Bodies come from the blended mesher (`src/MorphBlend.h`): one smooth skin with filleted joins,
  0.05-1 s per species at load; thin organs (feathers, fin rays, whiskers) stay separate thin shells.
  `kit::bakeAnimal(...,false)` gives the older lofted tubes in milliseconds (parts overlap at joins).
  The SDF mesher's Q1 surfaces take seconds to minutes: run it offline.
- Plant leaves are true to size; trees and bushes whose leaves leave the crown bare get leaf clumps
  (`src/MorphCrown.h`), so a 24 m tree reads as a tree from a game camera. For photoreal forests, map
  plans to TerraWeave Arbor presets as the demo scene does (`examples/scene/Terra.h`).
- Bodies are drawn one by one with CPU skinning: a few hundred near animals is fine; for thousands see
  the crowd path of `genesis_wild` (`examples/scene/Crowd.h`, [crowd.md](../../docs/crowd.md)).
- Crawlers (about 1 cm) are drawn three times larger so they can be seen.
- Numeric mode: the engine's default (deterministic) applies to the plugin sources; the same request
  gives the same planet and bodies on every machine.
