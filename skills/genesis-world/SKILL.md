---
name: genesis-world
description: Turn a designer's brief for planet fauna and flora into a GENESIS world request (genesis_world), report what was and was not met, populate a map from a text description (genesis_populate), and bake the creatures to GLB.
---

# GENESIS world: creatures for one planet

The GENESIS SDK evolves a small community (trees, grazers, predators) for one
planet and returns a ready creature set. In AIVERSE Studio it is the trusted
Studio plugin `genesis` (see `docs/studio.md` in the GENESIS repository); its
operations appear among the `aiverse` MCP tools:

| Operation | Use |
| --- | --- |
| `genesis_world_options` | No parameters. Presets, styles, roles, scary levels, planet parameter ranges, request limits. Call it once when unsure of a value. |
| `genesis_world` | Run the world. Parameters are the world request below; `summary: true` drops each creature's large `recipe`. |
| `genesis_populate` | The same request plus `areaM`, `maxAgents`, `maxPlants`, `save`, `name`: who lives on a square map area, how many, in which groups and where. Writes `genesis/<name>.population.json` into the project. |
| `genesis_exoplanet` | A real planet from astronomy (`planet` catalogue id or star/orbit/mass/radius/age keys): air, climate, verdict, `why`, life. `{"catalogue":true}` lists measured planets; `hycean: true` poses a thin hydrogen layer over an ocean for an envelope planet (K2-18 b), the ocean and life still derived; `levers`/`timeline`/`uncertainty` are slow: add `background:true` and repeat the call until `status` is `ready`. Pass `{"exoplanet": <request>}` (or `{"planet": id}`) to `genesis_world` and `genesis_populate` for that planet's life. |
| `genesis_atlas` | The planet's atlas of life (tree of species, reasons per trait, forms with vectors) on a background worker: repeat until `ready`. |
| `genesis_describe` | `{text}`: a keyword draft request from a description (Russian or English) with `understood` phrases. A starting point only: refine with `genesis_world`. |
| `genesis_catalog` | `list` curated planets and the project's saved worlds; `save` `{name, note, request}` into `genesis/worlds/<name>.world.json`; `load`; `delete`. Use `lock` with `{name, request}` to freeze the recipes of a satisfied brief in a new project folder. Report the returned `saved` path and species ids. Run `world.py --locked <file> --species <id>` to bake one of them with its saved seed. |
| `genesis_share` | `{request}` → short world code `G1-…`; `{code}` → request. Give users the code when they want to share or bookmark a world. |
| `genesis_form_mesh` | `{vector}` from `bodyPlans[i].vector`: a draft 3D mesh of one body plan. Built in the background (2-9 s); the first call answers `pending`, call again (or pass `wait`) for `ready`. Preview only. |

The designer also has the **Planet** window (Window → Plugins → GENESIS → Planet):
sliders for the planet's numbers, the five animal plans and four plant layers
redrawn on every change with what changed, a draft 3D view of the selected
animal and a **Populate map** button that calls `genesis_populate`. When the
user wants to explore by hand, point them to it.

