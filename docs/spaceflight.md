# Leaving a planet

How the peoples of invented planets go to space, and what flies there. Nothing is set by hand for a people: the way up, the drive and the size of the ships follow from its planet, from the stuffs it has and from the power it has in a year of its history.

## The way up

A people whose whole story is known goes up the way it came to by itself: `src/Upways.h` puts roads together out of what holds, what drives and what burns, and `src/Choice.h` weighs them against all else the people wants ([upways.md](upways.md)). `examples/world/spaceport_told.cpp` takes the road the story chose, finds ground for it and writes it as `road` of the spaceport.

| Planet | Weight | Road | Let go at | Rocket | A start brings |
|---|---|---|---|---|---|
| Vihor | 0.74 g | wings | 13.7 km, 256 m/s | 35 t, two stages, 25 m | 2.6 t |
| Aera | 0.58 g, 2.2 bar | steam in two tubes up a mountain | 13.1 km, 294 m/s | 112 t, two stages, 39 m | 9 t |
| Lethe | 0.33 g | the rocket alone | the ground | 70 t, two stages, 37 m | 9.3 t |

All three burn spirit with oxygen. `src/Rocketry.h` flies each rocket second by second from where it is let go (`Start`): it holds its nose up until its way comes after, then follows it. It takes two stages where the estimate of `src/Upways.h` has two to four; the masses agree to a tenth or so.

`src/Carrier.h` works out what throws the rocket:

- `design()` tries 1 280 craft with wings: one or two pairs, one or two hulls, two to eight fans, sixteen slendernesses, five loads of the wing. The mass of each is counted until it closes, and the cheapest that gets off a field of 3.5 km stays. Vihor's has two pairs of narrow wings, one hull and two fans: 25 m across, 7 t of its own and 44 t with the rocket. Two hulls or one pair cost it a few per cent more.
- `climb()` is its way from the first move to letting go: 28 minutes.
- `sledge()` sizes the tubes: half of the road is for gathering pace, half for stopping the sledge. Water kept hot under pressure gives the steam.

Peoples without a story still take the cheapest way of `src/Ascent.h`: a thread, a river of iron, a beam or a rocket. Weights of machines are estimates.

## Ships

`src/Vessel.h`: seven steps, from the first craft to the one that leaves for another star. A fiftieth of all power goes into space; sixty megajoules bring up a kilogram with all losses; one ship gets a three-hundredth of what a year brings up. These are assumptions, not data. The drive: a coil that the wind of the star presses on where there is metal, a skin in the light where there is none, a throw from the far end of a thread where one stands. The ship to a star takes a twentieth of all power for twenty years and goes at a twentieth of the speed of light.

`examples/world/VesselForm.h` builds them. A people is known by its craft in all of them. No ship is a warship.

## A ship that the model works out

`src/Shipwright.h`: `design(yard,errand)` tries every engine in `Yard::engines` with every hull, way of giving weight, garden, landing craft, help from home and pace. The engines are those the people has come to by itself: `src/Fit.h` takes them from `src/Thrust.h` ([engines.md](engines.md)) for the year in which the people first goes to live off its planet, and leaves out those that another beats in everything. The Earth of today stands in where nobody tells a history. It weighs each from the folk, the stuffs and the way up, adds the price of building, of lifting and of the time of those aboard, all in joules (a person-year is what a head of that people spends in a year), and keeps the cheapest. `rivals` hold what each of the others would cost, or why it cannot be. `service()` gives a year's tonne-kilometres and joules to whoever decides whether a people wants such a ship.

One errand, 60 folk there and back and 200 t of cargo over 0.58 au:

| People | Hull | Days one way | Leaves with | Light it gathers | Weight for those aboard |
|---|---|---|---|---|---|
| Vihor | steel, slag against rays | 220 | 2 272 t | 0.80 km² | turns |
| Aera | grown | 330 | 7 302 t | 1.84 km² | none |
| Lethe | thread | 220 | 5 614 t | 1.96 km² | turns |

All throw water, charged and driven by the light of the star at 120 km/s: an engine of their own finding (`src/Thrust.h`, `src/Fit.h`). A sheet weighs more for every metre of its side, for something has to hold it out. The coil of `src/Vessel.h` fails: the wind of a star is too weak for it. Prices of stuffs and work and masses of machines are assumptions, named in the file; the pull of the star is left out.

