# Planet Safari · the GENESIS game template

Start your own game here. Copy this folder out of the SDK, put GENESIS next to it as `plugins/genesis`,
build, and you walk on a planet whose plants and animals GENESIS grew from its physics: skinned and
animated bodies in the coats that hide them there, herds that graze and flee, hunters that stalk,
flocks, schools and swarms, a meadow and a forest of its own plants, under the sky its air and star give. Around them runs a game: weather and lightning, wildfire, villages with
tasks for you, a field journal, animals you tame and ride.

![Earth: a herd of grazers in a meadow by the lake](../../docs/images/template-earth.jpg)

| Kepler-452b (catalogue) | Your own keys: 1.7 g, 31 °C |
|---|---|
| ![Kepler-452b](../../docs/images/template-kepler-452b.jpg) | ![heavy hot world](../../docs/images/template-heavy.jpg) |

| A village of the planet's people | A fire that runs with the wind |
|---|---|
| ![village](../../docs/images/template-village.jpg) | ![wildfire](../../docs/images/template-fire.jpg) |
| **Storm** | **On a tamed grazer at 0.4 g** |
| ![storm](../../docs/images/template-storm.jpg) | ![riding](../../docs/images/template-ride.jpg) |

## Start a game from it

```sh
# the light SDK, 6 MB (docs/package.md)
git clone --depth 1 --filter=blob:none --no-checkout https://github.com/chromealex/AIVERSE-SDK-GENESIS.git genesis
git -C genesis show HEAD:tools/package/sdk.txt | git -C genesis sparse-checkout set --no-cone --stdin
git -C genesis checkout
cp -r genesis/templates/planet-game my-planet && mkdir my-planet/plugins && mv genesis my-planet/plugins/ && cd my-planet
git clone --filter=blob:none https://github.com/chromealex/AIVERSE.git aiverse        # 1-2 GB; the full history is 3.6 GB
git -C aiverse checkout "$(grep -oE '[0-9a-f]{40}' plugins/genesis/src/Api.h | head -1)"   # the engine GENESIS is tested with
export AIVERSE_ROOT="$PWD/aiverse"
./run.sh                                         # Earth
./run.sh '{"planet":"kepler-452b"}'              # a real exoplanet from the catalogue
./run.sh '{"preset":"earth","gravityMilliG":1700,"temperatureC":31}' 3   # your own planet, seed 3
./run.sh --capture shot.png                      # autopilot, save frame 240 (--frames N), exit
./run.sh --show village                           # start before a village; also fire, storm, ride
./run.sh --bench                                 # frame, CPU and GPU times over 20 s of autopilot
```

On every planet but the Earth the animals are the [generated ones](../../docs/wildlife.md) (`kit::populate`): herds,
giants, hunters, flyers and swimmers grown from the planet's numbers, and a wood of its own trees, shrubs and herbs
(`kit::flourish`), other ones for every seed. `PLANET_GAME_PLANS=1` brings back one animal a niche and one plant a layer
from the `world` reply.

The first build compiles the engine runtime (about 7 minutes on 4 cores); after that a change in
`Game.cpp` takes about a minute. Each copy of the template has its own build folder.
Linux needs the X11/EGL/GLES development packages (`libx11-dev libegl-dev libgles-dev`); a headless
machine renders under `xvfb-run` (run.sh does that for `--capture`; at 1-3 frames a second in software,
so `--frames 30` is enough for a look there). Inside the SDK checkout the
template finds GENESIS two folders up, so `templates/planet-game/run.sh` works there too.

Keys: WASD walk, Shift run, X crouch (animals notice you later), arrows turn the camera, 1-6 planets, N another
seed, C near or far camera, H hides the windows (point at a species to read what it is).

| Key | Deed | Key | Deed |
|---|---|---|---|
| E | feed the nearest animal; several meals tame it | G | set fire to the ground |
| F | get on a tame animal, get off | P | plant |
| Q | hunt | J | gift to a village |
| R | scare off | T | companions stay or follow |
| Y | field journal, goals, the chronicle | B | breed two companions |
| F5 | save | F9 | load |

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

## The game around you

[`src/KitGame.h`](../../src/KitGame.h) runs it, [Systems.h](Systems.h) draws it and holds the keys. All of it
follows from the planet: its biome gives the weather, its oxygen decides whether anything burns, its history
whether a people lives there, its gravity and animals whether one can ride.

```cpp
kit::GameOptions options;
options.seed=seed;  options.world.worldM=170;    // half the side of your land
options.fire=false;                              // any part can be off: weather, fire, people, quests
kit::Game game(planet,ground,options);           // owns the living::World: game.world()
// 30 times a second
game.step(player);                               // herds, weather, fire, villages, tasks, your health
for (const auto& n:game.notices(game.take())) show(n.text);
// on a key
game.act(kit::Deed::feed);                       // feed, strike, scare, ride, burn, plant, gift...
game.ride(species);                              // can it carry you here, how fast
```

- **Saves**: F5 writes `planet-game.gsave` (or `PLANET_GAME_SAVE`) in the working folder, F9 brings it back: the planet's
  animals as they were, your companions, villages, tasks and burnt ground, also after an update of the SDK
  (`App::save`, `App::load`, [saves.md](../../docs/saves.md)). The generated animals are made
  again from the reply and the seed. If an update of the SDK makes others of them, the save is refused with a reason;
  a save without generated animals gets those of the plans.
