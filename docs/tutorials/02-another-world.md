# 2 · Another world

Goal: see that animals follow the planet's physics. Full program:
[02_another_world.cpp](../../examples/tutorials/02_another_world.cpp).

`bodyplan` is the light version of `world`: planet in, five body plans out, no simulation.

```cpp
for (int g = 500; g <= 3000; g += 500) {
    const auto reply = tutorial::call("bodyplan",
        "{\"schema\":1,\"gravityMilliG\":" + std::to_string(g) + "}");
    const auto& grazer = reply["plans"].arr.at(0);
    ...
}
```

```text
gravity  500 milli-g: grazer 1690 mm, 2 leg pairs, fur quadruped, ...
gravity 1000 milli-g: grazer 1194 mm, 2 leg pairs, fur quadruped, ...
gravity 2000 milli-g: grazer  843 mm, 3 leg pairs, fur hexapod, ...
gravity 3000 milli-g: grazer  687 mm, 3 leg pairs, fur hexapod, ...
hot world: scales quadruped, ectotherm, endoskeleton, horns, sprawling
irradiated world: shell quadruped, endotherm, endoskeleton, antlers
```

Each body plan is the cheapest way, in energy, to live in that niche under those conditions, then
evolved by mutation and selection ([bodyplan.md](../bodyplan.md), [evolution.md](../evolution.md)).
Heavy gravity makes legs expensive per kilogram, so bodies shrink and a third leg pair pays off;
heat makes warm blood a waste; radiation pays for armour. Nothing is keyed on a preset's name: every
parameter moves the result smoothly, which is what makes worlds between the presets believable.

Try it in a game: [Terraformer](../../examples/terraformer/README.md) is a puzzle built on exactly
this call.

Next: [a living population](03-living-population.md).
