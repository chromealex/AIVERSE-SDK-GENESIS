# GENESIS documentation map

Every system of the SDK, where it is described and how you reach it. If you are new, read the
[developer guide](guide.md) first, then the [tutorials](tutorials/README.md).

Labels:
- **Entry** is a plugin method (`world`), a C++ header to include (`src/Living.h`) or a tool (`genesis_export`).
- **Stability** for methods comes from [api.md](api.md). Headers and tools are part of the SDK but have no schema
  pin yet, so treat them as experimental.
- Pages marked *RU* are written in Russian for now. English versions are on the road to 1.0 ([ROADMAP.md](../ROADMAP.md), stage 7).

## Start here

| Page | What it covers |
|---|---|
| [guide.md](guide.md) | install, first call, what to read from a planet, meshes, determinism, troubleshooting |
| [package.md](package.md) | the light SDK: 6 MB for a game instead of the whole repository, how to get, update and pack it |
| [tutorials/](tutorials/README.md) | eight runnable steps, from the first `world` call to sapient species; CTest runs every one |
| [api.md](api.md) | versions, stability, schema pins, migrations; the contract checked by CTest |
| [CHANGELOG.md](../CHANGELOG.md) | what changed in each release and what is coming (Unreleased) |
| [STATUS.md](../STATUS.md) *RU* | what works today, open problems, the CTest list |
| [handoff.md](handoff.md) *RU* | handoff for the next session or person: what is in `main`, work in progress, weak spots, how to build, working rules |
| [Game template](../templates/planet-game/README.md) | start your own game: a planet's plants and animals as animated bodies, living around the player, with weather, fire, villages, quests and riding (`src/Kit.h`, `src/KitGame.h`) |
| [Field Guide](../examples/game/README.md), [Terraformer](../examples/terraformer/README.md) | two small example games on the public API |

## From a planet to its life (plugin methods)

