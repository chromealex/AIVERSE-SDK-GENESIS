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
| Shortwave | RRTMG-SW 4.0 (AER; Iacono et al. 2008) run on the column's own profiles: 14 bands, Rayleigh, H2O, CO2, O2 and O3 absorption, a liquid cloud deck (60 g/m², 10 µm), tabulated in `src/ExoplanetShortwave.h` and weighted by the star's spectrum | no |
| Clouds | Earth's measured radiation budget: a cover that reflects 45.8 W/m² more than the clear sky under the Sun, −27.9 W/m² of the 268.1 W/m² clear-sky emission (CERES EBAF Ed4.0, Loeb et al. 2018), in proportion to wetness | no: radiative fluxes, not the surface temperature |
| Ground albedo | Earth's measured clear-sky albedo 0.157 (same source) under the shortwave tables: 0.147 | no |
| Cosmic shoreline | fitted on 20 bodies (13 JWST bare rocks, the JWST lava worlds 55 Cnc e and TOI-561 b, Mercury, Moon, Mars, Earth, Venus), checked by leave-one-out, below | yes, to surface pressures, not temperatures |
| Host-star X-ray | measured luminosities of 12 hosts and the Sun (below); EUV scaled from them (King et al. 2018) | no |
| Magma-ocean shelter | 400 parts dissolved per part in the air (Nguyen et al. 2026), solidus 1393 K (Hirschmann 2000) | no: taken from the literature, its sensitivity below |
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
| Earth | surface temperature, astronomy only | 292.1 | 288.1 | 283.1..293.1 | K | pass | observed 288 K; nothing in the model is tuned to it; +-5 K for a 1D global mean |
| Earth | Bond albedo | 0.289 | 0.291 | 0.27..0.31 |  | pass | CERES EBAF Ed4.0 (Loeb et al. 2018) |
| Earth | warming of doubled CO2 at fixed clouds | 2.357 | 2.36 | 1.5..3 | K | pass | 1D fixed relative humidity, fixed clouds: Manabe & Wetherald 1967 2.36 K; AR6 ECS 3 K (2-5) adds cloud and ice feedbacks the model lacks |
| planets | Mars surface temperature (measured air and albedo) | 213.8 | 210 | 200..225 | K | pass | observed global mean ~210 K |
| planets | Venus surface temperature (measured air and albedo) | 550.5 | 737 | 690..780 | K | known miss | observed 737 K; no sulfuric-acid cloud opacity, SO2, H2O or far-wing CO2 continuum in the column |
| planets | Titan surface temperature (outside the model) | 85.67 | 93.7 | 88..100 | K | known miss | observed 93.7 K; no N2-N2/H2 collision absorption, no haze anti-greenhouse, CH4 not prescribed |
| THAI | Ben1 dry, N2 + 400 ppm CO2 | 203.2 | 216.5 | 203..230 | K | pass | THAI I GCMs 213-220 K (Turbet et al. 2022); at the cold edge: Koll's scaling moves little heat to the night of a thin dry air |
| THAI | Ben2 dry, 1 bar CO2 | 260.3 | 242 | 229..255 | K | known miss | THAI I GCMs 239-245 K; too warm although its albedo agrees: the longwave or the day-night transport of a thick CO2 air |
| THAI | Hab1 ocean, N2 + 400 ppm CO2 | 251.7 | 240.9 | 221.6..255.6 | K | pass | THAI II GCMs 231.6-245.6 K (Sergeev et al. 2022) |
| THAI | Hab2 ocean, 1 bar CO2 | 281.6 | 282.6 | 260.9..305.2 | K | pass | THAI II GCMs 270.9-295.2 K |
| THAI | Ben1 planetary albedo | 0.2813 | 0.285 | 0.24..0.33 |  | pass | THAI I GCMs 0.27-0.30 |
| THAI | Ben2 planetary albedo | 0.2305 | 0.2 | 0.15..0.25 |  | pass | THAI I GCMs 0.18-0.22: 1 bar of CO2 absorbs the star's near infrared |
| THAI | Hab1 planetary albedo | 0.1688 | 0.25 | 0.19..0.31 |  | known miss | THAI II GCMs 0.22-0.28; Earth's cloud cover, where the GCMs build a thick cloud deck under the star of a locked planet (Yang et al. 2013) |
| THAI | Hab2 planetary albedo | 0.1271 | 0.18 | 0.12..0.24 |  | pass | THAI II GCMs 0.15-0.21 |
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
**Venus** with its measured 92 bar and albedo 0.76 is only ~550 K against 737 K: with the
measured CO2-CO2 absorption the 8–12 µm window stays open, and the column has none of the
sulfuric-acid cloud opacity, SO2, the 30 ppm of water or the far-wing CO2 continuum that
close it on Venus. The old model reached ~730 K only because its collision absorption had
been set to do so. **Titan** is outside the model (no N2–N2 or H2–N2 absorption, no haze
anti-greenhouse, methane is not prescribed) and lands at 86 K against 94 K.

