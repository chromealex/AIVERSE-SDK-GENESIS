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

## A ship that the model works out

`src/Shipwright.h`: `design(yard,errand)` tries every engine in `Yard::engines` with every hull, way of giving weight, garden, landing craft, help from home and pace. The engines are those the people has come to by itself: `src/Fit.h` takes them from `src/Thrust.h` ([engines.md](engines.md)) for the year in which the people first goes to live off its planet, and leaves out those that another beats in everything. The Earth of today stands in where nobody tells a history. It weighs each from the folk, the stuffs and the way up, adds the price of building, of lifting and of the time of those aboard, all in joules (a person-year is what a head of that people spends in a year), and keeps the cheapest. `rivals` hold what each of the others would cost, or why it cannot be. `service()` gives a year's tonne-kilometres and joules to whoever decides whether a people wants such a ship.

One errand, 60 folk there and back and 200 t of cargo over 0.58 au:

| People | Hull | Days one way | Leaves with | Light it gathers | Weight for those aboard |
|---|---|---|---|---|---|
| Vihor | steel, slag against rays | 220 | 2 300 t | 0.83 km² | turns |
| Aera | grown | 330 | 7 450 t | 1.93 km² | none |
| Lethe | thread, thrown from the end of the one at home | 270 | 6 205 t | 1.46 km² | turns |

All throw water, charged and driven by the light of the star at 120 km/s: an engine of their own finding (`src/Thrust.h`, `src/Fit.h`). A sheet weighs more for every metre of its side, for something has to hold it out. The coil of `src/Vessel.h` fails: the wind of a star is too weak for it. Prices of stuffs and work and masses of machines are assumptions, named in the file; the pull of the star is left out.

## Its form
`src/Shipform.h` knows what has to be aboard, what it weighs and what the frame is made of, and no picture of a ship. Rooms, tanks, holds, engines and landing craft are bodies with a volume. A search splits, stretches and turns them; each set goes out along its own directions until it touches nothing. What counts is mass: walls that hold air, stone or water against rays (none where a tank stands before the wall), ways between rooms, wheels that turn the ship, room behind the jet, balance full and empty. The sheets are searched by themselves: how many, with how many corners, how long.

Then the frame: every bar that could join two places is there at first, the forces of a berthing, a turn and the spin go through all of them, and those that carry least are taken away for as long as the whole grows lighter. Long bars that are pressed become cages. What hangs on nothing after that is tied by three bars. No bar goes that would leave a corner of a sheet without a way to the pin, and a hub joins the two wings, which turn on it after the star (`hub()`). The same numbers and seed give the same form; another seed gives another ship that weighs a few parts in a hundred more or less.

Two ships of each people are grown so, one to planets and one to the nearest moon, and kept as rows of numbers with their planet (`form`, `near` in `systems.json`, by `tools/world/spaceports.py`). `examples/world/GrownHull.h` draws the rows and adds nothing but skin: how a wall is put together follows from its thickness and stuff. Assumed: volumes for each person, the jolt of a berthing (0.05 m/s²), safety factors, a room worth twenty tonnes of spare. Not reckoned: heat inside, noise, fatigue. The station, satellites, the great ships of `src/Vessel.h` and the craft of the launch are still drawn shapes.

## The craft of a town

`src/Skiff.h` tries three ways to stay up in the air of a place, at every size and speed: blown rings, two pairs of beating skins, a bag of hydrogen. It takes gravity, the density of the air, the weight of the folk, the load, the berth, the wind that people on the berth can stand, and closes the mass on itself. Costs are joules, as for the ships. In air like ours a slow trip across a town is cheapest in a bag: for three grown-ups of 90 kg a body 6.5 m wide and 14 m long that weighs 90 kg. Rings blow people off the berth or cost three times as much; at a third of our weight beating skins win for made craft. Assumed: 250 W/kg for grown flesh and 2500 W/kg for motors, skins of 0.18 kg/m2, a wind of 6 m/s in the streets. Left out: the ballast a bag takes when a load leaves it.

`examples/world/SkiffForm.h` draws it: `rocket::skiff(taste, craft, tall, seats, beat, tuck, far)`. The craft takes a spike 1.1 m thick with its mouth, folk go in and out through it; at a berth the fins lie along the body.

## In the scene

- `examples/world/LiftForm.h`: the launch places. `sit()` puts a part into the ground with `Footing.h`: soil lies against it, stones round it. Hardened ground and tracks follow the ground point by point.
- `examples/world/Spaceport.h`: draws them. What stands on the ground is set on the triangles that are drawn (`Ground::Floor`), anew when finer ground comes.
- `spaceport` of a planet in `systems.json`: place, craft, load, stuffs, years and power of the steps. `tools/world/spaceports.py` writes it from the history; `site_spaceports` tells when that was forgotten.
- `view.launch(12)` starts in twelve seconds, `view.launch(-60)` a minute ago. `view.rocket` tells where the craft is.
- `genesis_spaceport_stills` (`examples/world/spaceport_stills.cpp`): pictures without a browser.

## Checks

`core_shipwright`: parts add up to the ship, nothing is made of what the planet lacks, more to do never costs less. `world_spaceport`: the ways and what forbids them, whole meshes, no part held by two places of the ground, each step larger than the last. `site_spaceports`: the list agrees with the history.

## Open

- The ship of `src/Shipwright.h` flies in the scene where the year of planet ships has come, only Lethe so far; the ships of the later ages are still those of `src/Vessel.h`.
- The craft of a town are in no town yet.
- The ships of later ages do not fly in the scene yet: today's go to the moon and to planets.
- The camera from the ground on the new ways.
- Triangles of a launch place (up to 660 000) have no coarser form for a phone.
