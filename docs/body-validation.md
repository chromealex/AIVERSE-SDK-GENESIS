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

## Results

`body_validation_0/1` in CTest assert this table in both numeric modes with identical
output (`body_validation_parity`). A *known miss* must stay a miss until the model and
this page change together.

| group | check | model | reference | band | result | source |
|---|---|---|---|---|---|---|
| size | grazer mass, cold-blooded / warm-blooded | 5.234 | 16 | 8..32 | known miss | Burness, Diamond & Flannery 2001 |
| size | predator mass, cold-blooded / warm-blooded | 5.979 | 5 | 2.5..10 | pass | Burness, Diamond & Flannery 2001 |
| size | warm-blooded grazer / predator mass | 2.222 | 14 | 7..28 | known miss | Burness, Diamond & Flannery 2001 |
| size | grazer mass, tundra / temperate forest | 0.5148 | 1.5 | 1..5 | known miss | Rodriguez et al. 2008, sign |
| size | mass against land area, exponent | 0.5006 | 0.52 | 0.45..0.55 | calibration | Burness, Diamond & Flannery 2001 |
| size | insect length, 35 % / 21 % O2 | 1.818 | 1.5 | 1..2 | pass | Clapham & Karr 2012, sign |
| size | insect length, 12 % / 21 % O2 | 0.4545 | 0.8 | 0.5..1 | known miss | Harrison et al. 2010, sign |
| size | grazer mass, 2 g / 1 g | 0.353 | 0.9 | 0..1 | pass | Minois 2006, sign |
| speed | grazer top speed / record curve | 0.3215 | 1 | 0.5..2 | known miss | Hirt et al. 2017 |
| speed | predator top speed / record curve | 0.3177 | 1 | 0.5..2 | known miss | Hirt et al. 2017 |
| speed | flyer top speed / record curve | 0.8409 | 1 | 0.5..2 | pass | Hirt et al. 2017 |
| speed | crawler top speed / record curve | 0.1624 | 1 | 0.5..2 | known miss | Hirt et al. 2017 |
| speed | swimmer top speed / record curve | 0.4127 | 1 | 0.5..2 | known miss | Hirt et al. 2017 |
| shape | leg length against mass, exponent | 0.3355 | 0.29 | 0.24..0.34 | pass | Christiansen 1999 |
| shape | leg width against mass, exponent | 0.3913 | 0.375 | 0.325..0.425 | pass | Christiansen 1999 |
| shape | wing length against mass, exponent | 0.4093 | 0.37 | 0.32..0.42 | pass | bird wingspans, 0.35-0.39 |
| shape | grazer trunk, litres per kg of body | 0.6968 | 0.7 | 0.5..0.9 | calibration | flesh has the density of water |
| shape | predator trunk, litres per kg of body | 0.6886 | 0.7 | 0.5..0.9 | calibration | flesh has the density of water |
| climate | grazer: climates of five with Earth's plan | 5 | 5 | 5..5 | pass | present-day faunas |
| climate | predator: climates of five with Earth's plan | 5 | 5 | 5..5 | pass | present-day faunas |
| climate | flyer: climates of five with Earth's plan | 5 | 5 | 5..5 | pass | present-day faunas |
| climate | crawler: climates of five with Earth's plan; not boreal forest (chitin hexapod burrowing on short digging legs, two pairs of wings, ectotherm, exoskeleton, sprawling, dormant in winter), tundra (chitin hexapod burrowing on short digging legs, two pairs of wings, ectotherm, exoskeleton, sprawling, dormant in winter) | 3 | 5 | 5..5 | known miss | present-day faunas |
| climate | swimmer: climates of five with Earth's plan | 5 | 5 | 5..5 | pass | present-day faunas |

