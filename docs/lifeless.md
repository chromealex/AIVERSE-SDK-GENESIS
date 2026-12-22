# The lifeless twin: `"lifeless": true`

A gas is evidence for life only if the same planet without life could not hold
it. The `lifeless` key of the [`exoplanet`](exoplanet.md) method computes that
second planet: the same star, orbit, body and water had life never started, and
says which gases tell the two apart.

```json
{"planet":"earth","lifeless":true}
{"planet":"proxima-b","lifeless":{"profiles":true}}
{"planet":"earth","atAgeGyr":1.5,"lifeless":true}
```

Model `src/ExoplanetLifeless.h`, chemistry `src/ExoplanetPhotochem.h`, cross
sections and stellar ultraviolet `src/ExoplanetUltraviolet.h`, checks
`src/ExoplanetLifelessCheck.h`, test `exoplanet_lifeless_0/1` (+ parity). 2-4 s
per planet on 4 cores. The key is opt-in and changes no other number.

## What it does

| step | how | source |
|---|---|---|
| climate | `derive()` without photosynthesis and biogenic methane; rock weathering at 0.25 of its rate with roots, soils and microbes (0.5 and 0.1 give `surfaceLowC`, `surfaceHighC`), so more CO2 stays in the air | Berner & Kothavala 2001; Schwartzman & Volk 1989 |
| air | 1D photochemistry: 30 species of H, C, O and N, 64 layers from the ground to 1e-3 Pa, 94 reactions, 22 ways light breaks molecules, eddy and molecular diffusion, rain, escape of hydrogen at the diffusion limit; solved to a steady state | JPL 19-5; Toon et al. 1989 |
| volcanoes | H2 1e10, CO 1e8, CH4 1.1e9 molecules/cm2/s (0.3 Tmol a year) at Earth's outgassing, scaled with mass, area and age as in `derive()` | Catling & Kasting 2017; Guzmán-Marmolejo et al. 2013 |
| lightning | NO 1e8 molecules/cm2/s | Harman et al. 2018 |
| ground | a lifeless sea takes up O2 and CO at 1e-8 cm/s, O2 up to 1.4e-4 where iron and sulfur meet it | Kharecha et al. 2005; Harman et al. 2015 |
| cold trap | vapour frozen out at 0.90 of the skin temperature: 4 ppm above it on Earth, a prediction everywhere else | set on Earth |
| hot ground | above 600 K gas and rock equilibrate: hematite and magnetite fix O2, O2 fixes CO | Frost 1991; Fegley et al. 1997 |
| the living planet | the same chemistry with the oxygen, methane and biological sources of `derive()`; the methane flux that keeps its CH4 is an output | |

Four lifeless runs span what nobody knows: `nominal`; `least` and `most` oxygen
(volcanoes ×3 and ×0.1, the sea's sink, lightning, and the star's far to near
ultraviolet, which varies about tenfold between red dwarfs of one temperature);
`methane`, the most that rocks could give (10 Tmol a year where water alters
them, 1 without water; Krissansen-Totton et al. 2018, Wogan et al. 2020). `low`
and `high` of a gas are the ends of these runs, not a confidence interval.

## Four ways to oxygen without life

`oxygenWithoutLife` says for each whether it is open on this planet and why.

| id | route | how it is computed |
|---|---|---|
| `water-loss` | the young star strips the ocean's hydrogen (Luger & Barnes 2015) | water lost before the habitable zone reached the planet (`youngWaterLossOceans`) leaves 237 bar of O2 per ocean on Earth, less what the wind drags along (`youngOxygenKept`) and what volcanic gases take up over the age: `oxygenLeftBar`, `oxygenAfterSinksBar`. A magma ocean could take all of it, so this is an upper end |
| `cold-trap` | little nitrogen lets vapour rise, hydrogen leaves (Wordsworth & Pierrehumbert 2014) | the vapour above the cold trap goes into the photochemistry |
| `dry` | without water CO and O do not recombine (Gao et al. 2015) | vapour 1 ppm (0.1 to 30) where the water is gone |
| `ultraviolet` | strong far ultraviolet splits CO2 (Harman et al. 2015; Ranjan et al. 2023) | the photochemistry itself |

## What counts as evidence

* A gas `separates` when the living planet has more than three times the most of
  any lifeless run.
* `pairs.oxygenMethane`: O2 above 0.1 % beside methane whose replacement takes
  more than rocks can give (`methaneNeededTmolYr` against `methaneFromRocksMaxTmolYr`).
* `pairs.methaneWithoutMonoxide`: methane beside CO2 with at least three times
  less CO per CH4 than any lifeless run that reaches as much methane, and a flux
  above what rocks give (Krissansen-Totton et al. 2018). This is the anoxic
  (Archean) sign.
* `pairs.littleMonoxide`: less CO than any lifeless run, a hint and not evidence:
  it does not enter `distinguishable`.

