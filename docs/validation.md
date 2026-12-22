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
| CO2 in a CO2 air | a second CO2 table: lines broadened by CO2 itself (HITRAN γ_self) with sub-Lorentzian far wings to 500 cm⁻¹ (χ factor of Perrin & Hartmann 1989), mixed with the N2-broadened table in proportion to the CO2 share (`tools/validation/co2_wings.py`, which reproduces the N2 table bit for bit when asked); CO2 condenses aloft in an air that is half CO2 or more | no |
| Water continuum | MT_CKD 3.2 self and foreign (Mlawer et al. 2012), now switched **on** | no |
| CO2–CO2 pairs | HITRAN collision-induced absorption (Karman et al. 2019) | no (the old coefficients had been set so that Venus came out ~730 K) |
| N2–N2, N2–H2, H2–H2, N2–CH4 pairs | HITRAN CIA (Richard et al. 2012; N2–CH4 Borysow & Tang 1993) in sub-bands ≤ 50 cm⁻¹ wide, `src/ExoplanetPairs.h`; the background gas is N2; methane condenses where the air is cold, at the ground's relative humidity | no |
| Titan's haze | half of the absorbed sunlight taken up above 80 km (Tomasko et al. 2008), half of it re-emitted to space (input `hazeAbsorbedShare`, measured only) | no |
| CO2–H2, CO2–CH4 pairs | Turbet, Boulet & Karman (2020), same tables | no |
| Heat capacity | N2-like 29.1 J/mol/K; CO2 1000 (T/460)^0.35 J/kg/K (Lebonnois et al. 2010, within 1 % of VIRA above 200 K), so a hot deep CO2 adiabat is not too steep | no |
| Venus's acid deck | the four droplet modes and their profiles of Haus et al. (2016), 75 % H2SO4 (Palmer & Williams 1975), Mie in the 19 bands, `src/ExoplanetCloud.h` (`tools/validation/venus_clouds.py`); half of the absorbed sunlight above 63 km (Haus et al. 2016) | no: cloud microphysics and the measured heating profile, not the surface temperature |
| CH4 | 4-term band absorption scaled to the AR6 forcing 0.54 W/m² for 0.72 → 1.87 ppm | calibrated to a forcing, so its row is not a check |
| Shortwave | RRTMG-SW 4.0 (AER; Iacono et al. 2008) run on the column's own profiles: 14 bands, Rayleigh, H2O, CO2, O2 and O3 absorption, a liquid cloud deck (60 g/m², 10 µm), tabulated in `src/ExoplanetShortwave.h` and weighted by the star's spectrum; in airs with more CO2 than Earth's the change from that CO2 comes from ExoRT's HITRAN 2016 k-distributions (`tools/validation/co2_shortwave.py`) | no |
| Light of cool stars | BT-Settl model spectra (Allard et al. 2012) at 2600–4500 K in the 14 bands (`src/ExoplanetStar.h`, `tools/validation/star_bands.py`), faded to the Kurucz Sun at 5772 K | no |
| Clouds | Earth's measured radiation budget: a cover that reflects 45.8 W/m² more than the clear sky under the Sun, −27.9 W/m² of the 268.1 W/m² clear-sky emission (CERES EBAF Ed4.0, Loeb et al. 2018), in proportion to wetness | no: radiative fluxes, not the surface temperature |
| Ground albedo | Earth's measured clear-sky albedo 0.157 (same source) under the shortwave tables: 0.147 | no |
| Cosmic shoreline | fitted on 20 bodies (13 JWST bare rocks, the JWST lava worlds 55 Cnc e and TOI-561 b, Mercury, Moon, Mars, Earth, Venus), checked by leave-one-out, below | yes, to surface pressures, not temperatures |
| Host-star X-ray | measured luminosities of 12 hosts and the Sun (below); EUV scaled from them (King et al. 2018) | no |
| Magma-ocean shelter | 400 parts dissolved per part in the air (Nguyen et al. 2026), solidus 1393 K (Hirschmann 2000) | no: taken from the literature, its sensitivity below |
| Habitable-zone edges | Kopparapu et al. (2014) as published, runaway edge for 0.1, 1 and 5 M⊕ (the ×1.1 for 3D clouds is gone) | taken as given; checked against the column below |
| Frozen planets | weathering stops, volcanoes do not: Earth's ~6·10¹² mol CO2 a year (Marty & Tolstikhin 1998) fading as t^-1/2 builds up in the air of a planet with plate tectonics; Mars-size stagnant lids (Kite et al. 2009) keep 1 % of their carbon; the ramp between 0.3 and 0.6 M⊕ is an assumption | no |
| Locked night side | free-tropospheric relative humidity 30 % (Yang & Abbot 2014, from CAM3) for the night-side radiator of the runaway edge | no: taken from a GCM, not fitted to the edge |
| Weathering thermostat | normalised so that Earth's 288 K needs 420 ppm | yes, by construction (one rate constant) |

Before this change the column was calibrated so that Earth sat at 288.15 K, which made
Earth a fit rather than a test; the water self continuum was switched off by hand because
the 8-band grid made the emission flat in temperature. Both are gone.

## Results