| System | Entry | Stability | Page |
|---|---|---|---|
| One call for a whole planet and a designer brief | `world` | stable | [world.md](world.md) *RU* |
| Animal body plans from physics | `bodyplan` | stable | [bodyplan.md](bodyplan.md) *RU*, [evolution.md](evolution.md) *RU* |
| Plants grown from genes and chosen by their planet, and the food, trunks and stores they give | `src/Verdure.h`, `src/Sprout.h`, `src/Fodder.h` | experimental | [verdure.md](verdure.md) *RU* |
| Bodies grown from genes and chosen by their planet | `src/Descent.h`, `src/Flesh.h` | experimental | [descent.md](descent.md) *RU* |
| A people that comes out of a kind of its own planet, by the same selection with things in its hands | `src/Becoming.h` | experimental | [becoming.md](becoming.md) *RU* |
| Cover and colours of any body from warmth, water, light and eyes | `src/Cloak.h` | experimental | [cloak.md](cloak.md) *RU* |
| Skin, eyes and movement for a body of any plan | `src/Integument.h` | experimental | [integument.md](integument.md) *RU* |
| Generated animals and plants of a planet: up to thirty kinds with painted, animated bodies, trees, shrubs and herbs | `wildlife`, `wildflora`, `src/Wildlife.h`, `src/WildFlora.h`, `kit::populate`, `kit::flourish`, `genesis_export wild` | experimental | [wildlife.md](wildlife.md) *RU* |
| Plant plans from physics | `plantplan` | stable | [plantplan.md](plantplan.md) *RU* |
| Biomes, food webs, seasons, migrations | `biomes` | stable | [biomes.md](biomes.md) *RU*, [tutorial 4](tutorials/04-climate-and-biomes.md) |
| Real planets from catalogue values (star, orbit, mass, radius) to air, climate and life | `exoplanet` | experimental | [exoplanet.md](exoplanet.md), [validation.md](validation.md), [organisms.md](organisms.md), [surface.md](surface.md) |
| Atlas of a planet's life: possible flora and fauna as a tree with GLB, pictures and reasons | `atlas`, `examples/atlas.py` | experimental | [atlas.md](atlas.md) |
| Plants of other worlds grown from a genome: which kinds live on a planet, their wood, leaves, fleshy bodies and bark as meshes and pictures | `src/Flora.h`, `src/FloraGrow.h`, `src/Herbarium.h`, `examples/flora` | experimental | [flora.md](flora.md) *RU* |
| The whole planet from orbit down to the ground: maps from the model and a WebGL viewer | `genesis_globe`, `examples/atlas/orbit.js` | experimental | [globe.md](globe.md) *RU* |
| Macro materials for close-up views: sand, soil, rock, snow, litter, bark | `examples/atlas/macro.js`, `tools/macro/pack.py` | experimental | [macro-materials.md](macro-materials.md) *RU* |
| Places of known disasters on the Earth, wrecks on the sea floor to dive to | `examples/places`, `tools/places/wrecks.py` | experimental | [places.md](places.md) *RU* |
| The pyramids of Giza and the Great Wall, stone by stone on the ground of the Earth | `examples/planet/Stoneworks.h`, `examples/world/Stoneworks.h` | experimental | [stoneworks.md](stoneworks.md) *RU* |
| Under the sea of a planet: light, pressure and temperature by depth, life of the Earth by place, computed life elsewhere | `examples/atlas/sea.js`, `sea-life.js`, `tools/blender/sea.py` | experimental | [sea.md](sea.md) *RU* |
| Inside an icy moon: the crack, the ice, the ocean and the bed of Enceladus, what is known and what is drawn | `examples/world/Inside.h`, `InsideField.h`, `InsideLayer.h`, `inside.js` | experimental | [inside.md](inside.md) *RU* |
| A planet from its birth to the death of its star under one slider | `examples/evolution.py`, `examples/atlas/time.js` | experimental | [planet-time.md](planet-time.md) *RU* |
| Dinosaurs and woods on the Earth of the past, where their bones are found | `examples/world/bygone.js`, `tools/blender/dinos.py` | experimental | [bygone.md](bygone.md) *RU* |
| The Solar System of the site: planets, rings, moons, belts, artificial satellites | `examples/solar/solar.js` | experimental | [solar.md](solar.md) *RU* |
| The spacecraft of the site: every craft that reached a body, rover tracks on Mars | `examples/craft/craft.js` | experimental | [craft.md](craft.md) *RU*, [craft-mars.md](craft-mars.md) *RU* |
| Measured heights of the whole Moon and Mars for the viewer on AIVERSE | `examples/planet/MoonHeights.h` | experimental | [moon-heights.md](moon-heights.md) *RU* |
| The dive into the giant planets: rings, haze, cloud layers, glowing gas | `examples/solar/dive.js` | experimental | [dive.md](dive.md) *RU* |
| One planet on one page, from measured data to the living scene | `examples/showcase.py` | experimental | [showcase.md](showcase.md) |
| Every known planet: the archive's table, the model run on it, the page | `examples/catalog.py`, `examples/catalog/` | experimental | [catalog.md](catalog.md) *RU* |
| The history of the Universe from the first instant to the birth of the Sun, as a film one can stop and look around in | `examples/world/Cosmos.h`, `cosmos.js`, `examples/site/universe.js` | experimental | [cosmos.md](cosmos.md) *RU* |
| The sound of the worlds on the site: recordings, data turned into sound, calculations | `examples/site/sound.js` | experimental | [sound.md](sound.md) *RU* |
| Systems people put together on the site: star, planets, moons, orbits that hold or fall apart, links and files | `examples/site/forge` | experimental | [own-system.md](own-system.md) *RU* |
| A people that settles: places, growth, eras from the first fire to ships, plans of its towns, roads between them | `src/Nation.h` | experimental | [nations.md](nations.md) *RU* |
| From star to star slower than light, and the wave of a people over the galaxy | `src/Starflight.h`, `src/Farship.h`, `src/Diaspora.h` | experimental | [starfaring.md](starfaring.md) |
| The look of its houses and towns, from huts to a city over a whole planet | `examples/world/Abodes.h` | experimental | [folk-houses.md](folk-houses.md) *RU* |
| Where the houses of a town stand: streets, places, paths, fields | `examples/world/Lots.h` | experimental | [lots.md](lots.md) *RU* |
| Everyday life of a settlement: a day for everybody, carriers, smoke, sounds, all of it in the viewer | `examples/world/Settlers.h` | experimental | [town-life.md](town-life.md) *RU* |
| What houses are built of: rock, earth, plants, ores and paints of the planet itself | `src/Fabric.h`, `examples/world/AbodeFabric.h` | experimental | [building-stuffs.md](building-stuffs.md) |
| What the pieces of a wall measure and what weather and years do to them | `src/Wear.h` | experimental | [wear.md](wear.md) *RU* |
| Real places of the Earth against the model that finds buildings: where it comes to what people built there, where not | `examples/world/cells_earth.cpp` | experimental | [earth-houses.md](earth-houses.md) *RU* |
| What a planet is made of: elements, rocks, soil, ores and the walls they give, from its star, weight and light | `src/Lithos.h`, `src/LithosStuff.h` | experimental | [lithos.md](lithos.md) *RU* |
| What a people can make on its planet and why, what can never be there and what stands in for it | `src/Craftwork.h`, `src/Metals.h` | experimental | [nations.md](nations.md) *RU* |
| What digging costs a people and what the ground bears; pits, heaps and houses in the ground | `src/Dig.h`, `examples/world/Diggings.h` | experimental | [digging.md](digging.md) *RU* |
| How a people brings water to its fields, by physics alone; what it costs at any place and when it pays | `src/Watering.h`, `examples/world/Waterings.h` | experimental | [watering.md](watering.md) *RU* |
| Collectors round a star up to a Dyson sphere: power, matter, growth by years, light left for the planets | `src/StarSwarm.h` | experimental | [star-swarm.md](star-swarm.md) *RU* |
| What a people hangs at its star: form, stuff and matter found by weighing, share of the light by years | `src/StarWork.h` | experimental | [star-work.md](star-work.md) *RU* |
| A people that weighs by itself what to build, and why it stops | `src/Choice.h`, `src/Weigh.h` | experimental | [choice.md](choice.md) *RU* |
| Stages of a history out of what a people did, with no list of ages | `src/Course.h` | experimental | [course.md](course.md) *RU* |
| How many live in one town, out of food, carrying and walking | `src/Throng.h` | experimental | [throng.md](throng.md) *RU* |
| The tree of discoveries of a people, read off its history | `src/Discoveries.h` | experimental | [discoveries.md](discoveries.md) *RU* |
| Houses a people comes to by itself, from the first shelter to a town | `src/Shelter.h` | experimental | [shelter.md](shelter.md) *RU* |
| How lore is handed on and lost, how land tires, why towns fall | `src/Lore.h`, `src/Decline.h` | experimental | [lore.md](lore.md) *RU* |
| Dealing, illness, war and joining between the lands of a planet | `src/Among.h`, `src/Chart.h`, `src/Barter.h`, `src/Plague.h`, `src/Strife.h` | experimental | [among.md](among.md) *RU* |
| Food, stuffs, scales of craft and works round a star, put together and not listed | `src/Fare.h`, `src/Bonds.h`, `src/Reach.h`, `src/StarWork.h` | experimental | [derived.md](derived.md) *RU* |
| Every user has peoples of their own: one seed, and in which order it is reckoned in the browser | `src/Own.h`, `src/Kinfolk.h` | experimental | [own.md](own.md) *RU* |
| Houses of any outline, for any body | `src/Hollows.h` | experimental | [hollows.md](hollows.md) *RU* |
| What stands in a house: beds, seats, work, stores, fire, light | `src/Things.h` | experimental | [things.md](things.md) *RU* |
| What stands on the ground beside a house: water, stores, racks, beds, pens, fences, each because it pays | `src/Yard.h` | experimental | [yard.md](yard.md) *RU* |
| What stands in the streets of a town: shafts to the water, places to swap, work under the sky, stacks and heaps, how many and how far apart | `src/Street.h` | experimental | [street.md](street.md) *RU* |
| The wall round a town: how high, how thick, of what, with whom on it, or none | `src/Rampart.h` | experimental | [rampart.md](rampart.md) *RU* |
| The light on the ways of a settlement, or none | `src/Lamps.h` | experimental | [lamps.md](lamps.md) *RU* |
| What is brought home by hand: how much, in what, on which part of the body | `src/Borne.h` | experimental | [borne.md](borne.md) *RU* |
| What a town builds together: hall, holy place, workshop, market, stores, byres, quay, mill, wall, each out of its deed | `src/Commons.h` | experimental | [commons.md](commons.md) *RU* |
| Houses of one skin, and the air that goes through them | `src/Shells.h`, `src/Breath.h` | experimental | [shells.md](shells.md) *RU* |
| Holes in a shell, by the body and the senses | `src/Openings.h` | experimental | [openings.md](openings.md) *RU* |
| Houses anywhere in a section of the land: in rock, under ice, on the bottom of the sea, under an overhang, down at a hot spring | `src/Deep.h` | experimental | [deep.md](deep.md) *RU* |
| Buildings without parts: matter put down and taken away cell by cell | `src/Cells.h` | experimental | [cells.md](cells.md) *RU* |
| What is high or wide: towns that grow into the air, halls without a post, towers of a smooth outline | `src/Tall.h`, `src/Rise.h` | experimental | [tall.md](tall.md) *RU* |
| How a building looks: glass, shade, colour, lamps, signs and gardens out of the star, the heat and the senses | `src/Facade.h` | experimental | [facade.md](facade.md) *RU* |
| A house of many places: rooms, storeys, stairs, hearth and yard out of noise, smoke, eyes, work and the price of land | `src/Rooms.h` | experimental | [rooms.md](rooms.md) *RU* |
| Where all ways of building meet: each brings matter, one reckoning weighs it | `src/Ways.h` | experimental | [ways.md](ways.md) *RU* |
| Found houses drawn out, widened, bent and set beside themselves, as long as it pays | `src/Reshape.h` | experimental | [ways.md](ways.md) *RU* |
| Which machines stand in every house, which are shared, and the place they ask for | `src/Workplace.h` | experimental | [ways.md](ways.md) *RU* |
| What a building is for: what stays in the house, what gets a roof of its own and with what | `src/Purpose.h` | experimental | [purpose.md](purpose.md) *RU* |
| A village of different houses: forms that are nearly as good share its people | `src/Medley.h` | experimental | [ways.md](ways.md) *RU* |
| Wood and stalks round a settlement: growth, felling for fires and houses, the walk for the next load | `src/Woods.h` | experimental | [woods.md](woods.md) *RU* |
| Of what size to cut what is laid: dried mud, burnt clay, stone, turf, snow | `src/Pieces.h` | experimental | [pieces.md](pieces.md) *RU* |
| Houses out of long poles and flat sheets; roofs over any walls; rain that is kept | `src/Frames.h`, `src/Poles.h`, `src/Raised.h` | experimental | [frames.md](frames.md) *RU* |
| Trunks that are built under what hangs high; ways, ropes and common feet between them | `src/Spire.h`, `src/SpireShape.h` | experimental | [spire.md](spire.md) *RU* |
| Even walls and roofs, no thicker than they need be | `src/True.h` | experimental | [cells.md](cells.md) *RU* |
| Dwellings that bodies put out of themselves: hives, living walls | `src/Accrete.h` | experimental | [accrete.md](accrete.md) *RU* |
| Houses grown, frozen, settled and spun; the hill of old houses; walkways of thread | `src/Bred.h`, `src/BredTown.h` | experimental | [bred.md](bred.md) *RU* |
| What is high or wide: towns that grow into the air, halls without a post | `src/Tall.h` | experimental | [tall.md](tall.md) *RU* |
| Where the model of peoples is still wrong, with its goals | `tests/Known.h` | list | [flaws.md](flaws.md) *RU* |
| Buildings that work: vats, water towers, mirrors, hulls that are taken along; ribs, points and legs out of pressure, heat, beasts and carrying | `src/Burden.h` | experimental | [burden.md](burden.md) *RU* |
| What the model of peoples is still given by hand, and what is to take its place | marks `GIVEN(` in `src/` | list | [given.md](given.md) *RU* |
| Technology out of what nature does: what takes the place of electricity | `src/Phenomena.h` | experimental | [phenomena.md](phenomena.md) *RU* |
| Metal from asteroids: whether it pays a people, and what it does it with | `src/Skymetal.h` | experimental | [skymetal.md](skymetal.md) *RU* |
| Engines a people comes to by itself, chemical and not, and their fuels | `src/Thrust.h`, `src/Fuels.h` | experimental | [engines.md](engines.md) *RU* |
| Ways off a planet, put together out of parts | `src/Upways.h`, `src/Fuels.h` | experimental | [upways.md](upways.md) *RU* |
| What a people rides in its towns: seats, pace, blades, wings, tubes and how many fly | `src/Ride.h`, `src/RideOf.h` | experimental | [ride.md](ride.md) *RU* |
| What carries the loads of a settlement: pack beasts, carts, cabins on a thread, how large and how many | `src/Cart.h`, `src/CartOf.h` | experimental | [cart.md](cart.md) *RU* |
| Tools, clothes and carriage a people comes to by itself | `src/Goods.h`, `src/Carriage.h` | experimental | [goods.md](goods.md) *RU* |
| Devices out of mechanics alone, and what a people can do in a year | `src/Devise.h` | experimental | [devise.md](devise.md) *RU* |
| Clocks, reckoning machines and things that mind themselves, out of physics | `src/Automat.h`, `src/Mind.h` | experimental | [automat.md](automat.md) *RU* |
| A people that goes the Earth's way, and its city over all the land | `examples/world/AbodeTall.h`, `src/Craftwork.h` | experimental | [earthlike.md](earthlike.md) *RU* |
| Giants of the deep in the seas of our own planets: who lives there, how they come by | `examples/planet/Leviathan.h`, `examples/world/LeviathanLayer.h` | experimental | [leviathans.md](leviathans.md) *RU* |
| Floaters: animals like jellyfish under a roof of stone, in the seas of our own planets | `examples/planet/Drifter.h`, `examples/world/DrifterLayer.h` | experimental | [drifters.md](drifters.md) *RU* |
| What a people does to its own planet and to its neighbours: air, warmth, ice, sea, plants, year by year | `src/Footprint.h`, `examples/site/forge/terra.js` | experimental | [terraforming.md](terraforming.md) *RU* |
| What a people finds beautiful, what it pays for ornament, styles by town and generation | `src/Taste.h` | experimental | [taste.md](taste.md) *RU* |
| Which of the houses that stand a people takes | `src/Chosen.h` | experimental | [liking.md](liking.md) *RU* |
| Whether a people likes a house as a whole, what it adds and paints for looks | `src/Liking.h` | experimental | [liking.md](liking.md) *RU* |
| A settlement that grows by itself: places of houses, trodden ways, common places, a wall, fields | `src/Dwell.h` | experimental | [dwell.md](dwell.md) *RU* |
| A town that grows by itself: streets, squares, walls, quays, the price of ground; other towns for those who fly, swim or think as one | `src/City.h` | experimental | [city.md](city.md) *RU* |
| A great city out of a village: middles, works, halls, how high they build, with nobody telling where | `src/Metro.h` | experimental | [metro.md](metro.md) *RU* |
| What a piece of a town looks like for a price of the ground: courts, rows, blocks, found and not given | `src/Weave.h` | experimental | [metro.md](metro.md) *RU* |
| A town of fliers in a wood that grows together: trunks, then spires, then one building | `src/SpireTown.h` | experimental | [spire-town.md](spire-town.md) *RU* |
| A town on the floor of the sea that light, waves, current and lime make into a reef | `src/ReefTown.h` | experimental | [reef-town.md](reef-town.md) *RU* |
| Current, storm and tide of a sea, from the moons, the star, the air and the spin of its planet | `src/SeaWeather.h` | experimental | [reef-town.md](reef-town.md) *RU* |
| What can be built of on the floor of a sea, by its chemistry, its waves and the hands | `src/SeaStuff.h` | experimental | [reef-town.md](reef-town.md) *RU* |
| How many the dark floor of a sea feeds, and what they build of there | `src/DarkTown.h` | experimental | [reef-town.md](reef-town.md) *RU* |
| Living in a wood and up on trunks or posts: what height saves and costs each kind of body | `src/Grove.h` | experimental | [grove.md](grove.md) *RU* |
| How a people leaves its planet and how large its ships grow | `src/Ascent.h`, `src/Outpost.h`, `src/Ferry.h`, `src/Liner.h` | experimental | [spaceflight.md](spaceflight.md) |
| Six invented systems with life unlike the Earth's: floating grazers, groves that face a still sun, mirrored colonies | `examples/site/alien` | experimental | [alien-systems.md](alien-systems.md) *RU* |
| Eola, an invented gas planet one can breathe on, and Verenitsa, the city that hangs in its clouds: walk the terraces, the market, the hall | `examples/world/Skytown.h` | experimental | [eola.md](eola.md) *RU* |
| Planets of films built anew from what the film says: the black hole of Interstellar as the light of its system, waves as high as mountains | `examples/site/films`, `examples/world/Surge.h` | experimental | [film-planets.md](film-planets.md) *RU* |
| Moons of invented planets, worked out from the planet, its star and its age | `examples/site/forge/moons.js`, `tools/world/moons.py` | experimental | [invented-moons.md](invented-moons.md) *RU* |
| The public site: home page, atlas, TOI-715 b | `examples/site.py` | experimental | [site.md](site.md) *RU* |
| The site as an application for the Mac, without a network | `tools/desktop` | experimental | [desktop.md](desktop.md) *RU* |
| A breeding, evolving population | `ecosystem` | stable | [ecosystem.md](ecosystem.md) *RU*, [tutorial 3](tutorials/03-living-population.md) |
| Walk, run and idle clips for any rig | `gait` | stable | [gait.md](gait.md) |
| Planet history, catastrophes, tree of life | `history` | experimental | [history.md](history.md) *RU*, [tutorial 5](tutorials/05-deep-time.md) |
| Coats, colour strategy, sex and age | `coat` | experimental | [coat.md](coat.md) *RU*, [tutorial 6](tutorials/06-look-and-sound.md) |
| Voices, steps and wings | `voice` | experimental | [voice.md](voice.md) *RU*, [tutorial 6](tutorials/06-look-and-sound.md) |
| Eyes, ears, echo and voice | `src/Senses.h` | experimental | [senses.md](senses.md) *RU* |
| Face, gestures and manners of a people, out of its body and senses | `src/Signals.h` | experimental | [manners.md](manners.md) *RU* |
| Pollinators, mutualisms, parasites | `symbiosis` | experimental | [symbiosis.md](symbiosis.md) *RU*, [tutorial 7](tutorials/07-hidden-life.md) |
| The sea by depth | `depths` | experimental | [depths.md](depths.md) *RU*, [tutorial 7](tutorials/07-hidden-life.md) |
| Swarms of small animals | `microfauna` | experimental | [microfauna.md](microfauna.md) *RU*, [tutorial 7](tutorials/07-hidden-life.md) |
| Sapient species, culture and tools | `sapience` | experimental | [sapience.md](sapience.md) *RU*, [tutorial 8](tutorials/08-minds.md) |
| Thinking peoples of a planet, each visitor's own | `src/Bestiary.h`, `src/Own.h` | experimental | [peoples.md](peoples.md) *RU* |
| How a people lives its life: bodies of the young, long winters, sexes and castes | `src/Lives.h` | experimental | [lives.md](lives.md) *RU* |
| Why no two of one people look alike: ages, growth, kin, faces, colour, work and wounds | `src/Selves.h` | experimental | [selves.md](selves.md) *RU* |
| The same for peoples out of the tree of life, out of their genes | `src/BecomingSelves.h` | experimental | [selves.md](selves.md) *RU* |
| Who of a people wears what: heat, rain, work, means, wear | `src/Wardrobe.h` | experimental | [selves.md](selves.md) *RU* |
| How many live together and how: alone, in packs, in houses with one mother, on the move, by robbing | `src/Society.h` | experimental | [society.md](society.md) *RU* |
| The food of a planet out of its own plants and beasts: seeds, leaves, game, herds, fields, mounts | `src/Larder.h` | experimental | [society.md](society.md) *RU* |
| Peoples with a mind in many bodies | `src/Wits.h` | experimental | [other-minds.md](other-minds.md) *RU* |
| Body vector to a draft surface | `morphospace` | experimental | [morphospace-contract.md](morphospace-contract.md) |
| The contract itself | `api` | stable | [api.md](api.md) |

