# 5 · Deep time

Goal: run evolution in every biome over many epochs, add a catastrophe, and read the tree of life.
Full program: [05_deep_time.cpp](../../examples/tutorials/05_deep_time.cpp).

```cpp
const auto natural  = tutorial::call("history", R"({"schema":1,"preset":"earth","epochs":1024})");
const auto eruption = tutorial::call("history", R"({"schema":1,"preset":"earth","epochs":1024,
    "events":[{"type":"eruption","epoch":500,"length":24,"strengthPermille":1000}]})");
```

```text
natural: 19753 lines ever, 127 alive, 19626 extinctions, 79 colonisations
  epoch  666 glaciation killed 710 lines, recovered at 708
eruption: 19400 lines ever, 122 alive, 19278 extinctions, 79 colonisations
  epoch  500 eruption   killed 267 lines, recovered at 534
  forest grazer   line   631 since epoch  133: fur quadruped, endotherm, endoskeleton, antlers
  forest predator line  1069 since epoch  153: fur quadruped, endotherm, endoskeleton
  forest flyer    line  1554 since epoch  173: feathers biped with one pair of wings, endotherm, endoskeleton
  forest crawler  line  8740 since epoch  524: chitin hexapod with two pairs of wings, ectotherm, exoskeleton, sprawling
  first line: swimmer in biome 13, outcompeted at epoch 139
```

- By default (`"events":"auto"`) the planet rolls its own droughts, eruptions and ice ages. `"none"` gives a calm
  history, and an array of up to 32 events puts the designer in charge of what happens and when.
- `biomes[].species` lists what holds each niche at the end and since which epoch.
- `tree` holds every line ever, with `parent`, `born`, `died` and `cause`. `timeline` and `records` let you
  replay history, for example in an in-game museum or a "how this world came to be" screen.
- The same request always gives the same history, so a world can be shared as a seed.

For every key, see [history.md](../history.md). To rewind and intervene in one world's evolution, see the `timeline` and
`interventions` keys of [world.md](../world.md).

Next: [looks and sound](06-look-and-sound.md).