## Its form
`src/Shipform.h` knows what has to be aboard, what it weighs and what the frame is made of, and no picture of a ship. Rooms, tanks, holds, engines and landing craft are bodies with a volume. A search splits, stretches and turns them; each set goes out along its own directions until it touches nothing. What counts is mass: walls that hold air, stone or water against rays (none where a tank stands before the wall), ways between rooms, wheels that turn the ship, room behind the jet, balance full and empty. The sheets are searched by themselves: how many, with how many corners, how long.

Then the frame: every bar that could join two places is there at first, the forces of a berthing, a turn and the spin go through all of them, and those that carry least are taken away for as long as the whole grows lighter. Long bars that are pressed become cages. What hangs on nothing after that is tied by three bars. No bar goes that would leave a corner of a sheet without a way to the pin, and a hub joins the two wings, which turn on it after the star (`hub()`). The same numbers and seed give the same form; another seed gives another ship that weighs a few parts in a hundred more or less.

Two ships of each people are grown so, one to planets and one to the nearest moon, and kept as rows of numbers with their planet (`form`, `near` in `systems.json`, by `tools/world/spaceports.py`). `examples/world/GrownHull.h` draws the rows and adds nothing but skin: how a wall is put together follows from its thickness and stuff. Assumed: volumes for each person, the jolt of a berthing (0.05 m/s²), safety factors, a room worth twenty tonnes of spare. Not reckoned: heat inside, noise, fatigue. The great ships of `src/Vessel.h` and the craft of the launch are still drawn shapes.

## Put together in orbit

No start brings a ship whole. The one to the nearest moon takes 159 flights from Vihor, 64 from Aera and 54 from Lethe (`flights`). `rocket::raised()` says what of it is there after so many: the frame from the middle outwards, the great bodies, what sheds heat, and last the sheets. In the scene every start adds a part beside the station (`view.escort('yard')`); a ship that is whole leaves and the next is begun. The order is ours; what goes into the ship is the model's.

## A home in orbit

`src/Outpost.h` works out the station as `src/Shipwright.h` does a ship: every hull, way of giving weight, garden and length of stay with every other, and what costs least in a year stays. What it is for sets its size: a start every five days brings parts, one pair of hands joins 25 t of them a year, six keep the place. Who floats has to go home after half a year, and a new head costs its way up and a year of learning; so all four peoples let their rooms go round.

| People | Folk | Each stays | Rooms | Food grown there | With its stores |
|---|---|---|---|---|---|
| Vihor | 14 | 400 days | go round, floor 30 m out | 95 % | 53 t |
| Aera | 33 | 400 days | go round, 23 m | 95 % | 231 t |
| Lethe | 34 | 400 days | go round, 13 m | 80 % | 195 t |
| Verna, from its 68th year from now | 182 | 700 days | go round, 36 m | 80 % | 2 038 t |

The form is grown by `src/Shipform.h`. In the scene the rooms turn at three rounds a minute, the cells follow the star, the store and what sheds heat stay still.

What flies without folk comes from the same file. One looks down: its eye is as wide as the waves of light ask to see half a metre from its height (0.28 m for Verna, 0.74 m for Lethe, which has to fly higher). One passes words on: its ear is as wide as costs least together with the force behind it, 1.5 to 1.7 m. The search knows only things folk walk in, so it shapes them ten times as large and brings them down after. Assumed: masses of the glass and the works, the force a word takes, half of the rays kept off by the planet.

### Up to it and home again, and the very first thing

`src/Ferry.h` works out the craft in which folk go to the station and come down. `design()` tries every number of seats, width, bluntness, slope of the walls, hull, a part that is thrown away or none, a cloth or jets for the ground; what costs least for a head there and home stays. The heat follows from how blunt the end is and how thin the air (Sutton and Graves), the weight in the fall from the height in which the air halves. Some ends glow and last, others are eaten and laid anew. Walls stand steep because the hood of their rocket is narrow.

| People | Seats | How many | Wide | With all in it | The end it falls on | Weight in the fall |
|---|---|---|---|---|---|---|
| Vihor | 5 | 3 | 2.1 m | 1.5 t | eaten, 2 030 K | 17 m/s² |
| Aera | 8 | 5 | 3.0 m | 7.1 t | eaten, 1 850 K | 9 m/s² |
| Lethe | 3 | 12 | 2.4 m | 3.9 t | glows, 1 320 K | 2.6 m/s² |
| Verna | 58 | 4 | 6.6 m | 7.3 t | eaten, 1 860 K | 29 m/s² |

