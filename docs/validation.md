# Validation of the exoplanet model

How far the `exoplanet` method (`src/Exoplanet.h`, `src/ExoplanetColumn.h`) can be
trusted, checked against references it was **not** fitted to. Every check is an
ordinary SDK test (`exoplanet_validation_0/1` in CTest, `tests/ExoplanetValidation.cpp`,
rows in `src/ExoplanetValidation.h`) and runs in both numeric modes with identical
output (`exoplanet_validation_parity`). `genesis_exoplanet --validate` prints the table
below. This is the evidence base of paper A of the science plan (ROADMAP 2e).

## What the model may and may not have seen

| Input | Taken from | Tuned to a temperature? |
|---|---|---|
| H2O and CO2 absorption | HITRAN 2016 lines (Gordon et al. 2017) as correlated-k tables, `src/ExoplanetOpacity.h` | no |
| Water continuum | MT_CKD 3.2 self and foreign (Mlawer et al. 2012), now switched **on** | no |
| CO2–CO2 pairs | HITRAN collision-induced absorption (Karman et al. 2019) | no (the old coefficients had been set so that Venus came out ~730 K) |
| N2–N2, N2–H2, H2–H2 pairs | HITRAN CIA (Richard et al. 2012) in sub-bands ≤ 50 cm⁻¹ wide, `src/ExoplanetPairs.h`; the background gas is N2 | no |
| CO2–H2, CO2–CH4 pairs | Turbet, Boulet & Karman (2020), same tables | no |
| Heat capacity | N2-like 29.1 J/mol/K; CO2 1000 (T/460)^0.35 J/kg/K (Lebonnois et al. 2010, within 1 % of VIRA above 200 K), so a hot deep CO2 adiabat is not too steep | no |
| Venus's acid deck | the four droplet modes and their profiles of Haus et al. (2016), 75 % H2SO4 (Palmer & Williams 1975), Mie in the 19 bands, `src/ExoplanetCloud.h` (`tools/validation/venus_clouds.py`); half of the absorbed sunlight above 63 km (Haus et al. 2016) | no: cloud microphysics and the measured heating profile, not the surface temperature |
| CH4 | 4-term band absorption scaled to the AR6 forcing 0.54 W/m² for 0.72 → 1.87 ppm | calibrated to a forcing, so its row is not a check |
| Shortwave | RRTMG-SW 4.0 (AER; Iacono et al. 2008) run on the column's own profiles: 14 bands, Rayleigh, H2O, CO2, O2 and O3 absorption, a liquid cloud deck (60 g/m², 10 µm), tabulated in `src/ExoplanetShortwave.h` and weighted by the star's spectrum | no |
| Clouds | Earth's measured radiation budget: a cover that reflects 45.8 W/m² more than the clear sky under the Sun, −27.9 W/m² of the 268.1 W/m² clear-sky emission (CERES EBAF Ed4.0, Loeb et al. 2018), in proportion to wetness | no: radiative fluxes, not the surface temperature |
| Ground albedo | Earth's measured clear-sky albedo 0.157 (same source) under the shortwave tables: 0.147 | no |
| Cosmic shoreline | fitted on 20 bodies (13 JWST bare rocks, the JWST lava worlds 55 Cnc e and TOI-561 b, Mercury, Moon, Mars, Earth, Venus), checked by leave-one-out, below | yes, to surface pressures, not temperatures |
| Host-star X-ray | measured luminosities of 12 hosts and the Sun (below); EUV scaled from them (King et al. 2018) | no |
| Magma-ocean shelter | 400 parts dissolved per part in the air (Nguyen et al. 2026), solidus 1393 K (Hirschmann 2000) | no: taken from the literature, its sensitivity below |
| Habitable-zone edges | Kopparapu et al. (2014) as published, runaway edge for 0.1, 1 and 5 M⊕ (the ×1.1 for 3D clouds is gone) | taken as given; checked against the column below |
| Weathering thermostat | normalised so that Earth's 288 K needs 420 ppm | yes, by construction (one rate constant) |

Before this change the column was calibrated so that Earth sat at 288.15 K, which made
Earth a fit rather than a test; the water self continuum was switched off by hand because
the 8-band grid made the emission flat in temperature. Both are gone.

## Results

