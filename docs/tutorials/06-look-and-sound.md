# 6 · Looks and sound

Goal: give animals coats that match where they live, and voices that follow their bodies and the
planet's air. Full program: [06_look_and_sound.cpp](../../examples/tutorials/06_look_and_sound.cpp).

```cpp
const auto coat  = tutorial::call("coat",  R"({"schema":1,"niche":"grazer","biome":"tundra","month":7})");
const auto voice = tutorial::call("voice", R"({"schema":1,"preset":"earth"})");
```

```text
grazer in broadleaf-forest        camouflage fur, mottle pattern, base #3f2615
grazer in desert                  camouflage fur, plain pattern, base #56391e
grazer in tundra            snow  camouflage fur, plain pattern, base #cac7c2
newborn: juvenile, spots pattern
  grazer   larynx       in air      109.7 Hz
  predator larynx       in air      150.9 Hz
  flyer    syrinx       in air     2029.6 Hz
  crawler  stridulation in air     6628.8 Hz
  swimmer  swimbladder  in water    261.2 Hz
wrote genesis-earth-audio.json with 21 sounds
superEarth predator: hiss, 4180.6 Hz
```

- `coat` picks a strategy (camouflage, warning, display) from predators and backdrop. The `palette` is sampled from the
  biome's ground and plants in that month, so a tundra grazer turns white under snow. `markings` and the
  `phenotype` change with `sex`, `agePermille` and `breeding`. The reply's `vector` is the body with the coat
  applied, ready for the C++ mesher, which paints it into the GLB ([coat.md](../coat.md)).
- `voice` gives one kit per niche: the sound organ, its fundamental and formants (from body size and the
  medium's speed of sound), and `step` and `flap` rates. `audio` is in the engine's `audio.json` format,
  so you can drop it into a project as is. You can also render WAV files with the `genesis_voice` tool ([voice.md](../voice.md)).
- On a heavier, hotter planet the predator is a small cold-blooded animal that hisses. Nothing here is keyed on the preset's name.

Next: [hidden life](07-hidden-life.md).
