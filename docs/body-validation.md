# Validation of the body plans on Earth

`src/BodyPlan.h` and `src/Behavior.h` turn a planet into animals. Their costs were set
so that Earth's average numbers give a deer, a wolf, a crow, a beetle and a fish, so
those five animals prove nothing. This page checks the same frozen costs against Earth
data they were **not** set from: islands, climates, running, flying and swimming
records, bone and wing scaling.

## Protocol

Written and committed before the first run, against the model of commit `d5dfc8a`.

1. Costs, exponents and speeds are frozen at `d5dfc8a`. Nothing is changed to turn a
   row green; a disagreement is published as a known miss.
2. The rows, their references and their bands are those of the table below.
3. A row marked *calibration* reproduces a number the model was given and is not
   evidence.
4. The test is **not blind**. The model is a closed formula, and reading it had already
   shown that cold blood does not enter the mass, that mass follows food and so falls in
   the tundra, that sprints use a fixed Froude number, and that leg width follows
   length^1.5. The bands therefore come from the data, not from the expected result.
   The outcome of the climate rows (which plan is cheapest) was not known.
5. A later repair of the model must not reuse a row as evidence when that row's data set
   the repair: the row then becomes a calibration.

| group | row | reference | band | why this band |
|---|---|---|---|---|
| size | grazer mass, cold-blooded over warm-blooded, same land | 16 | 8..32 | Burness et al. 2001; factor 2 (three cold-blooded herbivores only) |
| size | predator mass, cold-blooded over warm-blooded, same land | 5 | 2.5..10 | same; factor 2 |
| size | warm-blooded grazer over predator, same land | 14 | 7..28 | same; factor 2. The data are the largest species of each land, the model a typical one |
| size | grazer mass, tundra over temperate forest | above 1 | 1..5 | Rodríguez et al. 2008: mean mammal size in the Nearctic grows towards the cold (r = -0.75) |
| size | mass against land area, exponent | 0.52, 0.47 | 0.45..0.55 | Burness et al. 2001; *calibration* |
| size | insect length at 35 % O2 over 21 % | above 1 | 1..2 | Clapham & Karr 2012: fossil wings follow pO2 before 140 Ma; the sign only |
| size | insect length at 12 % O2 over 21 % | below 1 | 0.5..1 | Harrison et al. 2010: 8 of 9 species shrink; the sign only |
| size | grazer mass at 2 g over 1 g | below 1 | 0..1 | rats in centrifuges stay lighter (Minois 2006); a lifetime, not evolution: the sign only |
| speed | top speed over the record curve at the same mass: grazer, predator, flyer, crawler, swimmer | 1 | 0.5..2 | Hirt et al. 2017, fitted to 474 species; factor 2 |
| shape | leg length against mass, exponent | 0.29 | 0.24..0.34 | Christiansen 1999, mammal long bones 0.28-0.30; +-0.05 |
| shape | leg width against mass, exponent | 0.375 | 0.325..0.425 | Christiansen 1999, bone diameters 0.36-0.39; +-0.05 |
| shape | wing length against mass, exponent | 0.37 | 0.32..0.42 | birds 0.35 (with phylogeny) to 0.39; +-0.05 |
| climate | climates of five where the cheapest plan is Earth's: grazer, predator, flyer, crawler, swimmer | 5 | 5..5 | rainforest, savanna, desert, boreal forest, tundra all hold such animals |

Climates (annual mean, rain, half the annual range, sunlight against the global mean):
temperate forest 10 °C, 1000 mm, 12 °C, 0.87; rainforest 26 °C, 2500 mm, 1 °C, 1.2;
savanna 25 °C, 900 mm, 4 °C, 1.2; desert 24 °C, 100 mm, 10 °C, 1.15; boreal forest
-2 °C, 500 mm, 18 °C, 0.7; tundra -10 °C, 250 mm, 17 °C, 0.6. The sea of the swimmers
takes the same temperatures, not below -1 °C.

Earth's plan, regardless of cover: grazer and predator are warm-blooded four-legged
walkers with a skeleton inside; the flyer is warm-blooded with one pair of wings; the
crawler has a skeleton outside and three pairs of legs, with or without wings; the
swimmer is a cold-blooded finned fish.
