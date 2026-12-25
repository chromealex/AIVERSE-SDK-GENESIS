# To other stars and other galaxies

A people that can leave its star spreads over the galaxy, colony by colony. Nothing goes faster than light. Everything here is worked out from a few numbers of the people; the prices are assumed and right to a factor of some, so the order of things is worth more than the dates.

## One crossing

`src/Starflight.h`, `cross(folk, might, road)`. Tried with each other:

- **What is carried:** bodies, cells, or a record they are grown from. A body can live at any pace; below a hundredth only one whose kind knows a winter sleep.
- **What pushes:** burning light nuclei, light sent after it, the bare light of the star, or the star itself, pushed by its own light with all its planets.
- **What stops it:** its own tank, or a ring of current that drags in the gas of the galaxy ahead.
- **How fast, how many.**

There is no list of ships. "Asleep", "a ship of generations" or "frozen cells" is the name of what the numbers gave. The one that ends soonest is taken, years of saving up counted in.

What rules things out: sleeping flesh does not mend itself, and its own potassium with the rays that pass the shield gives 0.3 mSv a year, so after ten thousand years no sleeper wakes; frozen cells last some hundred thousand; dust ahead digs away the shield as the square of the speed; a beam spreads; fuel grows as the rocket equation says; a star that moves itself needs billions of years.

Assumed: a shield of 4.5 t/m2, 45 t of walls and gardens a head awake and 0.4 t asleep, helium at 0.045 of the speed of light, 20 kW of thrust for each kilogram of the ship, closed worlds that lose a hundred-thousandth a year, brakes of 40 % of the mass.

The engines are a list of ours until `src/Thrust.h` gives those a people finds out of the phenomena it knows.

## The wave

`src/Diaspora.h`, `spread(settings)`. The galaxy is told by 12 000 places; dozens of colonies lie between two of them. A colony grows until going on is soonest for it, so the wave is held by births, not by the speed of ships. Births and the urge drift from colony to colony; some three or four in a hundred have enough and stay, and the wave goes round them. The disc turns meanwhile. A people sends a ship to another galaxy when no star within 500 pc is empty.

Lives, births, urge and power come from the general model of a people (`src/Choice.h`, docs/choice.md); `tools/world/waves.py` holds the numbers taken from it.

| People | To the next star | Then the colony grows | Half of the galaxy | All of it | Sagittarius dwarf | Andromeda |
|---|---|---|---|---|---|---|
| Vihor | 29 ly, 767 years, asleep | 2280 years | 2.5 My | 4.9 My | 0.44 My | 8.6 My |
| Aera | 30 ly, 842 years, asleep | 2339 years | 2.7 My | 5.2 My | 0.45 My | 8.6 My |
| Lethe | 32 ly, 821 years, asleep | 2333 years | 2.6 My | 5.0 My | 0.45 My | 8.6 My |

Years count from the first ship. Without the drift of births the wave of Vihor takes about twice as long: those who breed fastest lead it.

Left out: others who live there already, wars, news between colonies, the way of the galaxies through space, how a single colony builds and what its people come to look like.

## On the page

`tools/world/waves.py` writes `examples/site/alien/waves.json` and 108 kB of places for each people; `alien/wave.js` draws them over `galaxy.webp`. The button is «К другим звёздам» on a planet that has a wave. The other galaxies stand at the rim of the map: their side is true, their distance is not.

## Checks

`core_starfaring`: speeds below light, the rocket equation, a star under its own light, no sleepers between galaxies, nobody before those they come from. `site_waves`: the files agree with the model.