**THAI** (TRAPPIST-1e at 900 W/m², 1 bar, locked; Turbet et al. 2022, Sergeev et al. 2022):
the model's sphere average (`areaMeanK`, day side and night side from Koll 2022) falls
inside ±10 K of the four GCMs for both ocean cases and, at its cold edge, for the thin dry N2
case (203 K: Koll's scaling moves little heat to the night side of a thin dry air). The dry
cases have no clouds, so their Bond albedo checks the shortwave alone: 0.28 for N2 (GCMs
0.27–0.30) and 0.23 for 1 bar of CO2 (GCMs 0.18–0.22), whose near-infrared absorption the
tables now carry. Yet the CO2 case is 260 K against 239–245 K: with its albedo right, the
excess is in the longwave or the day-night transport of a thick CO2 air (known miss). The
ocean case Hab1 now reflects 0.17 of the light against the GCMs' 0.22–0.28 (it was 0.33 with
Earth's cloud reflection): the column keeps Earth's cloud cover, while the GCMs build a thick
deck under the star of a locked planet (Yang et al. 2013), which this 1D model does not.

## Shortwave under red stars

Sunlight reflected and absorbed is computed in RRTMG-SW's 14 bands (820–50 000 cm⁻¹,
k-distributions fitted to line by line; Iacono et al. 2008), run once on the column's own
temperature and vapour profiles for 8 surface temperatures (200–330 K), 3 wetnesses, 6 CO2
shares (0–97 %), 3 dry columns (0.3–3 Earth's) and with or without Earth's O2 and ozone. Each
band keeps the planetary albedo over a ground of albedo a as R0 + T a / (1 − Rs a), clear and
under a full liquid deck, averaged over the sunlit hemisphere. A star's light enters as the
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
f 0.34 → 1.3, g 0.05 → 0.37 (g now frozen with life under the ice, f microbial); Teegarden's
Star b 0.017 → 0.087; TOI-700 d 0.25 → 0.31; Proxima b, Kepler-442 b, Kepler-186 f,
Kepler-452 b, LHS 1140 b and K2-18 b within 5 %. Today's XUV falls with the measured X-ray:
LHS 1140 b 25 → 6 times Earth's, Teegarden's Star b 102 → 23; TRAPPIST-1 doubles (it is
still saturated). Mars from astronomy alone is 1.5 kPa (real 0.61), inside its band.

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
# shortwave tables -> src/ExoplanetShortwave.h, from RRTMG-SW (github.com/AER-RC/RRTMG_SW,
# its modules/*.f90 and src/rrtmg_sw_*.f90 except the mcica ones, built with gfortran)
gfortran -O2 -ffree-line-length-none -I"$RRTMG_BUILD" tools/validation/sw_driver.f90 "$RRTMG_BUILD"/*.o -o sw_driver
python3 tools/validation/rrtmg_shortwave.py "$BUILD_ROOT/genesis_column" ./sw_driver grid.json
python3 tools/validation/sw_clean.py grid.json clean.json
python3 tools/validation/write_shortwave.py clean.json src/ExoplanetShortwave.h
```

PyRADS as published needs three small compatibility shims on current NumPy/SciPy (the
scripts apply them). Its numba line routine freezes the first molecule's line list at
compile time, so CO2 computed after H2O silently uses water lines: the scripts use the
pure-Python routines.

## Still to do for the paper

The shoreline with the catalogue errors; X-ray for the hosts still without it (GJ 1252, GJ 3929, LTT 3780, TOI-1468, TOI-1685, TOI-561, TOI-700), several epochs per star and an EUV recipe checked on M dwarfs; volcanic resupply on solid planets (only magma oceans shelter air now); the thick day-side clouds of locked planets
(Hab1); M-dwarf model spectra instead of Planck curves; the longwave of thick CO2 airs (Ben2); Venus's acid clouds and the far-wing CO2 continuum; N2–N2 and H2
pairs (Titan, early Mars); an independent check of the habitable-zone edges with the column
in a saturated runaway configuration; uncertainty bands from the catalogue errors.
