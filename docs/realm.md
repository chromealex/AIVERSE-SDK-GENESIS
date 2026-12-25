# The living world as a game: weather, fire, people, consequences

`src/Realm.h` turns the living world (`src/Living.h`) into a game world: the sky changes in game
time, storms strike, fires run with the wind, floods rise, the planet's catastrophes come, a people
lives on the map, and what the player does to the ecosystem shows up later as consequences with a
named cause. C++ headers only (no plugin method), renderer-free, deterministic.

| Header | What it is |
| --- | --- |
| `src/Weather.h` | Weather spells from a biome's climate; soil water, drought, floods; the planet's catastrophes in game time |
| `src/Wildfire.h` | Fire on a 10 m grid: ignition, spread by fuel, dryness, wind and slope, burn-out, scorch |
| `src/Settlement.h` | Villages of the planet's people: food from the ecology, growth, eras, buildings, fire, floods, trust in the player |
| `src/Culture.h` | The villages' techniques, workshops, markets, walls, roads, trade and wars ([culture.md](culture.md)) |
| `src/Realm.h` | Puts them on a `living::World`; player actions; ledger and chronicle of consequences |

## Using it

Quickest: `kit::Game` ([`src/KitGame.h`](../src/KitGame.h), used by the
[game template](../templates/planet-game/README.md)) builds the world, the realm and the quests from a planet
in one call. The parts by hand:

```cpp
#include "Realm.h"
using namespace aiverse::genesis;

living::World world(cfg,species,ground,seed);                 // as in docs/living.md
const auto atlas=biome::atlas(planet);
const int b=biome::biomeAt(atlas,450,200);                     // the biome the map lies in
const auto mind=settlement::awaken(plans,env,seed);            // or sapience::think(...).mind
realm::Realm game(world,weather::climate(atlas,b),mind,env,realm::Config{},seed);

game.act({realm::ActionKind::burn,0,x,z});                     // put fire to a point
game.act({realm::ActionKind::plant,0,x,z,30});                 // plant 30 m around
game.act({realm::ActionKind::gift,0,x,z});                     // a gift to the village there
game.step();                                                   // instead of world.step()
for (auto& e:game.takeEvents()) ...                            // strikes, fires, floods, village news, consequences
for (auto& e:game.takeWorldEvents()) ...                       // the world's own events, passed on
player.health-=float(game.damage());                           // hostile villagers
```

`realm::Realm::step()` steps the world first, then the weather, the player's actions, lightning,
floods, drought, eruptions, fire, the people and the chronicle. `digest()` covers all of it
(including the ecology cells, which `World::digest` does not), so a lockstep game compares one
number. The realm only reads the time from the world's tick: a game year is `living::Config::yearS`.

## Weather (`Weather.h`)

The year is cut into spells (`weather::Config::spellMs`, 4 game minutes; an Earth game year of an
hour has 15). A spell is a pure function of the seed and its index, so every peer sees the same sky
and a spell can be looked up without running the ones before it.

- **Wet or dry**: the month's rain R makes a spell wet with R / (R + 200 mm) (Earth's 10 to 15 rain
  days a month), with persistence (Markov chain, r = 0.4, restarted every 16 spells so the chain
  stays a pure function).
- **What falls**: rain above freezing, snow below; warm wet spells become thunderstorms, 6 % plus
  2.5 % per degree above 10 C; snow in a gale is a blizzard; still, damp, dry spells are fog.
- **Wind**: 4 m/s mean on Earth, scaled by the air's density as rho^-1/3, gusts in storms.
- **Ground water**: soil holds 150 mm; rain in, evaporation out (0.16 mm per degree above
  freezing plus 0.6 mm a planet day, less under cloud); a dry spell keeps a third of the month's
  showers (a spell spans many planet days). Dryness is what fires burn on; dryness averaged over
  40 planet days is the drought index; rain on full soil runs off into the lowlands as a flood
  that drains over about two planet days.
- **Dust** (a dry planet under thin air with loose fines: no rain, 100 Pa to 0.5 bar; Mars): no
  water clouds; local and regional dust storms (optical depth 1.5-4) in a fifth of the spells of the
  dusty season (Ls 180-360) and a twentieth outside it; a planet-encircling storm in about one year
  in three (Zurek & Martin 1993, Kass et al. 2016), rising over a tenth of its 0.15-year length to
  optical depth 5-9 (2018: 8-11, Guzewich et al. 2019) and settling after. Under optical depth tau
  the ground gets about e^-0.3 tau of the clear sky's light, the day's swing shrinks as
  1/(1 + tau/2) (Viking, Ryan & Henry 1979), the view is 3.9 H / tau with H = 2 km. Clear Mars keeps
  tau 0.5. `Weather::globalDustAt`, `nextGlobalDust`, `Now::dustTauMilli`.
