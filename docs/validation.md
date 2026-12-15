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
| CH4 | 4-term band absorption scaled to the AR6 forcing 0.54 W/m² for 0.72 → 1.87 ppm | calibrated to a forcing, so its row is not a check |
| Clouds | Earth's measured radiation budget: +45.8 W/m² reflected, −27.9 W/m² of the 268.1 W/m² clear-sky emission (CERES EBAF Ed4.0, Loeb et al. 2018), in proportion to wetness | no: radiative fluxes, not the surface temperature |
| Ground albedo | Earth's measured clear-sky albedo 0.157 (same source) | no |
| Habitable-zone edges | Kopparapu et al. (2013, 2014), runaway edge ×1.1 (Leconte et al. 2013) | taken as given; **not validated here** |
| Weathering thermostat | normalised so that Earth's 288 K needs 420 ppm | yes, by construction (one rate constant) |

Before this change the column was calibrated so that Earth sat at 288.15 K, which made
Earth a fit rather than a test; the water self continuum was switched off by hand because
the 8-band grid made the emission flat in temperature. Both are gone.

## Results

| group | check | model | reference | band | unit | result | source |
|---|---|---|---|---|---|---|---|
| column | OLR rms error, 85 airs | 4.07 | 0 | 0..5 | W/m2 | pass | PyRADS line by line (Koll & Cronin 2018), HITRAN 2016, MT_CKD 3.2 |
| column | largest relative OLR error | 3.835 | 0 | 0..5 | % | pass | same |
| column | clear-sky feedback dOLR/dT at 280-300 K | 1.94 | 1.996 | 1.696..2.296 | W/m2/K | pass | line by line on the same profiles; Koll & Cronin 2018 ~2.2 |
| column | CO2 280 -> 560 ppm at 290 K (instantaneous) | 3.619 | 3.853 | 3.468..4.238 | W/m2 | pass | line by line on the same profiles at 0.01 cm-1 |
| column | CH4 0.72 -> 1.87 ppm at 290 K | 0.5368 | 0.54 | 0.35..0.75 | W/m2 | pass | IPCC AR6 0.54 W/m2 (Forster et al. 2021); CH4 has no line tables and is scaled to this: a calibration, not a check |
| Earth | surface temperature, astronomy only | 291.8 | 288.1 | 283.1..293.1 | K | pass | observed 288 K; nothing in the model is tuned to it; +-5 K for a 1D global mean |
| Earth | Bond albedo | 0.2908 | 0.291 | 0.27..0.31 |  | pass | CERES EBAF Ed4.0 (Loeb et al. 2018) |
| Earth | warming of doubled CO2 at fixed clouds | 1.984 | 2.36 | 1.5..3 | K | pass | 1D fixed relative humidity, fixed clouds: Manabe & Wetherald 1967 2.36 K; AR6 ECS 3 K (2-5) adds cloud and ice feedbacks the model lacks |
| planets | Mars surface temperature (measured air and albedo) | 213.8 | 210 | 200..225 | K | pass | observed global mean ~210 K |
| planets | Venus surface temperature (measured air and albedo) | 550.5 | 737 | 690..780 | K | known miss | observed 737 K; no sulfuric-acid cloud opacity, SO2, H2O or far-wing CO2 continuum in the column |
| planets | Titan surface temperature (outside the model) | 85.67 | 93.7 | 88..100 | K | known miss | observed 93.7 K; no N2-N2/H2 collision absorption, no haze anti-greenhouse, CH4 not prescribed |
| THAI | Ben1 dry, N2 + 400 ppm CO2 | 202.2 | 216.5 | 203..230 | K | known miss | THAI I GCMs 213-220 K (Turbet et al. 2022); Koll's scaling moves too little heat to the night of a thin dry air |
| THAI | Ben2 dry, 1 bar CO2 | 252.5 | 242 | 229..255 | K | pass | THAI I GCMs 239-245 K |
| THAI | Hab1 ocean, N2 + 400 ppm CO2 | 232.7 | 240.9 | 221.6..255.6 | K | pass | THAI II GCMs 231.6-245.6 K (Sergeev et al. 2022) |
| THAI | Hab2 ocean, 1 bar CO2 | 277 | 282.6 | 260.9..305.2 | K | pass | THAI II GCMs 270.9-295.2 K |
| THAI | Hab1 planetary albedo | 0.3331 | 0.25 | 0.19..0.31 |  | known miss | THAI II GCMs 0.22-0.28; Earth's cloud reflection is kept under a red star whose near infrared vapour and clouds absorb |
| THAI | Hab2 planetary albedo | 0.211 | 0.18 | 0.12..0.24 |  | pass | THAI II GCMs 0.15-0.21 |
| JWST | TRAPPIST-1 b surface pressure | 0.00302 | 0 | 0..0.1 | bar | pass | Greene et al. 2023; Ducrot et al. 2025; Gillon et al. 2025 |
| JWST | TRAPPIST-1 c surface pressure | 0.0003116 | 0 | 0..0.1 | bar | pass | Zieba et al. 2023; Gillon et al. 2025 |
| JWST | LHS 3844 b surface pressure | 2.579e-06 | 0 | 0..0.1 | bar | pass | Kreidberg et al. 2019 |
| JWST | GJ 1132 b surface pressure | 0.0002427 | 0 | 0..0.1 | bar | pass | Xue et al. 2024 |
| JWST | GJ 486 b surface pressure | 9.15e-05 | 0 | 0..0.1 | bar | pass | Weiner Mansfield et al. 2024 |
| JWST | LTT 1445 A b surface pressure | 5.799 | 0 | 0..0.1 | bar | known miss | Wachiraphan et al. 2025 |
| JWST | GJ 367 b surface pressure | 1e-09 | 0 | 0..0.1 | bar | pass | Zhang et al. 2024 |
| JWST | LHS 1140 c surface pressure | 0.0597 | 0 | 0..0.1 | bar | pass | Fortune et al. 2025 |

