# 1 · Your first planet

Goal: ask GENESIS what lives on Earth-like planet and print it. Full program:
[01_first_planet.cpp](../../examples/tutorials/01_first_planet.cpp).

## Check the plugin

```cpp
const auto api = tutorial::call("api", "{}");
std::printf("GENESIS SDK %s (%s)\n", api["sdk"].str().c_str(), api["license"].str().c_str());
```

`api` lists every method with its reply schema. A game checks it once at start-up
([api.md](../api.md#the-api-method)).

## One call for a whole world

```cpp
const auto world = tutorial::call("world",
    R"({"preset":"earth","seed":7,"schema":29,
        "creatures":[{"role":"producer"},{"role":"grazer"},{"role":"predator"}]})");
```

- `preset` sets every planet parameter; any key you add overrides it (`"gravityMilliG":1800`).
- `seed` varies the unset parameters slightly and names the species; the same request always gives
  the same reply.
- `creatures` is the designer brief: which roles you want, how many species, how scary, how big
  ([world.md](../world.md)).
- `schema` pins the reply layout this code reads. A later SDK that changes it fails with a clear
  message instead of feeding you different fields.

## Read the answer

```cpp
for (const auto& plan : world["bodyPlans"].arr) {
    if (!plan["viable"].boolean()) continue;
    std::printf("  %-9s %5lld mm  %s\n", plan["niche"].str().c_str(),
                (long long)plan["lengthMm"].i64(), plan["description"].str().c_str());
}
```

Output on Earth:

```text
  grazer     1165 mm  fur quadruped, endotherm, endoskeleton, antlers
  predator    893 mm  fur quadruped, endotherm, endoskeleton
  flyer       211 mm  feathers biped with one pair of wings, endotherm, endoskeleton
  crawler      11 mm  chitin hexapod with two pairs of wings, ectotherm, exoskeleton, sprawling
  swimmer     419 mm  scales finned swimmer, ectotherm, endoskeleton
  canopy    23951 mm  branched woody plant, broad leaves
  ...
  species Limo (grazer), 1295 mm
```

`bodyPlans` has one entry per animal niche: anatomy (`legPairs`, `wingPairs`, `cover`, `thermo`),
sizes in millimetres, linear RGB `color` and `accent`, and `vector`, the input of the body generator.
`plantPlans` does the same for four plant layers. `creatures` are the named species of your brief.

Next: [another world](02-another-world.md).