- **Frost**: the night's low (mean minus half the day's swing, `Now::diurnalMilliC`) against the
  frost points: water at 0 C on a wet planet, at -75 C on a dry one with ice (its trace vapour;
  Viking Lander 2 saw frost only once winter kept it all day), CO2 at T = 3148/(23.102 - ln p_mbar)
  K of its partial pressure (James et al. 1992: 148 K on Mars). A frost the day's high cannot burn
  off stays all day; otherwise it is a morning frost (Mars's mid-latitude diurnal CO2 frost,
  Piqueux et al. 2016); a dry air's nightly water frost is too thin to see; clouds keep nights warm.
  `Now::frostPermille`, `frostCarbonDioxide`.
- **Catastrophes**: the planet's own kinds from `History.h` (drought, eruption, glaciation as a
  cold snap), weighted as the history weights them, one per `catastropheYears` game years at a
  seeded time (never in the first period), shifting temperature, rain and light with History's
  `effect`. An eruption has a vent 1.5 to 4 km from the map origin.

`Weather::forecast`-style start: `Realm::forecast(weather::Sky::storm)` shifts the weather clock so
the game opens in the next storm (captures, a scripted opening); `Realm::forecastGlobalDust()`
opens near the peak of the next planet-encircling dust storm, `Realm::forecastFrost(permille)` in the
next spell with that much frost.

Measured (tests/Realm.cpp, 4 game years per preset): Earth at 45 N (broadleaf forest) is wet 37 %
of the time, storms 3 % (three quarters in the warm half), floods up to 0.35 m, droughts 17 % of
the time; a super-Earth woodland snows 4 months a year; a locked planet's ice side is never in
drought (frozen ground is not dry). Mars at 45 N (tests/Surface.cpp, 9 game years): dust in 19
of 135 spells, 15 of them in the dusty season, one planet-encircling storm (light down to 16 %,
view to 2 km), CO2 morning frost in 46 spells (winter), no visible water frost; Earth never has
dust or CO2 frost.

## Fire (`Wildfire.h`)

A sparse grid of 10 m cells in an ordered map. A cell catches when it has fuel (the ecology's
vegetation times the plant cover; none in water, a fifth under frost) and the ground is dry enough
(lightning needs dryness 450, a torch or camp fire 250) and it is not raining hard. Every half
second a burning cell tries its eight neighbours with a chance from fuel, dryness, the wind along
that direction (downwind x3 at 10 m/s, upwind a quarter) and the slope (uphill faster), damped by
rain; a downpour puts cells out. A cell burns 7 to 24 s by fuel, then stays scorched for half an
Earth game year and does not burn again until the scorch fades. Cells farther than 700 m from the
first player burn out, at most 4000 burn at once.

Measured: on flat full fuel, bone dry, an 8 m/s wind drives the front 440 m downwind in 90 s and
80 m upwind (about 5 m/s, a fast grass fire); still air on a 1:3 slope runs 440 m uphill and 110 m
down in 120 s; rain puts it out. On moist autumn ground (soil dryness 0.3, cool, cloudy) a set fire
only smoulders; litter dries faster than the soil, so a fair, warm spell adds up to 0.3 to the
dryness the fire sees.

What fire does in the realm: every burnt cell takes its share of the ecology cell's plants (and a
quarter of that of its grazers), so the herds, the predators and the drawn forest follow the burn
(`World::cullCell`); the front frightens animals around it once a second (`World::hazard`: hot
animals flee, warm herds take fright, the spot is remembered as dangerous).

## People (`Settlement.h`)

`settlement::awaken(plans,env,seed,minds,stage)` makes a people without a history run: the niche
plan with the highest `sapience::potential`, with Sapience's body and culture at a stage (fire
keepers by default). `sapience::think` gives one from a real history.

The first village is founded at the best site within 500 m of the first player (dry land 2.5 m
above the water, gentle slope, close to the water). Every 1/100 game year a village:

