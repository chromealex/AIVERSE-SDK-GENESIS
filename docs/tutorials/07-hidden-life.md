# 7 · Hidden life

Goal: read the life a player discovers later: partnerships and parasites, the sea by depth, and
swarms of small animals. Full program: [07_hidden_life.cpp](../../examples/tutorials/07_hidden_life.cpp).

```cpp
const auto ties   = tutorial::call("symbiosis",  R"({"schema":1,"preset":"earth"})");
const auto depths = tutorial::call("depths",     R"({"schema":1,"preset":"earth"})");
const auto micro  = tutorial::call("microfauna", R"({"schema":1,"preset":"earth"})");
```

```text
forest plants depend on pollinators: 572 permille
  arbuscular-mycorrhiza  plants:canopy + soil fungi: fungi bring nitrogen and phosphorus for sugar
  nitrogen-fixation      plants:ground + root bacteria: bacteria in root nodules fix N2 from the air
  foregut-fermentation   grazer + gut microbes: microbes ferment the cellulose the grazer cannot digest
  cleaning               grazer + flyer: flyers eat the ticks of grazers
  wood-digestion         crawler + gut microbes: gut protists and bacteria break down wood
  12 parasites
open-ocean column, floor at 4000 m:
  sunlit        0-  100 m  glow   60  eyes 1000  scales finned swimmer, ectotherm, endoskeleton
  twilight    100- 1002 m  glow  625  eyes 1975  scales finned swimmer, ectotherm, endoskeleton
  dark       1002- 4000 m  glow  850  eyes  700  skin soft swimmer with 10 arms, ectotherm, hydrostatic body
  floor      4000- 4000 m  glow  400  eyes  350  skin soft swimmer with 10 arms, ectotherm, hydrostatic body
  forest ants         5 mm,  135 per 100 m2, day
  forest midges       2 mm,  281 per 100 m2, dusk
  forest pollinators 13 mm,    9 per 100 m2, day
  forest butterflies 55 mm,    2 per 100 m2, day
  forest moths       22 mm,    4 per 100 m2, night
  forest fireflies   14 mm,   51 per 100 m2, dusk
```

- `symbiosis` lists the ties in each biome: `pollination` per plant layer (with flower colour and bloom months),
  `mutualisms` with a plain-language `why`, `parasites`, and how much disease costs a dense herd
  ([symbiosis.md](../symbiosis.md)).
- `depths` gives a column per marine biome, with zones from sunlit to floor. Each zone has its light, pressure, food,
  glow and eye size, and the swimmer that lives there ([depths.md](../depths.md)).
- `microfauna` gives swarms per biome. Each swarm has a size, a density, colours, glow and flash timing, height
  and the hours it is out. They are meant to be drawn as particles, not as animals ([microfauna.md](../microfauna.md)).

Next: [minds](08-minds.md).
