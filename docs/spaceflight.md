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

Every ship is worked out, none is drawn by hand: the one between planets and the one to the moon (`src/Shipwright.h`), the station (`src/Outpost.h`), the ferries (`src/Ferry.h`), the largest ones of later ages (`src/Liner.h`), the one to another star (`src/Farship.h`). A people is known in all of them by its craft. No ship is a warship.

## A ship that the model works out

`src/Shipwright.h`: `design(yard,errand)` tries every engine in `Yard::engines` with every hull, way of giving weight, garden, landing craft, help from home and pace. The engines are those the people has come to by itself: `src/Fit.h` takes them from `src/Thrust.h` ([engines.md](engines.md)) for the year in which the people first goes to live off its planet, and leaves out those that another beats in everything. The Earth of today stands in where nobody tells a history. It weighs each from the folk, the stuffs and the way up, adds the price of building, of lifting and of the time of those aboard, all in joules (a person-year is what a head of that people spends in a year), and keeps the cheapest. `rivals` hold what each of the others would cost, or why it cannot be. `service()` gives a year's tonne-kilometres and joules to whoever decides whether a people wants such a ship.

One errand, 60 folk there and back and 200 t of cargo over 0.58 au:

| People | Hull | Days one way | Leaves with | Light it gathers | Weight for those aboard |
|---|---|---|---|---|---|
| Vihor | steel, slag against rays | 220 | 2 272 t | 0.80 km² | turns |
| Aera | grown | 330 | 7 302 t | 1.84 km² | none |
| Lethe | thread | 220 | 5 614 t | 1.96 km² | turns |

All throw water, charged and driven by the light of the star at 120 km/s: an engine of their own finding (`src/Thrust.h`, `src/Fit.h`). A sheet weighs more for every metre of its side, for something has to hold it out. A coil that the wind of the star presses on fails: the wind of a star is too weak for it. Prices of stuffs and work and masses of machines are assumptions, named in the file; the pull of the star is left out.

## Its form
`src/Shipform.h` knows what has to be aboard, what it weighs and what the frame is made of, and no picture of a ship. Rooms, tanks, holds, engines and landing craft are bodies with a volume. A search splits, stretches and turns them; each set goes out along its own directions until it touches nothing. What counts is mass: walls that hold air, stone or water against rays (none where a tank stands before the wall), ways between rooms, wheels that turn the ship, room behind the jet, balance full and empty. The sheets are searched by themselves: how many, with how many corners, how long.

Then the frame: every bar that could join two places is there at first, the forces of a berthing, a turn and the spin go through all of them, and those that carry least are taken away for as long as the whole grows lighter. Long bars that are pressed become cages. What hangs on nothing after that is tied by three bars. No bar goes that would leave a corner of a sheet without a way to the pin, and a hub joins the two wings, which turn on it after the star (`hub()`). The same numbers and seed give the same form; another seed gives another ship that weighs a few parts in a hundred more or less.

Two ships of each people are grown so, one to planets and one to the nearest moon, and kept as rows of numbers with their planet (`form`, `near` in `systems.json`, by `tools/world/spaceports.py`). `examples/world/GrownHull.h` draws the rows and adds nothing but skin: how a wall is put together follows from its thickness and stuff. Assumed: volumes for each person, the jolt of a berthing (0.05 m/s²), safety factors, a room worth twenty tonnes of spare. Not reckoned: heat inside, noise, fatigue. The craft of the launch are still drawn shapes.

## The largest ships

`src/Liner.h` asks how large a ship between planets may grow. It tries 33 numbers of heads from sixty to sixty million, every engine the people has come to by then (`src/Thrust.h`), 21 paces, rooms that turn or not and three ways against rays, and counts joules for a head. A larger ship needs less wall and fewer hands for each of those aboard. But its frame, its ropes and its pipes grow faster than itself, and folk wait longer until it is full. So there is a size that costs least, and it is flat: many sizes cost nearly the same. The largest that costs no more than a hundredth above the least is the great ship; the column "as cheap from" names the smallest. Two years of the history are asked, 350 years after the first ships to planets and a thousand after a city covers the planet; the larger ship is shown.

| People | Year from now | Heads | As cheap from | One way | Leaves with | Pushed by | Rooms | Rays kept off by | Across |
|---|---|---|---|---|---|---|---|---|---|
| Vihor | 1 940 | 4 499 400 | 92 400 | 130 days | 10 930 000 t | fusion flashes | turn | a field | 6.8 km |
| Aera | 2 067 | 337 400 | 60 000 | 270 days | 2 227 000 t | fusion flashes | turn | a field | 4.3 km |
| Lethe | 327 | 10 700 | 6 900 | 220 days | 166 500 t | charged gas, a plant of split nuclei | turn | a field | 2.3 km |
| Verna | 1 989 | 60 000 | 6 900 | 150 days | 140 400 t | fusion flashes | still | their walls | 1.8 km |

What follows:

- **Heat gives the form.** What pushes and what lights the gardens leave heat, and in empty space it goes only as light. Leaves that stand in one plane see nothing but the sky, so there are two halves of a disc for what is hot and two for what is lukewarm, edges to the star. Round ones have the shortest pipes; the pipes branch as veins do (Murray's law). A cone behind the engine stays free. The leaves are kilometres wide, the rest is small beside them.
- **Who works there sets the shield.** A traveller bears the rays of one way. A crew that stays five years does not, and a wall of water costs far more than a field between coils that turns the rays aside. Without weight the crew goes home after half a year and needs neither: this is what Verna does.
- **Pace.** 130 to 270 days a way. Faster is possible, but the heat of a stronger engine asks for larger leaves.
- **Later is not always larger.** Lethe's later age does best with ships of 520 heads, and fusion giants would cost it six hundredths more, so its largest are the early ones.

Assumed: one in a thousand of all the people goes such a way each year, over 0.58 au in light of 1 kW/m²; 55 m³ of rooms and as much garden a head, 300 kg of goods; one hand for thirty travellers; magnets that hold 12 kJ a kilogram, 24 if bound with threads; the spectrum of the rays falls as the power 1.7; a hundredth of a fusion jet stays as heat, a plant of split nuclei turns a third of its heat into current; leaves of 4 kg/m². What engines weigh is good to a factor of ten ([engines.md](engines.md)), and the sizes are no better known. Left out: the loss of a whole ship at once, the ends of the field, rays that a fusion engine makes itself, the pull of the star, the years when planets stand badly. There is nothing here that physics does not know: no force without recoil, no weight without turning, no shield that stops a thing.

`liner::grow()` lets `src/Shipform.h` place rooms, tanks, holds and engines, then adds the leaves and the coils from the numbers. `view.farship(row)` shows it, the button is «Большой корабль».

## Put together in orbit

No start brings a ship whole. The one to the nearest moon takes 159 flights from Vihor, 64 from Aera and 54 from Lethe (`flights`). `rocket::raised()` says what of it is there after so many: the frame from the middle outwards, the great bodies, what sheds heat, and last the sheets. In the scene every start adds a part beside the station (`view.escort('yard')`); a ship that is whole leaves and the next is begun. The order is ours; what goes into the ship is the model's.

## A home in orbit

`src/Outpost.h` works out the station as `src/Shipwright.h` does a ship: every hull, way of giving weight, garden and length of stay with every other, and what costs least in a year stays. What it is for sets its size: a start every five days brings parts, one pair of hands joins 25 t of them a year, six keep the place. Who floats has to go home after half a year, and a new head costs its way up and a year of learning; so all four peoples let their rooms go round.

| People | Folk | Each stays | Rooms | Food grown there | With its stores |
|---|---|---|---|---|---|
| Vihor | 14 | 400 days | go round, floor 30 m out | 95 % | 53 t |
| Aera | 33 | 400 days | go round, 23 m | 95 % | 231 t |
| Lethe | 34 | 400 days | go round, 13 m | 80 % | 195 t |
| Verna, from its 68th year from now | 13 | 400 days | go round, 36 m | 95 % | 41 t |

The form is grown by `src/Shipform.h`. In the scene the rooms turn at three rounds a minute, the cells follow the star, the store and what sheds heat stay still.

What flies without folk comes from the same file. One looks down: its eye is as wide as the waves of light ask to see half a metre from its height (0.28 m for Verna, 0.74 m for Lethe, which has to fly higher). One passes words on: its ear is as wide as costs least together with the force behind it, 1.5 to 1.7 m. The search knows only things folk walk in, so it shapes them ten times as large and brings them down after. Assumed: masses of the glass and the works, the force a word takes, half of the rays kept off by the planet.

### Up to it and home again, and the very first thing

`src/Ferry.h` works out the craft in which folk go to the station and come down. The first of them had only one shape to choose from, a capsule like those of the Earth, so nothing else could come out. Now `fronts()` tries three ways to meet the air, each with one room or with balls grown together, seats, hulls, skins, ways to land and to feed the lights, and a part that is thrown away or none; what costs least for a head there and home stays.

- A blunt end as wide as the craft.
- An end that lies folded round the craft and opens far wider before the fall. It brakes higher up, where the air is thin, and stays cooler; what is behind it lies in its shadow.
- A long flat body that falls on its belly and glides. The fall is soft, but there is much more skin.

A front glows, is eaten, or sweats: water through its pores takes 2.4 MJ a kilogram along. Metal has no pores and living skin does not stand a glow, so a people with grown hulls has to sweat. Hulls are of the craft of the people (`Task::craft`). Lights and works live by what is stored, by light, or by the craft's own fuel burnt cold; for three days the last is lightest, so no ferry carries cells.

| People | Seats | How many | Room | Wide, open | With all in it | Its front | Lands |
|---|---|---|---|---|---|---|---|
| Vihor | 5 | 3 | one, of metal | 2.2 m, 4.0 m | 1.0 t | opens, glows at 1 470 K | on jets |
| Aera | 11 | 3 | three living balls in a row | 2.9 m, 5.1 m | 5.4 t | opens, sweats | under cloths |
| Lethe | 5 | 7 | three woven balls in a row | 2.5 m, 4.3 m | 3.2 t | opens, glows at 980 K | under cloths |
| Verna | 5 | 3 | one, low and wide, of metal | 2.8 m, 6.0 m | 1.0 t | opens, glows at 1 450 K | on jets |

The front that opens is the cheapest for all four; a fixed one costs 4 to 41 % more, a flat body 40 to 51 % more, and Lethe's folk do not fit into one under their narrow hood. A difference of a few parts in a hundred, as for Aera, is less than what is assumed here can tell.

So many wait at the station that all who live there can leave at once. `quay()` looks for places on what stands still, clear of rooms that turn, bars, sheets and each other. Where most of the station turns there are too few; then a neck grows on its axle, still behind a bearing, and it is the lightest of all that hold enough. Assumed: a hood half as wide again as its rocket, a third of the folk changed at once at most, five times the weight of a body borne lying down, 320 m/s to the station and back into the air, masses of seats and works. A glowing front of cloth or thin leaves stands 1 500 K, ribs as strong as their stuff, balls that share a door. Not reckoned: how the stream behind an open front shakes the craft, wind at the landing, a rescue from a rocket that fails, wear of the bearing.

`first()` works out the first satellite. It has to be heard whichever way it tumbles, so it is a ball, the least skin round what it holds, with two pairs of rods a quarter of a wave long. The wave is the one that makes all of it lightest: a short one is lost on the way, a long one needs long rods and drowns in the noise of the galaxy. It comes to 7.4 to 8 kg and rods of 0.42 to 0.67 m. All four live by the light. Its skin is polished, or it would freeze.

`examples/world/FerryForm.h` draws these numbers. How light comes in follows from the wall (`grown_::light()`), on stations and ships too: narrow slits between plates, film between cords, thin patches with veins in what is alive. Many small throats in a ring stand for one bell: they are short and turn the craft best at its rim. One ferry is always on its way with its front open; the others wait folded. `view.escort('ferry')` shows the one on its way, `{which: 1}` one that waits, `view.escort('satellite', {which: 0})` the first satellite.

## The craft of a town

`src/Skiff.h` tries three ways to stay up in the air of a place, at every size and speed: blown rings, two pairs of beating skins, a bag of hydrogen. It takes gravity, the density of the air, the weight of the folk, the load, the berth, the wind that people on the berth can stand, and closes the mass on itself. Costs are joules, as for the ships. In air like ours a slow trip across a town is cheapest in a bag: for three grown-ups of 90 kg a body 6.5 m wide and 14 m long that weighs 90 kg. Rings blow people off the berth or cost three times as much; at a third of our weight beating skins win for made craft. Assumed: 250 W/kg for grown flesh and 2500 W/kg for motors, skins of 0.18 kg/m2, a wind of 6 m/s in the streets. Left out: the ballast a bag takes when a load leaves it.

`examples/world/SkiffForm.h` draws it: `rocket::skiff(taste, craft, tall, seats, beat, tuck, far)`. The craft takes a spike 1.1 m thick with its mouth, folk go in and out through it; at a berth the fins lie along the body.

## In the scene

- `examples/world/LiftForm.h`: the launch places. `sit()` puts a part into the ground with `Footing.h`: soil lies against it, stones round it. Hardened ground and tracks follow the ground point by point.
- `examples/world/RoadForm.h`: the craft with wings and its field, the tubes and their sledge. The road lies on a smooth line over the real ground; banks and legs go down to it.
- `examples/world/Spaceport.h`: draws them. What stands on the ground is set on the triangles that are drawn (`Ground::Floor`), anew when finer ground comes.
- `spaceport` of a planet in `systems.json`: place, craft, load, stuffs, years of the steps, and the rows of what flies. `tools/world/spaceports.py` writes it from the history; `site_spaceports` tells when that was forgotten.
- `view.launch(12)` starts in twelve seconds, `view.launch(-60)` a minute ago. A rocket that is carried is let go then; its carrier starts `view.rocket.lead` seconds before. `view.rocket` tells where the craft is.
- `genesis_spaceport_stills` (`examples/world/spaceport_stills.cpp`): pictures without a browser.

## Checks

`core_carrier`: wings bear what they carry, a stronger stuff gives a lighter craft, the climb ends where it should. `core_shipwright`: parts add up to the ship, nothing is made of what the planet lacks, more to do never costs less. `core_ferry`: it fits its rocket, the fall can be borne, every craft has its place at the station and nothing touches it, the first satellite calls louder from higher up. `core_liner`: too small and too large both cost more, fewer travellers get a smaller ship, a field weighs less than a wall, the leaves are as large as the heat asks and no room swings through them. `world_spaceport`: the ways and what forbids them, whole meshes, no part held by two places of the ground, each step larger than the last. `site_spaceports`: the list agrees with the history.

## Open

- The great ship hangs beside the station of today, though its year has not come; it goes nowhere yet.
- The craft of a town are in no town yet.
- The ships of later ages do not fly in the scene yet: today's go to the moon and to planets.
- Triangles of a launch place (up to 660 000) have no coarser form for a phone.
