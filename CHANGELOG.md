# Changelog

All notable changes to the GENESIS SDK. Versions follow [semantic versioning](https://semver.org);
reply schemas and stability levels are defined in [docs/api.md](docs/api.md).
Add new entries under **Unreleased**; released sections are frozen (0.1.0 is tag `v0.1.0`, commit `0591828`).

## Unreleased

- World viewer on AIVERSE: [loose ground is made of single grains](docs/macro-materials.md#песчинки-как-тела) in the last centimetres: sand, dust, soil and snow as whole bodies at their own heights with shadows, sizes and minerals of the body (Mars after MAHLI). Titan has rounded cobbles as at Huygens' site and seas of organic sand where Cassini's mosaic is dark.
- World viewer on AIVERSE: on the time slider [the continents of the Earth move](docs/planet-time.md#материки-земли): Columbia, Rodinia, Pangaea, the opening Atlantic and an assumed future supercontinent, 120 plates by Cao et al. 2024 with heights by Scotese & Wright 2018 (`examples/drift.py`).
- World viewer on AIVERSE: [what rises over the land](docs/volcanoes.md#на-суше-и-в-небе) (`examples/world/Smokes.h`): the jet of gas and water of Lake Nyos, steam over Anak Krakatau, and the double trail of the Chelyabinsk meteor, there while its card is open.
- [Sound on the site](docs/sound.md): the pressure waves of the Perseus cluster (NASA, Chandra) and the first merger of black holes, GW150914 (LIGO), labelled as data turned into sound.
- Cities: the Netherlands and Flanders have narrow houses of dark brick with stepped gables to the street (drawn, the map gives only outlines and heights).
- [Sound on the site](docs/sound.md): black holes ring by their mass, gravitational waves turned into sound and labelled as a calculation; the pitch sinks on the way down to the horizon.
- World viewer on AIVERSE: [rubble and drifts of dry bodies](docs/world-viewer.md#россыпи-и-наносы) (`examples/planet/Drifts.h`): stones in swarms with bare dust between them, half buried, with banks and wind tails of sand; new material `rubble` in place of pale specks on Mars.
- World viewer on AIVERSE: [Paris by the Eiffel Tower](docs/landmarks.md#место-целиком) worked out as a whole place: the Seine below its quays, the Pont d'Iéna, landing stages and boats, the terrace, stairs and basins of the Trocadéro with volumetric jets (`examples/world/Fountains.h`), the gardens and the Champ de Mars by the open map, the foot of the tower close up. The tower's light show and modern sculptures are not copied.
- World viewer on AIVERSE: [black smokers smoke](docs/volcanoes.md#дым-и-объёмный-vfx-движка): billowing plumes from the engine's own gas solver, hot water that bends light, chimneys after NOAA's pictures, and the life of each place on them: Rimicaris swarms, Ridgeia, Vulcanolepas, mussels, crabs, Sclerolinum (six new models). Every volcano has its own floor: rust, ash with boulders, blocks of pumice, white mats. The cards now stand within reach of the lamp.
- Cities: the World Trade Center in New York as a whole place: the memorial with water falling into its two pools, the museum, the Oculus, the site of the last tower; shop fronts, entrances and letters on the Empire State and the Chrysler ([docs/landmarks.md](docs/landmarks.md#место-целиком)); an eighteenth stuff, plates of smooth limestone.
- Cities: three more whole places after photographs ([docs/landmarks.md](docs/landmarks.md#место-целиком)): in Tokyo the temple Zojo-ji with its gate and court, and Tokyo Tower with the house at its foot; in Amsterdam the Westerkerk made anew on its square; in Lagos the National Arts Theatre made anew with its grounds.
- Engine pin raised to AIVERSE `9c56b836` (5.1.0 with PRs 663 and 664). The sea of the world viewer is now the engine's own: its waves, surf, bed and view from under water live in NEREID (`engine/render/NereidSea.h`), so games and the site draw the same water. `examples/world/Sea.h` only tells it the air, the heights and the searchlight, `Waves.h` is gone ([docs/sea.md](docs/sea.md#море-на-движке-aiverse)). Far from any shore no waves are counted.
- Cities: goods, figures and lamps behind the panes of shops (drawn, not of the map), lamps along both sides of boulevards, no shimmer on walls that share one plane, brick houses of Britain and plastered ones of old Russian centres, columns of signs in the shopping streets of Japan, Korea and China.
- [Sound on the site](docs/sound.md) is quieter: planets and stars play as a faint background from orbit, the Earth's radio waves are heard only beside a satellite and fade with distance; `GenesisSound.place(view)` reads both viewers.
- [Set lava](docs/macro-materials.md#застывшая-лава) close up on AIVERSE: ropes, sharp blocks, a skin of glass with burst blisters and pillows under water, sculpted in Blender and carried on by the engine's grains; `Cover::lava` says where, the bed of the deep has it.
- World viewer on AIVERSE: [Venus close up](docs/world-viewer.md#плиты-венеры) (`examples/planet/Slabs.h`): slabs of layered basalt with cracks, true edges and rubble, dark soil between them, orange light of the thick sky that fades in cracks; sharp down to a millimetre. Stones of all bodies no longer stand on upright sides or hang over edges, and darken the ground under them where the sky gives the light.
- Licence: the SDK stays under Apache-2.0. The site, the common scene, the demos (PolyForm Noncommercial 1.0.0) and their models, textures and pictures (CC BY-NC 4.0) may no longer be sold; versions published earlier stay under Apache-2.0. The border is in [LICENSE](LICENSE) and `LICENSE.map`, `tests/licences.py` keeps it.
- Solar System: Saturn's rings from Cassini's stellar occultation, names of bodies from Wikidata.
- Every craft on the ground of the Moon can be looked at ([docs/craft.md](docs/craft.md#следы-падений)): new models of Luna 9, Luna 13, LEV-1, LEV-2, the Chang'e 6 rover, MAPP, YAOKI and Grace, painted surfaces on the older lunar models, and a crater with wreckage at 51 places of falls (`tools/craft/moon.py`, `tools/craft/moon_craters.py`, `planet::Tracks`). Craters measured by LRO have their true size; the cards say what is a guess.
- Cities: the travelling palace in Tver with its court and garden and Cathedral Square, made anew after photographs ([docs/landmarks.md](docs/landmarks.md#место-целиком)); a seventeenth stuff for buildings, fresh whitewash.
- Cities: rivers lie under the streets behind stone embankments, joinery of shops, gates and flowers on fronts, a light mode for phones.
- Site: [a manometer under the thermometer](docs/site.md#манометр) (`examples/atlas/manometer.js`): how hard the air, the water or the gas presses where the camera is, on one logarithmic dial for all worlds with the Earth on top, how many times that is more or less than at sea level, and where the number comes from. Thermometer: planets of other stars and the hour of the day also work in the AIVERSE scene, the zero of the scale no longer reads "−0".
- Site: the searchlight is a torch in the hand, light from the camera where it looks: a spot with a sharp edge that grows and pales with the height, offered from 6 km; the planet stays dark from orbit ([docs/site.md](docs/site.md#прожектор)).
- World viewer on AIVERSE: the shadow of a craft or a stone starts at its foot, no sunlit strip under the wheels of a rover ([docs/craft.md](docs/craft.md#на-aiverse)).
- Planet viewer: animals no longer appear before the camera; places and models are made ready from 20 km down, and a late herd waits until nobody looks at its place.
- Site: the cloud of satellites is drawn only with its box ticked and never while one craft is chosen; belts of asteroids stay away then too, on the site and in the viewer on AIVERSE. The arcs of planets and moons stay beside a chosen craft, on a narrow screen as one button ([docs/solar.md](docs/solar.md)). Pictures no longer show through each other at the end of a flight to a craft.
- World viewer on AIVERSE: cities closer to photographs of the same places ([docs/cities.md](docs/cities.md)): true roofs and chimneys as far as houses are seen, sheet iron and coloured plaster in Russian towns, shutters, twin carriageways of the right width, cars, people, signs and furniture in the streets.
- World viewer on AIVERSE: [the trees of towns](docs/world-viewer.md#лес) are those people plant, by the part of the world: linden, maple, plane, horse chestnut, Lombardy poplar, silver birch, blue spruce, with leaves of their true size and shape, also in parks among houses. Their models load when a town is near.
- World viewer on AIVERSE: [famous buildings](docs/landmarks.md) stand in the cities with models of their own (St Basil's, the Kremlin, Notre-Dame, the GUM, the Historical Museum and the Kazan cathedral on Red Square, the Palais de Chaillot, the Dome of the Invalides, the Eiffel and Tokyo towers, three skyscrapers of New York, Lagos, Amsterdam, Tver): `examples/world/Landmarks.h`, `tools/landmarks`, sixteen stuffs, five levels of detail.
- Site: the small globe with the place under the camera stands bottom right on wide screens and no longer covers the scale of depth and its note under water ([docs/site.md](docs/site.md)).
- Craft on the site: a leftover scroll of a trackpad no longer stops the flight to a chosen craft kilometres short of it, the camera fits the distance to the true size of the model, and the card says when a model did not load. Marks of craft and places behind the body, beyond the horizon or in thick clouds are neither drawn nor clickable, on the site and in the viewer on AIVERSE ([docs/craft.md](docs/craft.md#метки)).
- **Warm-blooded animals must be able to stay warm** ([docs/mechanics.md](docs/mechanics.md#тепло-и-ноги-при-выборе-тела)). `bodyplan::options` drops endotherms whose heat does not cover the coldest month (`warmthReserve`), so scaled or shelled warm fish, small bare seals and furred insects no longer come up in evolution, history or the ensemble; they are cold-blooded, insulated or absent. The `cold` check takes the conductance of living coats and the summit metabolism of birds (a chickadee at -15 °C used to fail). Legs of chitin flyers thicken with the load each carries. Climate, verdicts and timelines are unchanged; lists of alternatives and some histories differ.
- World viewer on AIVERSE: [trains and airliners of the Earth](docs/world-viewer.md#поезда-и-самолёты): live places of airliners from adsb.lol, computed trains on the real tracks of the map (`Traffic.h`, `Flights.h`, `Trains.h`).
- Site: 92 more craft wear [painted surfaces](docs/craft.md#нарисованная-поверхность) with foil, seams, rivets and solar cells: all at Venus, the orbiters of Mars, and the far ones, Voyager, Cassini, Juno, New Horizons, Rosetta, Hayabusa2 among them (`tools/craft/skins.py`). Painted models take a third less room (`tools/craft/pack.py`).
- World viewer on AIVERSE: [famous buildings](docs/landmarks.md) stand in the cities with models of their own (a place made whole round Notre-Dame: `examples/planet/places/NotreDame.h`; St Basil's, the Kremlin, Notre-Dame, the GUM, the Historical Museum and the Kazan cathedral on Red Square, the Palais de Chaillot, the Dome of the Invalides, the Eiffel and Tokyo towers, three skyscrapers of New York, Lagos, Amsterdam, Tver): `examples/world/Landmarks.h`, `tools/landmarks`, sixteen stuffs, five levels of detail.
- World viewer on AIVERSE: [the cities of the Earth](docs/cities.md) with the roads and railways between them: lights from orbit, houses and streets of the open map anywhere on the Earth, fronts with depth from Blender, worn plaster and brick, rooms behind the windows, Terra's trees along the streets, cars and lamps; what is measured and what is made up is told apart in the document.
- [Measured heights of the whole Moon](docs/moon-heights.md) for the viewer on AIVERSE (`examples/planet/MoonHeights.h`): LOLA at 950 m, and at 118 m around every landing place.
- World viewer: the Titanic's bow rebuilt after expedition footage ([docs/places.md](docs/places.md#на-aiverse)). Sculpted surfaces of rust, crust, paint, planks and silt (`tools/places/skin.py`) with MACRO's grains below a centimetre, metal eaten through with ragged edges, and rusticles, flakes and silt drawn by the card from one set of thirty round shapes (`tools/places/rusticles.py`), each as finely as it is near. The lamp under water throws shadows and its light goes from surface to surface.
- World viewer on AIVERSE: [light under water](docs/sea.md#свет-под-водой): the searchlight throws live soft shadows on the bed, in the water and from wrecks, its light goes from surface to surface through the engine's GI, the beam scatters and red is lost with distance; nothing is baked (`examples/world/Lamp.h`).
- Paper B recalculated on the one animals criterion (oxygen, CO2 at most 5 kPa, at most 50 °C): animals and intelligence now wait on an animal clock `A` (paper/B Section 2.1). Kepler-186 f, LHS 1140 b, Proxima b (also without LTT 1445 A b) and an Earth twin at 0.3 M_sun reach no animals, their air being rich in CO2; TOI-700 d animals ever 0.91 gated, 0.21 hard; best twin odds at 0.4-0.6 M_sun. Earth unchanged. Data, Tables 3-4, minds section and PDF updated.
- [Real surfaces for the craft of Mars](docs/craft.md#нарисованная-поверхность) (`tools/craft/skin.py`): paint, metal, foil, seams, rivets, scuffs, flags and dust in colour, relief and gloss maps on 40 models. Perseverance, Curiosity, Spirit and Opportunity, InSight, Ingenuity, Viking, Mars Odyssey, MGS and MAVEN are now NASA's own models. InSight's instruments stand on the ground, Ingenuity has its broken blades. The site's viewer reads normal and occlusion-roughness-metal maps.
- Site: a lander that has fallen lies on its side or leans as it does on the Moon: `at.tilt` in [the craft format](docs/craft.md), for SLIM, IM-1, IM-2 and Luna 23.
- Rover ruts and footprints for the viewer on AIVERSE ([docs/craft.md](docs/craft.md#колеи-и-следы)): `examples/planet/Tracks.h` presses routes into the ground of any body, with the 2132 sections of the Moon in `examples/craft/moon.tracks.bin`. 19 models of lunar craft joined the common set with pictures for the cards. A walker for the same viewer (`examples/world/Foot.h`): pace and jump by the body's gravity, fresh prints behind.
- Under water on the site: the bed no longer drops out of the picture when measured heights come late, the lamp of the diver reaches twice as far and keeps the colour of rust and mud, no half-black picture below 300 m, no cartoon bubbles; fish of a school turn one by one; WASD flies through the surface both ways and never into the bed ([docs/sea.md](docs/sea.md)).
- Sea animals and plants of the site have [real skins](docs/sea.md#жизнь-земли): all 52 models remade in Blender with scales, folds, scars and fin rays, a relief picture and light that comes through thin parts (`NAME.r.webp`); the sea pig, isopod, octopuses, anglerfish, turtle and whales are sculpted anew as one skin (`tools/blender/sea_form.py`). The folder grew from 6 to 24 MB, a dive loads only the kinds that live there.
- **Body sizes change: every plan weighs what it says** ([docs/mechanics.md](docs/mechanics.md)). Trunks fitted their mass only for legged walkers; the finished bird weighed 2.1 times its plan, the furred glider 3.4 (its legs failed the strength check), fish 1.4, octopus 13. `trunkOf` in `src/BodyPlan.h` cuts the length or girth of every form; wings, legs and flyers' tails keep their length, the choice of plans and the Earth validation table do not change.
- Wrecks look like footage of the real ones: rusticles under every edge, portholes with rims, frames and pipes on the mud; the Titanic's bow ploughed into a wall of mud with its chains and anchors, her stern with crushed decks and the engines standing in the break ([docs/places.md](docs/places.md)). All models of `tools/places/wrecks.py` are built anew; a position's spare fourth number holds the height above the keel, for riveted plates.
- Lizards, newts and two-legged animals have anatomy too ([docs/morph-runtime.md](docs/morph-runtime.md#game-anatomy-morphanatomyh)): sprawled thighs and flat feet with splayed toes, a trunk balanced over one pair of legs, scaled walkers with a reptile's skull and tail; claws stay on the feet. A bake whose mesh folds tries coarser grids. Bake version `genesis-bake/10`.
- Still water of `genesis_wild` freezes in winter (`examples/scene/LakeIce.h`, `plantlife::Phase::iceMm` from the biome's monthly temperatures): dark ice, cracks and wind-drawn snow; the land at the horizon turns white with the snow.
- Planet viewer: the ice no longer holds up the first picture. Its heights are programs of their own (`heightIce`, `heightCrust`), built aside after the planet is in the picture and only for worlds with ice; tiles with ice are made again when it is there. Without a video card the Earth opens in 9.5 s instead of 28, Europa in 9 instead of 31; not measured on a real one yet.
- Lunar web player: crater rims are no longer circles. Fresh craters have broken rims, slides and hummocky ejecta ([surface shading](docs/lunar-web/README.md#surface-shading)).
- Ice of the planets in C++ for the viewer on AIVERSE ([docs/globe.md](docs/globe.md#ice)): floes with their own thickness and underside, glaciers, icy crusts on the tiles of the ground, and icebergs as closed bodies that float by their weight (`examples/planet/Ice.h`, `Iceberg.h`). `Cover` has a share of clear ice. In the present viewer the middle of ice sheets lies under snow instead of scaly clear ice.
- Site: [a searchlight](docs/site.md#прожектор) (`examples/atlas/lamp.js`): over the dark side of a planet, moon, asteroid or craft a glass button turns on a beam from the camera that follows the pointer. A button in the panel of time takes the hour to daylight and turns the camera to the star; the small Sun of far worlds dazzles and is no longer lost among the stars.
- Site: [every known asteroid and comet](docs/solar.md#все-известные-астероиды-и-кометы) on its own orbit (`examples/solar/small.js`, data of JPL by `tools/solar/small.py`), as dull stones instead of bright dots. A search by name, number or designation, groups with counts, a card and the whole orbit of the chosen body; a new world «Comets».
- [Submarine volcanoes](docs/volcanoes.md): 17 real ones among the places of the site's Earth with cards in eight languages.
- [Places of known disasters](docs/places.md) on the site's Earth: 68 marks with cards and a flight, and 24 wrecks to dive to at their true place and depth (the Titanic in four parts, Britannic, Lusitania, Estonia, Endurance, Bismarck, Yorktown, Yamato, the submarines Scorpion, K-129, Komsomolets and others). `sea.js` takes measured depths (`view.places.deeps`) and can show the water thin and lit (`sea.veil`).
- Planet viewer: the programs of the stones are built while the planet is far and the pictures of the ground go to the video card one a frame, so the first descent does not stop there (`warm` in the layers' contract of `orbit.js`). Not measured on a real video card yet.
- Asteroids, small moons and comet 67P: [macro down to 4 cm](docs/solar.md) on all 36 bodies (`examples/solar/rock.js`), gravel, pebbles, grains and stones with shadows; before, the descent ended at 2 % of the radius (Vesta 3 km). Ceres: the camera near the ground stood in the wrong place where the land is above 20 km (`orbit.js`).
- [Sound on the site](docs/sound.md) (`examples/site/sound.js`): a button, off by default, plays what the chosen world sounds like and says what it is: a recording (Mars), data turned into sound (the radio of the Earth, Jupiter and Saturn, the tones of the Sun) or a calculation (wind, sea, falling through a giant, the star of an exoplanet). Where there is no air it stays silent. CTest `site_sound`.
- The arc beside a world holds all that has a name in its scene ([docs/solar.md](docs/solar.md)): moons, craft that fly there now, the rest in a group that unfolds; near the ground and under water satellites no longer answer the pointer.
- Site: below a kilometre the height scale speaks metres and centimetres; a tile with the distance from the Earth now, nearest and farthest, and the time of light.
- Site: two tabs beside the logo ([docs/site.md](docs/site.md#вкладки-планеты-и-атлас)). «Planets» is the 3D alone, without scrolling; in
  «Atlas» the planet moves aside and an article about it scrolls next to it: story, numbers, places, spacecraft, evolution, animals, tree of
  life. Stories about 33 worlds in eight languages; old links open the right article. The atlas is a module now (`examples/atlas/life.js`).
- [Models of the last spacecraft without one](docs/craft.md): MRO, Mars Express, Trace Gas Orbiter, Hope, Nozomi, MarCO, IMAP, Aditya-L1, SOLAR-1, Gaia, Shin'en and MINERVA; craft that passed Mars show the model of their own set. ACE, Wind, DSCOVR, IMAP, Aditya-L1 and SOLAR-1 get their true place from the daily feed.
- Site: the time of day is a picture on glass (`examples/atlas/daytime.js`): the sky of every hour, the star on its true way over the horizon, signs for the time to sunset and the length of the day; the words open on hover. [One glass for all panels](docs/site.md#стекло-панелей) (`examples/atlas/glass.js`); the coordinates moved to the lower left corner.
- `genesis_globe` writes clouds as a layer with a thickness ([docs/globe.md](docs/globe.md#карты)): `cloud-layer.jpg` (amount, cirrus, height of the tops) and `clouds` in `globe.json` (base, tropopause, wind, circulation cells), all from the planet's climate. The flat `clouds.jpg` is unchanged.
- A box “Artificial satellites”, first on the arc of moons of the site ([docs/solar.md](docs/solar.md)): hides or shows the points, orbits and names of spacecraft round every world; the choice is kept in the browser.
- [Mars: spacecraft and rover tracks](docs/craft-mars.md): 54 craft with cards; the paths of Sojourner, Spirit, Opportunity, Curiosity, Perseverance, Zhurong and Ingenuity's 72 flights lie on the ground unbroken from the lander to the parked machine, as ruts close by and a line from a height, reconstructed stretches dashed and labelled. Layer `examples/atlas/sites.js` keeps the grown ground passable where a craft stands.
- Snow and sand up close ([docs/macro-materials.md](docs/macro-materials.md)): snow is fine grains frozen together with light passing through and rare sparkles instead of white facets, sand is a mixture of three sizes of grains instead of an even tiling; one snow on ground and ice. The grain shader is shared with C++ (`tools/macro/skin.py`).
- Planet viewer: no more beds of rock on airless bodies (Ceres, Mercury, moons), where they looked like contour lines.
- Planet viewer: land higher than the clouds no longer cuts ragged holes in them (Proxima Centauri b, TOI-700 d), they thin out up its slopes. Volcano chains of computed planets are uneven in distance, size and outline instead of a row of equal dots; maps drawn before keep the old ones until `genesis_globe` runs again.
- [Heights of the whole Earth](docs/globe.md#высоты-земли) in the viewer: land to 30 m, ice sheets and sea floor to 2 km, loaded tile by tile from the open Terrain Tiles as one descends; `view.heightAt(lat, lon)` and `GenesisHeights` answer the height at any point. `earth-relief.bin` is made anew from the same data. Offline the 20 km relief stays.
- Spacecraft close up ([docs/solar.md](docs/solar.md)): the ISS, Hubble, Webb, LRO and Juno keep NASA's own pictures at full size with relief, fine texture of the skin from a few metres and reflections; no flicker of skins that share a place; Hubble has its wings of 2002 and an open tube with the mirror; LRO looks at the Moon with its instruments, not with the engine. Each point of a card flies the camera to its place (`go: {at, eye}`). A hidden planet no longer draws behind Webb, which stopped the page.
- [Macro materials](docs/macro-materials.md) for close-up views: 41 materials of sand, soil, rock, snow, litter, moss, leaves and bark on the MACRO grains of the AIVERSE engine (`tools/macro/Export.cpp`, `examples/atlas/macro.js`) over shapes modelled in Blender (`tools/blender/cover.py`). Planets with air choose sand, soil, rock and snow by their climate, colour and volcanism; grains stay sharp below a centimetre. All materials: `atlas/macro/`. `tools/macro/pack.py` writes them as layers of a texture array (`examples/world/materials`) and as glTF for AIVERSE.
- **`exoplanet` numbers change: two temperatures that were no balance** ([docs/exoplanet.md](docs/exoplanet.md#one-planet-one-answer)). On frozen planets CO2 above its frost point freezes onto the ground (Kepler-442 b at twice its distance 40 → 207 K; the cold samples of Kepler-186 f). An air thinner than 0.3 of Earth's keeps its clouds (Earth with 1/30 of its air 147 → 2 °C; TOI-700 d 4.5 → 3.5 °C). A wet planet with no balance below the search's end is a runaway. A sea that has a balance below the steam no longer lands on the flat steam branch (lifeless Earth with 1/12 of its nitrogen 96 → 9 °C): the lifeless twin needs 1/20 of Earth's nitrogen, not 1/5, before oxygen alone stops being evidence.
- [The ground of small bodies in C++](docs/globe.md#the-ground-in-c-examplesplanet) for the viewer on AIVERSE (`examples/planet/Rock.h`): 36 asteroids, small moons and comet 67P from their measured shapes down to centimetres.
- [The ground of planets in C++](docs/globe.md#the-ground-in-c-examplesplanet) for the viewer on AIVERSE (`examples/planet`): heights, colour and shares of sand, soil, rock, snow and grass from orbit down to a centimetre, the same planets as in the first viewer, with uneven craters and the measured shores and plains of the Earth and Mars left as measured.
- [Spacecraft of the Earth and the Moon](docs/craft.md): models and cards of Chandra, XMM-Newton, Tiangong, Vanguard 1, Danuri, Chandrayaan-2 and ARTEMIS P1/P2; the lunar demo of the main screen steps aside while one is looked at.
- [Animals on the living planets](docs/globe.md#animals-examplesatlasfaunajs): herds and flyers on the ground of `orbit.js`. The Earth has eleven real species in the lands where they live, other planets with animals show the bodies the model computed for them, labelled so. Main screen: button «К животным».
- Time slider: the layout follows the width of its section (container queries), so it fits a column of an article ([docs/planet-time.md](docs/planet-time.md)).
- Time slider: the planet was a black disc on Apple GPUs (a rounding error made the air NaN); checked on an M3 Ultra for all 11 planets and 11 ages each.
- Planet viewer: [ice up close](docs/globe.md) (`examples/atlas/ice.js`, a layer beside `orbit.js`). Sea ice is separate floes from kilometres to metres with edge and thickness, cracks, leads, pressure ridges, drifts, melt ponds and icebergs; glaciers have crevasses and swept blue ice; Europa and Enceladus have ridges and cracks; snow has grains at 2 cm. What is seen stays in place on approach, only detail is added.
- The [time slider](docs/planet-time.md) shows today's Earth with its real cover: forests, grass and ice come from the satellite maps of the globe, and the maps of other ages are shifted by what the model misses today.
- Planet viewer: [seas with real waves](docs/globe.md#вода) (`examples/atlas/water.js`): a wind-wave spectrum from 2.3 km to 1 cm by FFT, a mirror of the planet's sky, foam, clear shallows with light on the bed, surf and wet sand; the camera rides on the waves. The way under water shows the same surface from below.
- The globe of the Earth wears its real cover: forests, grass, glaciers (ESA WorldCover 2021) and the colour of deserts (Sentinel-2) replace the model's; `genesis_globe --cover`, `tools/site/earth_cover.py` ([docs/globe.md](docs/globe.md)). Deserts have a shape near the ground (`examples/atlas/landforms.js`): dunes with slip faces in the Earth's 36 real sand seas and wherever a planet has loose sand, steps and canyon walls in dry table land. Mountains have big folds with calmer flanks, sharp crests, filled valleys and snow on the heights; weak gravity no longer makes them spiky. Shores and foothills of computed planets have bays, capes and islands instead of the smooth lines of the 20 km map; high plains are plains, not a field of 40 km bumps.
- [Spacecraft of the planets](docs/craft.md): every craft that reached Venus (50) and the craft of 30 more bodies stand on the site's living views, with a flight to the model, a card, the error of the place and its fate; `examples/craft`, models from `tools/craft`, data checked by `tests/craft_data.py`.
- Planet viewer: [real ground from 50 m down to 2 cm](docs/globe.md#грунт-вблизи) on every body with a solid surface (`examples/atlas/ground.js`, `tools/blender/ground.py`): sand, pebbles, soil, slabs, bare rock and regolith as real relief, twelve models of stones with shadows, the kind of ground by the body, steep slopes without loose material. `look` in `globe.json` sets the ground of a body by hand.
- Planet viewer close to the ground ([docs/globe.md](docs/globe.md#close-to-the-ground-precision-and-shadows)): no black picture below about 15 cm, no lattices and stripes in the shadows or ripples on stones, shadows of ground outside the picture, and light of the sky in the colour of the star (shadows under a red dwarf were bright blue).
- Game template: `./run.sh --bench 20 '<planet>'` measures the frame, processor and video card times on your machine (median, 95 %, 99 %, worst). Shaders are compiled in the background behind a loading screen, so a new species entering the view no longer stops the game and the world never appears in pieces. On Apple silicon the template builds for arm64 even with an Intel CMake; it used to run under Rosetta.
- Planet viewer: [under water](docs/sea.md). Over a sea the wheel goes through the surface and down to the bed: light and colour of the water by depth, pressure, temperature, 50 kinds of real life on Earth in the places they live in, the model's own swimmers and water plants on computed planets (`examples/atlas/sea.js`, `sea-life.js`, `tools/blender/sea.py`; `atlas.py` writes `globe/sea.json`).
- [One star on the site](docs/site.md#звезда) (`examples/atlas/star.js`): the card, the orbit drawing and the 3D sky show the same star, its colour from the temperature by the table of `src/Sky.h`, its size from luminosity and distance, one surface and one glow; the light on the planet has the same colour. Before, the 3D view washed every star out to a white disc. The Sun now also stands in the skies of the giant planets, asteroids and small moons.
- [Thermometer on the way down](docs/site.md#градусник) (`examples/atlas/thermometer.js`): beside the scale of height it shows how warm it is where the camera is, and where the number comes from. The Earth has the measured climate of the place, season, hour and height (ERA5, `climate.js`), Venus, Mars and Titan the profiles of landers, bodies without air the course of their day between measured extremes, planets of other stars the map of the model. CTest `atlas_thermometer`.
- [Time of day on every planet](docs/site.md#время-суток) (`examples/atlas/daytime.js`): on the main screen and in the atlas descent a slider turns the day, the clock shows the local time under the camera, how long the day, its light and its night last and when the star sets; a button returns to the real moment. Planets locked to their star get a slider from the night side to the day side. The ground at night is lit by starlight instead of being black (`orbit.js`). CTest `atlas_daytime`.
- Main screen of the site: the Moon opens the whole [lunar demo](docs/site.md#луна-на-главном-экране) in place (craters down to the ground, landing sites, tracks, craft, LRO). It loads only when the Moon is chosen, takes over at the same place, size and light, and gives its memory back on the way to another world (`examples/site/moon.js`). The separate block and menu item are gone, the address `moon/` stays.
- [Catalogue of all known planets](docs/catalog.md): page `catalog/` of the site with the 6488 confirmed exoplanets of the NASA Exoplanet Archive (18 December 2026) and the planets of the Solar System. Search, filters, every planet as it may look from space (`examples/catalog/view.js`, drawn in the browser from the model's numbers), and for each number whether it is measured, estimated or unknown. `examples/catalog.py` takes the table and runs the model; eight languages.
- `exoplanet`: the ends of the temperature searches no longer come out as climates. A hot planet with next to no water stopped at 420 K whatever its light (DMPP-1 e: 420 → 1513 K); it now has the balance of a dry planet. Where CO2 could not balance above its own frost point the ground fell to 40 K, below the planet's equilibrium temperature (GJ 3323 c: 40 → 146 K); the CO2 now snows out until the rest is in balance with its ice. Planets away from these ends keep their numbers.
- Engine pin raised to AIVERSE `339f4f49` (5.1.0 with PR 660): on Android GLES programs build on a background thread, so the first launch after an install no longer waits for every shader ([docs/bench/android](docs/bench/android/README.md#the-very-first-launch-programs-built-in-the-background)).
- **`exoplanet` numbers change: one criterion for animals** ([docs/exoplanet.md](docs/exoplanet.md#one-planet-one-answer)). The stage `animals` asked for oxygen alone, `odds` also for CO2 (at most 5 kPa) and heat (at most 50 °C) that Earth's animals stand, so «Разброс» and «Шанс жизни» of one planet disagreed (Kepler-442 b 27 and 17 %). Now `Allows` in `src/Exoplanet.h` holds one set of limits for the verdict, `uncertainty`, `odds`, `biosphere` and `organisms`. The verdict names the CO2 or heat that keeps animals out. `odds` no longer counts a sample whose star has become a red giant (Kepler-452 b: water in 59 → 56 % of 64 samples). In `biosphere` animals and minds wait only through years that meet those limits (`window.animalGyr`). `uncertainty` and `odds` in one request read the same samples; `stageMeans` says what the stage shares count.
- [Spacecraft in real time](docs/solar.md): the Earth's active satellites and the probes at the Moon, Mars, Mercury, Jupiter and round the Sun stand where they are now, from orbits refreshed once a day (`tools/solar/live.py`); the ISS, Hubble, Webb, LRO and Juno can be seen close up over their worlds.
- Atlas page: [a planet through time](docs/planet-time.md). A slider takes every planet from the disc it was born in through its magma ocean, seas, ice and plants to a runaway greenhouse and the red giant; `examples/evolution.py` computes the frames, `examples/atlas/time.js` shows them. Every frame says whether it comes from the model, from rocks or from papers.
- [Solar System for the site](docs/solar.md): the Sun, the giant planets with their rings, 17 solid worlds from NASA/USGS maps down to the ground, 460 moons on their orbits, 24,249 real asteroids and trans-Neptunian bodies and 31,839 artificial satellites of the Earth (`examples/solar/solar.js`, `GenesisSolar`). 15 asteroids, comet 67P and 20 small moons have their measured shapes, prepared in Blender, with craters, grit, boulders and shadows (`rock.js`, `tools/solar/rocks.py`); the five large moons of Uranus come from the Voyager 2 maps. `orbit.js`: a zoom no longer starts extra drawing loops (the page slowed down after every wheel turn), measured maps may bring their own caption and deck colour.
- `genesis_wild` on GLES builds shaders without holding up frames (deferred builds, async model pipelines; `GENESIS_WILD_ASYNC_SHADERS=0` turns it off). With engine PR chromealex/AIVERSE#660 (not yet in the pin) a Galaxy A05s right after install is playable after 21 s instead of 70 s at medium and 12.5 s instead of 38 s at mobile ([docs/bench/android](docs/bench/android/README.md#the-very-first-launch-programs-built-in-the-background)).
- Animals have anatomy ([docs/morph-runtime.md](docs/morph-runtime.md#game-anatomy-morphanatomyh)): a skull with a muzzle, level eyes, ears, a raised neck, legs under the trunk with shoulder blades, haunches, hocks, hooves or paws (`src/MorphSculpt.h`). Fish and birds are streamlined, fins stand on the midline. `genesis_export --blend` (the atlas) uses it too. Game bakes only: plans, the planet model and Q1 do not change. Bake version `genesis-bake/9`.
- Models of `genesis_wild` are made in Blender ([docs/living.md](docs/living.md#вид-мира)): huts, workshops, towers, fences, standing stones, carts, boulders and corals in three levels of detail, ten tiling surfaces and eight animal covers photographed from real geometry (`tools/blender`, `examples/scene/kit`). Boulders and cobbles lie on the land. Coat materials of baked bodies are named (`coat-fur*62`), bake version `genesis-bake/8`.
- Studio windows speak Russian to the end: species and plant descriptions, the atlas tree, reasons and evidence, why the planet is so, levers, biochemistry, minds, planet and preset names and units are translated with the atlas page's own patterns, now one shared file `examples/atlas/words.js` (the page loads it after `i18n.js`; `package_studio` puts it in front of the window module). The model's notes and the rest of the climate story are translated too (on the page as well; other languages keep the English until their dictionaries have these lines), the minds branch of the Studio tree has its name again, leaf colours and units are Russian, and colours show as swatches. Layout: the ages strip no longer hides its hint, the interventions row and the evolution axis fit ([docs/studio.md](docs/studio.md#русский-текст-модели)).
- [Lunar web player](docs/lunar-web/README.md#surface-shading): craters down to 0.75 m from any height, soil and stones that stay in place during an approach, sand and a clean skyline at 2 cm, on WebGL 2 and WebGPU. Stones are modelled in Blender (`tools/reproduce/lunar/rocks.py`). The desktop WebGPU view uses the regular temporal shadow chain instead of virtual sun shadows.
- [Dive into the giant planets](docs/dive.md): from space past single blocks of ice in Saturn's rings, through haze and volumetric cloud layers of Saturn, Jupiter, Uranus and Neptune down to glowing gas (`examples/solar/dive.js`, `dive.json`). Temperature, pressure and wind are measured where probes and radio occultations reached and computed below; the gauge says which. `view.dive()`, `view.sink()`, `state().dive`; `tools/bench/dive_descent.mjs` measures frame times on the real GPU.
- Planet viewer (`examples/atlas/orbit.js`): the descent no longer freezes. It never waits for the GPU (heights come back later, at most two frames queue) and trades pixels and new tiles per frame for a steady pace; what the next step down needs is made ahead. Clouds from space are a smooth sheet with detail that does not repeat, instead of a grainy march with a visible net. Trees, palms, shrubs and grass are modelled in Blender (`tools/blender/plants.py`), far forest and near trees share one mean colour, stones look like stones, craters, stones and river plains end without a wall (`tools/bench/orbit_ground.mjs` walks the heights and finds steps). `tools/bench/orbit_descent.mjs` measures the way down in Chrome on the real GPU.
- Studio windows work in live Studio again: every `studio.op` call carries `expectedProject` (the path Studio passes to the window), without which Studio answered «Extension project changed»; `package_studio` names the module's own architecture (`CMAKE_OSX_ARCHITECTURES` or the compiler's), so an x86_64 CMake on Apple silicon no longer writes `darwin-x86_64`; the exoplanet window fits an 845 px panel, says «Где жить» instead of «[object Object]», counts «4 ноги», shows «—» instead of «NaN K» and translates the level needs and surface kind. The headless window tests now refuse a call without the project path and a window wider than the panel.
- `genesis_wild` looks natural instead of schematic ([docs/living.md](docs/living.md#вид-мира)). The ground is one material that blends grass, litter, shore and rock per pixel (`examples/scene/GroundBlend.h`), with relief to the horizon. Lakes and seas are the engine's NEREID water with surf. Villages are built of stone, thatch, timber, daub and cloth, with trodden yards, frayed roads and rows of grain (`examples/scene/Craft.h`). Far tree crowns have light, shade and gaps. Corals branch and carry polyps. Haze is thinner and the exposure higher. New switches `GENESIS_WILD_GROUND_BLEND`, `GENESIS_WILD_NEREID`, `GENESIS_WILD_EXPOSURE`.
- Every animal of the scenes wears the coat of its plan; before only feathered flyers did and the rest were one flat colour. Coat tiles are 256 px with combed fur locks and furrowed skin, coats have dorsal lines, dark lower legs, muzzles and eye rims, eyes are wet. Bake version `genesis-bake/8`: bodies bake once more.
- [Planets from orbit to the ground](docs/globe.md): `genesis_globe` (`src/Globe.h`) turns a planet request into relief with plates and river valleys, climate, forests, ice and clouds (2-3 MB of maps), and `examples/atlas/orbit.js` shows them in WebGL 2 with one continuous zoom to centimetres. Detail belongs to a place, not to a zoom step, so nothing moves on approach. Trees and grass stand near the eye on living planets. Earth, Mars and Venus use measured relief, Mars its measured colour (NASA, USGS). As a page background (`interactive: false`) the planet turns by itself and leaves the wheel to the page; `atlas.py --globe-only` draws the globes of a finished atlas. `examples/atlas.py` writes `globe/` with a portrait for every planet.
- Game kit and template, checked again as an outside developer: `kit::bakeAnimal` dresses animals in their coat and gives them a face (`kit::Look`: coat, face, fur, sex, age and genes; `kit::coatOf`), `kit::bakePlayer` builds a human figure. The [template](templates/planet-game/README.md) bakes on worker threads with the window alive, has a meadow, a forest, hills to the horizon and the planet's own sky, water plants stay under water, the planet window no longer covers half the picture, `run.sh` keeps one build folder per copy (a second game used to build the first one's code) and follows a changed `AIVERSE_ROOT`.
- Paper B recalculated on the corrected planet model (one answer per planet): TRAPPIST-1 e's window closes when its water is gone, TRAPPIST-1 f and g are dry rocks (f reaches oxygenic photosynthesis for 3 Gyr of light, g never), Proxima b freezes at 15 Gyr, Kepler-186 f locked; Earth's numbers unchanged.
- **`exoplanet` numbers change: one planet, one answer** ([docs/exoplanet.md](docs/exoplanet.md#one-planet-one-answer)). Eight places where parts of a reply contradicted each other are settled from the literature. Weathering stops at water's triple point (Teegarden's Star b 481 → 611 Pa). The night side gets the heat that the air carries (Cowan & Agol 2011: TOI-700 d 0 → 213 K, TRAPPIST-1 e 0 → 113 K). One set of mass-radius curves (`src/ExoplanetInterior.h`), and water beyond Earth's only where the density needs it: TRAPPIST-1 f and g are rock by default, not water worlds, and drop from plants to microbes (`waterOceans` poses an ocean; new `waterMassAllowedPermille`). Water plants are tried where the sea is open. The biosphere's window closes when the last water is gone. Venus keeps the vapour it is measured to have, Mars's measured air pins its past and future. `atmosphere: retained` next to a given pressure says that it changes nothing. New `oxygenChemistryPermille` with `lifeless`.
- Studio window «Экзопланета»: the atlas card shows the evidence labels (physics, pattern, hypothesis, drawn), shares of runs against the null models and the other bodies of the niche from the atlas `ensemble` (1024 runs), like the atlas page.
- [Site](docs/site.md): home page, atlas of planets and the TOI-715 b page at https://chromealex.github.io/AIVERSE-SDK-GENESIS/, built and published by `examples/site.py` (models packed to a fifth of their size). The atlas header has a place for the planet seen from orbit (`examples/atlas/space.js`); until the pictures exist it shows the rim of the air. `examples/planets/atlas.json` lists the public planets.
- Site redesign: the home page is now one day on a planet, with a gravity slider that changes an animal's mass and legs, a 3D walk beside the animals of four planets at true size, leaf colours under eight stars and a habitable-zone map, all from atlas data. Atlas and TOI-715 b pages share the look; headlines are as heavy as the planet's gravity.
- Site, main screen: a wheel of worlds on the left, the live planet with zoom to the ground on the right, and instruments instead of text (temperature, air, jump, star in the sky, orbit with the habitable zone, size next to Earth). `orbit.js`: zooming in from a planet that is small on the screen works (the camera used to stay in orbit).
- The site moved to the root of https://chromealex.github.io/AIVERSE-SDK-GENESIS/, the lunar demo to `moon/`; old links redirect. The gravity and walk blocks are real 3D scenes: animals in the coats of the model (`examples/coats.py`), soil and stones with Blender maps, light of the planet's own star, a two-metre pole for scale.
- Site: all worlds shown as they look from space with a few words and links; the home page and the atlas (labels, tree, evidence, reasons of the model) and the TOI-715 b page speak eight languages (Russian, English, Spanish, Portuguese, French, German, Chinese, Japanese; `examples/atlas/i18n.js`, `lang/`).
- Engine pin raised to AIVERSE `9cca2a4c` (5.1.0 with PR 659). Android no longer shows "not responding" when a key or touch comes during a long first frame, and later launches load shader programs from a GLES binary cache. On a Galaxy A05s the first frame of a medium relaunch takes under a second instead of 32-46 s ([docs/bench/android](docs/bench/android/README.md#first-launch-shader-compiles-and-not-responding)).
- Atlas page: microbes have a picture, a turning macro shot of a cut microbial mat and its cells under a microscope with a true scale bar (`examples/atlas/microbes.js`), instead of an empty window. Layers and sizes are those of Earth's mats, the colours come from the star; the page says that it is a drawing.
- Atlas page: the reasons why a planet is as it is are in Russian too (patterns next to those of the species), labels of the tree no longer overlap and the «наблюдается» mark is readable.
- `genesis_wild` and `genesis_scene` wear the one-skin bodies of the kit and the atlas (`genesis_bake --blend`, bake version `genesis-bake/6`); a plan that mesher cannot build falls back to the old one. `--no-lods` leaves the coarser levels to the caller. Road slabs of the living world follow the slope.
- `exoplanet` texts: no empty reason in the window for minds, no ozone shield where the air has no ozone, a nearly dry planet is no longer called frozen over an ocean, a lifeless twin that is cooler despite more CO2 says why (no methane), plain numbers instead of exponents. Numbers are unchanged. [docs/water.md](docs/water.md) explains why the climate and the `water` key give different water shares.
- [Planet showcase](docs/showcase.md): `examples/showcase.py` turns one catalogue planet into one page, from measured data through climate, water, the lifeless twin, odds and spectrum to creatures and frames of the living scene; every claim is marked measured, modelled or assumed. First page: TOI-715 b (`examples/planets/toi-715b.json`).
- `genesis_wild` and `kit::read` stand on the day side of a tidally locked planet when no latitude is given (45° from the point under the star). The old default, 45 N, meant its frozen night. Multiplayer peers need matching `genesis-wild-6` tickets.
- `genesis_wild` on entry-level phone GPUs starts at ¾ of the device's resolution (`quality::Look::renderScale`). On phone GPUs the engine's quality governor may also step the resolution down after shadows and lights. On a Galaxy A05s (Adreno 610) mobile goes from 89 to 35 ms per frame (10.7 → 28.6 fps) ([docs/bench/android](docs/bench/android/README.md#mobile-toward-30-fps-the-phone-pays-for-every-pixel)). Desktops are unchanged. New A/B switch `GENESIS_WILD_SEA=0`.
- Biosphere: the hard-steps posterior no longer depends on the seed through shared selection histories (each rate set draws its own; `Settings.earthHistories` = 1024). Paper B recalculated on the current climate model, with the Monte Carlo spread over eight seeds (Table 3, `tab3-seeds.csv`).
- `atlas`: every trait of a species says [what it rests on](docs/evidence.md) (physics, pattern, hypothesis, drawn). The `ensemble` key adds its share of up to 4096 runs with uncertain prices against two null models, the probable bodies of each niche and what a planet number would change. The atlas page colours bodies by label and shows the variants and a planet slider.
- **Body plans change** where Earth data refuted them ([docs/body-validation.md](docs/body-validation.md)): walkers' trunks fit their mass (a 70 kg grazer is 0.93 m long, was 1.19 m), cold-blooded walkers are 5-6 times heavier on the same food (Nagy 2005), food enters mass and the price of warm blood as its square root (warm-blooded animals in deserts, tundra grazers twice as heavy), leg width follows mass^3/8, cold-blooded flyers and walkers over 100 kg no longer sprawl, grazers longer than Earth's have shorter necks and smaller heads and horns for their size, a limbless predator is 4 trunks long. The warm-blooded animals of Earth's average climate keep their mass and speed. Seeds give other evolution, histories and atlas species than before. 11 of 20 checks agree (6 before).
- Studio window «Экзопланета» and the atlas page (examples/atlas) show the honest chance of life from `odds`: per level the share of samples whose conditions hold, the chance only as a range if they hold, and the assumption about the origin of life beside it; stage badges read «условия допускают», «жизнь наблюдается» on today's Earth only; no single life percent, «>99 %» instead of «100 %»; the window also draws the habitable zone (`zone`).
- `exoplanet`: [`odds`](docs/validation.md#odds-of-life) separates the share of samples whose conditions allow life from the chance that it is there if they do, always as a range, with the origin of life marked as an assumption. `verdict` gains `claim` (`observed` for today's Earth, else `conditions`) and `means`; the notes, reasons and levers no longer speak of life as a fact. `atlas` takes `odds` and carries `claim`. `genesis_exoplanet --odds` prints the catalogue. `stage` and its shares keep their values.
- Lunar web demo: [phone profile](docs/lunar-web/README.md#android-phones) with its own light renderer, soil fixed in metres and grain shadows. The bed next to boot prints is no longer three times too dark.
- [Light of cool stars from BT-Settl model spectra and CO2's near infrared from ExoRT](docs/validation.md#shortwave-under-red-stars) in the exoplanet shortwave: an Earth twin's freezing edge under a 3400 K star now agrees with Kopparapu et al. 2014, the solar maximum greenhouse is within 5 %, THAI Ben2's albedo 0.21; Ben2's temperature and LTT 1445 A b explained as known misses.
- Feet stay put on turns for bodies of any size: a planted sole keeps its heading for the whole stance, walkers turn no faster than `0.6 sqrt(g/L)` (`traverse::turnLimit`), and Climb plays at the pace its own feet keep. Distant herds choose paths off steep ground and water, and members on a slope too steep to walk are drawn climbing. **Changes living-world runs.** See [docs/living.md](docs/living.md#крупные-тела-и-новые-пропорции).
- Mechanics check: a neck, leg or wing is measured by its own outline (in bodies of overlapping tubes the tip of the trunk inside the neck was taken for the neck), and a mesh over 30 % thinner than its plan no longer condemns the animal: the planned section is judged and the new warning `skin` names the flaw.
- `genesis_wild` draws the bodies that [evolved in each biome](docs/living.md#местные-формы-животных), and the [zones of the sea](docs/depths.md#зоны-на-карте) with their swimmers, reefs, vents and an underwater view. Both scenes draw the [swarms of small life](docs/microfauna.md#на-карте) (`src/Backdrop.h`).
- Quality profiles carry the meadow's blades and bends (`quality::Look::grassBlades` / `grassSegments`), and `quality::profile(tier, device)` gives phone GPUs at most the mobile meadow: `genesis_wild` medium and high on a Galaxy A05s (Adreno 610) go from 573 / 647 to 392 / 428 ms per frame ([docs/bench/android](docs/bench/android/README.md#where-medium-and-high-spend-the-frame-the-meadow)); desktops are unchanged.
- `exoplanet` key `water` ([docs/water.md](docs/water.md), `src/ExoplanetWater.h`): the masses at which a planet's radius means rock or water, the day side's heat at 15 um with and without an air against JWST's eclipses, the false water of starspots, and what the vapour itself adds to the transit spectrum. New request key `distancePc`. Additive, schema stays 1.
- `genesis_wild`: forest and meadow live through [PlantLife](docs/plantlife.md): the weather's wind bends every layer by its own plan, leaves open, turn and fall tree by tree with the biome's months, snow covers the ground, and each plant's size follows its age and its ecology cell's biomass (`plantlife::stand`). Plans that are not trees get their own bodies (`examples/scene/Forms.h`): palms, cacti, rosettes, snap traps, pitchers, cushions. New `plantlife::blowing`, `terra::plantWind`, `foliageTint`, `plantState`, `bare`; environment `GENESIS_WILD_PLANT_WIND`, `GENESIS_WILD_BIOMASS`.
- [Mechanics of finished bodies](docs/mechanics.md) (`src/Mechanics.h`, `src/MorphMeasure.h`): the baked mesh with its skeleton and walk is measured and checked against its planet (leg bones and muscles, neck, stance, flight power, heat, storm). `genesis_export asset --mechanics planet.json` writes the report next to the GLB; `examples/atlas.py` drops the model of a body that cannot live there and shows why. `atlas` replies gain `biomes[].coldestTenthsC` and `environment.molarMg`, `dayHours`, `swingC`. Atlas models now walk under their planet's gravity (they were baked at 1 g).
- Atlas models use the blended skin games use (`genesis_export asset --blend`, new): necks and legs as thick as planned, files half the size (39 animals of Earth and Kepler-452 b: 41 MB instead of 83), animals meshed in 5 s instead of 70 on 4 cores. The contoured mesher stays as the fallback.
- `exoplanet`: reply key [`zone`](docs/exoplanet.md#reply) names the conservative (runaway to maximum greenhouse) and optimistic (recent Venus to early Mars) habitable zones, their edges in starlight and AU, and which one the planet is in; `why` says it in words. `derived` gains `recentVenusFluxEarth` and `earlyMarsFluxEarth`. No climate or life result changes.
- `exoplanet`: [`organisms`](docs/organisms.md) says which groups of Earth's organisms could live on in a planet's conditions, against measured limits with sources, and `uncertainty` gives their share of the samples. The four suitabilities of Apai et al. 2025 are reproduced within a point; the gap to this model is their assumed greenhouse.
- `organisms` knows the acidity of water: pH limits for every group (`minPH`, `maxPH`), and `organisms.ocean` estimates the pH of a planet's ocean from its CO2, temperature and contact with rock, with a range (`src/ExoplanetOcean.h`). The three Dallol pools are no longer misses: 19 of 19 known places agree. pH rules out no group on the catalogue's planets.
- Body plans checked against Earth data their costs were not set from ([docs/body-validation.md](docs/body-validation.md), `src/BodyValidation.h`, tests `body_validation_0/1` and parity): islands, climates, speed records, bone and wing scaling. 6 of 20 rows agree, 14 are recorded as known misses. No plan changes.
- Living world: walkers near the player [leap gullies and ledges, climb steep ground, go round cliffs and dig](docs/living.md#прыжки-подъёмы-и-рытьё) from their body plan and the planet's gravity (`src/Traverse.h`). `living::Instance` gains `motion`, `motionT`, `hop` and `grade`, `living::Ground` an optional `soil`, `animate::Input` an `action`. **Changes living-world runs and snapshots.** `genesis_wild` cuts dry gullies into its terrain (`GENESIS_WILD_GULLIES=0` to leave them out) and plants feet on slopes for bodies with two, six and eight legs as well as four.
- Paper B: test Earth's older dates of life (4.1 Ga) and oxygenic photosynthesis (3.7 Ga) (Table 4, `tab2-datings.csv`, `genesis_paperb <dir> datings`) and check every reference against Semantic Scholar/ADS.
- Select a landing point on the lunar globe. Stream browser STRATA geometry and generate regolith fragments dynamically on close approach.
- [Start the web flight in orbit](docs/lunar-web/README.md), stream Apollo 11 after first paint and load [prepared STRATA pages](docs/lunar-strata.md) on native flights.
- [Texture every Apollo descent-stage material](docs/lunar-budget/README.md#surface-finishes-and-macro) and limit grain rendering to scales where the surface can show individual grains.

- [Fly around Apollo 11 in a browser](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/) with WASD, wheel zoom, a vacuum sky, temporal AA and individually shaded foil folds.
- [Stream the lunar demo](docs/lunar-budget/README.md) with adaptive elevation grids, shared compressed materials, finer contact lighting and separate flight and capture memory checks.

- [Test the Dione ocean heat budget](docs/dione/README.md) against the conditional orbital constraints from S24.
- [Update spacecraft hardware and materials](docs/lunar-craft/README.md) and reduce peak memory during cached STRATA loading.

- Keep [lunar landing terrain](docs/lunar-sites.md) in place during excursions, reuse rock meshes and distinguish local ground from map levels in the flight HUD.
- Align medusa axis ties across Python and C++ and replay [core convergence](docs/core.md) when a platform rounds a near-threshold step differently.

- [Estimate the minimum Saturn torque share for Enceladus](docs/migration/README.md) across the S22 heat grid. Compare four conditional astrometric fits and three dissipation budgets for Dione.

- `exoplanet`: [`hycean`](docs/exoplanet.md) poses a thin hydrogen layer over a water ocean instead of a deep envelope. Only the layer is given (1 bar of H2 unless `pressurePa`); the ocean's temperature, the layer's liquid window (`hyceanLiquidMinPa`, `hyceanLiquidMaxPa`) and the life come from the model; in hydrogen O2 burns to water. K2-18 b: an 89 °C ocean of microbes under 0.42-3.2 bar, checked [against JWST](docs/validation.md#k2-18-b-against-jwst). New hydrogen-air chemistry (`src/ExoplanetEnvelope.h`) for envelopes and hycean layers: metals from the planet's mass, CO-CH4 and N2-NH3 quenching, JANAF equilibrium, the water cold trap and Henry's law into the ocean give `spectrumMethanePpm`, `spectrumCarbonDioxidePpm`, `spectrumCarbonMonoxidePpm`, `spectrumWaterPpm`, `spectrumAmmoniaPpm`. K2-18 b: CH4 within a factor 4-7 of JWST and the envelope's CO2 inside 1 sigma; water, ammonia and the hycean CO2 still missed, causes in validation.md. **Changes K2-18 b replies**: age 2.4 Gyr (Guinan & Engle 2019) and e = 0.20 (Sarkis et al. 2018) with their errors; a measured X-ray is cited to its own paper; an envelope's biochemistry says it has no surface instead of "too hot".

- lunar: stills of every view wait until the streamed terrain stops changing; on a busy machine a Copernicus still could show the coarsest globe as flat grey.

- lunar: the maps and landing mesh of Copernicus load only while the region can be in view and are released afterwards. At Apollo 11 (1080p, 10 m) the process footprint falls from 6.5 to 3.2 GB together with the shared textures.

- lunar: foil, paint, regolith and breccia textures are uploaded once and shared by all craft, patches and rings (`SharedTextures.h`).

- lunar: detailed ground is camera-centred. A 4.4 cm and a 1 cm patch (FollowPatch) rebuild on a worker thread around the eye whenever it drifts 1.5 m, on a 1.75 m lattice so nothing swims; heights come from the same hashed-crater `terrain()` as the rings; replaces the patches tied to the landing module.

- `ecosystem`: [each niche's own metabolism](docs/ecosystem.md#обмен-веществ-ниши). A planned population's waking upkeep is scaled by its evolved body's field metabolism per gram against the planet's grazer (Nagy's scaling, ectotherms a twelfth), shown as `config.upkeepPermille` and settable by hand. **Changes planned replies**: on Earth flyers fall from 27 to 13, predators and crawlers to 22, swimmers rise to 32; grazers stay. Unplanned replies are unchanged.

- `ecosystem`: `hunters` on any planned niche the planet's predators can take (`biome::canEat`) and share a biome with; others are refused. On Earth flyers are hunted, crawlers are too small and swimmers live at sea.

- `ecosystem`: migration [costs the road](docs/ecosystem.md#популяция-в-одном-биоме). Both journeys take the atlas's travel days without food (`roadWindows`); `"journey": false` makes the road free. Taiga grazers lose 17 % of their year's food to 36 days on the road and still survive.

- `ecosystem`: `"migrate": true` with `biome` spends the lean months in the [atlas's destination biome](docs/ecosystem.md#популяция-в-одном-биоме): its growth, scaled by its production against home's, feeds the population there. Earth's taiga grazers survive by wintering in broadleaf forest (9 alive against extinction at window 86).

- `ecosystem`: [a population in one biome](docs/ecosystem.md#популяция-в-одном-биоме) with `"biome": id` and a niche. The biome's monthly growth sets the light (new `light` `biome`, no light lost to rounding), its production against the niche's richest biome scales `peak_J` and `capacity`; `ties` and `hunters` follow the posed biome. On Earth resident grazers hold in rainforest, broadleaf forest and grassland and die out where growth stops for months. Replies without `biome` are byte-identical.

- `ecosystem`: [hunters and prey](docs/ecosystem.md#хищники-и-жертвы-srcfoodwebh) (`src/FoodWeb.h`; `"hunters": N` in the method). Two populations joined by the food web: hunters have no light and live on the body energy of the prey they catch (80 % assimilated, the rest heat), with a saturating catch rate and a refuge for the prey. Both ledgers stay exact. The reply's `web` object reports hunts, kills, the energy flow and the hunters; a planned population is hunted by its planet's predator niche. New `Config::fed`, `take` and `feed`; replies without `hunters` are byte-identical.
- `lunar`: [ground at the landing sites](docs/lunar-sites.md#ground-at-a-site-sitepatchh). The craft stand on a 14 m relief patch where boot prints and wheel ruts are pressed into the geometry, inside four crater rings (240 m to 64 km) that follow the exact base heights, so a flight from orbit down to a vehicle shows terrain all the way. All craft carry procedural PBR maps; `--tour --site ID --glide M` records the descent.


- `ecosystem`: [parasites and pollinators inside the population](docs/ecosystem.md#паразиты-и-опылители). Carriers (a lifelong hashed draw) pay extra waking upkeep to heat, and lost pollinators cut the light that becomes food. Set by hand (`parasitePermille`, `parasiteCostPermille`, `pollinationPermille`) or taken from the planet's own biomes with `"ties": true` (`"pollinators": false` removes them). The ledger stays exact; replies without these keys are byte-identical.

- `exoplanet`: [flares](docs/exoplanet.md#physics-and-sources). Where the star's flare frequency is measured (Proxima Centauri, TRAPPIST-1), the reply gives its superflares per year, the flare energy reaching the planet against Proxima b's (`flareDoseProxima`) and the ozone an Earth-like air would lose in 5 years if the flares carry proton events (`flareOzoneLossPermille`, Proxima b 90 % after Howard et al. 2018). Reported only; verdicts unchanged.

- Engine pin raised to AIVERSE `5c337ff1` (5.1.0 with PRs 648, 650 and 649): STRATA streams mesh pages, indices and vertices, and builds its hierarchy in time linear in source vertices. The lunar app (`tools/reproduce/lunar`) needs this pin for the whole-Moon base, the landing sites and the sand regolith.

- [The demo scene's herd is heard](docs/voice.md#стадо-демо-сцены) in `genesis_scene`: alarms, chases and births of the herd's entities, and steps and wings of all five niches in time with the gait, from the planet's voice bank (`examples/scene/SceneSound.h`). `GENESIS_SCENE_SOUND=0` turns it off. Checked headless by `wildsound` in both modes.

- `exoplanet`: young water loss follows [Luger & Barnes 2015](docs/exoplanet.md#physics-and-sources). Hydrogen escaping the steam air drags oxygen along and is slowed by it, or leaves it behind and is capped by diffusion through it (5.3 bar of O2 per Myr on an Earth, their 5.35). `youngWaterLossOceans` drops 3–6×: Proxima b 7.1 oceans, near Barnes et al.'s up to 5. The old figure stays as `youngWaterLossCapacityOceans`. Still applied only with `youngWaterLoss`; Proxima b still dries out then.

- `exoplanet`: [can the planet keep its hydrogen](docs/exoplanet.md#physics-and-sources). With a posed `hydrogenPpm`, the reply gives the escape rate (`hydrogenEscape`, the lower of the diffusion and XUV-energy limits), the resupply that holds the share in Earth's volcanic hydrogen (`hydrogenSupplyEarth`) and its lifetime without it (`hydrogenLifetimeMyr`). Young Mars with 6 % H2 needs ~90 times Earth's supply, matching Ramirez et al. 2014's 1.6e13 f cm⁻² s⁻¹. Replies without hydrogen are unchanged.

- `exoplanet`: [tides inside an ice shell](docs/exoplanet.md#physics-and-sources). A locked planet on an eccentric orbit now also heats its floating ice (`shellTidalMilliW`, `tide::shell`): Maxwell ice in the thin-membrane limit over the ocean, the S21 model. The shell is where conduction carries the basal heat plus its own, so `iceShellKm` gets thinner. Europa and Enceladus fall inside the S21 ice-dissipation ranges; no catalogue planet changes (none is frozen on an eccentric locked orbit).

- [Steps and wings in time with the gait](docs/voice.md#шаги-и-крылья-в-такт-походке) in `genesis_wild`: a footfall each time the drawn stride passes one of its 2-per-leg-pair marks, a whoosh per downstroke, and a held loop that follows buzzing insects, gliders and limbless crawlers; nearest moving animals first, pitch from each animal's size. `voice::Kit::footfalls` added. Checked headless by `wildsound` in both modes.

- [Hear the animals in `genesis_wild`](docs/voice.md#голоса-в-genesis_wild): alarms, fights and births play the planet's voice bank through the engine's `AudioEngine`, at the animal and at its own pitch from its genes (`voice::pitchPermille`, `Event::scale`). `GENESIS_WILD_SOUND=0` turns it off. Checked headless by `wildsound` in both modes.

- `exoplanet`: [water lost while the young star was brighter](docs/exoplanet.md#physics-and-sources). BHAC15 luminosity tracks (`src/ExoplanetTracks.h`) give how long a planet below the runaway edge today sat above it (`youngRunawayMyr`) and what energy-limited escape could remove then (`youngWaterLossOceans`). The new `youngWaterLoss: true` takes it out of the oceans, and `levers` name it where it changes the verdict. Off by default: no catalogue verdict or paper data change. Runaway ages within 12 % of Bourrier et al. 2017 (TRAPPIST-1); Proxima b 182 Myr against Barnes et al. 2016's 169 ± 13.

- `exoplanet`: [tidal heat](docs/exoplanet.md#solvents-and-habitats-srcexoplanetsolventh) of a locked rocky planet on an eccentric orbit (`tidalHeatMilliW`, `mantleK`), from the Maxwell-convection equilibrium of Barr, Dobos & Kiss 2018; added to `heatFluxMilliW` and the ice shell. Reproduces their Io benchmark and TRAPPIST-1 table within 18 %. No catalogue number changes: TOI-700 d, the only locked catalogue planet with an eccentricity, has no stable state and gets a note.

- [Host migration](docs/multiplayer.md#передача-хоста) in `genesis_wild` sessions: when the host leaves, the client with the lowest slot hosts on its spare port, the others reconnect and both sides resend the inputs they hold (`Lockstep::resend`, `Rollback::resend`); the old host's slot can be taken by a new process. Session version `genesis-wild-5`: older builds are refused at the ticket check.

- [Rejoin a rollback session](docs/multiplayer.md#повторный-вход-при-откате): `Rollback::snapshot` gives the confirmed world and the real inputs the sender holds, `join` restores it and `owes` refills the delay window. In `genesis_wild` a player who left a rollback session can take the slot again; the others wait at the end of the prediction window.

- `world` evolution events: every line made by `mutate` or `move` has an `outcome` (`fate` leads, alive or extinct, `rival`, `costDelta`, `died`, `abundance`, `peak`, `atEpoch`), so a designer can change one trait and see whether the species survives. Shown in the Studio history list. Replies without interventions are unchanged.

- [Test Saturn's torque under resonance locking](docs/locking/README.md) against the S22 Enceladus requirements, with the torque split between Enceladus and Dione as an explicit scenario.

- [Test rock tides and per-moon planetary torque](docs/core/README.md) against the S21 ice budgets of Europa and Enceladus, with a radial incompressible tide model checked against analytic limits and the S21 membrane.

- [Separate tidal heating within the ice from basal heat](docs/shell/README.md) on Europa and Enceladus. Test the response of Io independently.

- [Smooth lunar detail changes while zooming](docs/lunar-terrain.md).
  Nested ground maps now cross-fade over the whole octave, and the handoff
  to MACRO grains spans 8 to 4 m, so LOD steps no longer pop at fast zoom.

- [Improve lunar detail across the frame](docs/lunar-v3/README.md).
  The flight keeps rocks in place, blends ground materials, resolves
  stone surfaces in MACRO3 and displays live LOD, STRATA and MACRO levels.
- [Descend to Copernicus](docs/lunar-v2/README.md) with InputFlow,
  streamed STRATA terrain and MACRO3. The last view is 2 cm from
  simulated grains and rock fragments. [Native controls](docs/lunar-flight.md).
- [See the Moon in AIVERSE](docs/lunar/README.md). Download two relightable
  meshes, run the Renderer3D and PRISMA example and inspect three reference
  views made with NASA and JAXA terrain data.

- Compare [viscoelastic heating, ice circulation and brines](docs/mantle.md) on five moons. The [S20 grid](docs/mantle/README.md) includes oxygen-independent energy estimates and two satellite holdouts.

- Trace [orbital energy and dark ocean resources](docs/abyss.md) for five
  moons. The [archive](docs/abyss/README.md) separates water from rock
  contact, oxygen delivery and a conditional reaction energy estimate.

- Compare [carbon cycling, ice and food niches](docs/horizons.md) on Earth,
  Mars, Europa and Enceladus. The [archive](docs/horizons/README.md) shows
  how orbital forcing affects the persistence of subsurface oceans.

- Test [seasonal warming, volcanic carbon and geothermal refuges](docs/thaw.md).
  The [data and maps](docs/thaw/README.md) show persistent ice at the CO₂
  ceiling and a surviving alternative food chain in a separate impact study.

- Trace [regional dust and food-web recovery](docs/winter.md) with coupled
  air and ocean heat. [Maps and comparisons](docs/winter/README.md) include
  a Pliocene score tied with uniform warming and two failed repeated screens.

- Trace [sea ice, light and consumer survival](docs/cryosphere.md) after impact winter.
  [Maps and paired comparisons](docs/cryosphere/README.md) include a new glacial
  test, a repeated Antarctic miss and the corrected reserve boundary.

- Trace [marine refuges, flexible diets and recolonization](docs/refugia.md)
  in two ocean layers. The [archive](docs/refugia/README.md) includes paired
  controls, maps, recovery dates and the failed Antarctic comparison.

- Trace [volcanic carbon, dust and marine recovery](docs/crises.md).
  The [archive](docs/crises/README.md) preserves collapsed backgrounds,
  synchronized organic budgets and failed comparisons with new fossil evidence.

- Fit [ocean temperatures](docs/geologic.md) on a geographic split and
  compare five crises over 1 kyr to 1 Myr. The [paired controls](docs/geologic/README.md)
  separate inherited change, mutation, drift, costs, transport and erosion.

- Trace [massive bodies, tides, eclipses and stellar activity](docs/systems.md)
  in an offline CLI. Drive 256 synthetic species with [local PAR maps](docs/systems/README.md).
  The new production curve misses the report-level target on fresh data.

- Support [one to three moving stars and a massless object](docs/multiple.md)
  in an offline CLI. Compare eclipses, per-star spectra, temperature and
  potential production with a constant-flux control.
- Connect [256 regions](docs/regions.md) to marine observations and five
  geological events. The [archive](docs/regions/README.md) records failed
  predictions and sensitivity to individual model assumptions.

- Connect [inherited traits, migration and microbial exchange](docs/climate-feedback.md)
  to two water patches and a finite atmosphere. The [S9 archive](docs/feedback/README.md)
  includes the failed coarse time-step checks and both extinction comparisons.

- Simulate [daily oxygen and nutrient recycling](docs/persistence.md) with
  two grazer groups over 2000 model years. The [archive](docs/persistence/README.md)
  tracks reproduction, losses, recovery and step-size sensitivity.

- Connect archived underwater light to [algal production and animal maintenance](docs/production.md).
  The [scenario tables](docs/production/README.md) distinguish missing light
  coverage from oxygen shortfalls, with separate food and oxygen ceilings.

- Add a [spectral absorption study](docs/absorption.md) with static oxygen and
  ozone columns, refraction and pure water. The [tables](docs/absorption/README.md)
  separate known absorption from unresolved radiation at each depth.

- Add an optional [Kerr survey](docs/kerr.md) covering orbital stability,
  clocks, tidal stretching and microwave background heating. The [archive](docs/kerr/README.md)
  includes all 5616 samples and the unresolved flux discrepancy at Miller.

- Add [coupled histories](docs/coupled-history.md) with early solar and
  M-star radiation, atmospheric limits on escape, resonant orbital exchange,
  thermal cores and convecting ice. [All scenarios](docs/coupled-history/README.md)
  retain the mismatches with present-day observations.

- Add [six Solar System histories](docs/system-history.md) as a separate
  research tool. The [data and tables](docs/system-history/README.md)
  include the original runs, follow-up sensitivities and disagreements
  with observational constraints.

- Restore visible strides for wide-legged grazers in the hot and 3 g
  chapters of the [six-planet film](docs/evolution.md#один-предок-шесть-миров).
  Native gait playback follows scaled ground speed. The new
  `genesis-bake/5` cache key regenerates old walking clips.

- A [live Studio MCP check](docs/studio.md#три-вида-в-открытом-проекте-studio)
  locks three role recipes and verifies their saved contents. The
  [Unreal procedure](docs/export.md#проверка-трёх-ролей) adds an offline
  GLB preflight and scripts for import and inspection in a test project.
  Manual Studio interaction and in-editor Unreal import remain open.

- A [six-planet film and replay](docs/evolution.md#один-предок-шесть-миров)
  compare grazer lineages with the same founder across six environments.
  A focused test checks the recorded ancestry and body plans in both numeric modes.

- Herds in `genesis_wild` can use [different body models by biome](docs/living.md#местные-формы-животных).
  The visual choice follows the herd through migration and snapshot
  restore. Explicit assets take priority. The snapshot format is unchanged.

- Smooth excessive angles on labelled animal meshes when a bounded
  correction succeeds. Both quadruped references pass the original Q1
  geometry checks. Other animals still have open seam or budget issues.

- Lower [peak memory for native plant contours](docs/plant-memory.md)
  with bounded corner sampling, separate topology passes and faster
  clearance checks. Existing profiles and validation limits are unchanged.

- A [native export diagnostic](docs/morph-runtime.md#measured-coverage-on-macos-arm64-16-dec-2026)
  reports missing parts, triangle counts and optional smoothness across 14 models and two seeds.

- Regional herd settlement follows local biome densities in `genesis_wild`.
  Multiplayer peers need matching `genesis-wild-4` tickets for the new herd layout.
  Existing snapshot and public method schemas are unchanged.

- Studio can lock the actual species recipes and seeds in a new project folder with
  `genesis_catalog` action `lock`. Bake selected ids with `world.py --locked`.
  [Five GLBs were imported in Unity 6](docs/export.md#проверка-трёх-ролей).

- Close-up quadrupeds keep their footing through the walk-to-trot link on
  bends. Body tilt follows the ground under all four feet. See the
  [uneven terrain tests and Metal comparison](docs/living.md#переход-на-рысь-в-повороте).

- Walking quadrupeds take a short recovery step before a tight turn can
  drag a planted foot. The offline `slalom` capture and native checks cover
  [mirrored S-turns and measured contact](docs/living.md#переступ-на-s-образных-поворотах).

- Close-up quadrupeds in `genesis_wild` extend the outside step and lean
  into turns according to speed, curvature and planetary gravity.
  See [turn measurements](docs/living.md#внешняя-дуга-и-наклон-корпуса).

- Close-up quadrupeds in `genesis_wild` take shorter inside steps around
  turns. See [measurements on mirrored routes](docs/living.md#длина-шага-на-внутренней-дуге).

- `world.py --wild` exports the native gait ladder and transition clips.
  Close-up animals in `genesis_wild` use the shape of the sole for terrain
  contact during turns, trot, gallop and gait changes. See the [measurements](docs/living.md#поворот-рысь-и-галоп).

- `genesis_wild` plants the feet of close-up grazing and hunting quadrupeds
  on the terrain during Walk and Idle. Includes a [recorded comparison](docs/fauna/wild-footing.mp4)
  and [stance measurements](docs/living.md#опора-лап-на-рельеф). The simulation and baked crowd poses are unchanged.

No breaking changes: every stable method keeps its 0.1.0 schema, and a 0.1.0 program runs unchanged.


### Added: odds of life and minds in Studio and the atlas
- `atlas` key `biosphere` (0/1): the exoplanet `biosphere` block in the reply and `odds` (both readings) on the tree nodes of life, photosynthesis, animals and minds; default reply unchanged.
- Studio window «Экзопланета»: timeline of life as probabilities (table and curves per reading) and minds (odds, habitat, technology ladder); the atlas there asks for `biosphere` and `minds`.
### Changed: one rule for fire (`src/Fire.h`)
- Fire and smelting now follow the O2 share of the air everywhere: open fire from 16 % (sure from 18 %), metal from 18 %, at any total pressure from 2.8 kPa (Belcher et al. 2010; Balbi & Frank 2024; flammability follows the concentration, not the partial pressure, above 41 kPa: Harper et al. 2016). `sapience` fire keepers and `Culture.h` pottery and metal used 75 % and 85 % of Earth's O2 partial pressure, so a thick air poor in oxygen could burn and smelt there but not in `exoplanet` `minds`; `Surface.h` needed 20 kPa. `Wildfire.h`, `Surface.h`, `Sapience.h`, `Culture.h` and `ExoplanetMinds.h` share the thresholds. Earth and the catalogue planets keep their results; replies only change on thick, oxygen-poor airs.

### Animated world exports in genesis_wild (ROADMAP 4, 7, 9)

- Export a gait sidecar with `examples/world.py --wild`. Set `GENESIS_WILD_FAUNA` to the output directory to load the first grazer or predator visual on the existing population.
- Closing a scene during baking leaves the unfinished breed available to retry on the next launch.
- Follow one animal through a six-second camera sweep. The grass streams around the subject, and the draw log records the selected mesh and clip time.

### Forage, animal exports and paper B (ROADMAP 2c, 2e, 3, 4, 6, 9)

- Wild herds can move toward seasonal food on the biome map and leave depleted vegetation.
- The offline world baker accepts schema 30, gives predators a distinct head, paws, coat and slower walk and exports three animal mesh resolutions with shared animation.
- Recomputed paper B after the climate update. Added catalogue sensitivity runs for atmospheric retention, incident flux and marginal thaws.

### Changed: the exoplanet model's remaining known misses (paper A)
- CO2 in a CO2 air: a second correlated-k table of self-broadened CO2 lines with Perrin & Hartmann (1989) far wings to 500 cm-1 (`tools/validation/co2_wings.py`, `write_co2self.py`), mixed with the N2-broadened table by the CO2 share; CO2 follows its frost point aloft where it is half the air or more. The column's maximum-greenhouse edge for the Sun is 0.386 S_earth (Kopparapu 0.356; was 0.464).
- Frozen planets with plate tectonics build up the CO2 of their volcanoes until they thaw; Mars-size stagnant lids keep 1 % (ramp 0.3-0.6 M_earth). The Earth twin freezes over below 0.358 S_earth (was 0.484). TRAPPIST-1 g now thaws (~4.6 bar CO2, open water, microbes).
- Locked water planets run away where the saturated day side under its deck and the dry night side (30 % humidity, Yang & Abbot 2014) cannot emit what they absorb; reply `nightRadiatorWm2`. Inner edge around a 3400 K star 1.59 S_earth (CAM3 1.63; was 1.13).
- Titan: N2-CH4 pairs (HITRAN, Borysow & Tang 1993), methane cold trap, new inputs `methanePpm` and `hazeAbsorbedShare` (anti-greenhouse): 94.9 K (observed 93.7).
- Still known: THAI Ben2 267 K against 239-245 K, the outer edge under a 3400 K star 10-21 % inside, LTT 1445 A b in the shoreline's leave-one-out.

### Changed: plant colours from the light at the leaf
- Leaf colour is computed from the surface photon spectrum (`src/Pigment.h`, [docs/pigments.md](docs/pigments.md)): Planck star, Rayleigh, ozone (column from O2 and the star's UV), water vapour bands, water above aquatic fronds; Kiang et al. 2007 rules place the antenna, reaction centre and accessory pigments; reflectance through the CIE observer. Sun green, F stars red-orange, red dwarfs near black with the oxygenic 750 nm edge, teal with near-infrared photosynthesis; kelp dark red. Earth's leaves are darker than before (physical albedo, linear G 0.086 instead of 0.28).
- New planet key `photosynthesisEdgeNm` (600-1100, default 750) in every method; `exoplanet` passes its own through. Plant plans gain `autumnColor`, `chillColor`, `pigments` (additive). `exoplanet` `biochemistry.leaf` (additive). Autumn colours in `PlantLife` come from the plan; `coat` camouflage follows the month's foliage; `bodyplan` tint follows the planet's foliage against Earth's instead of the red share.
- Atlas plant cards show the leaf spectrum, pigments and season colours; Studio's exoplanet window shows leaf pigments; the living world colours untextured Terra leaves with the plan.

### Changed: body forms follow more of the planet (air composition, wind, winter, depth, burrows, flippers)
- `bodyplan::Environment` gains `molar_mg` (mean molar mass of the dry air), `day_hours`, `swing_C` (half the annual range), `wind_permille` (0 = derived) and `depth_kPa`. Air density uses the molar mass (CO2 airs 1.5x denser, hydrogen ones 14x thinner); the surface wind is the convective scale (flux/density)^1/3 times (24 h/day)^1/6, locked planets x1.8, so the plant wind load is density x wind^2 for real; the coldest month (mean - swing) prices frozen months: fat (`fatPermille`, wider bodies), dormancy (`hibernates`), Bergmann stockiness; dissolved O2 falls in warm water; a swimmer's gas bladder and carbonate shell pay for depth. `world`/`bodyplan` derive molar mass from the gases, the swing from tilt and ocean (Earth 10 C: Earth's plans unchanged), the day from `dayHours`; `exoplanet` from its composition, tilt and spin; biomes and `history` pass each place's own swing, `depths` each zone's water pressure.
- Two new forms, appended to `Form` (old indices keep their meaning): `burrowing` (grazer, crawler: digging pays against frost, heat and radiation; insects keep their wings) and `flippered` (an air-breathing, blubbered swimmer that needs a shore; wins in cold, oxygen-poor seas). Evolution has a rare form mutation (walker <-> digger/paddler), so histories with the same seed differ from earlier versions. `bodyplan` and `world` replies add `fatPermille`, `hibernates` and the two form names; additive, `bodyplan` schema stays 2, `world` schema stays 30.
- Fixed: `history` indexed its price table by a 5-form code; any new form overflowed it.
- Terraformer level "Dark sea" now asks for cold-blooded grazers instead of none (grazer extinction under a dim star was seed luck).

### Added: transit spectra with and without life
- `exoplanet` takes `spectrum` (`true` or `{"bands": bool}`) and `distancePc`: transit spectra of the living planet and its lifeless twin from 0.6 to 17 um (HITRAN 2012 lines, clouds, refraction), and how many JWST NIRSpec PRISM transits show the air, each gas and the difference. Within 0.1 km of line by line on Earth; repeats the published odds for 15 transits of TRAPPIST-1 e. Dated forecast in [docs/forecast-trappist-1e.md](docs/forecast-trappist-1e.md), limits in [docs/spectrum.md](docs/spectrum.md)

### Added: the lifeless twin of a planet
- `exoplanet` takes `lifeless` (`true` or `{"profiles": bool}`): the same planet had life never started. Climate with slower rock weathering, air from an own 1D photochemistry (30 species, `src/ExoplanetPhotochem.h`) over four runs of what is unknown, four routes to oxygen without life (`oxygenWithoutLife`), each gas living and lifeless (`gases`, `separates`) and the pairs only life explains (`pairs`, `distinguishable`). `derived` gains `youngOxygenKept` for planets that spent time above the runaway edge. Additive, schema stays 1. Test `exoplanet_lifeless_0/1` (+ parity), checks and limits in [docs/lifeless.md](docs/lifeless.md), `genesis_exoplanet --photochem-case`, `tools/validation/photochem_reference.py`.

### Added: minds from a planet's data
- `exoplanet` takes `minds` (`true`/`false`): a thinking species from the planet's data. Odds of the intelligence step of the biosphere chain under both readings (`hard`, the default, and `gated`) with `vsEarth`; `habitat` (land, sea, under-ice, none) and why; a technology `ladder` checked in the air of the age the minds would come (tools, fire from 16-18 % O2, metal from 18 %, industry, astronomy, chemical spaceflight up to ~27 km/s escape) with the reason it stops (`ceiling`, `stoppedBy`), each rung tagged physics/evidence/hypothesis/game with sources; game-level `body` hints. Sea minds stop at tools. `atlas` takes `minds` (0/1, default 0): a `minds` node on the tree with the same block. Additive. Model `src/ExoplanetMinds.h`, test `exoplanet_minds_0/1` (+ parity), section in `paper/B`.

### Added: probabilistic biosphere timelines (paper B)
- `exoplanet` takes `biosphere` (`true` or `{"curves", "draw"}`): when life, oxygenic photosynthesis, the Great Oxidation, complex cells, animal-grade oxygen, animals and intelligence would happen on the planet, as probabilities under two readings of Earth's record (gated, hard steps), on clocks computed for the planet at every age (liquid water, light, oxygen source vs sinks; pre-main-sequence runaway of red dwarfs). Additive; the `stage` keeps Earth's dates. Model `src/ExoplanetBiosphere.h`, test `exoplanet_biosphere_0/1` (+ parity), paper draft `paper/B`, data and figures through `tools/reproduce/reproduce.sh --paper B` (`genesis_paperb0/1`, `figures_b.py`).

### Changed: game animals with haunches and necks, leafy crowns, LODs
- `src/MorphAnatomy.h` `fleshOut`: game bakes give legs thighs near the body and necks that taper from the chest to the head (radii only grow, stations stay; exoskeletons, shells and winged legs unchanged). `kit::bakeAnimal` and `genesis_bake --blend` use it; `Options::anatomy`.
- Crowns: each clump gets fine bumps and ~80 small leaf lenses, tinted per vertex (hue per clump, darker inside and underneath).
- `src/MorphLod.h` `simplify`: two index-only LODs (30 % below 220 px, 10 % below 70 px) in `mesh.extras.aiverseLods` for blended bodies and plants, sharing the vertex table, skin and clips; far levels drop single leaves. On in `kit::bakeAnimal`, `kit::bakePlant`, `--blend`, `--plant`; `Options::lods`. CTest `morph_blend` checks all three.

### Added: smooth animal bodies and trees that read from afar
- `src/MorphBlend.h` `meshBlend`: animals as one closed skin with filleted joins in 0.05-1 s (SDF body contoured by surface nets on a narrow-band uniform grid, one vertex per patch so the skin is manifold, thin organs lofted). `kit::bakeAnimal` uses it by default (`smooth=false` or a failure: the lofted tubes as before); `Bake.h` `Options::blend`, `genesis_bake --blend`.
- `src/MorphCrown.h` `addCrown`: leaf clumps on branched plants whose true-size leaves leave the crown bare; `kit::bakePlant` always adds them, `Options::crown`, `genesis_bake --plant`. The template no longer draws its own sphere crowns; `PLANET_GAME_DISTANCE` sets its far camera.
- `LoftOptions::only` lofts a subset of parts. CTest `morph_blend`.

### Changed: stable atlas species ids (id scheme 2)
- `atlas` species and form ids no longer come from line numbers or positions (`a17`, `p0`, `m1`, `f3`), which changed with every model edit and broke game saves and links. They are built from what the species is (`src/AtlasId.h`): `a.<niche>.<topology>.<home biome>`, `p.<layer>.<habit>.<stem>.<leaf>`, `m.<habitat>`, forms `f.<niche>.<topology>.<size class>`; collisions get `~2`, `~3` by latitude. Replies carry `idScheme: 2`; every species and form keeps its old id as `legacyId`. New key `resolve` (up to 64 saved ids) answers `resolved: [{id, species, match: exact/nearest/legacy/none}]`; C++ `atlasid::resolve`, `kit::find(planet, id)`; `kit::Animal`/`kit::Plant` gain `legacyId`. `atlas` is experimental; reply schema stays 1, `world` schema stays 30. Migration in [docs/atlas.md](docs/atlas.md#стабильные-id-видов-схема-2-srcatlasidh).

### Added: the atlas in the living world and in games
- `world` takes `atlas` (0/1, default on for `planet`/`exoplanet` requests) and adds the planet's `atlas` (the `atlas` method's reply, no extinct lines) to the reply; additive, schema stays 30. `src/AtlasPick.h` picks the atlas species of a place (biome nearest its latitude, seas for swimmers). `genesis_scene`, `genesis_wild` and `kit::read` use them instead of `bodyPlans`/`plantPlans`: the same species ids, plans, colours and mesh vectors as the atlas tree. `kit::Animal`/`kit::Plant` gain `id`, `mesh`, `biomes`; `kit::Planet` gains `atlas`, `landBiome`, `seaBiome`, `atlasAnimals`, `atlasPlants`; `kit::read` takes the latitude. `atlas` biomes gain `latMeanTenths`.

### Fixed
- Engine pin raised to AIVERSE `cec3f65b` (PR 616): on mobile GPUs the PRISMA physical sky draws without god rays and at most at its Low budget. On a Galaxy A05s (Adreno 610) the god rays took 1-2 s per frame, the GPU watchdog reset the context, and medium/high showed a frozen screen; now 898 of 900 frames reach the screen ([docs/bench/android](docs/bench/android/README.md)).
- Real creature bodies in `genesis_wild` have LODs again: since blendshape faces (PR 84) the skinned LOD builder skipped every primitive with morph targets, so far animals drew all 15–18 thousand triangles. Coarse levels now drop the face shapes, simplify on position-welded indices (the baked GLBs split vertices at UV seams) and fall back to vertex clustering for small closed pieces: Earth deer 18 232 / 7 180 / 1 428 / 423 triangles.
- `atlas` with a catalogue id passes the exoplanet keys next to it (`atAgeGyr`, `atmosphere`, ...) to the exoplanet verdict; before, the stage of life ignored them.
- `world` with a catalogue planet no longer hides a mistyped key as "outside the world simulation's conditions": it fails with `Unknown or invalid parameter: <key>`.
- Exoplanet keys next to a catalogue id (`{"planet":"trappist-1e","atmosphere":"retained"}`, `"atAgeGyr"`, star and orbit values) reach the exoplanet model in every method; before they were dropped or rejected.
- Bodies whose foot digit starts on a tiny last leg segment (red-star flyers) bake again: the gait skips the zero-length joint instead of failing with "Leg segment shorter than 1 um".

### Added: phones and weak machines
- Real bodies load on a background thread in `genesis_wild` (GLB parse, skinned LODs, LOD copies, animation bake); the frame only uploads one finished breed. `GENESIS_WILD_ASYNC_LOAD=0` keeps the old in-frame read.
- LOD copies of a body share the full model's textures and baked animation and keep only the vertices they draw; the GPU memory of every body is measured (`GpuOwnedMemoryCounter`) and replaces the residency estimate.
- `quality::Look::maxTriangles` per tier (mobile 350k … ultra 6M) and `quality::Governor::frame(ms, triangles)`, `Governor::thermal(state)`: the look steps down when a frame's triangles exceed the cap or the device runs hot (engine `platform::thermalState()`).
- `src/FrameReport.h` and `GENESIS_WILD_REPORT=<file.json>`: CPU and frame-interval percentiles, hitches, triangles, draw calls, memory, thermal state and body loading of a run; `tools/bench/wild_tiers.sh` runs every tier and prints a table.
- CI: Linux arm64 (the CPU of phones) in the platform matrix; its world outputs must match the other platforms bit for bit.

### Added: paper A reproduces through the engine
- `tools/reproduce/reproduce.sh` fetches AIVERSE at the pinned revision, builds GENESIS, runs CTest in both numeric modes, writes the data of every paper-A figure with `genesis_paper0`/`genesis_paper1` (`tools/reproduce/PaperData.cpp`, byte-identical in both modes) and draws them (`tools/reproduce/figures.py`) into `paper/A/data` and `paper/A/figures`; `tools/reproduce/Dockerfile` does the same in a container ([docs/reproduce.md](docs/reproduce.md)).
- `CITATION.cff` (cites the AIVERSE engine at the pin) and `.zenodo.json` (archive metadata; no release or DOI yet).

### Changed: the exoplanet climate is validated, not tuned to Earth
- Habitable-zone edges are Kopparapu et al. (2014) as published: runaway edge for 0.1, 1 and 5 Earth masses (linear in log mass) instead of the 2013 fit x M^0.044 x 1.1. An Earth twin runs away at 1.107 S_earth (was 1.142); the locked edge around a 3400 K star is 1.13 S_earth (was 1.21). New `zone` rows in `exoplanet_validation` check the edges against the column (runaway within 7 % at 2600-5780 K; maximum greenhouse and the model's freezing edge are recorded misses).
- The column (`src/ExoplanetColumn.h`) now takes H2O and CO2 from correlated-k tables made from HITRAN 2016 lines (19 bands x 7 g-points, generated `src/ExoplanetOpacity.h`), switches the MT_CKD water continuum on, uses HITRAN CO2-CO2 collision absorption and Earth's measured cloud and clear-sky budget (CERES) instead of an albedo tuned to put Earth at 288 K. Derived Earth is now ~292 K, derived Venus ~550 K (both documented misses). `exoplanet` request key `surfaceAlbedo` and reply quantity `areaMeanK` (locked planets) are additive; schema stays 1.
- Day-side clouds of tidally locked water planets: a thick deck whose cover grows with the stellar flux, fitted on the cloud-permitting simulations of Yang et al. 2023 (TRAPPIST-1e 0.18, K2-72e 0.37; `genesis_clouds`); night-side ice no longer reflects; the runaway edge of locked planets moves out (new additive reply quantity `lockedRunawayFluxEarth`: 1.21 S_earth around a 3400 K star, 1D 0.94; Yang et al. 2014a 1.63 is a recorded miss). New validation rows `locked`.
- Shortwave under the star's own spectrum: 14-band tables from RRTMG-SW run on the column's profiles (`src/ExoplanetShortwave.h`, tools in `tools/validation/`): vapour, CO2, ozone and cloud drops absorb a red star's near infrared, so an Earth twin reflects 0.29 under the Sun and 0.17 under TRAPPIST-1. Ground and cloud cover still from CERES. THAI dry albedos now agree (Ben1 0.28, Ben2 0.23); Hab1 albedo 0.17 (was 0.33) and Ben2 temperature are recorded misses. Earth 292 K, albedo 0.289, doubled CO2 2.36 K.
- The cosmic shoreline is fitted, not set on Mars: retention r = 2.0 (v_esc/v_Earth)^2.5 / XUV (was 4.2, exponent 4), on 13 JWST rocky planets, Mercury, Moon, Mars, Earth and Venus with leave-one-out, 16 of 18 right held out (`src/ExoplanetShoreline.h`, tool `genesis_shoreline`). LTT 1445 A b now keeps 0.03 bar (was 5.8); TRAPPIST-1 e, f, g become thin-aired (7, 4, 50 mbar); lava worlds 55 Cnc e and TOI-561 b are recorded misses. `exoplanet` Input gains `shorelineScale`, `shorelineExponent`, `saturationExponent`.
- Collision-induced absorption of N2-N2, N2-H2, H2-H2 (HITRAN, Richard et al. 2012), CO2-H2 and CO2-CH4 (Turbet et al. 2020) in the column, in sub-bands at most 50 cm-1 wide (generated `src/ExoplanetPairs.h`, `tools/validation/cia_pairs.py`, within 1.8 % of their line-by-line emission). New `exoplanet` request key `hydrogenPpm` (additive). Titan 95.6 K with its measured air (observed 93.7, was 86), early Mars with 2 bar CO2 + 6 % H2 270 K (Turbet et al. 2020: 273).
- Venus's sulfuric-acid clouds: the four droplet modes of Haus et al. 2016 with Palmer & Williams 1975 indices in the 19 longwave bands (`src/ExoplanetCloud.h`, `tools/validation/venus_clouds.py`), a radiative-equilibrium floor inside the deck with the sunlight absorbed where Venus absorbs it, CO2's heat capacity rising with temperature and 30 ppm of water vapour: Venus 744 K (was 550 K, observed 737 K). Request keys `waterVapourPpm`, `acidClouds` (0/1, observed Venus-type airs only) ([docs/validation.md](docs/validation.md)).
- Uncertainty from the catalogue errors: `exoplanet` takes `"uncertainty": true` (or 16..4096 samples) and `errors` ({key: sigma or [minus, plus]}); the catalogue carries the published one-sigma errors of its 12 exoplanets. The model runs once per sample (Latin hypercube over split normals, isotropic inclination when only m sin i is known, fixed seed, same bytes on every platform and thread count); every `derived` number gains `low`/`high` (16th/84th percentile) and the reply gains an `uncertainty` block (inputs, medians, 68 % and 95 % ranges, share of samples per climate and stage of life). Additive, schema stays 1. `genesis_exoplanet --uncertainty` prints the catalogue table ([docs/validation.md](docs/validation.md)).
- Measured X-ray of the host stars and air sheltered by magma oceans: `exoplanet` Input gains `logXrayErgS`, `xrayLimit`, `xrayHistory`, `meltShield`; reply quantities `xuvTodayPerBolPpm`, `saturationGyr`, `xuvDeclineIndex`, `meltEquilibriumK`, `magmaOcean` (additive, schema 1). Today's XUV of 12 catalogue and calibration hosts comes from their measured X-ray plus the EUV it implies (King et al. 2018); a planet above the peridotite solidus keeps its volatiles in the melt (Nguyen et al. 2026), so 55 Cnc e and TOI-561 b keep air and join the shoreline fit. The fit now solves the water loss at each saturation exponent: s 2.82, n 3.25, q 2.5, 19 of 20 right held out (was 15 of 20). TRAPPIST-1 f and g keep 1.3 and 0.37 bar, e 17 mbar.
- New test `exoplanet_validation_0/1` (+ parity) and `genesis_exoplanet --validate`: the model against line by line, Earth, Mars, Venus, Titan, THAI TRAPPIST-1e and fifteen JWST rocky planets ([docs/validation.md](docs/validation.md)); tools in `tools/validation/`.

### Added: the living world on any planet
- `genesis_wild` and `genesis_scene` run on every catalogue planet, not only near-Earth ones: `src/Surface.h` gives the ground (soil, rust, regolith, basalt, ice, notional), the sea (water, ice to walk on, none), the life to show (no animals unless the planet's stage has them), whether a person needs a suit and why, and whether fire can burn (O2 >= 16 %, also in `Wildfire.h`). `src/Sky.h` adds the light under thick air and cloud decks (`deckPermille`, `direct`, `ground`): Venus is an orange overcast glow instead of a black sky; fine dust stays aloft in thin air (Mars's dusty sky). Wet worlds with wide cloud cover no longer get black clouds. `exoplanet` summary in every method gains `carbonDioxidePpm` and `cloudDeckPa` (additive). Env `GENESIS_SCENE_PLANET` / `GENESIS_SCENE_EXOPLANET` (request JSON or file) in both scenes, `GENESIS_WILD_SCRIPT=planet`. Test `surface_0/1` + parity ([docs/surface.md](docs/surface.md)).
### Added: Studio exoplanet window
- Studio plugin 0.6.0: window `exoplanet` («Экзопланета») for real planets: catalogue or custom star, orbit, mass, radius, age, water and air; verdict and climate with each number's source; the planet through the ages, levers, spread from catalogue errors and the planet atlas computed on a background worker; life with draft 3D; populate a map and save the request for the live scene ([docs/studio.md](docs/studio.md)).
- Studio ops `genesis_exoplanet` (the `exoplanet` method, cached; `catalogue`, `summary`, `background`, `saveAs`) and `genesis_atlas` (method `atlas` on the worker); `genesis_world` and `genesis_populate` schemas list `planet` and `exoplanet`. Headless check `tests/studio_exoplanet.mjs`.

### Added: new plugin methods (all schema 1, experimental)
- `atlas`: a planet's possible flora and fauna as one tree of life. Joins the `exoplanet` verdict (life only up to the planet's stage), the biome atlas and per-biome evolution (`history`); every species carries its plan, morphospace/1 vector, mesh form and `reasons` (size from the niche-mass formula with the planet's factors, each discrete trait priced against the cheapest body without it, eyes, colour, place) with drivers and sources; falls back to planet-wide plans outside the biome model. `examples/atlas.py` meshes every form to GLB, renders PNGs and writes an interactive tree page ([docs/atlas.md](docs/atlas.md)).
- `exoplanet`: a real planet from catalogue values (star, orbit, mass, radius) gets its air, climate, water, oxygen and spin from planetary physics, each number marked observed/derived/assumed, then its stage of life, plant and animal plans and biomes; catalogue of 15 measured planets (`src/ExoplanetCatalog.h`), CLI `genesis_exoplanet`; `DetMath.h` gains portable `log` and `pow` ([docs/exoplanet.md](docs/exoplanet.md)). Climate from a radiative-convective column (`src/ExoplanetColumn.h`: H2O/CO2/CH4 bands, moist adiabat, Rayleigh albedo under the star's spectrum), day-night heat transport on locked planets (Koll 2022), biogenic methane, `biochemistry` (solvent, temperature class, pace, pigment peak), `why` (every conclusion with its numbers and sources), the planet at any age (`atAgeGyr`, `timeline`: the star brightens, life arrives, land waits for ozone, oceans boil away). Then solvents and habitats (`biochemistry.solvents`, `biochemistry.habitats`: eight liquids, water under ice, temperate cloud layers, hycean oceans), `how` with formula and DOI links behind every number plus `references`, and `levers` (what would change the verdict).
- Every method takes a real planet: `"planet": "<catalogue id>"` or `"exoplanet": {...}` stands for its derived conditions. `world` adds `simulated` and `exoplanet` to its reply (additive) and builds planets outside its simulation from their plans; the live scene shows the catalogue (`P`).
- `history` (#44): lines evolve inside every biome, disperse between neighbours, die out and take niches over; droughts, eruptions and glaciations restart evolution; the reply carries the planet's tree of life, a chronicle and a timeline ([docs/history.md](docs/history.md)).
- `coat` (#36): cover, camouflage/warning/display colours, pattern, sexual dimorphism and growth with age ([docs/coat.md](docs/coat.md)).
- `voice` (#40): calls, alarms, threats, steps and wingbeats of the five animals from body size, anatomy, gravity and the medium; an `audio.json` bank for the AIVERSE synth and WAV export with `genesis_voice` ([docs/voice.md](docs/voice.md)).
- `symbiosis` (#32): pollination, mutualisms and parasites of every biome ([docs/symbiosis.md](docs/symbiosis.md)).
- `depths` (#47): the sea of every marine biome by depth, with plankton, reefs and vents ([docs/depths.md](docs/depths.md)).
- `microfauna` (#47): background swarms of every biome with a C++ particle sampler ([docs/microfauna.md](docs/microfauna.md)).
- `sapience` (#43): a sapient species late in evolution, with an upright body, tools, fire, shelters and camps from the planet ([docs/sapience.md](docs/sapience.md)).

### Added: additive keys on stable methods
- `world` request keys `timeline`, `atEpoch`, `interventions` (#31): evolution timeline, rewind and designer interventions; reply `evolution.timeline`, `evolution.events`. Schema 30 unchanged.
- `biomes` takes `"evolve":true` (with `seed`, `epochs`, `events`): each biome's animals are its own evolved lines, with a new `line` field. Schema stays 1.
- `gait` gait ladder with transitions, jumps, climbing, digging, paddling, flight and swim manoeuvres, and emotion poses (#37); stride budget from the planar IK reach (#65). Schema stays 1 ([docs/gait.md](docs/gait.md)).

### Added: game-side C++ headers
- Game kit and game template: `src/Kit.h` (`kit::read` a `world` reply into C++ plans, `kit::bakeAnimal` / `kit::bakePlant` skinned GLBs with clips in milliseconds, `kit::species` / `kit::config` for `living::World`, `kit::Animator`) and `templates/planet-game`, a standalone game to copy; CTest `kit_0/1`. `examples/scene/Bake.h` moved to `src/Bake.h` (same namespace).
- Social life: leaders, rut, young at heel, mothers defending, territories (`src/Social.h`, #39).
- Memory and learning: herds remember the player and kill sites (`src/Memory.h`, #55).
- Ecology as gameplay: plants, grazers and predators balanced per map cell (`src/Ecology.h`, #59).
- The living world as a game: weather, floods, droughts and catastrophes in game time (`src/Weather.h`), wildfire (`src/Wildfire.h`), villages of the planet's people (`src/Settlement.h`), player fire, planting and gifts with a chronicle of consequences (`src/Realm.h`); `living::World` gains `hazard`, `cullCell`, `plant`, `setFlood`/`water` ([docs/realm.md](docs/realm.md)).
- Culture of the people: techniques the planet allows, workshops, kilns, forges, markets, watchtowers, walls, stone circles and roads, trade, wars, peace and tribute between villages (`src/Culture.h`); `realm::Config::startVillages`, `historyYears`, `Realm::culture()`, `peopleMs()`, `realm::EventKind::culture`; `settlement::Context::imports`, `Settlements::village(id)` ([docs/culture.md](docs/culture.md)).
- Quests: a field journal of species learnt by watching, village tasks from the villages' needs, playthrough goals (`src/Quest.h`, `sync::QuestSim`, key Y in `genesis_wild`; [docs/quest.md](docs/quest.md)).
- Hunting, breeding and domestication (`src/Husbandry.h`, #33); riding, pack and draught animals under gravity (`src/Mount.h`, #45).
- Quality profiles mobile to ultra for the living world (`src/Quality.h`, #42); crowds on the GPU as a bit-exact twin and mesh residency streaming (`src/LivingCrowd.h`, `src/Residency.h`, #54).
- Biomes on the game map, seasonal migrations, day and night in behaviour (`src/Landscape.h`, #51).
- Plant life: wind sway, growth and seasons (`src/PlantLife.h`, #34), on TerraWeave as engine structs (`src/PlantLifeTerra.h`, #57).
- Sky, haze, light shafts and sunlight from the planet through PRISMA's physical sky (`src/Sky.h`, #66).
- Clips chosen by behaviour: gait, emotion, swim and flight (`src/Animate.h`, #62).
- Lockstep multiplayer of the living world from player inputs (`src/Sync.h`, #67) with deterministic maths for every OS (`src/DetMath.h`) ([docs/multiplayer.md](docs/multiplayer.md)).
- `genesis_wild` sessions for up to 8 players (`GENESIS_WILD_NET=host:PORT:N`): host relay, rejoin from the host's snapshot, rollback (`GENESIS_WILD_NET_ROLLBACK=1`), shared weather, fire and villages: realm actions travel as `sync::Act` (sync protocol 2) and `Realm::snapshot/restore` carries the realm; CTest `wildnet`.

### Added: bodies, export and scenes
- Faces on one skin and grown coats (`src/MorphFace.h`, `src/MorphFur.h`): blendshapes for the player (16: jaw, smiles, frowns, brows, eyes, sneer, pucker) and any animal head (jaw, snarl, sniff, eyes), a cut mouth with a dark bag, face weights in Talk / Smile / Frown / Surprise and Fear / Threat / Curious; fur shells and feather cards from the coat with LODs; flags `--faces --fur`, `genesis_export player --hair`; sparse morph targets in the GLB; CTest `morph_face` ([docs/morph-runtime.md](docs/morph-runtime.md)).
- `genesis_export` tool (#48): species and whole worlds as GLB for Blender, Unity and Unreal, with named bones and materials, origin on the ground, clips and a manifest; plants as static meshes; USD/USDZ with `--usdz` (#56) ([docs/export.md](docs/export.md)).
- Coats on exported bodies (#58): `morph export --coat` and `genesis_bake --coat` paint the `coat` reply as vertex colours and add 128x128 cover tiles (fur, feathers, scales, chitin, plates, shell, skin, down); CTest `morph_coat`. `coat` fur colours now use linear melanin albedos and pattern spacing follows the pattern kind (values only, schema 1).
- Birds and the player as real meshes: lofted bodies (`src/MorphLoft.h`) and a humanoid figure (`src/MorphHumanoid.h`) (#63).
- Birds tuck their legs in flight; the player figure gets hands with fingers and a face (#70).
- The player walks upright, curls its fingers and changes expression (face clips Blink/Talk/Smile/Frown/Surprise, `gait::Options::maxCrouch`); feathered flyers in the demo scenes wear their planet's plumage, coloured per feather (#74).
- Plan: digits fan out on the hand, ring tentacles head outwards (#69).
- Mesher: limbs leave the detail-check rays through a hip segment along the body normal (#52); shared surface finishing and sibling roots kept apart (#60); parallel dual contouring with caches across rounds, bird wing and tail tips fixed (#64); flat rims at thickness scale, plate fillets, defect patch and a triangle budget (#78); parallel wave edge collapse, a budget measured on the remeshed count, tail feather fans and spaced trap teeth and traps: bird 55 s and flytrap 98 s, both under the 120 000 cap. In-game mesher profile `PartMeshOptions::game()` (`MORPH_PROFILE=game`): 30 000 triangles, animals in 2–11 s; incremental DC refinement rounds. Game profile: sheets cut before the remesh (frozen cut loops in the remesher), local sheet cuts; pitcher 25 s to 9 s, armadillo 22 s to 15 s; `morph export` repairs folded corners of coarse meshes (`src/MorphRepair.h`, hard edges on thin toes and feathers), so game meshes export to valid GLB. Minimum feature size in the game profile (thin round parts thickened, cells floored): flytrap 50 s to 11 s, every form 0-11 s.
- `genesis_wild` open-world scene: procedural plants from plant plans and real bodies to the horizon (#53), plants and ground through TerraWeave (#61), native arm64 Metal build with a height cache, tree culling and GPU statistics (#50).
- Studio: planet window, history strip, catalog, world codes and a world from a description (#35, #38, #41); seasons of plants in the demo scene (#46).

### Added: developer experience
- Schema migrations (#49): `Step`s in `src/Api.h` serve pins below a method's `oldest` by converting the
  reply down; `api` rows carry `floor`, the oldest schema a caller may pin. Tagged schemas accept
  any version of their family (`"genesis.ecosystem/1"`) within the floor.
- Tutorials 1–8 ([docs/tutorials](docs/tutorials/README.md)) with programs checked by CTest in both modes
  (`tutorial01_first_planet_*` … `tutorial08_minds_*`): first planet, another world, a living population (#49),
  climate and biomes, deep time, looks and sound, hidden life, minds.
- Documentation map [docs/README.md](docs/README.md): every system with its entry point, stability and page.
- `specimens0`/`specimens1` call any method (`--biomes`, `--history`, …), not only the legacy ones.
- Second example game *Terraformer* ([examples/terraformer](examples/terraformer/README.md)), CTest `terraformer_0`, `terraformer_1` (#49).
- CI on Linux, macOS and Windows with a cross-OS determinism check of the Fixed-mode outputs (`.github/workflows/platforms.yml`, #30).

### Changed
- Engine pin raised to AIVERSE `7d8b7b3c` (GL ES samplers read at full precision, AIVERSE PR 593): PRISMA ambient occlusion no longer draws bands on GL backends and is on by default from the high profile everywhere.
- Engine pin raised to AIVERSE `e7d70775` (TerraWeave meadow blades no longer render black, AIVERSE PR 592, #72); `genesis_wild` draws the plan-coloured meadow grass by default (`GENESIS_WILD_MEADOW=0` for the classic grass).
- Engine pin raised to AIVERSE `ccb34213` (physical sky for other planets, AIVERSE PR 591, #68); `api` reports it as `engine`. The demo scenes now get the planet's radius, scale heights, dust colour and ground albedo in PRISMA's physical sky, and `genesis_scene` turns the sky on by default.

## 0.1.0 · 2026-12-14

First versioned release of the SDK.

### Added
- `api` method (schema 1): SDK version, licence, engine pin and every method with its schema,
  oldest compatible schema and stability.
- Schema pins: any request may carry `"schema"`; a pin outside the method's compatible range fails
  with a message naming both versions.
- Licence: Apache-2.0 (`LICENSE`, `NOTICE`); the packaged plugin adds both to the app's notices.
- Developer guide ([docs/guide.md](docs/guide.md)) and API contract ([docs/api.md](docs/api.md)).
- Example game *Field Guide* ([examples/game](examples/game/README.md)) with CTest `game_0`, `game_1`.
- GitHub Actions CI: build and the default CTest suite in both numeric modes.

### Also in 0.1.0
- `biomes` method (schema 1, #25): biomes, food webs, seasons and day/night from the planet ([docs/biomes.md](docs/biomes.md)).

### Changed
- Body plans evolve by mutation and selection (#21): `bodyplan` schema 2 adds `seed`, `epochs`,
  `origin`, `line`, `ancestry`, `evolution`; `world` schema 30 adds `evolution` and the same plan
  fields; `ecosystem` takes `evolutionSeed` / `evolve` and returns `evolution`. All additive: pins of
  `world` 29 and `bodyplan` 1 are still accepted.

### Schemas at this release
Stable: `world` 30 (readers of 29 still work), `bodyplan` 2 (readers of 1 still work), `plantplan` 1, `biomes` 1, `ecosystem` `genesis.ecosystem/2`, `gait` 1.
Experimental: `morphospace` `morphospace/1`. Legacy: `simulate` 1, `generate` 1, `anatomy` 2,
`grow` 3, `biosphere` 4, `fauna` 5, `origins` 6, `physiology` 7.
