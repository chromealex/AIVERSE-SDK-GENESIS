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

`world_fabric` (CTest) goes through made-up planets: nothing burnt where nothing burns, no wood without trees, no trade before roads, red earth makes redder brick. Stills: `tools/world/abodes_stills.py`; `YEAR=0 SAMPLE=1` builds a sample village of what the people of that planet have there.

Patterns are made in the shader from noise in metres on the wall itself, with a scan of the rock laid over from three sides, so nothing repeats. Phones keep 12 of the 14 scans; dark rock and granite are drawn there from two others.