This is evidence only as far as the list of lifeless sources is complete. It
never proves life, and it says nothing about how likely life is.

## Results

| planet | living | lifeless (nominal, low..high) | verdict |
|---|---|---|---|
| Earth | O2 21 %, O3 221 DU, CH4 1.8 ppm kept by 23 Tmol a year | O2 < 2e-14, CH4 1.2 ppm (0..60) | O2, O3, N2O and the O2-CH4 pair separate; 1.8 ppm of CH4 alone does not. The twin is 5.5 K warmer (3 to 9) |
| Earth at 1.5 Gyr | O2 6e-18, CH4 420 ppm, CO 15 ppm | CH4 5 ppm (up to 760 with 240 ppm of CO) | no oxygen sign; CH4 with little CO separates |
| Earth with 1/5 of its nitrogen | O2 21 % | O2 below 0.5 % | O2 is still evidence |
| Earth with 1/20 of its nitrogen | O2 21 % | O2 4 % (0..28 %) | O2 alone is no longer evidence; with methane it is |
| Proxima b | O2 0.06 %, CO 0.15 % | O2 3 % (2e-5..99 %), CO 48 % | not told apart; much CO would speak against life |
| TRAPPIST-1 e (dry in the catalogue run) | no life | O2 9e-5 (up to 5 % from dry CO2, more from lost water), CO 97 % | an O2 line alone would not mean life |

## Checks

Measured air:

| | model | measured |
|---|---|---|
| Earth, today's sources: O3 | 289 DU | about 300 |
| CH4 / CO / N2O | 4.1 ppm / 204 ppb / 355 ppb | 1.9 ppm / about 100 ppb / 335 ppb |
| Mars, prescribed column: O2 / CO / H2 | 1230 / 890 / 7 ppm | 1610 / 750-1000 / 15 ppm |
| Mars, from the climate model: O2 / CO / H2 | 940 / 2500 / 10 ppm | the same |
| Venus at the ground: CO / O2 | 4 ppm / 6e-23 | 20 ppm at 12 km (Venera 12) / below 0.3 ppm |
| Archean O2 | 6e-18 | below 2e-6 (sulfur isotopes) |

Published lifeless columns and Photochem 0.8.4 (Wogan et al. 2025), run on the
same temperature, vapour, starlight and ground with its own reactions, cross
sections and solver, from its own start. Photochem is GPL-3.0: it is only an
outside check, none of its code or data is here.

| column | gas | this model | Photochem | published |
|---|---|---|---|---|
| modern Earth | O3 | 290 DU | 367 DU | |
| | CH4 / CO / N2O | 4.1 ppm / 205 ppb / 355 ppb | 2.8 ppm / 214 ppb / 381 ppb | |
| 0.9 bar CO2, Sun | CO | 5.8 ppm | 62 ppm | 8.6-13 ppm (Ranjan et al. 2020) |
| | H2 / CH4 | 320 / 0.34 ppm | 780 / 0.75 ppm | |
| 0.9 bar CO2, TRAPPIST-1, after 6e11 s | CO / O2 | 3.1 % / 0.62 % | 3.5 % / 0.22 % | |
| the same, steady | CO / O2 | 51 % / 0.53 % | not reached | 7-10 % / 0.001-0.02 % (Ranjan et al. 2023) |

Photochem did not reach a steady state on the TRAPPIST-1 column in 15 minutes,
so both models are compared at the same moment. Its Mars run did not settle
either and had no oxygen escape: Mars is checked against measurements only.

```sh
genesis_exoplanet --photochem-case co2-sun > co2-sun.json   # co2-trappist-1, earth, mars; [seconds]
LIMIT=900 python3 tools/validation/photochem_reference.py co2-sun.json
python3 tools/validation/photo_tables.py <atmos>/PHOTOCHEM/DATA > src/ExoplanetUltraviolet.h
```

The spectra of these airs and how many transits tell them apart: [spectrum.md](spectrum.md).

## Limits

* CO of CO2 airs is known to a factor of about ten: the models disagree by that
  much. The steady CO and O2 around TRAPPIST-1 are 5 and 25 times or more above Ranjan et al. 2023:
  read them as upper ends.
* No sulfur, chlorine or organic haze. Volcanic sulfur counts only as hydrogen;
  Venus above its clouds is not solved.
* One column for the whole planet, half day and half night; on a locked planet
  the day side would be more extreme.
* CO and O2 that pile up do not feed back on the climate or the pressure.
* The stellar ultraviolet comes from eight measured stars by temperature, not
  from the planet's own star unless it is one of them.
* Water loss is not subtracted from the ocean unless `youngWaterLoss` is set, so
  a planet can show both an ocean and oxygen left by a lost one.
* Nitrogen is kept as in the living planet, and the twin keeps the same volcanoes.