| group | check | model | reference | band | unit | result | source |
|---|---|---|---|---|---|---|---|
| column | OLR rms error, 85 airs | 4.069 | 0 | 0..5 | W/m2 | pass | PyRADS line by line (Koll & Cronin 2018), HITRAN 2016, MT_CKD 3.2 |
| column | largest relative OLR error | 3.835 | 0 | 0..5 | % | pass | same |
| column | N2/H2/CH4 pairs: largest relative OLR error, 6 dry airs | 1.784 | 0 | 0..5 | % | pass | line by line on the same profiles with HITRAN CIA (Richard et al. 2012): Titan with and without its CH4, 3-10 bar N2, N2+H2, 5 bar H2 |
| column | clear-sky feedback dOLR/dT at 280-300 K | 1.938 | 1.996 | 1.696..2.296 | W/m2/K | pass | line by line on the same profiles; Koll & Cronin 2018 ~2.2 |
| column | CO2 280 -> 560 ppm at 290 K (instantaneous) | 3.607 | 3.853 | 3.468..4.238 | W/m2 | pass | line by line on the same profiles at 0.01 cm-1 |
| column | CH4 0.72 -> 1.87 ppm at 290 K | 0.5368 | 0.54 | 0.35..0.75 | W/m2 | pass | IPCC AR6 0.54 W/m2 (Forster et al. 2021); CH4 has no line tables and is scaled to this: a calibration, not a check |
| Earth | surface temperature, astronomy only | 292.2 | 288.1 | 283.1..293.1 | K | pass | observed 288 K; nothing in the model is tuned to it; +-5 K for a 1D global mean |
| Earth | Bond albedo | 0.2889 | 0.291 | 0.27..0.31 |  | pass | CERES EBAF Ed4.0 (Loeb et al. 2018) |
| Earth | warming of doubled CO2 at fixed clouds | 2.489 | 2.36 | 1.5..3 | K | pass | 1D fixed relative humidity, fixed clouds: Manabe & Wetherald 1967 2.36 K; AR6 ECS 3 K (2-5) adds cloud and ice feedbacks the model lacks |
| planets | Mars surface temperature (measured air and albedo) | 213.7 | 210 | 200..225 | K | pass | observed global mean ~210 K |
| planets | Venus surface temperature (measured air, albedo, 30 ppm H2O, acid deck) | 746.3 | 737 | 690..780 | K | pass | observed 737 K; deck of Haus et al. 2016 in 19 bands (Mie, Palmer & Williams 1975), sunlight absorbed in it as measured |
| planets | Venus greenhouse of the acid deck | 133.5 | 140 | 90..200 | K | pass | Bullock & Grinspoon 2001 model, clouds removed: -140 K (ISSI Sci. Rep. 11, 2013, Table 3.2) |
| planets | Titan surface temperature (measured air and albedo) | 94.92 | 93.7 | 88..100 | K | pass | observed 93.7 K (Huygens); N2-N2, N2-H2 and N2-CH4 pairs (H2 0.1 %, CH4 5.7 % at the ground and cold-trapped above, Niemann et al. 2010) carry the greenhouse; the haze takes half the absorbed light high up (Tomasko et al. 2008): the anti-greenhouse |
| planets | early Mars, 2 bar CO2 + 6 % H2 at 75 % sunlight | 268.4 | 273 | 263..283 | K | pass | Turbet et al. 2020 (Icarus 346, 113762) 1D: 6 % H2 brings 2 bar CO2 to 273 K; their CO2-H2 pairs; dry here, no clouds |
| THAI | Ben1 dry, N2 + 400 ppm CO2 | 227.8 | 216.5 | 203..230 | K | pass | THAI I GCMs 213-220 K (Turbet et al. 2022); night side after Cowan & Agol 2011 with Koll's share of heat |
| THAI | Ben2 dry, 1 bar CO2 | 276.2 | 242 | 229..255 | K | known miss | THAI I GCMs 239-245 K; too warm, now with the GCMs' albedo: the GCMs heat the upper air with the near infrared CO2 absorbs there and their night side cools its ground under a warmer air; one column with a stratosphere at the skin temperature and Koll's day-night scaling has neither (a solved radiative equilibrium is still to do) |
| THAI | Hab1 ocean, N2 + 400 ppm CO2 | 261.3 | 240.9 | 221.6..255.6 | K | known miss | THAI II GCMs 231.6-245.6 K (Sergeev et al. 2022); too warm since the night side gets the heat that the air carries: with colder nights this row passed (250.7 K) because the cold night hid the dark day (albedo 0.18, below) |
| THAI | Hab1 ocean, with the GCMs' own albedo 0.25 | 253.3 | 240.9 | 221.6..255.6 | K | pass | THAI II GCMs 231.6-245.6 K: what is left without the difference in clouds |
| THAI | Hab2 ocean, 1 bar CO2 | 288.9 | 282.6 | 260.9..305.2 | K | pass | THAI II GCMs 270.9-295.2 K |
| THAI | Ben1 planetary albedo | 0.2837 | 0.285 | 0.24..0.33 |  | pass | THAI I GCMs 0.27-0.30 |
| THAI | Ben2 planetary albedo | 0.2053 | 0.2 | 0.15..0.25 |  | pass | THAI I GCMs 0.18-0.22: 1 bar of CO2 absorbs the star's near infrared |
| THAI | Hab1 planetary albedo | 0.1801 | 0.25 | 0.19..0.31 |  | known miss | THAI II GCMs 0.22-0.28, parameterised clouds; the day-side deck here follows the cloud-permitting SAM, which gives this planet 0.18 (Yang et al. 2023) |
| THAI | Hab2 planetary albedo | 0.137 | 0.18 | 0.12..0.24 |  | pass | THAI II GCMs 0.15-0.21 |
| zone | steam-atmosphere emission limit | 272.7 | 280 | 260..300 | W/m2 | pass | 1D models ~280 (Kopparapu et al. 2014), 282 (Goldblatt et al. 2013); the column overshoots to ~340 W/m2 near 350 K before it |
| zone | runaway edge from the column, 2600 K star | 0.864 | 0.9129 | 0.8216..1.004 | S_earth | pass | Kopparapu et al. 2014, 1 M_earth, +-10 %; albedo of a 330 K column (the shortwave table's end) |
| zone | runaway edge from the column, 3400 K star | 0.8885 | 0.9295 | 0.8366..1.022 | S_earth | pass | Kopparapu et al. 2014, 1 M_earth, +-10 %; albedo of a 330 K column (the shortwave table's end) |
| zone | runaway edge from the column, 5780 K star | 1.035 | 1.107 | 0.9963..1.218 | S_earth | pass | Kopparapu et al. 2014, 1 M_earth, +-10 %; albedo of a 330 K column (the shortwave table's end) |
| zone | runaway edge from the column, 7200 K star | 1.112 | 1.296 | 1.167..1.426 | S_earth | known miss | Kopparapu et al. 2014: the hot star's light meets a steam air whose Rayleigh albedo the table (<= 330 K) lacks, so the edge comes out low |
| zone | maximum-greenhouse edge from the column (8 bar CO2), 3400 K star | 0.2757 | 0.244 | 0.2196..0.2684 | S_earth | known miss | Kopparapu et al. 2014; 13 % inside under the M dwarf: past the table's 3 Earth columns Rayleigh scattering sits on top of the absorbing air and reflects more of a red star's light (ExoRT two-stream on the whole column: albedo 0.23 vs 0.29) |
| zone | maximum-greenhouse edge from the column (8 bar CO2), 5780 K star | 0.3753 | 0.356 | 0.3204..0.3916 | S_earth | pass | Kopparapu et al. 2014, +-10 %; CO2 self-broadened with sub-Lorentzian far wings (Perrin & Hartmann 1989), condensing aloft |
| zone | Earth twin freezes over below, 3400 K star | 0.2513 | 0.244 | 0.2196..0.2684 | S_earth | pass | Kopparapu et al. 2014 maximum greenhouse, +-10 %; BT-Settl light of the M dwarf, CO2's near infrared from ExoRT |
| zone | Earth twin freezes over below, 5780 K star | 0.3481 | 0.356 | 0.3204..0.3916 | S_earth | pass | Kopparapu et al. 2014 maximum greenhouse, +-10 %; frozen, the planet's volcanoes build up CO2 until its warmest belt thaws (8 bar at most) |
| locked | TRAPPIST-1e aqua planet albedo (calibration) | 0.18 | 0.18 | 0.15..0.21 |  | pass | SAM 4 km, Yang et al. 2023 (CAM3 0.29, ExoCAM 0.22): fitted |
| locked | K2-72e aqua planet albedo (calibration) | 0.37 | 0.37 | 0.34..0.4 |  | pass | SAM 4 km, Yang et al. 2023 (CAM3 0.47, ExoCAM 0.39): fitted |
| locked | albedo rise 1000 -> 1400 W/m2, 3300 K star | 0.08452 | 0.08 | 0.04..0.12 |  | pass | SAM flux sweep, Yang et al. 2023: ~0.08 per 400 W/m2 (a small-domain run, Lefevre et al. 2021: ~0.03) |
| locked | inner edge, 3400 K star | 1.538 | 1.626 | 1.46..1.79 | S_earth | pass | Yang et al. 2014a (CAM3) 1.626; the deck shields the day side and the dry night side radiates (Yang & Abbot 2014, 30 % humidity) |
| JWST | TRAPPIST-1 b surface pressure | 0.0004549 | 0 | 0..0.1 | bar | pass | Greene et al. 2023; Ducrot et al. 2025; Gillon et al. 2025 |
| JWST | TRAPPIST-1 c surface pressure | 0.004427 | 0 | 0..0.1 | bar | pass | Zieba et al. 2023; Gillon et al. 2025 |
| JWST | LHS 3844 b surface pressure | 1.223e-07 | 0 | 0..0.1 | bar | pass | Kreidberg et al. 2019 |
| JWST | GJ 1132 b surface pressure | 2.219e-05 | 0 | 0..0.1 | bar | pass | Xue et al. 2024 |
| JWST | GJ 486 b surface pressure | 0.0001247 | 0 | 0..0.1 | bar | pass | Weiner Mansfield et al. 2024 |
| JWST | LTT 1445 A b surface pressure | 0.00611 | 0 | 0..0.1 | bar | pass | Wachiraphan et al. 2025 |
| JWST | GJ 367 b surface pressure | 7.186e-11 | 0 | 0..0.1 | bar | pass | Zhang et al. 2024 |
| JWST | LHS 1140 c surface pressure | 0.004647 | 0 | 0..0.1 | bar | pass | Fortune et al. 2025 |
| JWST | GJ 1252 b surface pressure | 6.719e-09 | 0 | 0..0.1 | bar | pass | Crossfield et al. 2022 |
| JWST | GJ 3929 b surface pressure | 0.0001997 | 0 | 0..0.1 | bar | pass | Xue et al. 2025 |
| JWST | LTT 3780 b surface pressure | 1.497e-06 | 0 | 0..0.1 | bar | pass | Allen et al. 2025 |
| JWST | TOI-1468 b surface pressure | 0.0003205 | 0 | 0..0.1 | bar | pass | Meier Valdes et al. 2025 |
| JWST | TOI-1685 b surface pressure | 7.606e-06 | 0 | 0..0.1 | bar | pass | Luque et al. 2025 |
| shoreline | Mercury surface pressure | 1.442e-06 | 0 | 0..0.01 | bar | pass | NASA fact sheet |
| shoreline | Moon surface pressure | 2.827e-07 | 0 | 0..0.01 | bar | pass | NASA fact sheet |
| shoreline | Mars surface pressure | 0.01481 | 0 | 0.001..0.1 | bar | pass | 610 Pa (NASA fact sheet) |
| shoreline | Earth surface pressure | 1.013 | 0 | 0.3..3 | bar | pass | NASA fact sheet; 1 atm by construction (the kept share is normalised to Earth) |
| shoreline | Venus surface pressure | 48 | 0 | 10..1000 | bar | pass | 9.2 MPa (NASA fact sheet) |
| JWST | 55 Cnc e surface pressure | 14.44 | 0 | 0.1..1e+07 | bar | pass | Hu et al. 2024 |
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
uneven planet. The fixed-cloud sensitivity to doubled CO2, 2.49 K (2.36 K before CO2's
near-infrared absorption above 420 ppm came from ExoRT, see *Shortwave under red stars*), sits
with one-dimensional fixed-humidity models (Manabe & Wetherald 1967: 2.36 K) and below the IPCC AR6 3 K, which
includes the cloud and ice feedbacks this model does not have; vapour absorbing more of the
sunlight as the air warms adds ~0.3 K of it over the longwave alone.

**Mars** with its measured 610 Pa of CO2 and albedo 0.25 is 214 K (observed ~210 K).
**Venus** with its measured 92 bar, albedo 0.76, 30 ppm of water vapour and its sulfuric-acid
deck is 746 K against 737 K (was 550 K without the deck and the vapour; see *Venus's acid
deck* below). The old model reached ~730 K only because its collision absorption had
been set to do so. **Titan** with its measured 1.47 bar, 0.1 % H2 and 5.7 % CH4 at the ground
(Niemann et al. 2010) and Bond albedo 0.27 is 94.9 K against 93.7 K. Its greenhouse is the
far-infrared absorption of N2–N2, N2–H2 and N2–CH4 pairs (without the pairs it was 86 K; N2–N2
and N2–H2 alone give 95.6 K, N2–CH4 adds 6.8 K). Methane condenses where the air is cold: its
share keeps the ground's relative humidity (48 % at 94 K) up to the cold trap and stays there,
~1.1 % above the tropopause against the measured 1.5 %. The haze takes up half of the absorbed
sunlight above 80 km (Tomasko et al. 2008: 80 % of the light absorbed, 40 % below 80 km) and,
clear in the infrared, sends half of that back to space: −7.4 K, the anti-greenhouse (McKay et
al. 1991: −9 K). The N2–CH4 file is HITRAN's (Borysow & Tang 1993), taken from a public mirror
(`cia_pairs.py`) because hitran.org is not reachable from the build machines. **Early Mars**
under the faint young Sun (75 % of today's light at Mars), 2 bar of CO2 with 6 % H2 over a 0.2
ground, is 268.4 K (270 K before CO2 broadened its own lines; 218 K without the hydrogen);
Turbet et al. (2020), with the same CO2–H2 pairs, need 6 % for 273 K. Theirs holds 80 % humidity
without clouds, this row is dry: the water vapour they carry is about the 6 K left.

**Pairs against line by line.** The pairs' sub-band means are checked against their own
line-by-line emission (HITRAN CIA at 0.5 cm⁻¹ on the same profiles, `cia_pairs.py`) for
Titan, 3 and 10 bar of N2, 2 bar of N2 with 20 % H2 and 5 bar of H2: within 0.5 % for the
warm airs and 1.8 % for Titan, whose 94 K emission sits in the far infrared where the
pairs are strongest. A first version that sorted each band into a 6-point k-distribution
was 7.7 % off for Titan: the band's Planck source changes within it as much as the
absorption does, so each sub-band now carries its own source. On Earth the pairs add
~0.1 K; the thin dry THAI case Ben1 cools 4 K because N2–N2 makes its
stratosphere radiate more.

**THAI** (TRAPPIST-1e at 900 W/m², 1 bar, locked; Turbet et al. 2022, Sergeev et al. 2022):
the model's sphere average (`areaMeanK`: Koll's 2022 share of heat, spread over the night side as in
Cowan & Agol 2011) falls inside ±10 K of the four GCMs for the thin dry N2 case (228 K) and the
ocean under CO2 (289 K). The ocean under N2, Hab1, is 6 K outside (261 K): until December 2026
the night side came out too cold (0 K in thin airs), which hid that the day side reflects less than
in the GCMs. With their albedo of 0.25 the same case gives 253 K and passes. The dry
cases have no clouds, so their Bond albedo checks the shortwave alone: 0.28 for N2 (GCMs
0.27–0.30) and 0.205 for 1 bar of CO2 (GCMs 0.18–0.22), now that CO2's near-infrared absorption
in a CO2 air comes from ExoRT's k-distributions (below; RRTMG gave 0.24). Yet the CO2 case is
276 K against 239–245 K (known miss), and a better albedo made it 3 K warmer. The air now
absorbs as much of the star's light as in the GCMs, but where: 1 bar of CO2 takes the near
infrared high up, in lines that saturate deep down (Turbet et al. 2022: the Ben2 upper air is
heated by the star and cooled by CO2's emission), and the GCMs' night side cools its ground
under a warmer air (cold traps near CO2's frost point, 194 K). The column keeps a stratosphere
at the skin temperature and puts all absorbed light into the convective balance, and Koll's
day-night scaling has no night-side inversion; a 20 K warmer stratosphere alone would lower the
mean by about 18 K. Both need a solved radiative equilibrium with the shortwave heating by height,
which is still to do. The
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
K2-72e (1510 W/m², 0.37; CAM3 0.47, ExoCAM 0.39) give a cover of 0.40 at 900 W/m² plus 0.68 per
kW/m² (`genesis_clouds`; 0.42 and 0.58 with Planck-shaped stars before the BT-Settl spectra).
Checks it was not fitted on: SAM's own flux sweep around a 3300 K star rises ~0.08 per
400 W/m², the model 0.085; THAI Hab1 sits at SAM's 0.18, under the four
GCMs (0.22–0.28, known miss in the table, kept as the difference between the two kinds of
model).

A locked water planet is two columns (Yang & Abbot 2014): a saturated day side under its deck,
which emits at most what a planet with Earth's clouds emits at the 1D edge, and a clear night
side whose free troposphere holds 30 % relative humidity (their value from CAM3) under the same
temperatures aloft, which a weak-gradient air carries round. The dry night side is a radiator
fin: at the edge (taken with the 330 K day-side adiabat, the end of the shortwave tables) it
emits ~390 W/m², far above the ~280 W/m² limit of a saturated air. The planet runs away where it
absorbs, under its deck, more than the two halves emit together (reply
`lockedRunawayFluxEarth`, the fin in `nightRadiatorWm2`). Around a 3400 K star the edge moves
from 0.91 (1D) and 1.13 (deck alone) to 1.59 S⊕; the climate, still one column, finds no wet
balance a little before (1.54 S⊕), so the planet runs away there (row `locked`), against 1.63
S⊕ of Yang et al. (2014a) with CAM3 and up to 20 % higher with ExoCAM above 3700 K (Kopparapu
et al. 2016, 2017). The humidity is the GCM's, not fitted to the edge; the fin is used for the
edge only, not yet in the climate below it (with it, THAI Hab1 would fall from 251 to 242 K, at
the GCMs' centre, but the deck's cover would need a refit against SAM's ice-free flux sweep).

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
| column: steam limit / absorbed share | 0.864 | 0.889 | 1.035 | 1.112 (known miss) |
| Kopparapu 2014 maximum greenhouse | | 0.244 | 0.356 | |
| column: 273 K under 8 bar CO2 | | 0.276 (known miss) | 0.375 | |
| model: Earth twin freezes over below | | 0.251 | 0.348 | |

**Runaway.** A saturated column far past the runaway emits 272.7 W/m², against ~280 W/m² of the
1D models (Kopparapu et al. 2014; Goldblatt et al. 2013 282). Divided by what a hot wet column
absorbs, that gives the runaway flux within 4–7 % of Kopparapu from 2600 to 5780 K, a little
inside it. At 7200 K it is 14 % low: the shortwave tables end at 330 K, so the steam air's
Rayleigh reflection, which grows with the blue light of a hot star, is missing. On its way to
the limit the column overshoots to ~340–360 W/m² near 350 K, where its relative humidity
profile still dries the upper air; that bump is why the column does not set the runaway itself.

**Maximum greenhouse.** With the CO2 the model allows at most (8 bar, Kopparapu's minimum lies
at ~8 bar too), the column's outer edge is now 0.375 S⊕ for the Sun against 0.356 (5 % inside)
and the Earth twin freezes over below 0.348 S⊕. Before this change the 8 bar air at 273 K
emitted ~86 W/m², ~20 more than the 1D models, and the edges were 30–45 % further in (0.46 and
0.48 S⊕). Three things were missing, each the physics of the Kasting-type models:

* **CO2 broadening itself, with measured far wings.** The CO2 table was made for CO2 diluted in
  N2: air-broadened Lorentz lines cut at 25 cm⁻¹, as in the line-by-line reference. A second
  table now holds CO2 lines broadened by CO2 (HITRAN γ_self, ~1.3 γ_air) whose wings follow
  the χ factor of Perrin & Hartmann (1989) out to 500 cm⁻¹ from the line centre; the column
  mixes the two in proportion to the CO2 share (broadening is linear in the partners). The
  script `tools/validation/co2_wings.py` reproduces the N2 table bit for bit with `--check`
  (same lines, grid, partition function and k-distribution as PyRADS), so the only difference
  is the broadener and the wings. Earth's rows do not move (0.04 % CO2).
* **CO2 condensing aloft.** In an air that is half CO2 or more, the temperature follows the
  CO2 frost point where the adiabat would cool below it (Kasting 1991). Without it the wings
  alone overshot: 0.27 S⊕ for the Sun. A trace of CO2 (Titan, 1 ppm) would just snow out.
* **CO2 building up on a frozen planet.** Weathering needs liquid water, outgassing does not:
  a frozen water planet with plate tectonics accumulates the CO2 its volcanoes release (Earth:
  ~6·10¹² mol a year, Marty & Tolstikhin 1998, i.e. 0.05 bar per Myr, fading as t^-1/2) until
  its warmest belt thaws (the snowball edge, at most the 8 bar cap). Before, a frozen planet
  kept 1 % of its carbon (~0.9 bar). Stagnant-lid planets the size of Mars (Kite et al. 2009)
  keep the 1 %: their carbonates stay buried (Mars stays at 15 mbar in the shoreline row); the
  ramp between 0.3 and 0.6 M⊕ is an assumption. TRAPPIST-1 g now thaws at ~4.6 bar of CO2 (it
  was frozen over), as the 1D zone of Kopparapu et al. puts it inside the outer edge.

Under a 3400 K star the maximum-greenhouse edge of the column is 0.276 S⊕ against 0.244 (13 %
inside, a known miss; it was 0.296 before the CO2 near-infrared absorption and the BT-Settl
spectra below), and the Earth twin freezes over below 0.251 S⊕ (pass). What is left there is
an albedo at 8 bar: the table ends at 3 Earth columns and thicker airs add a Rayleigh layer on
top of the absorbing air, which reflects more of a red star's light than the same Rayleigh mixed
through the air (ExoRT two-stream on the full column: 0.23 for a dry 8 bar CO2 air under a
3300 K star, the model 0.29). The polynomial edge is used only for `zonePermille` and the
note; the climate itself follows the column.

**Locked planets.** Yang et al. (2014a, CAM3) put the edge around a 3400 K star at 1.63 S⊕;
Kopparapu et al. (2016, 2017), with ExoCAM and the star's own orbit, find it up to 20 % higher
above 3700 K and a moist (not runaway) inner edge. The model's edge is now 1.59 S⊕ (row
`locked`): the deck plus the dry night side as a radiator fin (see *Day-side clouds of locked
planets*); before it was 1.13 S⊕, the 1D threshold of absorbed light under the deck alone.

## Shortwave under red stars

Sunlight reflected and absorbed is computed in RRTMG-SW's 14 bands (820–50 000 cm⁻¹,
k-distributions fitted to line by line; Iacono et al. 2008), run once on the column's own
temperature and vapour profiles for 8 surface temperatures (200–330 K), 3 wetnesses, 6 CO2
shares (0–97 %), 3 dry columns (0.3–3 Earth's) and with or without Earth's O2 and ozone. Each
band keeps the planetary albedo over a ground of albedo a as R0 + T a / (1 − Rs a), clear and
under a full liquid deck (and under the thick deck of a locked planet, below), averaged over the sunlit hemisphere. A star's light enters as the
Kurucz solar spectrum per band reshaped by the ratio of Planck at the star's temperature to
Planck at the Sun's, so the Sun keeps the solar spectrum exactly; below 5772 K the band shares
of BT-Settl model spectra (Allard et al. 2012; log g 4.5, solar metallicity, at 2600, 3000, 3300,
3700, 4000 and 4500 K, as mirrored in ExoRT) replace the Planck shape, faded out between 4500 K
and the Sun. An M dwarf gives less blue and green light than a black body of its temperature
(TiO and VO) and more around 1 µm: at 2600 K the 0.6–0.8 µm band carries 0.29 of the Planck
share, the 0.8–1.2 µm band 1.31 times it.

**CO2-rich airs.** RRTMG is fitted to Earth's air; with 1 bar of CO2 its k-distributions leave
out most of CO2's near-infrared absorption (THAI Ben2 reflected 0.24 of TRAPPIST-1's light, the
four GCMs 0.18–0.22). The tables now keep RRTMG for an air with 420 ppm and take the change
from more CO2 from the HITRAN 2016 CO2 k-distributions of ExoRT (Wolf et al. 2022, the
radiation of ExoCAM, one of the THAI GCMs: 68 bins, 8 g-points, 500 cm⁻¹ cut with the
Perrin & Hartmann sub-Lorentzian wings, plus CO2–CO2 near-infrared pairs) in an Eddington
two-stream on the same profiles, with water from ExoRT's HITRAN 2016 H2O k-distributions in
both airs (the gas with the larger optical depth in a bin keeps its g-points, the other its
equivalent grey extinction, as ExoRT does) and the same clouds (delta-scaled, asymmetry 0.85):
X = X_RRTMG(420 ppm) + X_ExoRT(share) − X_ExoRT(420 ppm) for R0, T and Rs of every band
(`tools/validation/co2_shortwave.py`). The same two-stream gives Ben1 0.285 (RRTMG 0.284), so
it agrees with RRTMG where RRTMG is built to work. Ben2's albedo is now 0.205, Hab2's 0.137
(0.15–0.21), doubling CO2 on Earth warms 2.49 K at fixed clouds (2.36 before: CO2's
near-infrared absorption above 420 ppm). Past 3 Earth columns the change grows (in log column)
to its value for a dry air at 10 columns. Thinner airs fade linearly
to the bare ground; thicker ones add a Rayleigh layer on top, as does CO2's stronger
scattering. Ozone follows the model's own oxygen (one pass, Segura et al. 2003 for the column
against O2). The ground (0.147) and the cloud cover (0.49) are set by CERES on today's Earth;
what the clouds add is taken at 288 K, so there is no cloud feedback.

On Earth the air then absorbs 76 W/m² of the 340 (RRTMG on the same profile; observed ~79,
Wild et al. 2013), the ground 165 (161). An Earth twin at 288 K reflects 0.29 of the Sun's light,
0.25 of a 4500 K star's, 0.21 at 3300 K and 0.18 at 2566 K (TRAPPIST-1; BT-Settl light): vapour and cloud
drops absorb the near infrared, Rayleigh scattering weakens. Limits: pressure broadening uses
Earth's gravity at the same column; the CO2 change is computed for a sun-like spectrum inside
each band; above 3 Earth columns Rayleigh scattering sits on top of the absorbing air.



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

The model's constants are **s = 2.82, n = 3.25, q = 2.5**, all 20 bodies inside. They were fitted
before the climate fixes of 22 December 2026 (0.47 dex of room at the tightest). Refitted on main
9ac275c the best point is s = 2.82, n = 3, q = 2.75, 0.33 dex of room; the same score holds for
s 1.78–3.16, n 2.5–3.75, q 2–4.25. The model's constants lie inside that range, so they stay. Leave-one-out refits
without each body and predicts it ("old" is the Mars-set line s 4.2, n 4, q 2):

| body | known, bar | fitted without it | there, bar | old, bar | held out |
|---|---|---|---|---|---|
| TRAPPIST-1 b | 0..0.1 | 2.82, 3, 2.75 | 0.000409 | 0.00244 | right |
| TRAPPIST-1 c | 0..0.1 | 2.82, 3, 2.75 | 0.00404 | 0.00611 | right |
| LHS 3844 b | 0..0.1 | 2.82, 3, 2.75 | 8.99e-08 | 2.08e-06 | right |
| GJ 1132 b | 0..0.1 | 2.82, 3, 2.75 | 1.87e-05 | 0.000196 | right |
| GJ 486 b | 0..0.1 | 2.82, 3, 2.75 | 4.71e-05 | 0.00664 | right |
| LTT 1445 A b | 0..0.1 | 2.24, 3.25, 1.5 | 0.95 | 4.71 | WRONG |
| GJ 367 b | 0..0.1 | 2.82, 3, 2.75 | 1.53e-08 | 1.53e-08 | right |
| LHS 1140 c | 0..0.1 | 2.82, 3, 2.75 | 0.00378 | 0.00611 | right |
| GJ 1252 b | 0..0.1 | 2.82, 3, 2.75 | 1.08e-08 | 1.46e-07 | right |
| GJ 3929 b | 0..0.1 | 2.82, 3, 2.75 | 7.55e-05 | 0.0083 | right |
| LTT 3780 b | 0..0.1 | 2.82, 3, 2.75 | 6.67e-07 | 4.9e-05 | right |
| TOI-1468 b | 0..0.1 | 2.82, 3, 2.75 | 0.000116 | 0.0167 | right |
| TOI-1685 b | 0..0.1 | 2.82, 3, 2.75 | 3.65e-06 | 0.000222 | right |
| Mercury | 0..0.01 | 2.82, 3, 2.75 | 3.79e-06 | 3.11e-07 | right |
| Moon | 0..0.01 | 2.82, 3, 2.75 | 1.33e-06 | 1.06e-08 | right |
| Mars | 0.001..0.1 | 3.55, 2, 2.5 | 0.245 | 0.00546 | WRONG |
| Earth | 0.3..3 | 2.82, 3, 2.75 | 1.01 | 1.01 | right |
| Venus | 10..1e+03 | 2.82, 3, 2.75 | 49.3 | 63.1 | right |
| 55 Cnc e | 0.1..1e+07 | 2.82, 3, 2.75 | 14.3 | 14.3 | right |
| TOI-561 b | 0.1..1e+07 | 2.24, 2.75, 2.25 | 0.117 | 3.34 | right |

leave-one-out: 18 of 20 right

18 of 20 held-out bodies are right. One miss is LTT 1445 A b, which without itself in the
fit gets 0.95 bar (q drops to 1.5). It is the one bare rock of its corner: the highest escape
speed of the sample (16.6 km/s, with GJ 486 b, TOI-1468 b and TOI-1685 b, which all take
two to fifty times its dose) at the lowest dose among them, so nothing else holds the line
there and the held-out fit is free to let it keep air. The Rocky Worlds DDT eclipses at 15 µm
(Ih et al. 2026: 528 K on the day side, at most ~0.1 bar) confirm the band; GJ 3473 b (Hot Rocks
Survey V, 2026; a thick CO2 air excluded only above 1.2–6.5 bar) and LTT 1445 A c (Ih et al.
2026; only ≥1 bar with ≥1 % CO2 excluded) are too loosely bounded to hold it. A bare rock of
high escape speed and low dose (a cool M dwarf's planet with ≥3 M⊕ and S of a few S⊕) is
what would test it. Unchanged by the BT-Settl spectra and the CO2 shortwave of this change. The other miss is Mars: without it the refit goes to n = 2 (s 3.55), which leaves Mars 0.25 bar against
its band of 0.001–0.1. Mars is the small body that holds the velocity exponent up; on the climate the constants
were fitted with it was still right (19 of 20). The lava worlds bound the line from above, as
Venus does, so Venus is right when held out. Variants, all scored on that earlier climate and not
repeated since:

| variant | leave-one-out |
|---|---|
| this model (shelter 400, dose from the mass scaling) | 19 of 20 (now 18) |
| lava worlds left out | 15 of 18 (LTT 1445 A b, Mars, Venus) |
| no magma shelter (main before this change) | 15 of 20 (both lava worlds, LTT 1445 A b, LHS 1140 c, Mars) |
| dose anchored on the measured X-ray (`--xray-history`) | 16 of 20 (LTT 1445 A b, LHS 1140 c, Mars, TOI-561 b) |

What it changes in the catalogue (pressure, bar, before → after): TRAPPIST-1 e 0.007 → 0.017,
f 0.34 → 1.3, g 0.05 → 0.37 (f now has plants, g freezes with life only under the ice); Teegarden's
Star b 0.017 → 0.087; TOI-700 d 0.25 → 0.32; Proxima b, Kepler-442 b, Kepler-186 f,
Kepler-452 b, LHS 1140 b and K2-18 b within 5 %. Today's XUV falls with the measured X-ray:
LHS 1140 b 25 → 6 times Earth's, Teegarden's Star b 102 → 23; TRAPPIST-1 doubles (it is
still saturated). Mars from astronomy alone is 1.5 kPa (real 0.61), inside its band.

## K2-18 b against JWST

The model is never told what JWST saw: the catalogue holds only the star, the
orbit (age 2.4 ± 0.6 Gyr, Guinan & Engle 2019; e = 0.20 ± 0.08, Sarkis et al.
2018), the mass, the radius and the measured X-ray (Rukdee et al. 2026). The
spectra are the check. Observed (Hu et al. 2025, four NIRSpec transits; the
reanalysis of Schmidt et al. 2025 agrees on CH4 and finds no DMS): an air
dominated by H2, log CH4 = −1.06 (+0.24 −0.37), log CO2 = −3.35 (+0.66 −0.80),
no NH3 (< 10^−5.6, 2σ), no H2O above a cold trap below 215 K (2σ), which needs a
Bond albedo of at least 0.3 (2σ).

| | default (envelope) | `hycean: true` (1 bar of H2 posed) | JWST |
|---|---|---|---|
| main gas | H2 (+He) | H2 (posed) | H2 ✓ |
| log CH4 | −1.87 | −1.67 | −1.06 (+0.24 −0.37): ~2σ low both |
| log CO2 | −3.66 | −14 | −3.35 (+0.66 −0.80): envelope ✓, hycean **missed** |
| log CO | −2.09 | −18 | not detected (upper limit) |
| log NH3 | −4.04 | −4.68 | < −5.6 (2σ): **both missed**, the ocean lowers it ~8× too little |
| log H2O | −2.68 | −2.36 | < −5.25 (1σ): **both missed**, the cold trap is too warm |
| Bond albedo | 0.23 (notional) | 0.33 (the column's day-side cloud deck) | ≥ 0.3 (2σ) ✓ |
| cold trap | 224 K | 213 K = T_eq 2^−1/4 | < 215 K (2σ) |
| surface | none | ocean 89 °C mean, day side 133 °C, night 43 °C; liquid 190 km | not seen |

The gases come from `src/ExoplanetEnvelope.h`, not from the spectrum: metals
49 times solar from the planet's mass (Thorngren et al. 2016), C, N, O in the
Sun's ratios; a grey Milne-Eddington profile on the H2 adiabat with the
interior heat of the model (T_int 40 K); carbon frozen where CO → CH4 is slower
than mixing (1216 K, 18 bar; K_zz = 1e8 cm²/s assumed) and nitrogen at 1514 K
(Zahnle & Marley 2014); JANAF equilibrium there; water above its coldest
saturated level. Under a hycean layer the gases sit in equilibrium at the
ocean's surface and Henry's law takes the soluble ones into a liquid layer
down to ice VI/VII.

Liquid window of the layer (`hyceanLiquidMinPa`, `hyceanLiquidMaxPa`): up to 3.2
bar of H2, liquid still at 0.1 bar, the thinnest tried (0.42 while thin air lost its
clouds); the same column at 0.1–100 bar with nothing tuned. Leconte et al.
(2024, 3D) need a Bond albedo above ~0.5 for an ocean under K2-18 b's
hydrogen; the column keeps a hot one at 0.33, with the day side above boiling:
the 1D mean is the optimistic case. Without resupply the 1 bar of H2 escapes in
~30 Myr (XUV energy limited).

What it says: H2, methane within a factor of 4–7, the albedo and the envelope's
CO2 come out of the model. Three misses, each with its cause:
- **Water** stays at 10^−2.7 instead of < 10^−5.25: the grey profile has no
  stratosphere colder than the skin (224 K), so water is not cold-trapped. A
  non-grey upper air (CH4 cooling) is needed.
- **Ammonia** stays at 10^−4 in both: the envelope quenches nitrogen hot but
  not hot enough for N2; the hycean ocean dissolves only neutral NH3. Ammonium
  (NH4+) at the ocean's pH would take ~10³ times more; the pH needs the
  ocean's carbonate chemistry.
- **CO2 under a hycean layer** vanishes: at 89 °C equilibrium turns all carbon
  into CH4. On a real ocean CO2 comes from the water's dissolved carbon, which
  is not modelled.

Neither scenario fits all of JWST yet; on these gases the envelope misses two
(H2O, NH3), the hycean three (H2O, NH3, CO2).

## Spread from the catalogue errors

`genesis_exoplanet --uncertainty [samples]` runs every catalogue planet 256
times over its published one-sigma errors (the `uncertainty` option of the
method, [exoplanet.md](exoplanet.md)) and prints the median and 16th-84th
percentile of the key numbers and the share of samples per verdict. The last
column is how far the *conditions* would let life go, not a chance of life:
"plants 100%" says that every sample has water and light. The chance of life is
the [next section](#odds-of-life).

| planet | flux S_earth | surface C | pressure Pa | O2 permille | climate | conditions allow |
|---|---|---|---|---|---|---|
| Earth | 1 (1-1) | 15 (15-15) | 1.01e+05 (1.01e+05-1.01e+05) | 210 (210-210) | temperate 100% | animals 100% |
| Mars | 0.433 (0.433-0.433) | -63 (-63--63) | 610 (610-610) | 1.6 (1.6-1.6) | airless 100% | subsurface 100% |
| Venus | 1.91 (1.91-1.91) | 464 (464-464) | 9.2e+06 (9.2e+06-9.2e+06) | 0 (0-0) | runaway 100% | none 100% |
| TRAPPIST-1 d | 1.1 (1.06-1.14) | 2 (-1-4) | 7.56 (3.19-31.3) | 0 (0-0) | airless 94%, runaway 6% | none 100% |
| TRAPPIST-1 e | 0.64 (0.615-0.661) | -29 (-31--24) | 1.81e+03 (760-7.51e+03) | 0 (0-9.75e-11) | temperate 22%, frozen 68%, airless 10% | microbial 14%, none 78%, plants 8%, subsurface 0% |
| TRAPPIST-1 f | 0.37 (0.355-0.382) | -16 (-36--12) | 1.24e+05 (5.69e+04-1.45e+05) | 1.04e-11 (1.1e-12-8.16e-11) | temperate 100% | microbial 95%, plants 5% |
| TRAPPIST-1 g | 0.25 (0.24-0.258) | -12 (-69--12) | 3.87e+05 (1.03e+04-4.7e+05) | 3.64e-18 (1.26e-18-2.02e-17) | temperate 100% | microbial 99%, plants 1% |
| Proxima Centauri b | 0.642 (0.615-0.675) | -6 (-6--3) | 4.26e+04 (3.4e+04-6e+04) | 2.18e-06 (6.57e-07-7.71e-06) | temperate 100% | plants 100% |
| Kepler-442 b | 0.673 (0.314-1.02) | 5 (-5-16) | 3.11e+05 (1.92e+05-5.43e+05) | 0.002 (8.97e-11-154) | frozen 13%, temperate 85%, runaway 2%, dry 0% | subsurface 13%, plants 69%, animals 16%, microbial 1%, none 2% |
| Kepler-186 f | 0.291 (0.156-0.403) | -6 (-105--3) | 3.13e+05 (1.95e+05-4.4e+05) | 1.39e-09 (0-3.52e-05) | frozen 41%, temperate 59% | subsurface 41%, plants 59%, microbial 0% |
| Kepler-452 b | 1.1 (0.917-1.41) | 43 (26-402) | 1.02e+06 (4.36e+05-4.79e+07) | 0.0918 (0-116) | temperate 56%, runaway 36%, giant-star 8% | plants 27%, none 44%, animals 28%, microbial 0% |
| TOI-700 d | 0.861 (0.766-0.964) | 3 (-2-8) | 3.49e+04 (1.34e+04-7.52e+04) | 0.011 (0.005-0.025) | temperate 97%, runaway 3% | plants 97%, none 3% |
| LHS 1140 b | 0.443 (0.413-0.48) | 14 (6-16) | 4.69e+05 (4.35e+05-5.03e+05) | 1.32e-06 (3.95e-07-2.96e-06) | temperate 100% | plants 100% |
| Teegarden's Star b | 1.09 (0.835-1.35) | 9 (-4-30) | 611 (611-5.23e+04) | 0 (0-7.16e-05) | temperate 31%, airless 44%, dry 7%, runaway 17%, frozen 1% | plants 29%, none 67%, subsurface 2%, microbial 3% |
| K2-18 b | 1.02 (0.938-1.09) | 128 (120-136) | 9.64e+05 (9.24e+05-1.02e+06) | 0 (0-0) | envelope 100% | none 100% |

Median (16th-84th percentile) of 256 samples of the catalogue errors; shares of the samples.

What it shows: the measured errors alone decide the verdict for several
planets. TRAPPIST-1 e sits on the cosmic shoreline (its escape speed and XUV
dose put it airless in 10 % of samples, frozen in 68 % and temperate in 22 %: a mass and radius that a dry rock explains no longer bring an ocean);
TRAPPIST-1 g thaws under ~4 bar of degassed CO2 in 98 %; Kepler-442 b
and Kepler-452 b span frozen to runaway because their orbit, radius and
star are known to 20-30 %; Teegarden's Star b is anything from airless to
runaway; the verdicts of Proxima b, LHS 1140 b and K2-18 b do not move with these
errors (Proxima b's does with the water it lost when young, [below](#odds-of-life)). Surface temperature
ranges of a few kelvin (LHS 1140 b) to 100-370 K (Kepler-186 f, Kepler-452 b) are
what the paper should quote with each number. Not included: the model's own
error (see the misses above) and correlated errors between star and orbit
(archives publish none; independent sampling over-states the flux error where
the semi-major axis was derived from the star's mass).

## Odds of life

`genesis_exoplanet --odds [samples]` (64 by default; the table has 256, the same
samples as the spread above; the `odds` key of the method,
`src/ExoplanetOdds.h`) keeps three numbers apart for each level of life: the
share of samples whose conditions allow it, the chance that it is there now if
they do, and the range of that chance. No single "chance of life" is printed.

| planet | surface water | life, given water | light for photosynthesis | photosynthesis, given light | air for animals | animals, given that air | water under ice or rock |
|---|---|---|---|---|---|---|---|
| Earth | 100 % | 1 to >99 % | 100 % | <1 to >99 % | 100 % | <1 to 94 % | 0 % |
| Mars | 0 % | - | 0 % | - | 0 % | - | 100 % |
| Venus | 0 % | - | 0 % | - | 0 % | - | 0 % |
| TRAPPIST-1 d | 0 % | - | 0 % | - | 0 % | - | 0 % |
| TRAPPIST-1 e | <1 to 22 % | 1 to >99 % | <1 to 8 % | <1 to 98 % | 0 % | - | <1 % |
| TRAPPIST-1 f | 2 to 100 % | 2 to >99 % | 2 to 5 % | <1 to >99 % | 0 % | - | 0 % |
| TRAPPIST-1 g | 7 to 100 % | 2 to >99 % | <1 % | <1 to >99 % | 0 % | - | 0 % |
| Proxima Centauri b | 0 to 100 % | 1 to >99 % | 0 to 100 % | <1 to >99 % | 0 % | - | 0 % |
| Kepler-442 b | 64 to 85 % | 1 to 75 % | 63 to 84 % | <1 to 75 % | 11 to 16 % | <1 to >99 % | 13 % |
| Kepler-186 f | 58 to 59 % | <1 to >99 % | 58 to 59 % | <1 to >99 % | 0 % | - | 41 % |
| Kepler-452 b | 56 % | 1 to >99 % | 56 % | <1 to 89 % | 28 % | <1 to 73 % | 0 % |
| TOI-700 d | 7 to 97 % | 1 to >99 % | 7 to 97 % | <1 to >99 % | 0 % | - | 0 % |
| LHS 1140 b | 72 to 100 % | 1 to >99 % | 72 to 100 % | <1 to >99 % | 0 % | - | 0 % |
| Teegarden's Star b | 5 to 31 % | 2 to >99 % | 4 to 29 % | <1 to >99 % | 0 % | - | 0 % |
| K2-18 b | 0 % | - | 0 % | - | 0 % | - | 0 % |

How to read it:

* **Conditions** are shares of samples of the catalogue errors. The low end
  takes out the water lost while a young red dwarf was brighter
  (`youngWaterLoss`, Luger & Barnes 2015), which the default verdict reports but
  does not apply. It decides everything for Proxima b (0 or 100 %) and nearly
  so for TOI-700 d (7 or 97 %) and TRAPPIST-1 f and g (2 or 100, 7 or 100 %): with one Earth ocean to start with they end dry.
  The model's other errors are not in the share, so "100 %" is a statement
  about the measurements, not certainty.
* **The chance given the conditions** comes from the waiting times of Earth's
  history (paper B, `src/ExoplanetBiosphere.h`): the range runs over both
  readings of it (`gated`, `hard`) and 5-95 % of their posteriors (the 16th
  percentile that paper B quotes used to jump between 5 and 55 % with the
  random draw; since each rate set gets its own selection histories and the
  likelihood 1024 Earth histories, it stays at 5-11 % for Earth over seeds in
  the hard reading, and the 5th percentile is 1-2 %). It is wide everywhere
  and hardly differs between planets: one inhabited planet does not tell how
  often life begins. Kepler-442 b stops at 75 % because two of its eight
  followed samples were in a runaway when young, before tides locked them.
* **The origin of life is an assumption.** The low end is set by the prior (no
  step takes longer than 1000 Gyr on average), not by data. For life on an Earth
  twin in the hard reading it falls from 0.03 to 3e-5, 3e-8 and 4e-11 when the
  slowest step allowed is 1e6, 1e9 and 1e12 Gyr. Spiegel & Turner (2012) found
  the same: Earth's early life fits an arbitrarily low rate. Kipping (2020)
  argues for a fast origin, which is the upper part of the range.
* **Earth** is in the table as a check. Life there is observed; the row is what
  the model would say of an Earth twin nobody has looked at.
* **Air for animals** is the verdict's stage `animals` (one set of limits, `Allows` in
  `src/Exoplanet.h`): at least 2.1 kPa of O2, no more than 5 kPa of CO2 and 50 °C
  ([organisms.md](organisms.md)). Until December 2026 the stage asked for oxygen alone,
  so the spread called Kepler-442 b fit for animals in 27 % of the samples of which the
  odds passed 17 %.
* **Water under ice or rock** has conditions only: Earth's record holds no origin
  of life there to learn a chance from.

The histories behind the chances are run on 10 ages up to today for 8 samples
per level; for Earth the means agree with paper B's 112 ages within 0.004
(`tests/ExoplanetOdds.cpp` holds them to 0.02).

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
# CO2-rich airs and cool stars, from ExoRT (github.com/storyofthewolf/ExoRT at 0e30c4d: its
# n68 CO2/H2O k-distributions, CO2-CO2 near-infrared pairs, radgrid.F90 and raw BT-Settl spectra)
python3 tools/validation/co2_shortwave.py "$EXORT" "$BUILD_ROOT/genesis_column" src/ExoplanetShortwave.h
python3 tools/validation/star_bands.py "$EXORT/data/solar/raw" src/ExoplanetStar.h
# day-side cloud cover of locked planets (prints the constants of Exoplanet.h lockedCover)
cmake --build "$BUILD_ROOT" --target genesis_clouds && "$BUILD_ROOT/genesis_clouds"
```

PyRADS as published needs three small compatibility shims on current NumPy/SciPy (the
scripts apply them). Its numba line routine freezes the first molecule's line list at
compile time, so CO2 computed after H2O silently uses water lines: the scripts use the
pure-Python routines.

## Gases with and without life

The photochemistry of living and lifeless air is checked against Earth, Mars, Venus,
the Archean, published lifeless columns and Photochem in [lifeless.md](lifeless.md).

## Still to do for the paper

The shoreline with the catalogue errors; X-ray for the hosts still without it (GJ 1252, GJ 3929, LTT 3780, TOI-1468, TOI-1685, TOI-561, TOI-700), several epochs per star and an EUV recipe checked on M dwarfs; volcanic resupply on solid planets (only magma oceans shelter air now); the night-side radiator inside the climate of locked planets, not only at their edge (needs the deck refitted); THAI Ben2 (a dry 1 bar CO2 air 28 K warmer than the GCM mean with the GCMs' albedo: a solved radiative equilibrium with the shortwave heating by height, and the night-side inversion; see THAI above); the 8 bar albedo past the table's 3 columns (Rayleigh on top of the absorbing air; the maximum-greenhouse edge under a 3400 K star is 13 % inside); a bare rock of high escape speed and low dose to test the shoreline where only LTT 1445 A b holds it; a solved radiative equilibrium for Venus's deck, the deck derived on hot dry planets and SO2; steam albedo above 330 K; a tectonic regime instead of the mass ramp for frozen planets' CO2. Done: BT-Settl spectra for cool stars and CO2's near-infrared absorption from ExoRT (Ben2's albedo, the Earth twin's outer edge under a 3400 K star); uncertainty bands from the catalogue errors (above); N2–CH4 pairs and the haze anti-greenhouse (Titan); CO2 self broadening, far wings and condensation (maximum greenhouse); CO2 build-up on frozen planets; the dry night side of locked planets at their runaway edge.