The window also has **Describe the world** (a keyword draft at once, or **Ask
the agent**, which starts you with a prompt that names a world `name`: follow it,
refine the draft and save with `genesis_catalog` under exactly that name, since
the window waits for that file), an **Evolution history** strip with rewind and
interventions (`timeline`, `atEpoch`, `interventions` keys: pin a species,
mutate it, move half of it to another niche; report `evolution.events`; each
made line has `outcome.fate` `leads`, `alive` or `extinct` and `costDelta`
against the rival it met, so a mutate at epoch 900 answers "does this species
survive with one trait changed?"), and
the **Planet catalog** with saved worlds and world codes.

If neither operation is listed, the plugin is not installed or failed to load:
tell the user to install GENESIS from Plugin Manager and restart Studio. Do not
imitate the result with other tools.

## When to use

- The user wants creatures, animals, monsters, fauna, flora or trees that fit a
  planet, an alien world or an evolved ecosystem.
- The user gives planet conditions (gravity, heat, ocean world, red star, thin
  air) and wants to know what lives there.

Do not use it for humanoids, characters or robots. Birds, fish and insects
exist only as body plans (`bodyPlans` in the reply), not as baked creatures
(see Limitations).

## From brief to request

Request (JSON object, at most 4096 bytes when serialised, planet keys alone at most 1024; send integers, never
strings for numbers):

```json
{"preset":"earth","generations":192,"seed":7,"style":"natural","budgetMs":20000,
 "creatures":[{"role":"predator","count":2,"legs":4,"scary":"low","minSizeMm":400,"maxSizeMm":1500}],
 "summary":true}
```

| Key | Values | Default |
| --- | --- | --- |
| `preset` | `earth`, `superEarth` (2 g), `ocean`, `redStar`, `locked` (tidally locked, dry), `alteredAir` (high CO2, low O2) | `earth` |
| planet keys | integers, override the preset: `gravityMilliG` 250..3000, `temperatureC` -10..40, `oxygenPermille` 120..300, `pressurePa` 65000..150000, `lightPermille` 400..1600, `oceanPermille` 0..1000, `rainMm` 0..6000, `redPermille`, `radiationPermille`, `magneticPermille`, `locked` 0/1, `dayHours` 4..240, `tiltTenths`, `orbitMilliAU`, gas `...Ppm` keys | preset values |
| `generations` | 0..512 | 192 |
| `seed` | 0..4294967295; varies unpinned planet parameters slightly, species proportions and bake seeds | fixed |
| `style` | `natural`, `cute`, `majestic`, `alien` | `natural` |
| `budgetMs` | 10..600000; estimated run time incl. baking: drops extra species first, then caps generations | no cap |
| `creatures` | up to 8 entries, at most 12 species in total | default community |
| `summary` | `true`: no `recipe` in the reply | `false` |

Each `creatures` entry: `role` (`producer` = tree, `grazer` = herbivore,
`predator` = carnivore), `count` 1..6 (distinct species), `legs` (whatever the planet grows: `bodyPlans` / `form.legPairs`),
`scary` (`low`, `medium`, `high`), `minSizeMm`, `maxSizeMm`.

Mapping rules:

1. Planet words → preset first, then keys. "Heavy world" → `superEarth` or
   `gravityMilliG` 1500..3000; "water world" → `ocean`; "dim red sun" →
   `redStar`; "one side always day" → `locked`; "strange air" → `alteredAir`;
   "hot" → `temperatureC` 30..40; "cold" → `temperatureC` -10..5. Leave out
   what the brief does not say.
2. Kind of creature → `role`: plants/trees → `producer`; herbivores, prey,
   "deer", "cattle", "grazing" → `grazer`; hunters, carnivores, "wolf",
   "monster that hunts" → `predator`.
3. "Two species", "a pair of kinds" → `count`. One entry per role and look.
4. Sizes → millimetres: "up to 1.5 m" → `maxSizeMm: 1500`; "at least knee
   high" → `minSizeMm: 500`; "small" → `maxSizeMm` about 600; "large" →
   `minSizeMm` about 1500.
5. Mood → `scary`: "not scary", "friendly", "harmless" → `low`; "wary",
   "dangerous-looking" → `medium`; "terrifying", "nightmare" → `high`. Tone →
   `style`: "cartoon", "cute", "for kids" → `cute`; "epic", "noble" →
   `majestic`; "weird", "otherworldly" → `alien`; otherwise `natural`.
6. Legs: the planet decides. Send `legs` only when the user insists; if the
   request comes back unmet, report the planet's count (`form.legPairs` x 2) and
   which planet keys would change it (more gravity grows 6-legged grazers).
7. Use `seed` only when the user wants a variation ("another version", "reroll")
   or reproducibility; same request and seed always give the same reply.
8. Studio calls are synchronous: add `budgetMs` (for example 20000) when the user
   needs a quick answer or asks for many species.

Example: «хищник, 4 ноги, не страшный, 2 вида, до 1,5 м» →

```json
{"preset":"earth","creatures":[{"role":"predator","count":2,"legs":4,"scary":"low","maxSizeMm":1500}],"summary":true}
```

Always send `summary: true` first. Request recipes (without `summary`) only for
baking, and do not paste them into the conversation.

## Read the reply and report

- `status`: `living` (animals alive), `plants-only` (animals died out; animals
  are returned as their last survivors), `barren` (no living producers). A
  creature with status `design-only` is a predator on a planet whose community
  has no predators: it can be baked but is not backed by the simulation. Say
  which one, in plain words.
- `design.requests[]`: per requested entry `count`, `made`, `satisfied` and
  `unmet[]` (reasons). If `satisfied` is false, say what was missed and why;
  never present an unmet request as done. Offer a concrete fix (relax size,
  lower `count`, change the planet, raise `budgetMs`).
- `design.warnings[]`: repeat every warning to the user.
- `design.budget.clipped`: true means fewer generations ran than asked; say so.
- `creatures[]`: report for each `name`, `role`, `bodyPlan`, `sizeMm` (in
  metres), `scaryPermille` (0 harmless .. 1000 terrifying), `status` and
  `adjusted[]` (what GENESIS changed from the request, for example a size
  clamped to what the body allows). Mention key `traits` only when asked.
- `planet` and `community` summarise the world; quote a few values only if
  they matter to the brief.

Keep the report short: one line per species, then unmet requests and warnings.

## Populate a world from a description

When the user describes a world and asks to fill it with life ("заселить мир",
"populate this map", "a cold swampy planet with big slow herbivores"):

1. Map the description to a world request with the rules above (planet words
   to preset and keys, creatures to `creatures`, mood and tone to `scary` and
   `style`). Keep what the description does not say at the preset's values.
2. Call `genesis_world` with `summary: true`. Report the status and the five
   body plans in one line each (`bodyPlans[].description`, legs, size), plus
   unmet requests and warnings as above. If the status is not `living`, say
   that animals die out on this planet and offer the planet keys that would
   keep them (milder temperature, more rain, less radiation), then stop unless
   the user wants a plants-only world.
3. Call `genesis_populate` with the same request plus `areaM` (the map's side
   in metres if known, else 500), and `name` (a short slug of the world, a-z,
   0-9, -). It returns `animals[]` and `plants[]` with `count` (estimate for the
   area), `spawn` (what to place), `groupSize` and `groups[{count, centerM
   [x, z], radiusM}]`; water is a band along +X starting at `area.shoreXM`.
4. Report: per niche and layer `spawn` of `~count`, the saved file
   `genesis/<name>.population.json`, and that densities are a designer
   heuristic (body mass and plant cover), not a simulation.
5. Place, only if asked and only with tools the project has: in a map project
   whose rules have entity types for these creatures (`rules_list`), one
   `entity_place {type, x, z, count, spread: radiusM}` per group. Otherwise
   offer to bake GLBs (below) and leave placement to the game, which reads the
   population file. Never invent entity types or assets.

Example: «холодная болотистая планета, крупные медлительные травоядные, хищники
не страшные, карта 1 км» →

```json
{"preset":"earth","temperatureC":2,"rainMm":2400,"oceanPermille":400,
 "creatures":[{"role":"grazer","minSizeMm":1500},{"role":"predator","scary":"low"}],
 "areaM":1000,"name":"cold-swamp"}
```

## Bake GLBs

Baking runs the existing Python generators and needs a shell, Python 3.10+
and NumPy. It is not a Studio operation. From the GENESIS repository with a
native build (`$BUILD_ROOT/native/specimens0`, see `docs/model.md`):

```sh
python3 examples/world.py "$BUILD_ROOT/native/specimens0" "$BUILD_ROOT/my-world" \
  --planet '<the same request without "summary">' --cache "$BUILD_ROOT/textures"
```

It applies each creature's `traits`, `look` and `bakeSeed`, stops baking when
`budgetMs` of wall-clock time is spent, and writes a new folder with one GLB per
species (`predator-0.glb`, ...) and `world.json` (request,
status, sizes, SHA-256 of each GLB, full reply). Add `--last-survivor` to also
bake animals that died out. Tree baking downloads six pinned textures on first
use unless `--cache` has them. Then import the GLBs into the project with the
usual asset tools. If you cannot run a shell, give the user this command with
their request filled in.

## Limitations

- Body plans (`bodyPlans`, `form`) come from a cost model of the planet
  (docs/bodyplan.md): they choose skeleton, legs, wings, warm blood and cover,
  but they are not yet baked. Baked recipes are still the tree and the
  deer-derived quadruped; the predator recipe is an artistic derivation of it.
- Plant plans (`plantPlans`, the producer's `form`) come from the same kind of
  cost model (docs/plantplan.md): growth form, height, crown, leaves and leaf
  colour per layer (canopy, shrub, ground, aquatic). The demo scene draws them;
  the GLB bake still grows the tree from `growth`.
- Look, colour and coat follow artistic rules of the generators; `style` and
  `scary` steer them, they do not come from the simulation.
- Planet parameters outside the listed ranges are rejected, not clamped.

## Catalog

This skill lives in the GENESIS repository (`skills/genesis-world/SKILL.md`).
It is meant for the engine catalog as `skills/world/genesis-world`; propose it
through the engine's capability-request process
(`skills/workflow/aiverse-capability-request/SKILL.md`) rather than editing the
engine checkout directly.
