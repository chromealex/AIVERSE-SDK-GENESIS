# Leaving a planet

How the peoples of invented planets go to space, and what flies there. Nothing is set by hand for a people: the way up, the drive and the size of the ships follow from its planet, from the stuffs it has and from the power it has in a year of its history.

## The way up

`src/Ascent.h`, no engine. `ascent::choose(world,means,load)` takes the cheapest way that the planet and the stuffs allow. `Means` holds the strongest fibre, metal within reach, the thinnest tight skin and the power that can be gathered in one place; [nations](nations.md) count them (`src/Craftwork.h`).

| Way | What it is | What forbids it |
|---|---|---|
| Thread | a rope from the ground past the height where a satellite stands over one place | a fibre too weak for the weight and the turn of the planet: the rope would have to be thousands of times thicker in the middle |
| River | iron grains run round inside two tubes and carry them, an arc over the air | no metal |
| Beam | a bladder lifts the craft through thick air, then light from the ground heats water in it | thin air, no tight skin, too little power |
| Rocket | `src/Rocketry.h` | heavy planets: no stage carries the next |

Three planets of `examples/site/alien/systems.json`:

| Planet | Weight | Way | Numbers of the model |
|---|---|---|---|
| Vihor | 0.74 g | river | 126 km high, iron at 12.5 km/s, 60 t a start |
| Aera | 0.58 g, 2.2 bar | beam | the bladder to 47 km, then 5 GW, 30 t a start |
| Lethe | 0.33 g, a day of 40 h | thread | stands at 25 442 km, ends at 51 800 km, 58 times thicker there than at the ground; the climb takes 3.7 days |

With its present fibres the Earth gets no thread, and a load for a river or a beam fails there too.

## Ships

`src/Vessel.h`: seven steps, from the first craft to the one that leaves for another star. A fiftieth of all power goes into space; sixty megajoules bring up a kilogram with all losses; one ship gets a three-hundredth of what a year brings up. These are assumptions, not data. The drive: a coil that the wind of the star presses on where there is metal, a skin in the light where there is none, a throw from the far end of a thread where one stands. The ship to a star takes a twentieth of all power for twenty years and goes at a twentieth of the speed of light.

`examples/world/VesselForm.h` builds them. A people is known by its craft in all of them. No ship is a warship.

## In the scene

- `examples/world/LiftForm.h`: the launch places. `sit()` puts a part into the ground with `Footing.h`: soil lies against it, stones round it. Hardened ground and tracks follow the ground point by point.
- `examples/world/Spaceport.h`: draws them. What stands on the ground is set on the triangles that are drawn (`Ground::Floor`), anew when finer ground comes.
- `spaceport` of a planet in `systems.json`: place, craft, load, stuffs, years and power of the steps. `tools/world/spaceports.py` writes it from the history; `site_spaceports` tells when that was forgotten.
- `view.launch(12)` starts in twelve seconds, `view.launch(-60)` a minute ago. `view.rocket` tells where the craft is.
- `genesis_spaceport_stills` (`examples/world/spaceport_stills.cpp`): pictures without a browser.

## Checks

`world_spaceport`: the ways and what forbids them, whole meshes, no part held by two places of the ground, each step larger than the last. `site_spaceports`: the list agrees with the history.

## Open

- The ships of later ages do not fly in the scene yet: today's go to the moon and to planets.
- Sound, a button on the page, the camera from the ground on the new ways.
- Triangles of a launch place (up to 660 000) have no coarser form for a phone.