| group | check | model | reference | band | unit | result | source |
|---|---|---|---|---|---|---|---|
| column | OLR rms error, 85 airs | 4.069 | 0 | 0..5 | W/m2 | pass | PyRADS line by line (Koll & Cronin 2018), HITRAN 2016, MT_CKD 3.2 |
| column | largest relative OLR error | 3.835 | 0 | 0..5 | % | pass | same |
| column | N2/H2 pairs: largest relative OLR error, 5 dry airs | 1.784 | 0 | 0..5 | % | pass | line by line on the same profiles with HITRAN CIA (Richard et al. 2012): Titan, 3-10 bar N2, N2+H2, 5 bar H2 |
| column | clear-sky feedback dOLR/dT at 280-300 K | 1.938 | 1.996 | 1.696..2.296 | W/m2/K | pass | line by line on the same profiles; Koll & Cronin 2018 ~2.2 |
| column | CO2 280 -> 560 ppm at 290 K (instantaneous) | 3.607 | 3.853 | 3.468..4.238 | W/m2 | pass | line by line on the same profiles at 0.01 cm-1 |
| column | CH4 0.72 -> 1.87 ppm at 290 K | 0.5368 | 0.54 | 0.35..0.75 | W/m2 | pass | IPCC AR6 0.54 W/m2 (Forster et al. 2021); CH4 has no line tables and is scaled to this: a calibration, not a check |
| Earth | surface temperature, astronomy only | 292.2 | 288.1 | 283.1..293.1 | K | pass | observed 288 K; nothing in the model is tuned to it; +-5 K for a 1D global mean |
| Earth | Bond albedo | 0.2889 | 0.291 | 0.27..0.31 |  | pass | CERES EBAF Ed4.0 (Loeb et al. 2018) |
| Earth | warming of doubled CO2 at fixed clouds | 2.357 | 2.36 | 1.5..3 | K | pass | 1D fixed relative humidity, fixed clouds: Manabe & Wetherald 1967 2.36 K; AR6 ECS 3 K (2-5) adds cloud and ice feedbacks the model lacks |
| planets | Mars surface temperature (measured air and albedo) | 213.8 | 210 | 200..225 | K | pass | observed global mean ~210 K |
| planets | Venus surface temperature (measured air, albedo, 30 ppm H2O, acid deck) | 744.2 | 737 | 690..780 | K | pass | observed 737 K; deck of Haus et al. 2016 in 19 bands (Mie, Palmer & Williams 1975), sunlight absorbed in it as measured |
| planets | Venus greenhouse of the acid deck | 152.8 | 140 | 90..200 | K | pass | Bullock & Grinspoon 2001 model, clouds removed: -140 K (ISSI Sci. Rep. 11, 2013, Table 3.2) |
| planets | Titan surface temperature (measured air and albedo) | 95.62 | 93.7 | 88..100 | K | pass | observed 93.7 K (Huygens); N2-N2 and N2-H2 pairs (H2 0.1 %, Niemann et al. 2010) carry the greenhouse. Two missing terms partly cancel: N2-CH4 pairs (warming) and the haze anti-greenhouse (~9 K cooling, McKay et al. 1991) |
| planets | early Mars, 2 bar CO2 + 6 % H2 at 75 % sunlight | 269.8 | 273 | 263..283 | K | pass | Turbet et al. 2020 (Icarus 346, 113762) 1D: 6 % H2 brings 2 bar CO2 to 273 K; their CO2-H2 pairs; dry here, no clouds |
| THAI | Ben1 dry, N2 + 400 ppm CO2 | 207.5 | 216.5 | 203..230 | K | pass | THAI I GCMs 213-220 K (Turbet et al. 2022); at the cold edge: Koll's scaling moves little heat to the night of a thin dry air |
| THAI | Ben2 dry, 1 bar CO2 | 260.7 | 242 | 229..255 | K | known miss | THAI I GCMs 239-245 K; too warm although its albedo agrees: the longwave or the day-night transport of a thick CO2 air |
| THAI | Hab1 ocean, N2 + 400 ppm CO2 | 250.7 | 240.9 | 221.6..255.6 | K | pass | THAI II GCMs 231.6-245.6 K (Sergeev et al. 2022) |
| THAI | Hab2 ocean, 1 bar CO2 | 280.6 | 282.6 | 260.9..305.2 | K | pass | THAI II GCMs 270.9-295.2 K |
| THAI | Ben1 planetary albedo | 0.2813 | 0.285 | 0.24..0.33 |  | pass | THAI I GCMs 0.27-0.30 |
| THAI | Ben2 planetary albedo | 0.2305 | 0.2 | 0.15..0.25 |  | pass | THAI I GCMs 0.18-0.22: 1 bar of CO2 absorbs the star's near infrared |
| THAI | Hab1 planetary albedo | 0.18 | 0.25 | 0.19..0.31 |  | known miss | THAI II GCMs 0.22-0.28, parameterised clouds; the day-side deck here follows the cloud-permitting SAM, which gives this planet 0.18 (Yang et al. 2023) |
| THAI | Hab2 planetary albedo | 0.1462 | 0.18 | 0.12..0.24 |  | pass | THAI II GCMs 0.15-0.21 |
| zone | steam-atmosphere emission limit | 272.7 | 280 | 260..300 | W/m2 | pass | 1D models ~280 (Kopparapu et al. 2014), 282 (Goldblatt et al. 2013); the column overshoots to ~340 W/m2 near 350 K before it |
| zone | runaway edge from the column, 2600 K star | 0.8664 | 0.9129 | 0.8216..1.004 | S_earth | pass | Kopparapu et al. 2014, 1 M_earth, +-10 %; albedo of a 330 K column (the shortwave table's end) |
| zone | runaway edge from the column, 3400 K star | 0.9021 | 0.9295 | 0.8366..1.022 | S_earth | pass | Kopparapu et al. 2014, 1 M_earth, +-10 %; albedo of a 330 K column (the shortwave table's end) |
| zone | runaway edge from the column, 5780 K star | 1.035 | 1.107 | 0.9963..1.218 | S_earth | pass | Kopparapu et al. 2014, 1 M_earth, +-10 %; albedo of a 330 K column (the shortwave table's end) |
| zone | runaway edge from the column, 7200 K star | 1.112 | 1.296 | 1.167..1.426 | S_earth | known miss | Kopparapu et al. 2014: the hot star's light meets a steam air whose Rayleigh albedo the table (<= 330 K) lacks, so the edge comes out low |
| zone | maximum-greenhouse edge from the column (8 bar CO2), 3400 K star | 0.3553 | 0.244 | 0.2196..0.2684 | S_earth | known miss | Kopparapu et al. 2014; the column's 8 bar CO2 air at 273 K emits ~86 W/m2, ~20 more than theirs: weaker CO2 continuum and far wings than Kasting-type models, no CO2 condensation |
| zone | maximum-greenhouse edge from the column (8 bar CO2), 5780 K star | 0.4636 | 0.356 | 0.3204..0.3916 | S_earth | known miss | Kopparapu et al. 2014; the column's 8 bar CO2 air at 273 K emits ~86 W/m2, ~20 more than theirs: weaker CO2 continuum and far wings than Kasting-type models, no CO2 condensation |
| zone | Earth twin freezes over below, 3400 K star | 0.37 | 0.244 | 0.2196..0.2684 | S_earth | known miss | Kopparapu et al. 2014 maximum greenhouse; a frozen water planet keeps 1 % of its carbon in the air (~0.9 bar), far short of the 8 bar of the edge, and the edge is the warmest belt at 276 K |
| zone | Earth twin freezes over below, 5780 K star | 0.4833 | 0.356 | 0.3204..0.3916 | S_earth | known miss | Kopparapu et al. 2014 maximum greenhouse; a frozen water planet keeps 1 % of its carbon in the air (~0.9 bar), far short of the 8 bar of the edge, and the edge is the warmest belt at 276 K |
| locked | TRAPPIST-1e aqua planet albedo (calibration) | 0.1797 | 0.18 | 0.15..0.21 |  | pass | SAM 4 km, Yang et al. 2023 (CAM3 0.29, ExoCAM 0.22): fitted |
| locked | K2-72e aqua planet albedo (calibration) | 0.3697 | 0.37 | 0.34..0.4 |  | pass | SAM 4 km, Yang et al. 2023 (CAM3 0.47, ExoCAM 0.39): fitted |
| locked | albedo rise 1000 -> 1400 W/m2, 3300 K star | 0.06242 | 0.08 | 0.04..0.12 |  | pass | SAM flux sweep, Yang et al. 2023: ~0.08 per 400 W/m2 (a small-domain run, Lefevre et al. 2021: ~0.03) |
| locked | inner edge, 3400 K star | 1.125 | 1.626 | 1.46..1.79 | S_earth | known miss | Yang et al. 2014a (CAM3) 1.626; the deck moves the edge from the 1D 0.93 but the absorbed-flux threshold stays the 1D one |
| JWST | TRAPPIST-1 b surface pressure | 0.0004549 | 0 | 0..0.1 | bar | pass | Greene et al. 2023; Ducrot et al. 2025; Gillon et al. 2025 |
| JWST | TRAPPIST-1 c surface pressure | 4.933e-05 | 0 | 0..0.1 | bar | pass | Zieba et al. 2023; Gillon et al. 2025 |
| JWST | LHS 3844 b surface pressure | 1.223e-07 | 0 | 0..0.1 | bar | pass | Kreidberg et al. 2019 |
| JWST | GJ 1132 b surface pressure | 2.219e-05 | 0 | 0..0.1 | bar | pass | Xue et al. 2024 |
| JWST | GJ 486 b surface pressure | 0.0001247 | 0 | 0..0.1 | bar | pass | Weiner Mansfield et al. 2024 |
| JWST | LTT 1445 A b surface pressure | 0.001074 | 0 | 0..0.1 | bar | pass | Wachiraphan et al. 2025 |
| JWST | GJ 367 b surface pressure | 7.186e-11 | 0 | 0..0.1 | bar | pass | Zhang et al. 2024 |
| JWST | LHS 1140 c surface pressure | 0.004647 | 0 | 0..0.1 | bar | pass | Fortune et al. 2025 |
| JWST | GJ 1252 b surface pressure | 6.719e-09 | 0 | 0..0.1 | bar | pass | Crossfield et al. 2022 |
| JWST | GJ 3929 b surface pressure | 2.232e-06 | 0 | 0..0.1 | bar | pass | Xue et al. 2025 |
| JWST | LTT 3780 b surface pressure | 1.497e-06 | 0 | 0..0.1 | bar | pass | Allen et al. 2025 |
| JWST | TOI-1468 b surface pressure | 0.0003205 | 0 | 0..0.1 | bar | pass | Meier Valdes et al. 2025 |
| JWST | TOI-1685 b surface pressure | 7.606e-06 | 0 | 0..0.1 | bar | pass | Luque et al. 2025 |
| shoreline | Mercury surface pressure | 1.442e-06 | 0 | 0..0.01 | bar | pass | NASA fact sheet |
| shoreline | Moon surface pressure | 2.827e-07 | 0 | 0..0.01 | bar | pass | NASA fact sheet |
| shoreline | Mars surface pressure | 0.01481 | 0 | 0.001..0.1 | bar | pass | 610 Pa (NASA fact sheet) |
| shoreline | Earth surface pressure | 1.013 | 0 | 0.3..3 | bar | pass | NASA fact sheet; 1 atm by construction (the kept share is normalised to Earth) |
| shoreline | Venus surface pressure | 48 | 0 | 10..1000 | bar | pass | 9.2 MPa (NASA fact sheet) |
| JWST | 55 Cnc e surface pressure | 578.6 | 0 | 0.1..1e+07 | bar | pass | Hu et al. 2024 |
| JWST | TOI-561 b surface pressure | 0.3425 | 0 | 0.1..1e+07 | bar | pass | Teske et al. 2025 |

## Reading the table

**Radiative transfer.** Against line by line (PyRADS, Koll & Cronin 2018; HITRAN 2016 lines,
Lorentz shapes cut at 25 cm⁻¹, MT_CKD 3.2) computed on the column's own 40-layer profiles
for 85 airs (210–360 K, 0–1 % CO2, 0.3–3 bar, wet and dry), the column is within 4 W/m²
rms and 4 % at worst; the worst cases are hot (≥ 340 K) and CO2-rich. The clear-sky
feedback is 1.94 against 2.00 W/m²/K, doubling CO2 3.6 against 3.85 W/m² (6 % low: the
correlated-k assumption across the 15 µm band; splitting it into 8 narrow bands took it
from 3.36). The reference was run at 0.05 cm⁻¹; at 0.01 cm⁻¹ OLR rises 1.8 W/m² and the
doubling falls 0.1 W/m², which the doubling row uses.

**Earth from astronomy alone** comes out 3–4 K warm (292 K) with a Bond albedo of 0.291
(CERES 0.291). Most of it is the clear-sky emission: the column emits ~264 W/m² at 290 K
where line by line on the same profile gives ~268 and CERES measures 268 for the real,
uneven planet. The fixed-cloud sensitivity to doubled CO2, 2.36 K, sits with one-dimensional
fixed-humidity models (Manabe & Wetherald 1967: 2.36 K) and below the IPCC AR6 3 K, which
includes the cloud and ice feedbacks this model does not have; vapour absorbing more of the
sunlight as the air warms adds ~0.3 K of it over the longwave alone.

**Mars** with its measured 610 Pa of CO2 and albedo 0.25 is 214 K (observed ~210 K).
**Venus** with its measured 92 bar, albedo 0.76, 30 ppm of water vapour and its sulfuric-acid
deck is 744 K against 737 K (was 550 K without the deck and the vapour; see *Venus's acid
deck* below). The old model reached ~730 K only because its collision absorption had
been set to do so. **Titan** with its measured 1.47 bar, 0.1 % H2 (Niemann et al. 2010) and
Bond albedo 0.27 is 95.6 K against 93.7 K: its greenhouse is the far-infrared absorption of
N2–N2 and N2–H2 pairs (without the pairs it was 86 K; N2–N2 alone gives 92.9 K). Two terms
are still missing and pull opposite ways: N2–CH4 pairs (5.7 % methane at the surface; the
HITRAN file was not reachable from the build machines) would warm it, and the haze
anti-greenhouse (~9 K, McKay et al. 1991), which a fixed Bond albedo with all the absorbed
light at the ground cannot represent, would cool it. **Early Mars** under the faint young
Sun (75 % of today's light at Mars), 2 bar of CO2 with 6 % H2 over a 0.2 ground, is 270 K
(218 K without the hydrogen); Turbet et al. (2020), with the same CO2–H2 pairs, need 6 %
for 273 K. Theirs holds 80 % humidity without clouds, this row is dry: the water vapour
they carry is about the 3 K left.

**Pairs against line by line.** The pairs' sub-band means are checked against their own
line-by-line emission (HITRAN CIA at 0.5 cm⁻¹ on the same profiles, `cia_pairs.py`) for
Titan, 3 and 10 bar of N2, 2 bar of N2 with 20 % H2 and 5 bar of H2: within 0.5 % for the
warm airs and 1.8 % for Titan, whose 94 K emission sits in the far infrared where the
pairs are strongest. A first version that sorted each band into a 6-point k-distribution
was 7.7 % off for Titan: the band's Planck source changes within it as much as the
absorption does, so each sub-band now carries its own source. On Earth the pairs add
~0.1 K; the thin dry THAI case Ben1 cools 4 K (to 208 K) because N2–N2 makes its
stratosphere radiate more.

**THAI** (TRAPPIST-1e at 900 W/m², 1 bar, locked; Turbet et al. 2022, Sergeev et al. 2022):
the model's sphere average (`areaMeanK`, day side and night side from Koll 2022) falls
inside ±10 K of the four GCMs for both ocean cases and, at its cold edge, for the thin dry N2
case (208 K: Koll's scaling moves little heat to the night side of a thin dry air). The dry
cases have no clouds, so their Bond albedo checks the shortwave alone: 0.28 for N2 (GCMs
0.27–0.30) and 0.23 for 1 bar of CO2 (GCMs 0.18–0.22), whose near-infrared absorption the
tables now carry. Yet the CO2 case is 260 K against 239–245 K: with its albedo right, the
excess is in the longwave or the day-night transport of a thick CO2 air (known miss). The
ocean case Hab1 reflects 0.18 of the light against the GCMs' 0.22–0.28: its day-side deck
follows the cloud-permitting model, which gives the same planet 0.18 (below).

## Day-side clouds of locked planets

Convection under the star of a tidally locked water planet builds a thick cloud deck that
grows with the stellar flux and shields the day side (Yang, Cowan & Abbot 2013). Here a locked
planet carries a thick liquid deck (200 g/m² in the shortwave tables) over a share of its day
side that rises linearly with the flux, and its sea ice counts only from 15 K below the day
side's freezing (the ice lies on the dark side). The share is fitted on the cloud-permitting
simulations of Yang et al. (2023, SAM at 4 km), not on GCMs with parameterised clouds, which
reflect more: TRAPPIST-1e as an aqua planet (900 W/m², albedo 0.18; CAM3 0.29, ExoCAM 0.22) and
K2-72e (1510 W/m², 0.37; CAM3 0.47, ExoCAM 0.39) give a cover of 0.42 at 900 W/m² plus 0.58 per
kW/m² (`genesis_clouds`). Checks it was not fitted on: SAM's own flux sweep around a 3300 K
star rises ~0.08 per 400 W/m², the model 0.06; THAI Hab1 sits at SAM's 0.18, under the four
GCMs (0.22–0.28, known miss in the table, kept as the difference between the two kinds of
model).

A locked water planet runs away where, under its deck, it absorbs what a planet with Earth's
clouds absorbs at the 1D edge (reply `lockedRunawayFluxEarth`). Around a 3400 K star that
moves the edge from 0.93 to 1.13 S⊕ (1.21 before the ×1.1 went); with the cover fitted the same way on CAM3's albedos it is
higher, against 1.63 S⊕ that Yang et al. (2014a) found with CAM3 (known miss): the threshold
of absorbed flux is still the 1D one, while a GCM also moves heat to the night side and dries
the upper air. Proxima b, TOI-700 d and LHS 1140 b keep their verdicts; TOI-700 d's albedo
rises from 0.19 to 0.25.

## Habitable-zone edges

The model takes the edges of Kopparapu et al. (2014) as published: the runaway edge for 0.1, 1
and 5 Earth masses (linear in log mass between them) and the maximum greenhouse. The factor 1.1
that moved the runaway edge outwards for 3D clouds and dry subtropics (Leconte et al. 2013) is
gone: it was a hand-set number, and the column's own runaway lands near the 1D edge, not 10 %
beyond it. An Earth twin now runs away at 1.107 S⊕ (was 1.142), so the brightening Sun boils
Earth's oceans in ~1 Gyr rather than ~1.5 Gyr.

The rows of group `zone` ask where the model's own column would put the edges, set up as in the
1D models (1 bar N2, 330 ppm CO2, saturated water, ground albedo 0.32, no clouds):

| Edge, 1 M⊕ | 2600 K | 3400 K | 5780 K | 7200 K |
|---|---|---|---|---|
| Kopparapu 2014 runaway | 0.913 | 0.930 | 1.107 | 1.296 |
| column: steam limit / absorbed share | 0.866 | 0.902 | 1.035 | 1.112 (known miss) |
| Kopparapu 2014 maximum greenhouse | | 0.244 | 0.356 | |
| column: 273 K under 8 bar CO2 | | 0.356 (known miss) | 0.465 (known miss) | |
| model: Earth twin freezes over below | | 0.371 (known miss) | 0.484 (known miss) | |

**Runaway.** A saturated column far past the runaway emits 272.7 W/m², against ~280 W/m² of the
1D models (Kopparapu et al. 2014; Goldblatt et al. 2013 282). Divided by what a hot wet column
absorbs, that gives the runaway flux within 5–7 % of Kopparapu from 2600 to 5780 K, a little
inside it. At 7200 K it is 14 % low: the shortwave tables end at 330 K, so the steam air's
Rayleigh reflection, which grows with the blue light of a hot star, is missing. On its way to
the limit the column overshoots to ~340–360 W/m² near 350 K, where its relative humidity
profile still dries the upper air; that bump is why the column does not set the runaway itself.

**Maximum greenhouse.** With the CO2 the model allows at most (8 bar, Kopparapu's minimum lies
at ~8 bar too) a 273 K surface emits ~86 W/m², about 20 W/m² more than the 1D models need for
their edge, so the column's outer edge is 30–45 % further in: 0.46 S⊕ for the Sun (1.47 AU)
against 0.36 (1.68 AU). Candidates: the CO2 far wings and continuum (the column has HITRAN
lines and HITRAN CO2–CO2 pairs; the Kasting-type models used stronger sub-Lorentzian wings
and pair absorption, Wordsworth et al. 2010), and no CO2 condensation aloft. The model's
Earth twin freezes over still sooner (0.48 S⊕) because a frozen water planet keeps only 1 %
of its carbon in the air (~0.9 bar) and the edge is set by its warmest belt reaching 276 K. The
polynomial edge is used only for `zonePermille` and the note; the climate itself follows the
column, so the cold side of the zone is narrower in the model than in the literature.

**Locked planets.** Yang et al. (2014a, CAM3) put the edge around a 3400 K star at 1.63 S⊕;
Kopparapu et al. (2016, 2017), with ExoCAM and the star's own orbit, find it up to 20 % higher
above 3700 K and a moist (not runaway) inner edge. The model's 1.13 S⊕ (row `locked`) is
still the 1D threshold of absorbed light under a thicker deck: heat carried to the night side
and the dried upper air of a GCM are next.

## Shortwave under red stars

Sunlight reflected and absorbed is computed in RRTMG-SW's 14 bands (820–50 000 cm⁻¹,
k-distributions fitted to line by line; Iacono et al. 2008), run once on the column's own
temperature and vapour profiles for 8 surface temperatures (200–330 K), 3 wetnesses, 6 CO2
shares (0–97 %), 3 dry columns (0.3–3 Earth's) and with or without Earth's O2 and ozone. Each
band keeps the planetary albedo over a ground of albedo a as R0 + T a / (1 − Rs a), clear and
under a full liquid deck (and under the thick deck of a locked planet, below), averaged over the sunlit hemisphere. A star's light enters as the
Kurucz solar spectrum per band reshaped by the ratio of Planck at the star's temperature to
Planck at the Sun's, so the Sun keeps the solar spectrum exactly. Thinner airs fade linearly
to the bare ground; thicker ones add a Rayleigh layer on top, as does CO2's stronger
scattering. Ozone follows the model's own oxygen (one pass, Segura et al. 2003 for the column
against O2). The ground (0.147) and the cloud cover (0.49) are set by CERES on today's Earth;
what the clouds add is taken at 288 K, so there is no cloud feedback.

On Earth the air then absorbs 76 W/m² of the 340 (RRTMG on the same profile; observed ~79,
Wild et al. 2013), the ground 165 (161). An Earth twin at 288 K reflects 0.29 of the Sun's light,
0.26 of a 4500 K star's, 0.21 at 3300 K and 0.17 at 2566 K (TRAPPIST-1): vapour and cloud
drops absorb the near infrared, Rayleigh scattering weakens. Limits: M-dwarf spectra are
Planck curves here, not model spectra with molecular bands; RRTMG is not built for hot, wet,
CO2-rich airs (those take the next lower CO2 share: 231 of 20 160 band entries, all at 300 K and above);
pressure broadening uses Earth's gravity at the same column.



**JWST rocky planets** without a thick atmosphere (thermal emission close to a bare rock)
are the calibration sample of the cosmic shoreline, below, with the two lava worlds that do
show an atmosphere, 55 Cnc e (Hu et al. 2024) and TOI-561 b (Teske et al. 2025). With the
fitted shoreline all thirteen bare rocks keep less than 0.1 bar (LTT 1445 A b 1 mbar, the
closest LHS 1140 c 5 mbar) and both lava worlds keep air (580 and 0.34 bar), because their
magma ocean shelters it (below).

## Measured X-ray of the host stars

The model's XUV is a mass scaling: 10⁻³ of the starlight saturated for 0.1·M★^-q Gyr,
then t^−1.23. Where an X-ray telescope has measured the star, `logXrayErgS` holds its X-ray
luminosity (`xrayLimit` for an upper limit). The EUV, which no telescope sees for other
stars, follows from the X-ray surface flux by King et al. (2018, table 4, 0.1–2.4 keV):
F_EUV/F_X = 460·F_X^−0.425. Both together over the bolometric light, relative to the Sun
done the same way (L_X 10^27.35 erg/s, the middle of its cycle, Judge et al. 2003: 3.7 ppm),
give today's XUV (`xuvNowEarth`, observed) and `xuvTodayPerBolPpm`. The recipe gives
TRAPPIST-1 7.4·10⁻⁴ (Wheatley et al. 2017: 6–9·10⁻⁴).

| host (planet) | log L_X, erg/s | X-ray from | XUV / L_bol | XUV today vs Earth | scaled estimate |
|---|---|---|---|---|---|
| TRAPPIST-1 (b) | 26.80 | XMM, L_X/L_bol 2–4·10⁻⁴ (Wheatley et al. 2017) | 7.4·10⁻⁴ | 837 | 411 |
| LHS 3844 (b) | < 26.46 | Swift upper limit (Diamond-Lowe et al. 2021) | limit | 2140 | 6660 |
| GJ 1132 (b) | 26.00 | XMM (Morales-Calderón et al. 2024) | 3.7·10⁻⁵ | 188 | 2050 |
| GJ 486 (b) | 25.98 | XMM 25.80, Chandra 26.17 (Diamond-Lowe et al. 2024) | 1.9·10⁻⁵ | 202 | 1410 |
| LTT 1445 A (b) | 26.02 | Chandra 25.57 (2021) and 26.46 (2023) (Diamond-Lowe et al. 2024) | 2.2·10⁻⁵ | 37 | 404 |
| GJ 367 (b) | 26.70 | XMM (Poppenhaeger et al. 2024) | 2.8·10⁻⁵ | 4350 | 6460 |
| LHS 1140 (b, c) | 26.13 | XMM (Foster et al. 2022) | 5.1·10⁻⁵ | 6.2, 76 | 49, 601 |
| 55 Cnc (e) | 26.65 | XMM/Chandra (Sanz-Forcada et al. 2011; Foster et al. 2022: 10^25.6–27.2) | 2.1·10⁻⁶ | 1400 | 900 |
| Proxima Cen (b) | 26.93 | flares averaged in (Ribas et al. 2017) | 3.7·10⁻⁴ | 65 | 71 |
| Teegarden's Star (b) | 25.62 | Chandra + XMM quiescent (Fuhrmeister et al. 2024) | 7.9·10⁻⁵ | 23 | 102 |
| K2-18 (b) | 26.85 | XMM MOS1 (Rukdee et al. 2026) | 3.9·10⁻⁵ | 11 | 8.7 |

No X-ray measurement was found for GJ 1252, GJ 3929, LTT 3780, TOI-1468, TOI-1685, TOI-561,
TOI-700 or the Kepler hosts; they keep the scaling. Measured, most quiet M dwarfs emit 3–10
times less XUV today than the scaling says. Two caveats: one X-ray epoch varies up to ~8
times (LTT 1445 A, 55 Cnc), and M-dwarf EUV reconstructions disagree by up to ~10 times
(Diamond-Lowe et al. 2024 reconstruct 3.5·10⁻⁴ for LTT 1445 A from a DEM and call it an
upper estimate; the X-ray scaling here gives 2.2·10⁻⁵).

**Today's output does not date the past.** The lifetime dose that strips air is set by the
saturated youth. Anchoring the whole track on today's X-ray (`xrayHistory`: a star still
saturated keeps its measured level, a quieter one declines from saturation to today's value)
scores 16 of 20 held out instead of 19 (LTT 1445 A b, LHS 1140 c, Mars and TOI-561 b
wrong): fully convective M dwarfs stay active for Gyr and then spin down fast (Pass et al.
2022), so a quiet star today says little about how long it was saturated. The default keeps
the dose on the mass scaling and uses the measurement for today's flux (surface radiation).

## Lava worlds: air sheltered by the magma ocean

A planet whose ground, black and with the heat spread round it, is above the dry peridotite
solidus (1393 K, Hirschmann 2000) has a global magma ocean (`meltEquilibriumK`,
`magmaOcean`). The melt holds most of the volatiles and gives back what escapes, so escape
reaches only the share in the air: the shoreline index is multiplied by 1 + 400, the
dissolved-to-air ratio of Nguyen et al. (2026, the "cosmic sandbar"; their worked case,
0.01 bar of water on an Earth-mass planet). Of the sample only 55 Cnc e (1962 K) and
TOI-561 b (2312 K) qualify; the hottest bare rock, GJ 367 b, is at 1362 K, 2 % below the
solidus. Their air is then the carbon of an Earth-like inventory as CO2 (no water, no
weathering): 580 bar on 55 Cnc e, 0.34 bar on TOI-561 b. Sensitivity at the fitted line:
55 Cnc e keeps > 0.1 bar for any shelter above ~10 (17 bar at 30), TOI-561 b needs ~300
or more (0.02 bar at 200, 0.11 at 300, 12 bar at 1000). TOI-561 b is the tight one (its star has no X-ray
measurement and is 11 Gyr old); thick-atmosphere evolution models for it need inventories
and low escape efficiencies of the same kind (arXiv:2609.03144).

## Venus's acid deck

Without clouds, the measured CO2–CO2 absorption leaves the 8–12 µm window of 92 bar of CO2
open and Venus settles at 514 K (591 K with its 30 ppm of water, Bézard & de Bergh 2007).
Three things close the gap, none fitted to the surface temperature:

1. **Heat capacity.** CO2's cp rises from 37 J/mol/K at 300 K to 52 at 740 K
   (Lebonnois et al. 2010). With the old constant value the adiabat from 737 K reached
   1 bar at 270 K; now ~320 K (VIRA 350 K). This alone cools Venus (the air aloft is warmer
   and emits more), but without it the deck would sit in air that is too cold.
2. **The deck in the longwave.** The four lognormal droplet modes of Haus et al. (2016,
   after Pollack et al. 1993) with their vertical profiles, put on VIRA pressures (Seiff et
   al. 1985); 75 % H2SO4 with Palmer & Williams (1975) indices (held at 400 cm⁻¹ below it,
   where no table exists); Mie per wavenumber, averaged over each of the 19 bands; scattering
   folded into absorption (Chou et al. 1999). Visible optical depth 34.7 (Haus 35.0);
   longwave optical depth ~7–20 per band, most of it in mode 3.
3. **Where the deck is heated.** A non-scattering column puts the top of an opaque deck at
   the skin temperature (193 K), far below Venus's 230 K at 70 km, and Venus came out at
   850 K. Inside the deck the temperature is now at least the grey radiative equilibrium with
   the sunlight absorbed in the air (Robinson & Catling 2012, one shortwave channel, D = 3/2),
   with the deck's Rosseland-mean optical depth and the shortwave absorption put so that half
   of it is taken up above 63 km, 0.135 bar on VIRA, as Haus et al. (2016) find.

Removing the deck cools Venus by 153 K; in the Bullock & Grinspoon (2001) model it is 140 K
(ISSI Scientific Report 11, Table 3.2). The answer leans on point 3: putting the half-absorption
level at 1.2·10⁴ Pa gives 725 K, at 1.75·10⁴ Pa 771 K, and above ~64 km (1.1·10⁴ Pa) the
temperature floor alone emits more than the absorbed sunlight and the column has no balance.
That is the price of a temperature floor instead of a solved radiative equilibrium, and it is why
the deck is only on (`acidClouds: 1`, with `waterVapourPpm`) for an observed Venus-type air:
it is not yet derived for other planets, and thinner decks (0 < acidClouds < 1) are not
allowed. Missing still: SO2 (−3 K in Bullock & Grinspoon), the sub-Lorentzian far wings of
CO2 (the tables cut lines at 25 cm⁻¹, ~4 half-widths at 92 bar), H2SO4 indices below
400 cm⁻¹ and at Venus's 230–370 K, and the deck in the shortwave (Venus's albedo is measured).

To rebuild the tables: `pip install miepython`, take the 75 % column of Palmer & Williams
from the `aerosol_optprop` wheel on PyPI (`aerosol_optprop/data/refractive_index`, wavenumber
n k), `python3 tools/validation/venus_clouds.py <that file>` (~10 s) and paste the output
into `src/ExoplanetCloud.h`.

## Calibrating the cosmic shoreline

The kept share of an Earth-like inventory is keep(r)/keep(s) with keep(r)=r⁴/(1+r⁴) and

  r = s · (v_esc / 11.19 km/s)^n / (cumulative XUV / Earth's),

the XUV saturated for 0.1·M★^-q Gyr (Zahnle & Catling 2017 for the form). Each body's band
of surface pressure is what is known of it: < 0.1 bar for the JWST planets (Greene et al.
2023, Zieba et al. 2023, Kreidberg et al. 2019, Xue et al. 2024, Weiner Mansfield et al. 2024,
Wachiraphan et al. 2025, Zhang et al. 2024, Fortune et al. 2025, Crossfield et al. 2022,
Xue et al. 2025, Allen et al. 2025, Meier Valdes et al. 2025, Luque et al. 2025), < 0.01 bar
for Mercury and the Moon, 1–100 mbar for Mars, 0.3–3 bar for Earth and 10–1000 bar for
Venus, the last three derived from astronomy alone (`src/ExoplanetShoreline.h`). Earth is
the normalisation (its kept share is 1 by construction), so it does not constrain the fit.
Above the solidus the index is multiplied by 401 (magma-ocean shelter, above); 55 Cnc e and
TOI-561 b must keep at least 0.1 bar, the air their emission needs.
The fit searches s (0.1–1000, log), n (1–11) and q (1–5): fewest bodies outside their bands,
then fewest decades outside, then the largest smallest room inside a band. Every body's
pressure depends only on its kept share and on q (q also sets the water lost to escape,
which shapes the climate), so the climate is solved per body and q on 41 shares, on all
cores, and the grid interpolates (`genesis_shoreline`, ~4 min on 4 cores; before, the water
loss was held at the default q, which made the fit depend on its own starting point):

```sh
cmake --build "$BUILD_ROOT" --target genesis_shoreline
"$BUILD_ROOT/genesis_shoreline"            # options: --no-lava --no-saturation --xray-history --melt-shield N
```

Result: **s = 2.82, n = 3.25, q = 2.5**, all 20 bodies inside, 0.47 dex of room at the
tightest; the same score holds for s 1.78–5.62, n 2.5–4.5, q 2–5. Leave-one-out refits
without each body and predicts it ("old" is the Mars-set line s 4.2, n 4, q 2):

| body | known, bar | fitted without it | there, bar | old, bar | held out |
|---|---|---|---|---|---|
| TRAPPIST-1 b | 0..0.1 | 2.82, 3.25, 2.5 | 0.000454 | 0.00244 | right |
| TRAPPIST-1 c | 0..0.1 | 2.82, 3.25, 2.5 | 4.92e-05 | 0.000252 | right |
| LHS 3844 b | 0..0.1 | 2.82, 3.25, 2.5 | 1.22e-07 | 2.08e-06 | right |
| GJ 1132 b | 0..0.1 | 2.82, 3.25, 2.5 | 2.21e-05 | 0.000196 | right |
| GJ 486 b | 0..0.1 | 2.82, 3.25, 2.5 | 0.000124 | 7.39e-05 | right |
| LTT 1445 A b | 0..0.1 | 2.24, 3.25, 1.5 | 0.95 | 4.71 | WRONG |
| GJ 367 b | 0..0.1 | 2.82, 3.25, 2.5 | 1.53e-08 | 1.53e-08 | right |
| LHS 1140 c | 0..0.1 | 2.82, 3.25, 2.5 | 0.00464 | 0.0482 | right |
| GJ 1252 b | 0..0.1 | 2.82, 3.25, 2.5 | 1.08e-08 | 1.46e-07 | right |
| GJ 3929 b | 0..0.1 | 2.82, 3.25, 2.5 | 2.23e-06 | 9.23e-05 | right |
| LTT 3780 b | 0..0.1 | 2.82, 3.25, 2.5 | 1.49e-06 | 4.9e-05 | right |
| TOI-1468 b | 0..0.1 | 2.82, 3.25, 2.5 | 0.00032 | 0.0167 | right |
| TOI-1685 b | 0..0.1 | 2.82, 3.25, 2.5 | 7.59e-06 | 0.000222 | right |
| Mercury | 0..0.01 | 2.82, 3.25, 2.5 | 1.44e-06 | 3.11e-07 | right |
| Moon | 0..0.01 | 2.82, 3.25, 2.5 | 2.82e-07 | 1.06e-08 | right |
| Mars | 0.001..0.1 | 2.51, 3.75, 2.5 | 0.00199 | 0.00546 | right |
| Earth | 0.3..3 | 3.55, 3.5, 2.5 | 1.01 | 1.01 | right |
| Venus | 10..1e+03 | 2.82, 3.25, 2.5 | 48 | 63.1 | right |
| 55 Cnc e | 0.1..1e+07 | 2.82, 3.25, 2.5 | 570 | 570 | right |
| TOI-561 b | 0.1..1e+07 | 2.24, 2.75, 2.25 | 0.117 | 3.34 | right |

leave-one-out: 19 of 20 right

19 of 20 held-out bodies are right; the miss is LTT 1445 A b, which without itself in the
fit gets 0.95 bar (q drops to 1.5). The lava worlds now bound the line from above, as
Venus does, so Mars and Venus are right when held out (both were wrong before). Variants,
same data:

| variant | leave-one-out |
|---|---|
| this model (shelter 400, dose from the mass scaling) | 19 of 20 |
| lava worlds left out | 15 of 18 (LTT 1445 A b, Mars, Venus) |
| no magma shelter (main before this change) | 15 of 20 (both lava worlds, LTT 1445 A b, LHS 1140 c, Mars) |
| dose anchored on the measured X-ray (`--xray-history`) | 16 of 20 (LTT 1445 A b, LHS 1140 c, Mars, TOI-561 b) |

What it changes in the catalogue (pressure, bar, before → after): TRAPPIST-1 e 0.007 → 0.017,
f 0.34 → 1.3, g 0.05 → 0.37 (f now has plants, g freezes with life only under the ice); Teegarden's
Star b 0.017 → 0.087; TOI-700 d 0.25 → 0.32; Proxima b, Kepler-442 b, Kepler-186 f,
Kepler-452 b, LHS 1140 b and K2-18 b within 5 %. Today's XUV falls with the measured X-ray:
LHS 1140 b 25 → 6 times Earth's, Teegarden's Star b 102 → 23; TRAPPIST-1 doubles (it is
still saturated). Mars from astronomy alone is 1.5 kPa (real 0.61), inside its band.

## Spread from the catalogue errors

`genesis_exoplanet --uncertainty [samples]` runs every catalogue planet 256
times over its published one-sigma errors (the `uncertainty` option of the
method, [exoplanet.md](exoplanet.md)) and prints the median and 16th-84th
percentile of the key numbers and the share of samples per verdict:

| planet | flux S_earth | surface C | pressure Pa | O2 permille | climate | life |
|---|---|---|---|---|---|---|
| Earth | 1 (1-1) | 15 (15-15) | 1.01e+05 (1.01e+05-1.01e+05) | 210 (210-210) | temperate 100% | animals 100% |
| Mars | 0.433 (0.433-0.433) | -63 (-63--63) | 610 (610-610) | 1.6 (1.6-1.6) | airless 100% | subsurface 100% |
| Venus | 1.91 (1.91-1.91) | 464 (464-464) | 9.2e+06 (9.2e+06-9.2e+06) | 0 (0-0) | runaway 100% | none 100% |
| TRAPPIST-1 d | 1.1 (1.06-1.14) | 2 (-1-4) | 5.77 (2.5-23) | 0 (0-0) | airless 57%, runaway 43% | none 100% |
| TRAPPIST-1 e | 0.64 (0.615-0.661) | -30 (-33--26) | 725 (315-2.93e+03) | 0 (0-1.64e-05) | temperate 33%, airless 43%, frozen 23% | microbial 12%, plants 21%, subsurface 21%, none 46% |
| TRAPPIST-1 f | 0.37 (0.355-0.382) | -49 (-58--18) | 3.04e+04 (1.19e+04-1.35e+05) | 2.85e-09 (1.69e-13-3.84e-07) | temperate 97%, airless 3% | microbial 55%, plants 42%, subsurface 3% |
| TRAPPIST-1 g | 0.25 (0.24-0.258) | -74 (-76--70) | 4.96e+03 (2.19e+03-3.75e+04) | 4.53e-15 (0-6.92e-14) | frozen 27%, temperate 73% | subsurface 27%, microbial 73% |
| Proxima Centauri b | 0.642 (0.615-0.675) | -6 (-11--5) | 4.27e+04 (2.83e+04-5.58e+04) | 1.8e-06 (5.36e-07-7.47e-06) | temperate 100% | plants 100% |
| Kepler-442 b | 0.673 (0.314-1.02) | 3 (-56-15) | 3.58e+05 (2.09e+05-6.58e+05) | 0.00166 (0-136) | frozen 23%, temperate 74%, runaway 3% | subsurface 23%, plants 51%, animals 23%, none 3% |
| Kepler-186 f | 0.291 (0.156-0.403) | -59 (-93--5) | 3.62e+05 (2.59e+05-5.19e+05) | 0 (0-2.05e-06) | frozen 61%, temperate 39% | subsurface 61%, plants 39%, microbial 0% |
| Kepler-452 b | 1.1 (0.917-1.41) | 43 (26-333) | 9.18e+05 (4.61e+05-4.92e+07) | 0.104 (0-116) | temperate 56%, runaway 36%, giant-star 8% | plants 21%, none 44%, animals 34%, microbial 0% |
| TOI-700 d | 0.861 (0.766-0.964) | 4 (-1-11) | 3.57e+04 (1.24e+04-9.65e+04) | 0.0178 (0.00536-0.0443) | temperate 87%, dry 2%, runaway 12% | plants 87%, subsurface 2%, none 12% |
| LHS 1140 b | 0.443 (0.413-0.48) | 13 (12-14) | 5.09e+05 (4.57e+05-5.81e+05) | 1.48e-06 (6.02e-07-3.17e-06) | temperate 100% | plants 100% |
| Teegarden's Star b | 1.09 (0.835-1.35) | 7 (-3-23) | 1.86e+03 (34.4-1.54e+04) | 0 (0-7.06e-06) | temperate 25%, runaway 33%, airless 38%, dry 4%, frozen 1% | plants 23%, none 73%, subsurface 2%, microbial 1% |
| K2-18 b | 0.998 (0.912-1.07) | 55 (41-64) | 3.23e+05 (2.16e+05-4.29e+05) | 0 (0-0) | envelope 98%, temperate 2% | none 98%, plants 2% |

Median (16th-84th percentile) of 256 samples of the catalogue errors; shares of the samples.

What it shows: the measured errors alone decide the verdict for several
planets. TRAPPIST-1 e sits on the cosmic shoreline (its escape speed and XUV
dose put it airless in 43 % of samples and temperate in 33 %); Kepler-442 b
and Kepler-452 b span frozen to runaway because their orbit, radius and
star are known to 20-30 %; Teegarden's Star b is anything from airless to
runaway; Proxima b, LHS 1140 b and K2-18 b are robust. Surface temperature
ranges of a few kelvin (LHS 1140 b) to 100 K (Kepler-186 f, Kepler-452 b) are
what the paper should quote with each number. Not included: the model's own
error (see the misses above) and correlated errors between star and orbit
(archives publish none; independent sampling over-states the flux error where
the semi-major axis was derived from the star's mass).

## Reproducing the references

`tools/validation/` holds everything that made the generated headers, with PyRADS
(github.com/ddbkoll/PyRADS, with its HITRAN 2016 and MT_CKD 3.2 data; build MT_CKD with
gfortran), the HITRAN CO2–CO2 CIA file (CO2-CO2_2018.cia) and, for the other pairs,
N2-N2_2011.cia, N2-H2_2011.cia, H2-H2_2011.cia, CO2-H2_TURBET2020_cm5mol-2.cia and
CO2-CH4_TURBET2020_cm5mol-2.cia (HITRAN; mirrored in github.com/storyofthewolf/ExoRT
data/cia/raw, used because hitran.org is not reachable from the cloud machines):

```sh
# line-by-line reference on the column's profiles -> src/ExoplanetReference.h
cmake --build "$BUILD_ROOT" --target genesis_column
CASES='[[290,28,100000,1,9.81,200]]' python3 tools/validation/pyrads_reference.py "$PYRADS" "$BUILD_ROOT/genesis_column" ref.json 0.05
python3 tools/validation/write_reference.py src/ExoplanetReference.h ref*.json
# correlated-k and CIA tables -> src/ExoplanetOpacity.h
CK_EDGES='[10,350,500,560,600,630,660,700,740,780,820,900,980,1100,1250,1500,2000,2200,2500,4000]' \
  python3 tools/validation/ck_tables.py "$PYRADS" ck.json 0/4     # parts 0/4 .. 3/4 in separate directories
python3 tools/validation/cia_tables.py CO2-CO2_2018.cia cia.json
python3 tools/validation/write_header.py ck.json src/ExoplanetOpacity.h cia.json
# N2/H2/CO2-H2/CO2-CH4 pairs and their line-by-line check -> src/ExoplanetPairs.h
python3 tools/validation/cia_pairs.py "$CIA_DIR" src/ExoplanetPairs.h
# shortwave tables -> src/ExoplanetShortwave.h, from RRTMG-SW (github.com/AER-RC/RRTMG_SW,
# its modules/*.f90 and src/rrtmg_sw_*.f90 except the mcica ones, built with gfortran)
gfortran -O2 -ffree-line-length-none -I"$RRTMG_BUILD" tools/validation/sw_driver.f90 "$RRTMG_BUILD"/*.o -o sw_driver
python3 tools/validation/rrtmg_shortwave.py "$BUILD_ROOT/genesis_column" ./sw_driver grid.json
python3 tools/validation/sw_clean.py grid.json clean.json
SW_LWP=200 python3 tools/validation/rrtmg_shortwave.py "$BUILD_ROOT/genesis_column" ./sw_driver thick-grid.json
python3 tools/validation/sw_clean.py thick-grid.json thick.json
python3 tools/validation/write_shortwave.py clean.json thick.json src/ExoplanetShortwave.h
# day-side cloud cover of locked planets (prints the constants of Exoplanet.h lockedCover)
cmake --build "$BUILD_ROOT" --target genesis_clouds && "$BUILD_ROOT/genesis_clouds"
```

PyRADS as published needs three small compatibility shims on current NumPy/SciPy (the
scripts apply them). Its numba line routine freezes the first molecule's line list at
compile time, so CO2 computed after H2O silently uses water lines: the scripts use the
pure-Python routines.

## Still to do for the paper

The shoreline with the catalogue errors; X-ray for the hosts still without it (GJ 1252, GJ 3929, LTT 3780, TOI-1468, TOI-1685, TOI-561, TOI-700), several epochs per star and an EUV recipe checked on M dwarfs; volcanic resupply on solid planets (only magma oceans shelter air now); the runaway threshold of locked
planets (heat transport, upper-air drying: inner edge 1.13 vs 1.63 S⊕); M-dwarf model spectra instead of Planck curves; the longwave of thick CO2 airs (Ben2); a solved radiative equilibrium for Venus's deck, the deck derived on hot dry planets, SO2 and the far-wing CO2 continuum; N2–CH4 pairs and the
haze anti-greenhouse (Titan); the column's maximum greenhouse (CO2 wings, condensation) and
steam albedo above 330 K. Done: uncertainty bands from the catalogue errors (above).