- **Your own deed or key**: one line in `kDeeds` (Systems.h). **Your own rules**: read `game.take()`, it has every
  event of the animals, the realm and the quests; `game.realm()` and `game.quests()` give the rest
  ([realm.md](../../docs/realm.md), [quest.md](../../docs/quest.md), [mount.md](../../docs/mount.md)).
- **Riding is rare**: you weigh 60 kg and the grazers of Earth weigh less than a deer. The light world on key 6 has
  mounts; `game.ride()` says why not elsewhere, the journal shows it to the player.
- **A people is rare too**: where the planet's odds are against one, set `options.minds=sapience::Minds::always`.
- When your health runs out you wake where you started; change that in `Systems::step`.

## How it works

The bodies and the herds are five calls of [`src/Kit.h`](../../src/Kit.h) (the game on top: above); the rest of
[Game.cpp](Game.cpp) is an ordinary AIVERSE window (Renderer3D, PRISMA, InputFlow, ImGui).

```cpp
plugins::call("genesis","world",R"({"planet":"kepler-452b","schema":30})",[&](const plugins::Result& r) {
    kit::Planet planet;
    std::string why;
    if (!kit::read(r.data,planet,&why)) return show(why);           // reply -> C++ plans
    for (const auto& a:planet.animals) {
        kit::Body b=kit::bakeAnimal(a,planet);                      // GLB bytes + clips; safe on a worker thread
        auto model=render::loadModel(a.niche()+std::string(".glb"),[&](const std::string&,std::string& out) { out=b.glb; return true; });
        ...                                                          // uploadModel, kit::library(b, clip names, durations)
    }
    living::World world(kit::config(planet),kit::species(planet),ground,seed);   // herds, hunters, flocks; or kit::Game
});
// each frame: world.setPlayer(you); world.step(); world.collect(view, animals);
//             kit::Animator::choose(...) -> which clip; render::sampleClip; renderer.drawModel(...)
```

| Step | What you get | Time (Linux, 1 core) |
|---|---|---|
| `world` | plans for 5 animal niches and 4 plant layers, the planet's conditions | 2-200 ms |
| `kit::bakeAnimal` | skinned GLB, one smooth skin of 10-35 k faces with 2 LODs (30 %, 10 %), its coat (camouflage, pattern and fur, feather or scale texture for this planet), a face that opens its mouth and frowns, gait ladder (Walk, Trot, Gallop...), Jump, Climb, Dig, Swim, Flap, Soar, Fear, Threat, Curious | 0.3-1.5 s |
| `kit::bakePlayer` | a human figure with hair, Walk, Run, Idle, Crouch and face clips for this gravity | under 1 s |
| `kit::bakePlant` | static GLB (or `Sway` clip), 2-90 k faces with leafy crowns and 2 LODs | 5-1200 ms |
| `living::World::step` | streaming herds and agents around the player, LOD | ~0.1 ms |

The template bakes every body on its own thread and keeps the old planet on screen meanwhile.
`kit::Look` changes how an animal is built: `coat`, `face`, `smooth`, and `fur` (real hair shells and
feather cards, about ten times the triangles: for a hero or a close-up). Its `who` picks sex, age and
genes, so one species can wear several patterns:

```cpp
kit::Look look;
look.who.genes[genesis::ecosystem::pattern]=200;     // spots instead of stripes
look.who.sex=genesis::coat::Sex::male;
kit::Body b=kit::bakeAnimal(animal,planet,seed,look);
```

## Assumptions and limits

- Villages, flames and rain are simple shapes (`examples/scene/RealmDraw.h`, `Craft.h`): replace them with your
  models. The nearest two dozen villagers wear the player's body, the others are drawn as plain figures.
- One player. For several, run the same parts in lockstep through `src/Sync.h`.
- The ground is a sine field with a lake and hills around it; the living world needs only a height
  function and a sea level, so swap in your terrain (TerraWeave: `examples/scene/Terra.h`).
- Bodies come from the blended mesher (`src/MorphBlend.h`): one smooth skin with filleted joins,
  about a second per species at load; thin organs (feathers, fin rays, whiskers) stay separate thin shells.
  `kit::bakeAnimal(...,false)` gives the older lofted tubes in milliseconds (parts overlap at joins).
  The SDF mesher's Q1 surfaces take seconds to minutes: run it offline.
- Grass is drawn as blades of the plan's height, leaf colour and cover; other ground plants (cushions,
  rosettes) as their own bodies. The forest on the hills beyond the playable 340 m is scenery.
- The sky and the light are the planet's air and star (`examples/scene/Atmosphere.h`, PRISMA's physical
  sky): dense air is bright and hazy, a red star makes everything orange. That is the model, not a grade.
- Plant leaves are true to size; trees and bushes whose leaves leave the crown bare get leaf clumps
  (`src/MorphCrown.h`), so a 24 m tree reads as a tree from a game camera. For photoreal forests, map
  plans to TerraWeave Arbor presets as the demo scene does (`examples/scene/Terra.h`).
- Bodies are drawn one by one with CPU skinning: a few hundred near animals is fine; for thousands see
  the crowd path of `genesis_wild` (`examples/scene/Crowd.h`, [crowd.md](../../docs/crowd.md)).
- Crawlers (about 1 cm) are drawn three times larger so they can be seen.
- Numeric mode: the engine's default (deterministic) applies to the plugin sources; the same request
  gives the same planet and bodies on every machine.
