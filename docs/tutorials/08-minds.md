# 8 · Minds

Goal: find out which species could become sapient, make one awaken, and read its culture. Full
program: [08_minds.cpp](../../examples/tutorials/08_minds.cpp).

```cpp
const auto natural = tutorial::call("sapience", R"({"schema":1,"preset":"earth"})");
const auto story   = tutorial::call("sapience", R"({"schema":1,"preset":"earth","minds":"always"})");
```

```text
natural: never awakened
  candidate predator hands forelimbs  potential 1000
  candidate grazer   hands forelimbs  potential  750
  candidate flyer    hands beak       potential  350
  candidate crawler  hands forelegs   potential    0
  candidate swimmer  hands none       potential    0
awakened at epoch 688: upright fur biped, endotherm, endoskeleton, hands: forelimbs, 1596 mm tall
  culture settler, fire yes, 9 tools: hammerstone; digging stick; flaked blade; spear; carrying sling; torch; fire-hardened point; fish trap; fired pot;
```

- `candidates` scores every niche on hands, grip, brain, oxygen, food and society. Swimmers without hands and crawlers
  score zero.
- With `"minds":"auto"` a mind awakens only by chance above `threshold`, so most planets stay without one.
  `"always"` is for story worlds, and `"never"` keeps a planet wild.
- `mind.culture` grows in stages, from tool user to settler. Each stage depends on the planet: fire needs land, oxygen
  and fuel, and villages need rich land. `tools` and materials come from what the biome offers ([sapience.md](../sapience.md)).

That's the last step. Next, see the [developer guide](../guide.md) and the [documentation map](../README.md).