`known miss` rows are disagreements the test asserts **as disagreements**: when the model
starts to agree, the test fails so that this page and the model change together.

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
uneven planet. The fixed-cloud sensitivity to doubled CO2, 2.0 K, sits with one-dimensional
fixed-humidity models (Manabe & Wetherald 1967: 2.36 K) and below the IPCC AR6 3 K, which
includes the cloud and ice feedbacks this model does not have.

**Mars** with its measured 610 Pa of CO2 and albedo 0.25 is 214 K (observed ~210 K).
**Venus** with its measured 92 bar and albedo 0.76 is only ~550 K against 737 K: with the
measured CO2-CO2 absorption the 8–12 µm window stays open, and the column has none of the
sulfuric-acid cloud opacity, SO2, the 30 ppm of water or the far-wing CO2 continuum that
close it on Venus. The old model reached ~730 K only because its collision absorption had
been set to do so. **Titan** is outside the model (no N2–N2 or H2–N2 absorption, no haze
anti-greenhouse, methane is not prescribed) and lands at 86 K against 94 K.

**THAI** (TRAPPIST-1e at 900 W/m², 1 bar, locked; Turbet et al. 2022, Sergeev et al. 2022):
the model's sphere average (`areaMeanK`, day side and night side from Koll 2022) falls
inside ±10 K of the four GCMs for the 1-bar CO2 dry case and both ocean cases. The thin
dry N2 case is 11 K colder than the coldest GCM: the scaling moves too little heat to the
night side of a thin dry air. The ocean case Hab1 reflects 0.33 of the light against the
GCMs' 0.22–0.28: Earth's cloud reflection is applied under a red star whose near infrared
is absorbed by vapour and clouds, which the column does not model.

**JWST rocky planets** without a thick atmosphere (thermal emission close to a bare rock):
the model's cosmic shoreline (cumulative XUV against escape velocity⁴, Zahnle & Catling 2017)
leaves seven of eight with less than 0.1 bar. It keeps 5.8 bar of CO2 on **LTT 1445 A b**,
which JWST MIRI/LRS shows as a bare rock (Wachiraphan et al. 2025): its 2.9 Earth masses put
it on the safe side of the model's shoreline, which was set on Mars. This is the most direct
evidence that the shoreline needs the M-dwarf XUV history (saturation length, flares) and a
calibration on the JWST sample with held-out planets, rather than Mars alone.

## Reproducing the references

`tools/validation/` holds everything that made the generated headers, with PyRADS
(github.com/ddbkoll/PyRADS, with its HITRAN 2016 and MT_CKD 3.2 data; build MT_CKD with
gfortran) and the HITRAN CO2–CO2 CIA file (CO2-CO2_2018.cia):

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
```

PyRADS as published needs three small compatibility shims on current NumPy/SciPy (the
scripts apply them). Its numba line routine freezes the first molecule's line list at
compile time, so CO2 computed after H2O silently uses water lines: the scripts use the
pure-Python routines.

## Still to do for the paper

The shoreline on the JWST sample with leave-one-out; cloud and shortwave absorption under
red stars (Hab1, Venus); Venus's acid clouds and the far-wing CO2 continuum; N2–N2 and H2
pairs (Titan, early Mars); an independent check of the habitable-zone edges with the column
in a saturated runaway configuration; uncertainty bands from the catalogue errors.
