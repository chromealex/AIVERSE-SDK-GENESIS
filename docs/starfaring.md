# To other stars and other galaxies

A people that can leave its star spreads over the galaxy, colony by colony. Nothing goes faster than light. Everything here is worked out from a few numbers of the people; the prices are assumed and right to a factor of some, so the order of things is worth more than the dates.

## One crossing

`src/Starflight.h`, `cross(folk, might, road)`. Tried with each other:

- **What is carried:** bodies, cells, or a record they are grown from. A body can live at any pace; below a hundredth only one whose kind knows a winter sleep.
- **What pushes:** any engine the people has that throws faster than 100 km/s, light sent after it, the bare light of the star, or the star itself, pushed by its own light with all its planets.
- **What stops it:** its own tank, or a ring of current that drags in the gas of the galaxy ahead.
- **How fast, how many.**

There is no list of ships. "Asleep", "a ship of generations" or "frozen cells" is the name of what the numbers gave. The one that ends soonest is taken, years of saving up counted in.

What rules things out: sleeping flesh does not mend itself, and its own potassium with the rays that pass the shield gives 0.3 mSv a year, so after ten thousand years no sleeper wakes; frozen cells last some hundred thousand; dust ahead digs away the shield as the square of the speed; a beam spreads; fuel grows as the rocket equation says; a star that moves itself needs billions of years.

Assumed: a shield of 4.5 t/m2, 45 t of walls and gardens a head awake and 0.4 t asleep, a fifth of the ship at its end is engine, closed worlds that lose a hundred-thousandth a year, brakes of 40 % of the mass.

The engines are not a list of ours. `src/Fit.h` takes them from `src/Thrust.h` ([engines.md](engines.md)), which derives them from the phenomena a people has met, for the year in which it can first go; for other galaxies, for the year of its greatest power. Pace, pull, tanks and the price of the fuel all come from there. All three peoples end with flashes of fusion in a magnetic throat, 3000 km/s. Before that this file assumed 13 500 km/s, more than fusion gives when a fifth of the fuel burns, so the ships of today are half as fast.

## The wave

`src/Diaspora.h`, `spread(settings)`. The galaxy is told by 12 000 places; dozens of colonies lie between two of them. A colony grows until going on is soonest for it, so the wave is held by births, not by the speed of ships. Births and the urge drift from colony to colony; some three or four in a hundred have enough and stay, and the wave goes round them. The disc turns meanwhile. A people sends a ship to another galaxy when no star within 500 pc is empty.

Lives, births, urge and power come from the general model of a people (`src/Choice.h`, [choice.md](choice.md)); `world_diaspora_told` lives its story through and asks for them.

| People | To the next star | Then the colony grows | Half of the galaxy | All of it | Sagittarius dwarf | Andromeda |
|---|---|---|---|---|---|---|
| Vihor | 29 ly, 1693 years, asleep | 3103 years | 4.2 My | 8.3 My | 0.53 My | 7.5 My |
| Aera | 30 ly, 4410 years, asleep | 4836 years | 8.2 My | 15.4 My | 0.80 My | 54.2 My |
| Lethe | 32 ly, 1520 years, asleep | 2522 years | 3.6 My | 7.3 My | 0.50 My | 7.5 My |

Years count from the first ship. Without the drift of births the wave of Vihor takes about twice as long: those who breed fastest lead it.

Left out: others who live there already, wars, news between colonies, the way of the galaxies through space, how a single colony builds and what its people come to look like.

## What becomes of the light

A people hangs sheets round its star that stop the light (`src/StarWork.h`). The energy does not vanish: it leaves as heat at 400 to 600 K, so a settled star darkens to the eye and brightens in the infrared. `world_diaspora_told` asks for eleven kinds of stars what share is stopped after so many years, and sums them by the light they give.

| | After the wave has passed | The stars come back after |
|---|---|---|
| Vihor, Aera (mirrors) | a fifth of the visible light is left, three quarters of all energy leaves as heat | 3 to 110 My, most of them after 20 |
| Lethe (lenses) | a fifth of the visible light is left | 1.5 to 10 My |

The wind of a star carries sheets off, and the matter to mend them with runs out: so the galaxy darkens as the wave goes over it and does not stay dark for a billion years. Behind the wave of Lethe stars shine again before its front has crossed the galaxy.

A people stops only the light it wants. How much that is in a year follows from its own story (`src/Choice.h`), told on to the year 100 000: a colony grows as the people did at home. Vihor and Lethe want all the light of a star some 20 000 years after they come to it, Aera some 70 000.

Assumed: one star in four has homes; at the others machines alone gather light, from the time when the light at home is not enough; one star in twenty has a world with life of its own, where only moons may be dug, so its star comes back sooner. Left out: matter brought from other systems, stars that are born and die, dust. Stars by mass after Kroupa (2001), giants as one kind.

## On the page

`tools/world/waves.py` writes `examples/site/alien/waves.json` and 108 kB of places for each people; `alien/wave.js` draws them over `galaxy.webp`. The button is «К другим звёздам» on a planet that has a wave. The other galaxies stand at the rim of the map: their side is true, their distance is not. The slider goes on to a billion years, and two buttons show the galaxy in visible light and in the infrared.

## Checks

`core_fit`: every ship has an engine its people has, no engine means no ship. `core_starfaring`: speeds below light, the rocket equation, a star under its own light, no sleepers between galaxies, nobody before those they come from. `site_waves`: the files agree with the model.
