# 4 · Climate and biomes

Goal: split a planet into places, each with its own plants, animals, food web and seasons. Full
program: [04_climate_and_biomes.cpp](../../examples/tutorials/04_climate_and_biomes.cpp).

```cpp
const auto earth  = tutorial::call("biomes", R"({"schema":1,"preset":"earth"})");
const auto locked = tutorial::call("biomes", R"({"schema":1,"preset":"locked"})");
```

```text
earth: seasons, 26 biomes, 41 links
  broadleaf-forest  north  39927 ppm of the surface, 1692 g/m2/yr plants, 4 animal niches
  broadleaf-forest  south  39927 ppm of the surface, 1747 g/m2/yr plants, 4 animal niches
  grassland         south  32674 ppm of the surface,  802 g/m2/yr plants, 4 animal niches
  forest grazer   diurnal     fur quadruped, endotherm, endoskeleton, antlers
  forest predator crepuscular fur quadruped, endotherm, endoskeleton
  forest flyer    diurnal     feathers biped with one pair of wings, endotherm, endoskeleton
  forest crawler  diurnal     chitin hexapod with two pairs of wings, ectotherm, exoskeleton, sprawling
  flyer migrate 3035 km from biome 9 to 5 (lean season)
locked: tidally locked, 12 biomes, 5 links
  ice                     176196 ppm of the surface,    0 g/m2/yr plants, 0 animal niches
  desert                   44198 ppm of the surface,  677 g/m2/yr plants, 4 animal niches
  grassland                30362 ppm of the surface, 2802 g/m2/yr plants, 4 animal niches
```

- `climate` describes the whole planet: seasons, day length, circulation cells, how much colder the poles are.
- `bands` gives 18 latitude bands with temperature, rain and ice. On a tidally locked planet they are measured as angles from the star.
- `biomes` lists the climate cells, largest first. Each has a `kind` (`broadleaf-forest`, `tundra`, `reef`, …), plant
  production `nppGm2`, per-month values, `plants`, `animals` and a `foodWeb` of energy flows.
- `links` ties biomes together: `migration` in the lean season and `hunts` across borders.

The biomes follow from the planet's physics, not from a name. A locked planet loses its seasons and turns
into an ice cap, a dry ring and a ring of rich grassland near the warm point.

Draw it: the [demo scene](../scene.md) paints biomes on the terrain, and its sun follows the biome through the day and the seasons.
For every key, see [biomes.md](../biomes.md).

Next: [deep time](05-deep-time.md).