## Bodies, meshes and animation (C++ runtime and tools)

| System | Entry | Page |
|---|---|---|
| Game kit: `world` reply to C++ plans, bodies with clips in milliseconds, living species | `src/Kit.h` | [template](../templates/planet-game/README.md) |
| Body vector to a skinned, textured GLB (SDF mesher, rig, UV, materials) | `src/Morph*.h`, CLI `morph export` | [morph-runtime.md](morph-runtime.md) |
| Can a finished 3D body live on its planet: bones, muscles, flight, heat, stance | `src/Mechanics.h`, `genesis_export asset --mechanics` | experimental | [mechanics.md](mechanics.md) *RU* |
| How a grown body moves: stand, walk, run, swim, fly, climb, crawl; speed, energy, gait found by lowest cost | `src/Locomotion.h` | experimental | [locomotion.md](locomotion.md) *RU* |
| Export species and worlds to Blender, Unity, Unreal (GLB, USD, USDZ) | `genesis_export` | [export.md](export.md) *RU* |
| Gait ladder, transitions, jumps, swimming and flight manoeuvres, emotion poses | `src/Gait.h`, `src/Animate.h`, `src/MorphMotion.h` | [gait.md](gait.md) |
| Coats painted into exported bodies | `src/MorphCoat.h` | [coat.md](coat.md) *RU* |
| Offline photoreal bake from CC0 sources (Python) | `examples/world.py`, `examples/bake.py` | [model.md](model.md) |