- **eats** from the 3 x 3 ecology cells around it (wild plants and grazers, 10 people per cell at
  the balance on Earth's productivity), then from fields (farmers) and pens (herders); drought
  thins both. Its hunting takes up to 15 % of the grazers of those cells a year and its gathering
  10 % of the plants: a village is a visible weight on the ecology.
- **grows** logistically to what it can eat (40 % a year at best), starves when the harvest falls
  below 70 % of the need (up to half a year), freezes without fire in a cold snap (1 % a year per
  degree of frost), never loses more than 5 % in a step; below 3 people it is abandoned.
- **learns** (square root of the people) and moves through the eras: foragers, fire keepers (land,
  oxygen, fuel), villagers (productive land), farmers (land), herders (the planet has grazers that
  can be tamed).
- **builds** one structure a step: huts on rings (one per family of eight, the people's own shelter
  and material), a hearth, fields (forest cleared, farmers burn the clearing in dry weather and the
  fire may run), a granary, a pen, a totem of its totem animal, a palisade when it is threatened.
- **burns**: a hearth in a dry wind can start a wildfire; a fire that reaches the village burns its
  huts, which are rebuilt once it passes.
- **moves** to higher ground when the flood reaches the hearth; **sends out** a third of its people
  to found a daughter village at 140 people (6 villages at most).
- **remembers the player**: trust starts from the culture's curiosity, fear and aggression; a gift
  +150, planting +60, taming +40, a kill -15, killing the totem animal -250, fire set nearby -400.
  At -400 the village is hostile: villagers attack a player within 25 m (`Realm::damage`).

Villagers for a renderer: `Settlements::folk(village, ms, dayPermille, max, out)` is a pure function
of the village and the time: who forages (loops out into the territory), tends fields, crafts by
the fire, builds at the newest structure or walks between the huts, who sleeps at night, who comes
at the player.

Measured on Earth (6 game years from fire keepers): one village of 59 people with 8 huts and 5
fields reaches herders; the grazers of its cells fall from 0.99 to about 0.4 of the balance.

## Consequences (the chronicle)

Every deed is booked in the ledger of its ecology cell: the player's kills by niche, fires the
player set, fires from lightning, camps and eruptions, burnt area, planting, taming, a village's
hunting, drought and flood steps. Four times a game year every cell with a history is compared with
its balance:

| Change | When | Named cause (first that applies) |
| --- | --- | --- |
| grazers boom | grazers >= 1.5 of the balance | the player's predator kills, planting, too few predators |
| grazers crash / back | <= 0.5 / back to 0.85 | the player's hunting, a village's hunting, fire (the player's or wild), flood, drought |
| predators gone / back | <= 0.3 / back to 0.8 | the player's hunting, a village's hunting, too few grazers |
| forest lost / back | vegetation <= 0.5 / back to 0.9 | fire, drought, grazers released by the player's predator kills, a village |

Crossings of one change and cause in a survey are merged into one `Consequence` with the cells'
centre, count and mean level and a sentence such as "Grazers multiplied after you hunted here (60
cells, 153% of the balance)". `Realm::killed(niche,x,z)` books a kill the game made by its own means
(a cull, a poison, a trap).

Measured on Earth: all predators within 700 m shot out gives within two game years "Predators
vanished after you hunted here", "Grazers multiplied after you hunted here" and "The forest was lost
after you hunted here".

## In genesis_wild

The window steps a realm on its world (`GENESIS_WILD_REALM=0` turns it off). The weather follows
the biome at `GENESIS_SCENE_LATITUDE` (45 N; on a tidally locked planet −450, 45° from the point under the star, because its +45 is frozen night); cloud, wind and haze go into PRISMA's physical sky,
sunlight, ambient and fog follow the cloud, the visibility and eruption ash; a dust storm turns
the sky, fog and sun to the colour of the planet's own dust (its fine soil, `src/Mineral.h`) and
drives grains along the ground; frost whitens the bare ground (water or CO2 ice); rain and snow fall
around the camera, strikes flash; flames and smoke rise from burning cells, scorch darkens burnt
ground, the forest thins with the ecology; the sea rises by the flood. Villages are drawn from their
structures (the people start as settlers: cone, dome or windbreak huts by the people's shelter, hearth fire, fields, granary,
pen, totem, palisade) and their villagers as the humanoid figure near the camera and capsules
farther away. Keys: G set fire 6 m ahead, H plant 30 m around, J give a gift, T print the weather,
the villages and the chronicle. `GENESIS_WILD_WEATHER=storm` starts in the next storm (`dust` in
the next dust spell, `global-dust` at the peak of the next planet-encircling dust storm, `frost` in a
frosty spell),
`GENESIS_WILD_SCRIPT=fire` sets the land ahead alight and watches, `GENESIS_WILD_YEAR=0.55` starts in summer, `GENESIS_WILD_SCRIPT=village`
walks to the first village (`examples/scene/RealmDraw.h`).

## Model limitations

- One climate for the whole map (the biome under the player's start); weather does not vary
  across the map, and water is one soil column for the map.
- Floods are a lowland water level over the sea, not a river network; walkers keep out of it.
- Fire has no spotting (embers jumping ahead), no fire breaks other than water and bare ground,
  and no crown/ground distinction.
- One people per planet; no trade or war between villages; numbers are a game density.
- Multiplayer: the realm is deterministic and its digest covers everything, but the realm's own
  actions (burn, plant, gift) do not travel in `Sync.h` inputs and the realm is not in the
  snapshots yet, so a networked `genesis_wild` session runs without weather, fire and villages.
- Everything is integer except the world's float presentation; tests compare traces and digests in
  both numeric modes (`realm_0`, `realm_1`, `realm_parity`).