So many wait at the station that all who live there can leave at once. `quay()` looks for places on what stands still, clear of rooms that turn, bars, sheets and each other. Where most of the station turns there are too few; then a neck grows on its axle, still behind a bearing, and it is the lightest of all that hold enough. Assumed: a hood half as wide again as its rocket, a third of the folk changed at once at most, five times the weight of a body borne lying down, 320 m/s to the station and back into the air, masses of seats and works. Not reckoned: wind at the landing, a rescue from a rocket that fails, wear of the bearing.

`first()` works out the first satellite. It has to be heard whichever way it tumbles, so it is a ball, the least skin round what it holds, with two pairs of rods a quarter of a wave long. The wave is the one that makes all of it lightest: a short one is lost on the way, a long one needs long rods and drowns in the noise of the galaxy. It comes to 7.4 to 8 kg and rods of 0.42 to 0.67 m. All four live by the light. Its skin is polished, or it would freeze.

`examples/world/FerryForm.h` draws these numbers. `view.escort('ferry')` shows one from the side that is lit and open, `view.escort('satellite', {which: 0})` the first satellite.

## The craft of a town

`src/Skiff.h` tries three ways to stay up in the air of a place, at every size and speed: blown rings, two pairs of beating skins, a bag of hydrogen. It takes gravity, the density of the air, the weight of the folk, the load, the berth, the wind that people on the berth can stand, and closes the mass on itself. Costs are joules, as for the ships. In air like ours a slow trip across a town is cheapest in a bag: for three grown-ups of 90 kg a body 6.5 m wide and 14 m long that weighs 90 kg. Rings blow people off the berth or cost three times as much; at a third of our weight beating skins win for made craft. Assumed: 250 W/kg for grown flesh and 2500 W/kg for motors, skins of 0.18 kg/m2, a wind of 6 m/s in the streets. Left out: the ballast a bag takes when a load leaves it.

`examples/world/SkiffForm.h` draws it: `rocket::skiff(taste, craft, tall, seats, beat, tuck, far)`. The craft takes a spike 1.1 m thick with its mouth, folk go in and out through it; at a berth the fins lie along the body.

## In the scene

- `examples/world/LiftForm.h`: the launch places. `sit()` puts a part into the ground with `Footing.h`: soil lies against it, stones round it. Hardened ground and tracks follow the ground point by point.
- `examples/world/RoadForm.h`: the craft with wings and its field, the tubes and their sledge. The road lies on a smooth line over the real ground; banks and legs go down to it.
- `examples/world/Spaceport.h`: draws them. What stands on the ground is set on the triangles that are drawn (`Ground::Floor`), anew when finer ground comes.
- `spaceport` of a planet in `systems.json`: place, craft, load, stuffs, years and power of the steps. `tools/world/spaceports.py` writes it from the history; `site_spaceports` tells when that was forgotten.
- `view.launch(12)` starts in twelve seconds, `view.launch(-60)` a minute ago. A rocket that is carried is let go then; its carrier starts `view.rocket.lead` seconds before. `view.rocket` tells where the craft is.
- `genesis_spaceport_stills` (`examples/world/spaceport_stills.cpp`): pictures without a browser.

## Checks

`core_carrier`: wings bear what they carry, a stronger stuff gives a lighter craft, the climb ends where it should. `core_shipwright`: parts add up to the ship, nothing is made of what the planet lacks, more to do never costs less. `core_ferry`: it fits its rocket, the fall can be borne, every craft has its place at the station and nothing touches it, the first satellite calls louder from higher up. `world_spaceport`: the ways and what forbids them, whole meshes, no part held by two places of the ground, each step larger than the last. `site_spaceports`: the list agrees with the history.

## Open

- The ferry and the great ships of `src/Vessel.h` are still drawn shapes and fly nowhere in the scene; the one to another star is worked out ([starfaring.md](starfaring.md)).
- The craft of a town are in no town yet.
- The ships of later ages do not fly in the scene yet: today's go to the moon and to planets.
- Triangles of a launch place (up to 660 000) have no coarser form for a phone.