## A living world in your game (C++ headers)

| System | Entry | Page |
|---|---|---|
| Thousands of animals at game scale: herds, LOD, spawning | `src/Living.h` | [living.md](living.md) *RU* |
| Crowds on CPU and GPU, bit-exact twins | `src/LivingCrowd.h` | [crowd.md](crowd.md) *RU* |
| Quality profiles mobile to ultra | `src/Quality.h` | [quality.md](quality.md) *RU* |
| Mesh residency and streaming for open worlds | `src/Residency.h` | [streaming.md](streaming.md) *RU* |
| Behaviour per niche: herds, hunters, flyers, schools | `src/Behavior.h` | [behavior.md](behavior.md) *RU* |
| Social life: leaders, rut, young, territories | `src/Social.h` | [social.md](social.md) *RU* |
| Memory and learning: herds remember the player | `src/Memory.h` | [memory.md](memory.md) *RU* |
| Ecology as gameplay: plants, grazers and predators balanced per cell | `src/Ecology.h` | [living-ecology.md](living-ecology.md) *RU* |
| Living world as a game: weather, fire, floods, catastrophes, villages, consequences | `src/Realm.h`, `src/Weather.h`, `src/Wildfire.h`, `src/Settlement.h` | [realm.md](realm.md) |
| Culture of the people: tools, building, trade, war between villages | `src/Culture.h` | [culture.md](culture.md) |
| All of the above as one object for a game: step, deeds, notices, save | `src/KitGame.h` | [template](../templates/planet-game/README.md) |
| Quests: field journal of species, village tasks, goals | `src/Quest.h` | [quest.md](quest.md) |
| Hunting, breeding, domestication | `src/Husbandry.h` | [husbandry.md](husbandry.md) *RU* |
| Riding, pack and draught animals under gravity | `src/Mount.h` | [mount.md](mount.md) *RU* |
| Biomes on the game map, migrations, day and night | `src/Landscape.h`, `src/Biome.h` | [landscape.md](landscape.md) *RU* |
| Length of the day, axial tilt, tidal locking, day against night, dry months and droughts | `src/Spin.h`, `src/Daily.h`, `src/Biome.h` (`placeYear`) | [turning.md](turning.md) *RU* |
| Plant wind sway, growth and seasons on TerraWeave | `src/PlantLife.h`, `src/PlantLifeTerra.h` | [plantlife.md](plantlife.md) *RU* |
| Leaf pigments from the light at the leaf (star, air, water, photosynthesis edge) | `src/Pigment.h` | [pigments.md](pigments.md) *RU* |
| Sky, haze and sunlight from the planet (PRISMA) | `src/Sky.h` | [sky.md](sky.md) |