**First run, frozen model: 6 of 20 checks agreed** ([table](#first-run)). **After the
repair: 11 of 20.** Only the first number measures how well the rules carried to data
the costs were not set from. The repairs were made with the misses in view, so the five new
passes show that the rules can hold Earth, not that they predicted it.

Cold-blooded animals were given 30 °C for the speed rows, because records are set by warm
muscles; the protocol had not said so. It helps the model and changes no verdict.

## What was repaired

| miss | repair | where it comes from | still evidence? |
|---|---|---|---|
| cold-blooded animals as light as warm-blooded | a cold-blooded walker grows until it eats what the warm-blooded one does: 5.2 times at 70 kg, 6.0 at 31.5 kg | field metabolic rates of Nagy 2005, not the islands | partly: the size of the step was not fitted to the island row |
| warm blood priced out of deserts; tundra animals too small | food on hand enters mass and the price of warm blood as its square root | the exponent the islands give for land area; food is production times area | no: chosen after seeing the desert miss |
| legs too thin on small bodies, too thick on giants | leg width as mass^3/8 | elastic similarity, McMahon 1973 | weakly: a theory known to describe these bones |
| bodies 2-3 times larger than their own mass (found by the strength check of the meshes, not by a row here) | walkers' trunks hold 70 % of the mass; a 70 kg grazer is 0.93 m long instead of 1.19 m | density of water | yes, on the finished meshes ([mechanics.md](mechanics.md)), which the repair did not measure: 71 kg for the 70 kg grazer (243 kg before), 31 kg for the 31.5 kg predator (109 kg before). The two trunk rows are calibrations |

Bodies this heavy failed the strength check at first: sprawling legs of a 339 kg grazer and
its neck were too weak. Cold-blooded walkers over 100 kg now stand upright, and large
grazers carry shorter necks and smaller heads. On seven hot planets one body of fourteen
still fails (the 114 kg predator of a dim warm one, neck), where the measured neck section
is less than half that of its neighbours in size.

## What still misses

- **Large cold-blooded grazers.** Equal food gives 5.2 times the mass, islands show about
  16, from three species.
- **Hunters.** A predator is always 45 % of the grazer. On islands the largest
  warm-blooded grazer outweighs the largest predator 14 times. The comparison is of
  largest species, so a typical pair may differ less.
- **Cold.** The tundra's grazer is half the forest's (a quarter before the repair). Mean
  mammal size in North America runs the other way. Winter fasting favours big bodies and
  is not in the mass.
- **Speed.** Walkers sprint at a third of the record speed for their mass, fish at two
  fifths, the beetle at a sixth. Birds agree. Speeds set the balance of the games, so the
  owner chose to keep them (Dec 21 2026).
- **Thin air for insects.** The sign is right. The number falls below the band because
  lengths and masses of such small bodies are rounded to whole millimetres and
  milligrams: the formula itself gives 0.57.
- **Insects of the boreal forest and the tundra** come out as winged burrowers. Real
  beetles do winter in the soil there, so this miss is partly the strict definition of
  Earth's plan.

## First run

The model of `d5dfc8a`, unchanged.

| group | check | model | reference | band | result | source |
|---|---|---|---|---|---|---|
| size | grazer mass, cold-blooded / warm-blooded | 1 | 16 | 8..32 | known miss | Burness, Diamond & Flannery 2001 |
| size | predator mass, cold-blooded / warm-blooded | 1 | 5 | 2.5..10 | known miss | Burness, Diamond & Flannery 2001 |
| size | warm-blooded grazer / predator mass | 2.222 | 14 | 7..28 | known miss | Burness, Diamond & Flannery 2001 |
| size | grazer mass, tundra / temperate forest | 0.2659 | 1.5 | 1..5 | known miss | Rodriguez et al. 2008, sign |
| size | mass against land area, exponent | 0.5006 | 0.52 | 0.45..0.55 | calibration | Burness, Diamond & Flannery 2001 |
| size | insect length, 35 % / 21 % O2 | 1.818 | 1.5 | 1..2 | pass | Clapham & Karr 2012, sign |
| size | insect length, 12 % / 21 % O2 | 0.4545 | 0.8 | 0.5..1 | known miss | Harrison et al. 2010, sign |
| size | grazer mass, 2 g / 1 g | 0.353 | 0.9 | 0..1 | pass | Minois 2006, sign |
| speed | grazer top speed / record curve | 0.3215 | 1 | 0.5..2 | known miss | Hirt et al. 2017 |
| speed | predator top speed / record curve | 0.318 | 1 | 0.5..2 | known miss | Hirt et al. 2017 |
| speed | flyer top speed / record curve | 0.8409 | 1 | 0.5..2 | pass | Hirt et al. 2017 |
| speed | crawler top speed / record curve | 0.1624 | 1 | 0.5..2 | known miss | Hirt et al. 2017 |
| speed | swimmer top speed / record curve | 0.4127 | 1 | 0.5..2 | known miss | Hirt et al. 2017 |
| shape | leg length against mass, exponent | 0.3337 | 0.29 | 0.24..0.34 | pass | Christiansen 1999 |
| shape | leg width against mass, exponent | 0.5029 | 0.375 | 0.325..0.425 | known miss | Christiansen 1999 |
| shape | wing length against mass, exponent | 0.4093 | 0.37 | 0.32..0.42 | pass | bird wingspans, 0.35-0.39 |
| climate | grazer: climates of five with Earth's plan; not desert (scales quadruped, ectotherm, endoskeleton, horns, sprawling) | 4 | 5 | 5..5 | known miss | present-day faunas |
| climate | predator: climates of five with Earth's plan; not desert (scales quadruped, ectotherm, endoskeleton, sprawling) | 4 | 5 | 5..5 | known miss | present-day faunas |
| climate | flyer: climates of five with Earth's plan; not desert (skin biped with one pair of wings, ectotherm, endoskeleton, sprawling) | 4 | 5 | 5..5 | known miss | present-day faunas |
| climate | crawler: climates of five with Earth's plan; not boreal forest (chitin hexapod burrowing on short digging legs, two pairs of wings, ectotherm, exoskeleton, sprawling, dormant in winter), tundra (chitin hexapod burrowing on short digging legs, two pairs of wings, ectotherm, exoskeleton, sprawling, dormant in winter) | 3 | 5 | 5..5 | known miss | present-day faunas |
| climate | swimmer: climates of five with Earth's plan | 5 | 5 | 5..5 | pass | present-day faunas |

## Limits

Reference numbers were read from the published tables and formulas, not refitted from raw
data. Three rows test only a sign. No row tests an animal on another planet: the page
shows how well the rules carry inside Earth's range, and says nothing beyond it.

## References

- Burness, Diamond & Flannery 2001, PNAS 98, 14518 (doi:10.1073/pnas.251548698).
- Christiansen 1999, scaling of mammalian long bones, as summarised in arXiv:physics/0303074.
- Clapham & Karr 2012, PNAS 109, 10927 (doi:10.1073/pnas.1204026109).
- Harrison, Kaiser & VandenBrooks 2010, Proc. R. Soc. B 277, 1937 (doi:10.1098/rspb.2010.0001).
- Hirt, Jetz, Rall & Brose 2017, Nature Ecology & Evolution 1, 1116 (doi:10.1038/s41559-017-0241-4).
- McMahon 1973, Size and shape in biology, Science 179, 1201.
- Minois 2006, hypergravity and ageing, a review (PMC2477671).
- Nagy 2005, J. Exp. Biol. 208, 1621.
- Rodríguez, Olalla-Tárraga & Hawkins 2008, Global Ecology and Biogeography 17, 274.
- Bird wingspans against mass: PMC3036594.
