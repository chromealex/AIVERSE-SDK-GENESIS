# Planet showcase

`examples/showcase.py` puts one planet on one page: measured data, climate, signs of water, the same
planet without life, the odds of life, the spectrum for JWST, the creatures with their evidence labels
and frames of the living scene. Every claim carries one of three marks: *измерено* (measured), *модель*
(computed by GENESIS), *предположение* (assumed). The page is in Russian.

The first planet is TOI-715 b. Its request is [`examples/planets/toi-715b.json`](../examples/planets/toi-715b.json),
with values and errors from Dransfield et al. 2024 (MNRAS 527, 35) and the star's luminosity from the measured
flux and distance. It is not in the built-in catalogue, whose size the paper's tables depend on.

## Build the page

```sh
B=<build>                                  # genesis_exoplanet, genesis_export, genesis_wild
P=examples/planets/toi-715b.json

# 1. Creatures: two atlases, today and at 18 Gyr (examples/atlas.py; see atlas.md for its setup)
#    requests: {"exoplanet": <planet file>, "ensemble": 1024}, the second with "atAgeGyr": 18

# 2. Frames 1280x720 of genesis_wild: hero, now-1, now-2, later-1, later-2 (.jpg) in one folder
#    scene request: the planet file's values without their errors, for the later frames plus "atAgeGyr": 18
GENESIS_SCENE_EXOPLANET=<scene request> GENESIS_WILD_SCRIPT=planet GENESIS_SCENE_DISTANCE=16 \
GENESIS_WILD_WEATHER=clear AIVERSE_SCREENSHOT=hero.ppm AIVERSE_EXIT_AFTER_FRAMES=20 $B/genesis_wild

# 3. The page
python3 examples/showcase.py --planet $P --bin $B --atlas-now <atlas> --atlas-later <atlas 18 Gyr> \
  --frames <frames> --replies <cache> --revision $(git rev-parse --short HEAD) --out page
```

The scripts used for the other frames: `overview` (from above), `grazer` and `predator` (at 18 Gyr, with
`GENESIS_WILD_MINDS=never`). `--replies` keeps the model's replies; empty that folder after any model change.

`page/numbers.json` lists the numbers that went into the text. The sentences around them rest on
conditions such as "no animals today" or "carbon monoxide gives the lifeless twin away"; the script
checks these and stops if the model no longer says so. Then the text of `examples/showcase/index.html`
needs a new look, not only new numbers.

## Limits

- The text is written for TOI-715 b. Another planet needs its own text and its own list of checked conditions.
- Brackets hold catalogue errors only, not the error of the model.
- The climate assumes that the planet kept its water. With one Earth ocean at the start and the losses
  under the young star it is dry in every sample; the page says so next to the result.
- The place in the scene is the default one on a locked planet, 45° from the point under the star. Terrain,
  weather and the layout of plants are invented; sky, ground, sea, plants and animals follow the model.