## Scenes, Studio and agents

| What | Entry | Page |
|---|---|---|
| Demo scene: a whole planet alive in one window | `examples/scene/run.sh` | [scene.md](scene.md) *RU* |
| Open-world scene with TerraWeave plants and real bodies to the horizon | `genesis_wild` (`examples/scene/WildScene.cpp`) | [landscape.md](landscape.md) *RU*, [streaming.md](streaming.md) *RU* |
| AIVERSE Studio plugin: planet panel, catalog, world codes, agent ops | `studio/` | [studio.md](studio.md) *RU* |
| Agent skill: plain description to a `world` request | `skills/genesis-world` | [SKILL.md](../skills/genesis-world/SKILL.md) |

## Platforms, determinism and multiplayer

- Both numeric modes, and what determinism buys you: [guide.md, section 5](guide.md#5-numeric-modes-and-determinism).
- [CI](../.github/workflows/ci.yml) runs both numeric modes in one Linux job on each push to `main`.
  Run [Platforms](../.github/workflows/platforms.yml) manually to compare deterministic outputs byte for byte
  across Linux GCC, macOS AppleClang and Windows MSVC.
- Damaged saves, network messages and world codes, the search for memory errors, the iPhone simulator: [hostile-bytes.md](hostile-bytes.md).
- Saved games that outlive an SDK update, and build ids: `src/Save.h`, `src/Build.h` ([saves.md](saves.md)).
- Lockstep multiplayer: `src/Sync.h` keeps every peer's living world in step by exchanging only player inputs per
  tick, never animals; the transport stays with the game ([multiplayer.md](multiplayer.md) *RU*).
- Rule for new living-world code: call `dmath::` from `src/DetMath.h` for trigonometry, `exp` and `hypot`, not `std::`.
  libm differs between operating systems, and one differing bit desyncs a multiplayer session.

## Visual series

- [Fly from orbit to 2 cm in a browser](lunar-web/README.md) or [prepare native STRATA pages](lunar-strata.md).
- [Fly the current lunar demo and check the memory budget](lunar-budget/README.md).
- [Inspect lunar spacecraft and memory measurements](lunar-craft/README.md).
- [See the revised lunar descent](lunar-v3/README.md). Compare matching
  views of Copernicus and follow LOD, STRATA and MACRO in the
  [native flight recording](lunar-v3/flight.mp4).
- [Fly from orbit to the lunar surface](lunar-v2/README.md). Watch the
  [36-second descent](lunar-v2/flight.mp4), compare MACRO3 on and off,
  or [take control in AIVERSE](lunar-flight.md).
- [The Moon and Copernicus](lunar/README.md). Download the two GLBs,
  [render them in AIVERSE](lunar-native.md) and
  [reproduce the reference views](lunar.md).

## Science and papers

| What | Entry | Page |
|---|---|---|
| Dione ocean heat budget | `tools/reproduce/dione/budget.py` | [Methods and results](dione/README.md) |
| Orbital drift and the allocation of tidal heat | `tools/reproduce/migration/invert.py` | [Methods](migration.md), [results](migration/README.md) |
| Resonance locking and Saturn's torque | `tools/reproduce/locking/Study.cpp` | [Methods](locking.md), [results](locking/README.md) |
| Rock tides and planetary torque | `tools/reproduce/core/Study.cpp` | [Methods](core.md), [results](core/README.md) |
| Ice shell and basal heat | `tools/reproduce/shell/Study.cpp` | [Methods](shell.md), [results](shell/README.md) |
| Viscoelastic moons, convection and brines | `tools/reproduce/mantle/infer.py` | [Methods](mantle.md), [results](mantle/README.md) |
| Resonant satellites and dark oceans | `tools/reproduce/abyss/study.py` | [Methods](abyss.md), [results](abyss/README.md) |
| Long-term carbon, moon oceans and evolving food niches | `tools/reproduce/horizons/study.py` | [Methods](horizons.md), [results](horizons/README.md) |
| Seasonal warming, volcanic thaw and hydrothermal refuges | `tools/reproduce/thaw/deglaciate.py` | [Methods](thaw.md), [results](thaw/README.md) |
| Regional dust, air–sea exchange, food recovery and Pliocene temperatures | `tools/reproduce/winter/experiment.py` | [Methods](winter.md), [results](winter/README.md) |
| Marine ice, under-ice production, dormancy and the Last Glacial Maximum | `tools/reproduce/cryosphere/replay.py` | [Methods](cryosphere.md), [results](cryosphere/README.md) |
| Ocean layers, refuges, diet switching and recolonization | `tools/reproduce/refugia/study.py` | [Methods](refugia.md), [results](refugia/README.md) |
| Volcanic carbon, impact winter and marine food webs | `tools/reproduce/crises/report.py` | [Methods](crises.md), [results](crises/README.md) |
| Ocean temperatures, geological crises and generation turnover | `tools/reproduce/geologic/report.py` | [Methods and data](geologic.md), [results](geologic/README.md) |
| Rotating surfaces, stellar activity and 256 evolving species | `tools/reproduce/systems/report.py` | [Methods and custom input](systems.md), [maps](systems/README.md), [observations](diversity.md) |
| Multiple stars, eclipses and thermal storage | `tools/reproduce/multiple/report.py` | [Methods and custom input](multiple.md), [results](multiple/README.md) |
| Regions, modern forecasts and Earth history | `tools/reproduce/regions/report.py` | [Methods](regions.md), [residuals and checks](regions/README.md) |
| Inherited traits, trophic exchange and a shared atmosphere | `tools/reproduce/feedback/report.py` | [Methods](climate-feedback.md), [trajectories and historical checks](feedback/README.md) |
| Daily oxygen, nutrients, competing grazers and recovery | `tools/reproduce/persistence/report.py` | [Methods](persistence.md), [trajectories and checks](persistence/README.md) |
| Primary production, food supply and dissolved oxygen | `tools/reproduce/production/report.py` | [Methods](production.md), [results and sensitivity](production/README.md) |
| Atmospheric absorption and illumination by depth | `tools/reproduce/absorption/report.py` | [Methods](absorption.md), [results and bounds](absorption/README.md) |
| Kerr orbits, clocks, tides and microwave background heating | `tools/reproduce/kerr/report.py` | [Methods](kerr.md), [results and comparisons](kerr/README.md) |
| Early stars, atmospheric transport, resonant orbits and thermal interiors | `tools/reproduce/coupled/report.py` | [Methods](coupled-history.md), [data and comparisons](coupled-history/README.md) |
| Solar System histories, water inventories, ice and heat budgets | `tools/reproduce/history/report.py` | [Methods](system-history.md), [data and comparisons](system-history/README.md) |
| Paper A (exoplanet climate and life model): manuscript, figures, data provenance | `paper/A` | [paper/A/README.md](../paper/A/README.md) |
| Reproduce the papers from an empty machine: pinned engine, CTest, figures, container, citation | `tools/reproduce/reproduce.sh` | [reproduce.md](reproduce.md) |
| The lifeless twin of a planet: photochemistry, abiotic oxygen, which gases are evidence | `exoplanet` key `lifeless`, CTest `exoplanet_lifeless` | [lifeless.md](lifeless.md) |
| Transit spectra with and without life, transits JWST needs, dated forecast for TRAPPIST-1 e | `exoplanet` key `spectrum`, CTest `exoplanet_spectrum` | [spectrum.md](spectrum.md), [forecast](forecast-trappist-1e.md) |
| Limits of Earth's organisms against known places and Apai et al. 2025 | CTest `exoplanet_organisms` | [organisms.md](organisms.md) |
| Is there water: density, day-side heat, starspots of a real planet | `exoplanet` key `water`, CTest `exoplanet_water` | [water.md](water.md) |
| Validation of the exoplanet column against line-by-line, Earth, Mars, Venus, THAI, JWST | CTest `exoplanet_validation` | [validation.md](validation.md) |

## Research archive (legacy methods)

The science track that GENESIS grew out of. These methods are `legacy` in [api.md](api.md): they still answer and
are still tested, but they will not get new features, and a decision about them is part of 1.0.

| Method | Pages |
|---|---|
| `simulate`, `generate`, `anatomy` | [gallery.md](gallery.md), [collection.md](collection.md) *RU*, [fauna-anatomy.md](fauna-anatomy.md) *RU*, [fauna-head.md](fauna-head.md) *RU*, [fauna-legs.md](fauna-legs.md) |
| `grow` | [growth.md](growth.md) *RU*, [morphology.md](morphology.md) *RU* |
| `biosphere`, `fauna` | [biosphere.md](biosphere.md) *RU*, [community.md](community.md) *RU*, [fauna.md](fauna.md) *RU*, [atmosphere.md](atmosphere.md) *RU*, [habitat.md](habitat.md) *RU*, [ecology.md](ecology.md) *RU* |
| `origins` | [origins.md](origins.md) *RU*, [origins-selection.md](origins-selection.md) *RU*, [origins-body.md](origins-body.md) *RU* |
| `physiology` | [physiology.md](physiology.md) *RU*, [physiology-view.md](physiology-view.md) *RU*, [organs.md](organs.md) *RU*, [movement.md](movement.md) *RU*, [feedback.md](feedback.md) *RU* |
| Python mesher quality protocol | [morphospace-q1.md](morphospace-q1.md), [morphospace.md](morphospace.md) *RU* |

Project notes: [related.md](related.md) *RU* (similar projects), [branch-inventory.md](branch-inventory.md) *RU* (branch cleanup, Dec 2026).
