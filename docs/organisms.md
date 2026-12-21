# Limits of Earth's organisms: `organisms`

The `exoplanet` verdict asks whether a planet has liquid water. This block asks
whether a real group of Earth's organisms could live on in the conditions the
model derives (`src/ExoplanetOrganisms.h`). The question and the word *viable*
follow [Apai et al. 2025](https://doi.org/10.3847/PSJ/addda8) (PSJ 6, 165).

**It is not a chance of life.** "Viable" means that such organisms could go on
living there if someone brought them. Whether life ever arose is a separate
number that nobody knows.

```json
{"planet":"trappist-1f","organisms":true,"uncertainty":true}
```

`organisms.groups[]` gives for each group `atMeanTemperature`,
`anywhereOnSurface` (between the coldest and the warmest part), `underIce`, the
`limit` (every reason that rules it out), `acidityOpen` (part of the ocean's possible
pH is outside the limits), its `limits` and their `sources`. With `uncertainty`,
`uncertainty.organismsPermille` gives the share of the samples of the catalogue
errors inside each group's limits.

## The limits

Each end is the most extreme condition at which growth has been measured
(for the methanogens' cold end: methane production in permafrost).

| group | temperature, °C | water activity ≥ | pressure ≤, MPa | also | sources |
|---|---|---|---|---|---|
| `methanogens` | −16.5 … 122 | 0.80 (24–25 % salt, on methyl compounds; on H2 they stop near 12 %) | 75 | H2 or methyl compounds; not checked | Rivkina et al. 2007; Takai et al. 2008; Miller et al. 1988; Oren 1999 |
| `bacteria` | −15 … 100 | 0.748 | 140 | | Mykytczuk et al. 2013; Clarke 2014; Stevenson et al. 2015; Kusube et al. 2017 |
| `cyanobacteria` | 0 … 73 | 0.755 (salt saturation) | 140 | light ≥ 0.04 µmol/m²/s | Apai et al. 2025; Miller et al. 1998; Oren 1999; Hoppe et al. 2024 |
| `algae` | −2 … 56 | 0.739 | 140 | light ≥ 0.04 µmol/m²/s | Clarke 2014; Stevenson et al. 2015; Hoppe et al. 2024 |
| `animals` | −2 … 50 | 0.632 (a fungus: the lowest of any eukaryote) | 110 | O2 ≥ 106 Pa, CO2 ≤ 5.1 kPa | Clarke 2014; Mills et al. 2014; Schwieterman et al. 2019 |
| `any-cell` | −16.5 … 122 | 0.585 | 140 | the envelope of all groups; no organism reaches all its ends | Stevenson et al. 2017 and the above |

* All groups need at least 700 Pa of air. It was measured on one bacterium
  (*Serratia liquefaciens*, Schuerger et al. 2013) and is borrowed for the rest.
* Below 0 °C the liquid is brine between ice grains. Its water activity is the
  ratio of the vapour pressures of ice and supercooled water (Murphy & Koop
  2005): 0.86 at −15 °C, 0.82 at −20 °C.
* The highest-pressure and the hottest records are different organisms.
  Two extremes at once usually kill earlier (Harrison et al. 2013, Trends
  Microbiol. 21, 204), so these limits err on the side of "viable".
* pH of a planet's ocean is a range, see below; for the places on Earth it is the
  published value. Limits on pH, one organism at a time: methanogens 4.0–10.2 (Bräuer
  et al. 2006; Khomyakova et al. 2023), bacteria 0.29–12.5 (Hynek et al. 2018;
  Merino et al. 2019), cyanobacteria 4.0–11.4 (Brock 1973; Yi et al. 2024), algae
  0.2–12 (Toplin et al. 2008; Roesler et al. 2002), animals 2.7–10 (a rotifer,
  Weisse et al. 2013; nematodes, Shih et al. 2019), any cell −0.06–12.5 (Merino et al. 2019).
* Not modelled: membrane-destroying (chaotropic) salts, ultraviolet,
  nutrients, hydrogen supply, toxic gases other than CO2 for animals.

## Checked on Earth

Places where people looked for life. The limits must allow what was found and
forbid what was not. Venus's droplets are the one row nobody has sampled.

| place | group | life found | limits say | result | source |
|---|---|---|---|---|---|
| Octopus Spring mat, Yellowstone, 70 C | cyanobacteria | yes | viable | agrees | Miller et al. 1998: a living Synechococcus mat |
| the same outflow at 80 C | cyanobacteria | no | not viable | agrees | Miller et al. 1998: photosynthetic life ends at ~73 C |
| the same outflow at 80 C | bacteria | yes | viable | agrees | Clarke 2014: bacteria such as Aquifex grow above 90 C |
| Lake Bonney under its ice, Antarctica, -1 C | algae | yes | viable | agrees | Morgan-Kiss et al. 2006, Microbiol. Mol. Biol. Rev. 70, 222 |
| Challenger Deep sediment, 11 km | bacteria | yes | viable | agrees | Glud et al. 2013, Nature Geoscience 6, 284: high microbial turnover |
| Challenger Deep sediment, 11 km | cyanobacteria | no | not viable | agrees | no light |
| Karum Lake, Danakil | any-cell | yes | viable | agrees | Moors et al. 2023: ATP in cultures; Belilla et al. 2019: diverse archaea in the same salt lake |
| Asale karst hole, Danakil | any-cell | yes | viable | agrees | Moors et al. 2023: ATP in cultures |
| Gaet'ale Pond, Danakil | any-cell | no | not viable | agrees | Belilla et al. 2019, Nat. Ecol. Evol. 3, 1552: no cells, genes or cultures; water activity from Moors et al. 2023 |
| Black Lake, Danakil | any-cell | no | not viable | agrees | Belilla et al. 2019, Nat. Ecol. Evol. 3, 1552: no cells, genes or cultures; water activity from Moors et al. 2023 |
| central green pool, Dallol | any-cell | no | not viable | agrees | Belilla et al. 2019 and Moors et al. 2023 (Front. Microbiol. 14, 1134760): no active life; pH -0.5 to -0.4 |
| left green pool, Dallol | any-cell | no | not viable | agrees | Belilla et al. 2019 and Moors et al. 2023 (Front. Microbiol. 14, 1134760): no active life; pH -0.5 to -0.4 |
| right yellow pool, Dallol | any-cell | no | not viable | agrees | Belilla et al. 2019 and Moors et al. 2023 (Front. Microbiol. 14, 1134760): no active life; pH -0.5 to -0.4 |
| Venus's cloud droplets, 27 C | any-cell | no | not viable | agrees | Hallsworth et al. 2021: water activity 0.004, no known cell could live (nobody has looked) |
| Laguna Caliente, Poas volcano | any-cell | yes | viable | agrees | Hynek et al. 2018: Acidiphilium in the crater lake at pH 0.29 |
| Rio Tinto, Spain | algae | yes | viable | agrees | Aguilera 2013, Life 3, 363: algae make most of the biomass at a mean pH of 2.3, no cyanobacteria in the acid water, doi:10.3390/life3030363 |
| Rio Tinto, Spain | cyanobacteria | no | not viable | agrees | Aguilera 2013, Life 3, 363: algae make most of the biomass at a mean pH of 2.3, no cyanobacteria in the acid water, doi:10.3390/life3030363 |
| Lake Osorezan, Japan | animals | yes | viable | agrees | Osorezan dace live in the lake at pH 3.4-3.8, doi:10.1007/s00360-024-01552-6; the temperature is assumed |
| Fish Springs Lagoon, Lake Magadi, Kenya | animals | yes | viable | agrees | Wood et al. 2016, Scientific Reports 6, 26990: tilapia at pH 9.75, 33-36 C |

All 19 agree. The three Dallol pools (pH −0.5 to −0.4) were misses until the
limits learned pH. The pH ends were published before and are not fitted to those
pools, but the pools are the reason pH was added, so they are not a blind test.
The last five rows are acid and alkaline waters. No limit they are checked against
comes from the same source (Laguna Caliente also sets the lowest pH of `bacteria`, so
it is checked against `any-cell`). Two micro ponds of Moors et al. are left out, because
cultures from their area grew and the paper does not say from which pond. The check is not fully
independent: the hot-spring rows and the cyanobacteria's upper limit come from
the same field work.

## Acidity of a planet's ocean

`organisms.ocean` gives the pH of the surface ocean (`src/ExoplanetOcean.h`).
CO2 from the air makes water acid; rock on the sea floor gives it calcium until
calcite falls out, and that holds the pH. CO2 pressure, temperature and calcite
fix the pH together with one unknown: all the other ions of the sea.

* `pH` takes the other ions and the fivefold calcite supersaturation of Earth's
  ocean. It is an estimate, not a measurement: nobody knows another planet's salts.
* `lowPH`–`highPH` runs from a calcium-rich ocean (100 mmol/kg, just saturated)
  to one ten times supersaturated whose other ions cancel out. A soda ocean (more
  sodium than chloride) would lie above it.
* Where the sea is so deep that high-pressure ice covers its floor
  (`rockContact: false`), rock may not reach the water. There is no `pH`, and the range starts
  at plain water under that CO2.
* `unknown` says why there is no answer: no liquid water at the surface, no CO2,
  or a hydrogen air, whose ammonia is a base. Water under ice gets no pH either.

Checked on water of known pH:

| water | pH here | must lie in | published |
|---|---|---|---|
| pure water under air, 25 C | 5.61 | 5.56-5.66 | 5.61, https://www.aqion.de/sd/166 |
| water with calcite under air, 25 C | 8.22 | 8.17-8.27 | 8.22, https://www.aqion.de/sd/166 |
| Earth's sea surface today | 8.17 | 7.97-8.27 | 8.07 in 2000 on the total scale, which reads ~0.1 below the activity scale used here: Jiang et al. 2019; saturation and the other ions are Earth's own |
| Earth 2.5 billion years ago | 7.42 | 6.50-7.70 | 95 % range of Krissansen-Totton et al. 2018 |
| Earth 4.0 billion years ago | 6.82 | 6.30-7.20 | 95 % range of Krissansen-Totton et al. 2018 |

The early-Earth rows run through the whole model: its own CO2 and temperature at
that age, then this pH. The published values are a model too, not a measurement.

Planets of the catalogue with a surface ocean ("assumed kept": the model strips the air, the
row supposes that it stayed):

| planet | air | surface, C | CO2, Pa | sea floor | pH, Earth's other ions | pH range |
|---|---|---|---|---|---|---|
| Earth | derived | 15 | 43 | rock | 8.2 | 7.3-8.6 |
| TRAPPIST-1 d | assumed kept | 30 | 0.066 | rock | 9.5 | 8.7-10.2 |
| TRAPPIST-1 e | assumed kept | -3 | 1.7e+03 | rock | 7.4 | 6.6-7.6 |
| TRAPPIST-1 f | derived | -9 | 1.3e+05 | high-pressure ice | unknown | 3.8-6.4 |
| TRAPPIST-1 g | derived | -1 | 4.4e+05 | high-pressure ice | unknown | 3.5-6.0 |
| Proxima Centauri b | derived | -6 | 3.9e+04 | rock | 6.5 | 5.9-6.7 |
| Kepler-442 b | derived | 6 | 2.1e+04 | rock | 6.7 | 6.0-6.9 |
| Kepler-186 f | derived | -6 | 6.1e+05 | rock | 5.8 | 5.3-5.9 |
| Kepler-452 b | derived | 44 | 29 | rock | 8.2 | 7.3-8.7 |
| TOI-700 d | derived | 3 | 7.3e+02 | rock | 7.6 | 6.8-7.8 |
| LHS 1140 b | derived | 14 | 1.4e+05 | high-pressure ice | unknown | 3.8-6.3 |
| Teegarden's Star b | assumed kept | 25 | 6.5 | rock | 8.5 | 7.7-9.1 |

A group is ruled out ("too acid", "too alkaline") only when the whole range is
outside its limits; `acidityOpen` marks a group for which part of it is. For no
planet here does pH rule out a group. It stays open for cyanobacteria and methanogens under
the deep oceans (TRAPPIST-1 f and g, LHS 1140 b), where plain water under the CO2 has a pH of 3.5–3.8,
and for methanogens and animals on TRAPPIST-1 d, which may be too alkaline.

Not included: acids from volcanoes (SO2, HCl), and seas whose acidity differs
from place to place. CO2 on TRAPPIST-1 d and Teegarden's Star b is so low that
their pH is an extrapolation.

## Against Apai et al. 2025

They publish four suitabilities for planets like TRAPPIST-1 e and f. Running
their habitat model here reproduces all four within a point, but only with the
greenhouse of [their program](https://github.com/danielapai/QHF) (commit
`9932c48`): +150 ± 30 K on e and +90 ± 15 K on f. The article's text describes
something else, one leaky layer with α = 0.77 ± 0.05 on both planets, and that
leaves f at 226 K, too cold for either organism.

| planet | organism | published, % | their program, % | mean K | the article's text, % | mean K |
|---|---|---|---|---|---|---|
| trappist-1e | methanogens | 69 | 68.8 | 379 | 58.6 | 259 |
| trappist-1f | methanogens | 93 | 93.3 | 290 | 0.0 | 226 |
| trappist-1e | cyanobacteria | 13 | 12.8 | 379 | 7.6 | 259 |
| trappist-1f | cyanobacteria | 80 | 80.5 | 290 | 0.0 | 226 |

So the four numbers measure an assumed greenhouse. With this model's climate,
derived from the air instead of assumed, the same organisms give:

| planet | organism | air | greenhouse, K | mean K | their limits, % | our limits at the mean, % | anywhere on the surface, % |
|---|---|---|---|---|---|---|---|
| trappist-1e | methanogens | their pressures, N2 with 400 ppm CO2 | 38 | 272 | 100 | 100 | 100 |
| trappist-1e | methanogens | their pressures, all CO2 | 87 | 324 | 100 | 100 | 100 |
| trappist-1e | methanogens | air and ocean kept, CO2 from weathering | 38 | 274 | 100 | 100 | 100 |
| trappist-1e | methanogens | nothing assumed kept | 8 | 244 | 0 | 0 | 39 |
| trappist-1f | methanogens | their pressures, N2 with 400 ppm CO2 | 12 | 211 | 0 | 0 | 44 |
| trappist-1f | methanogens | their pressures, all CO2 | 47 | 253 | 46 | 55 | 100 |
| trappist-1f | methanogens | air and ocean kept, CO2 from weathering | 64 | 272 | 100 | 100 | 100 |
| trappist-1f | methanogens | nothing assumed kept | 53 | 262 | 83 | 84 | 100 |
| trappist-1e | cyanobacteria | their pressures, N2 with 400 ppm CO2 | 38 | 272 | 41 | 41 | 100 |
| trappist-1e | cyanobacteria | their pressures, all CO2 | 87 | 324 | 99 | 100 | 100 |
| trappist-1e | cyanobacteria | air and ocean kept, CO2 from weathering | 38 | 274 | 41 | 41 | 100 |
| trappist-1e | cyanobacteria | nothing assumed kept | 8 | 244 | 0 | 0 | 39 |
| trappist-1f | cyanobacteria | their pressures, N2 with 400 ppm CO2 | 12 | 211 | 0 | 0 | 6 |
| trappist-1f | cyanobacteria | their pressures, all CO2 | 47 | 253 | 15 | 14 | 100 |
| trappist-1f | cyanobacteria | air and ocean kept, CO2 from weathering | 64 | 272 | 83 | 83 | 100 |
| trappist-1f | cyanobacteria | nothing assumed kept | 53 | 262 | 4 | 3 | 100 |

"Their pressures" are 5 ± 2 atm on e and 1 ± 0.5 atm on f; 128 samples of the
pressure and the catalogue errors, so shares carry about ±4 points.

Why the numbers differ:

1. **e, methanogens (69 % there, 100 % here while the air is kept).** They lose
   a third of the cases to heat above 122 °C. 5 atm warm the planet by 38 K
   (N2) to 87 K (all CO2) in this column, not by 150 K, so nothing overheats.
2. **e, cyanobacteria (13 % there, 41–100 % here).** The same greenhouse: their e
   is too hot at 379 K on average, ours sits near 0 °C in N2 and near 50 °C in CO2.
3. **f, methanogens (93 % there, 0–55 % here at their pressures).** f gets a
   third of Earth's light. 1 atm gives 12–47 K of greenhouse, not 90 K, and the planet stays frozen
   on average. When volcanoes may build up CO2 (about 2 bar), the greenhouse
   grows to 64 K and the share returns to 100 %.
4. **f, cyanobacteria (80 % there, 0–15 % here at their pressures, 83 % with
   CO2 built up).** The last number is close to theirs for a different reason:
   less greenhouse, but no spread in it.
5. **Nothing assumed kept.** Both of their planets have air by construction. Here
   the star may strip it: e keeps an air in under half of the samples, and at
   the mean temperature neither organism is viable there.
6. **One temperature against a map.** They take the planet as isothermal. Both
   planets are probably locked, so the day side can be warm while the mean is
   frozen: hence "anywhere" is higher than "at the mean".

The organisms' own limits barely matter: with theirs or ours the shares move by
at most 9 points.

Where this comparison is weak: the column is checked at 1 bar on TRAPPIST-1 e
(THAI, [validation.md](validation.md)), where its dry CO2 case is about 25 K too
warm; 5 atm lie outside those checks. A bias of that sign makes the gap to their
150 K larger, not smaller. The spread here holds the measurement errors, not the
model's own error, so 0 % and 100 % are sharper than the truth.

## Reproduce

`genesis_exoplanet --organisms` prints the tables (about 20 s on 4 cores). CTest
`exoplanet_organisms_0/1` asserts them and `exoplanet_organisms_parity` compares
the two numeric modes byte for byte.
