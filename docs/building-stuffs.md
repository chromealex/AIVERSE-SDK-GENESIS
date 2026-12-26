# What houses are built of

A people builds of what lies on its planet. `src/Fabric.h` reads the ground, the plants and the air of a place and says what its walls, frames, roofs, trims, cords and paints are made of; `examples/world/AbodeFabric.h` puts that on the forms of the settlements ([folk houses](folk-houses.md)); `examples/world/Matter.h` draws it. Nobody picks a stuff or a colour for a people by hand.

## What is derived

| From | What follows |
| --- | --- |
| Minerals of the soil and the bedrock (`src/Mineral.h`) | colour of earth, brick, cast rock and quarried stone; how much iron can redden a brick or a glaze |
| Colour of leaves, stems and mats of the planet | straw, wood, felt, turf, living walls, dyes |
| Wood, stone, clay, ore, fuel and ice within reach of the town (`src/Nation.h`) | which stuffs there are, and whether a kiln can be fed |
| Other towns of the nation | what comes by trade, from the third age on |
| Oxygen of the air | whether anything burns at all; the colour iron gives to a glaze |
| Gravity | how high a wall may stand, how far a beam reaches, how thick a wall is |
| Heat, cold and rain | how long a wall lasts, moss, splashes at the foot, stains |
| Age of the nation | which stuffs its hands can make: earth and hides, burnt brick, glass and cast rock, concrete and metal, stuffs grown atom by atom |
| Craft of the people | what they turn to first, where the place has it |

Grains that lie in one another are mixed by the law of Kubelka and Munk, as the ground itself is, so a brick is its own earth with the iron in it burnt to hematite. Only metals keep their colour in a glaze: iron, copper, cobalt, manganese. Dyes of plants are for paint and cloth.

## How grown, frozen and spun stuffs look

`src/Gleam.h` works out the look of six stuffs: living tissue, shell (`bone`), ice, reef (`lime`), thread and film. Nothing in it is picked for one people. It starts from what the stuff is made of: the refraction of its body, the share and size of its pores, how thick a wall and a thin leaf of it are, and the colour it has at that place.

| What is seen | What it follows from |
| --- | --- |
| Colour in the depth, light through a wall or a leaf | how often light turns at the borders of pores and how much is swallowed on the way (Kubelka and Munk); for ice the measured absorption of pure ice |
| Sheen | refraction alone (Fresnel) |
| Darker and smoother when wet | water in the pores turns light less than air does |
| Coats in ice | how much freezes in one night (Stefan); a colder place has thicker coats |
| Plates of a skin | a dead crust splits about seven times as wide as it is thick; the crust grows with warmth and rain |
| Cups and lines of a reef, lines of a shell | growth in a warm year; cups are wider in dim light |
| Own light | only on living walls, and only where the people has learnt living light (`alight` in `src/Craftwork.h`) |

At night the lamps of a room show through a wall by as much as the wall lets through, so ice glows and living walls do not. By day the sun behind a house comes through the same way.

`Matter::gleams()` puts the numbers into the uniform block of `Abodes.h`, `matter()` in `Matter.h` draws them. The sizes marked `GIVEN` in `Gleam.h` are those of the Earth's beings, good to a factor of two: cells, tablets of nacre, coral pores, silk, how fast cork, lime and shell grow. Not modelled: the thickness of each single wall (one number for a stuff at a place), and films do not let the sun through onto the wall behind them, because the shadow map knows only what is opaque.

## Which stuffs are known

Hides, bone, felt, turf, reed, thatch, woven branches, timber; raw earth as cob, sun-dried brick and rammed earth; burnt brick, glaze, lime and gypsum plaster, bitumen; basalt, granite, sandstone, limestone, slate, marble, tuff and rock salt, found, squared or cut where they stood; cast rock, ice, living walls, lime of small beings; concrete, reinforced concrete, concrete of sulfur for worlds without rain; metal, with steel and bronze; glass, tough ceramic, plastic, foam glass; thread, film, carbon thread, and what is put together atom by atom. Not every stuff on the Earth, but one of every group that changes how a house looks, how high it goes or how long it stands. A stuff is offered only where its raw matter lies and the people can make it. Slate, marble, tuff and salt are drawn with the scans of the four other rocks, in their own colours.

## Metals

`src/Metals.h` is the one table of metals: for builders, for `src/Craftwork.h` and for those who fetch metal from asteroids. For each of 19 metals it says whether there is ore, how rich, how much of it can be reached, how deep, and how many years of bare hands a kilogram costs (the unit of `src/Weigh.h`). A planet can be without any of them.

- While a young planet is molten, iron sinks and takes nickel, cobalt, gold and platinum with it. The bigger the core, the less is left above. What fell later brings a little back.
- Ore is where something gathered it: melts of the depths (chromium, platinum, nickel), hot water in cracks (copper, zinc, lead, tin, gold, silver), rain (aluminium), a sea that takes up oxygen (iron, manganese). Where none of these worked there is no ore, however much metal the rock holds.
- Work is rock to break, depth to go down and heat to smelt. Metals that only electricity wins wait for it.
- The metal a people builds of is the strongest for its price that it can smelt. A dear metal goes into fewer houses; without copper and cobalt there are no blue and green glazes.
- `metals::fragment` gives the same metals in asteroids: rubble never molten, stone, and the iron heart of a broken body.

Shares in the crust and in meteorites are rounded reference values for the Earth and the Solar System. Grades of ore, heat and labour are estimates, good to a factor of two or three. The luck of a planet with each metal, the heat of its birth and what fell late are drawn from its seed.

## What is assumed

- Which of the possible rocks crops out at a town, and which ore veins there are: drawn from the seed. The first is marked `drawn`.
- What a people likes: drawn from the seed of the people, the same in every age.
- Strengths, weights and spans in `kKinds` are round values for whole walls, not for test cubes. `mostM` is a limit by weight alone, with a quarter of the strength used and a wall that narrows upwards. It leaves out wind, buckling and quakes, so it is an upper bound and not a design.
- Years of life are an order of magnitude.

## Use

```cpp
land.place=abode::place(numbers,history,life,year); land.known=true;
const Style style=abode::clad(abode::style(land,folk,material,era),land,folk);   // style.fabric.wall.mostM, .thickM, ...
abode::dress(form,style,way);                                                    // the form keeps its shape
```

A page asks `view.townBuilt()` and gets `{wall: {of, rock, from, drawn, mostM, years}, frame, roof, trim, paint, glaze, second}`; `examples/atlas/built.js` turns it into lines and plain notes on what is computed and what is assumed.

Numbers of stuffs in a mesh: `kFound` of `AbodeForm.h` and on, in the order of `Matter::What` from `kCob`. 128 more: a wall of that stuff with openings.

## Pictures and checks

`world_fabric` (CTest) goes through made-up planets: nothing burnt where nothing burns, no wood without trees, no trade before roads, red earth makes redder brick, deep ice is blue and lets light through, wet lime is darker than dry. Stills: `tools/world/abodes_stills.py`; `YEAR=0 SAMPLE=1` builds a sample village of what the people of that planet have there.

Patterns are made in the shader from noise in metres on the wall itself, with a scan of the rock laid over from three sides, so nothing repeats. Phones keep 12 of the 14 scans; dark rock and granite are drawn there from two others.
