# Is there water

`{"planet": "lhs-1140b", "water": true}` in the `exoplanet` method answers with four signs an
observer can go after (`src/ExoplanetWater.h`). **None of them sees a sea.** Each says what it can
exclude and what measurement would decide.

## Density

Radius against mass on the curves of Zeng et al. (2016, Table 2): iron, rock, 25, 50 and 100 % water.
An iron core under water removes volume in proportion to the solid part (our assumption).

* `massFor`: the masses at which the measured radius means an Earth-like rock, a rock without iron,
  a quarter or half water, with the radius error, and the star's wobble (m/s) for each. Below
  `rockWithoutIron` the planet needs water or a gas envelope; density alone cannot tell which.
* `wobbleErrorNeededMS`: the error that tells Earth-like rock from half water at 3 sigma.
* `hiddenOceans`: how many Earth oceans fit inside the errors of radius and mass.
* `verdict`: `rock-suffices`, `water-or-gas`, `gas-envelope`, `undecided` (2.5-97.5 % of the error
  samples), `mass-unknown`, `minimum-mass`, `radius-unknown`. `rock-suffices` does not mean dry:
  Earth's oceans are 0.023 % of its mass.

The climate reads the same curves (`src/ExoplanetInterior.h`). `waterPermille` here and
`waterMassAllowedPermille` there are one number: the water that would explain the radius over an
Earth-like core. The climate assumes it (`waterMassPermille`, `surface: water-world`) only where rock
without iron is too small as well. TRAPPIST-1 f is allowed 5.8 % (Agol et al. 2021: 4.5 %) but fits a
dry rock with less iron just as well (theirs: 21 %), so it starts with Earth's ocean like any other rock.

Check: LHS 1140 b comes to 15 % water over an Earth-like rock (Cadieux et al. 2024: 9-19 %).

## Day-side heat

For a locked planet that transits: the eclipse depth at 15 um (MIRI F1500W, taken as 600-740 cm-1)
of a dark bare rock (albedo 0.1), of this model's own air and of 1 and 10 bar of CO2. Winds: Koll
(2022); emission: the model's own column. A red star is fainter at 15 um than a black body: the
factor comes from the fluxes JWST measured for three stars. The error of one eclipse is scaled from
four measured planets by the star's flux and the eclipse's length; it leaves out a noise floor, so
large eclipse counts are lower limits.

Bare rock against the uniform reanalysis (doi 10.3847/1538-3881/ae5ba5), ppm:

| planet | measured | bare rock | 10 bar CO2 |
|---|---|---|---|
| TRAPPIST-1 b | 840 +- 58 | 839 | 319 |
| TRAPPIST-1 c | 397 +- 69 | 554 | 181 |
| LHS 1140 c | 273 +- 43 | 226 | 91 |
| TOI-1468 b | 311 +- 31 | 198 | 107 |
| GJ 3929 b | 160 +- 26 | 125 | 62 |
| LTT 3780 b | 312 +- 38 | 271 | 164 |
| LHS 1478 b | 138 +- 53 | 247 | 125 |

Four of seven agree within 2 sigma. TOI-1468 b is hotter than any bare rock; TRAPPIST-1 c and
LHS 1478 b are cooler than a dark one, which a bright rock or a thin air both explain. The stellar
factor uses three of these stars, so the depths are not fully independent of the data.

## Starspots

Cool spots hold water vapour and imprint it on a transit (Rackham et al. 2018). `clearAirPpm` is five
scale heights of the planet's own cloudless air; `falseWater...Ppm` the star's false signal from
their tables for M dwarfs with few giant or many small spots and the span of covers. Clouds and a dry
upper air only make the planet's signal smaller. `starCorrectionNeeded` is the share of the false
signal that may remain.
This is a size estimate; the next block has the computed spectrum.
`scaleHeightKm` here is taken at the equilibrium temperature; `spectrum.scaleHeightKm` at that of
the upper air the ray crosses, so it is up to 1.5 times smaller.

## The vapour itself

`vapour`: what water adds to the transit spectrum of this planet's own air ([spectrum.md](spectrum.md)):
the largest band in ppm, where it is, and the JWST PRISM transits for 3 sigma with `distancePc`
(`null`: over 1000), clear and with clouds at 0.1 of the ground pressure; CO2 beside it. The air is
the one with life where the model lets life change it, else the lifeless one. A cold trap keeps the vapour near the
ground, where the ray does not reach, so it is far below `clearAirPpm`: 0.2-2 ppm on the temperate
catalogue planets of red dwarfs. CO2 is easier (6-11 transits on TRAPPIST-1 e, f, g and LHS 1140 b),
and says there is an air, not that there is water. This block takes 2-4 s.

## TOI-715 b

Star and planet: Dransfield et al. (2024), 42.46 pc.

| sign | numbers | reading |
|---|---|---|
| mass | rock 5.1 (4.3-5.9) Earth masses, 3.3 m/s; needs water or gas below 3.8; half water 2.2, 1.4 m/s | needs an error of 0.6 m/s |
| density | 290 Earth oceans hide inside the radius error | never shows an ordinary sea |
| eclipse at 15 um | rock 73 ppm, 1 bar CO2 25, model's air 17; one eclipse +-144 | at least 81 eclipses, 4.3 years of every one |
| transit | clear air 12 ppm (hydrogen air 147); false water 12-163, up to 445 | the star must be corrected to ~2 % if it has many small spots |
| vapour | 1.0 ppm at 2.6 um for a rock, up to 5.1 at 2.2 Earth masses; CO2 13-28 ppm | vapour: about 1000 transits or more; CO2: 34-148 |

The authors' own estimate agrees: ~4.5 m/s for 7 Earth masses and ~1.3 m/s for 2.
