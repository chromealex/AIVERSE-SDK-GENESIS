# Transit spectra: `"spectrum": true`

What a telescope would see of a planet with life and of the same planet without
it, and how many transits tell the two apart. The `spectrum` key of the
[`exoplanet`](exoplanet.md) method takes the airs of the
[lifeless twin](lifeless.md) and computes how much starlight each blocks from
0.6 to 17 um while the planet crosses its star.

```json
{"planet":"trappist-1e","atmosphere":"retained","spectrum":true}
{"planet":"trappist-1e","atmosphere":"retained","spectrum":{"bands":true}}
```

Spectrum `src/ExoplanetSpectrum.h`, tables `src/ExoplanetSpectrumTables.h`, noise
and counts `src/ExoplanetTelescope.h`, life against no life
`src/ExoplanetForecast.h`, checks `src/ExoplanetSpectrumCheck.h`, test
`exoplanet_spectrum_0/1` (+ parity). 2-5 s. The key changes no other number.

![TRAPPIST-1 e with and without life](images/spectrum-trappist-1e.png)

## What it does

| step | how | source |
|---|---|---|
| lines | H2O, CO2, O3, N2O, CO, CH4, O2 line by line, Voigt, air broadened, cut at 25 cm-1, on a grid of 1e6 points per e-fold of wavenumber | HITRAN 2012 (Rothman et al. 2013), TIPS |
| bands | 166: R = 60 to 5.3 um, R = 30 to 17 um; the sorted k of each at 8 points, 6 pressures, 4 temperatures; gases overlap at random | |
| pairs | N2-N2, O2-O2, O2-N2, CO2-CO2 | HITRAN CIA (Karman et al. 2019) |
| rays | straight, through 64 spherical layers in hydrostatic balance; those the air bends past the star's edge are lost | Betremieux & Kaltenegger 2014 |
| clouds | where there is a sea every air is also seen with an opaque deck up to a tenth of the ground pressure | assumed |
| star | BT-Settl photons between 2600 and 4000 K, beyond by black-body ratio | Allard et al. 2012 |
| noise | JWST NIRSpec PRISM: photons through an assumed throughput, times the excess of real TRAPPIST-1 visits (1.84 short of 2 um, falling to 1.25 at 4.5 um) | Glidden et al. 2025; Rathcke & Buchhave 2026 |
| counts | expected chi^2 of the difference after a free offset; `Spots` also after a free parabola in ln wavelength and with a floor of 10 ppm that never averages down | the instrument's own floor is below 14 ppm (Rustamkulov et al. 2022) |

## The reply

| field | meaning |
|---|---|
| `views[]` | each run (`nominal`, `least`, `most`, `methane`, `living`), clear and with `clouds` |
| `transitsAir5`, `transitsAir5Spots` | transits for 5 sigma against bare rock |
| `gases.<X>` | `ppm`, `um`: what gas X adds where it adds most; `transits3`, `transits3Spots`: transits for 3 sigma |
| `livingAgainstLifeless[]` | transits for 3 sigma between the living air and each lifeless one; `transits3SpotsTenthCO`: had the lifeless air ten times less CO |
| `transitsToTellLife`, `transitsToTellLifeTenthCO` | the worst of them, with spots |
| `heightKm`, `um`, `noisePpm` | with `{"bands": true}`: effective height per band, band centres, error of one transit |

`null` means more than 1000 transits. Without `distancePc` (the catalogue has it for
its transiting and nearby planets) nothing is counted. A star brighter than 1.5
TRAPPIST-1 (`brightnessTrappist1`) saturates the PRISM: the reply says so.

## Checks

Against line by line, with the same air, rays and pairs (`tools/validation/spectrum_lbl.py`):

| height, km | 1.01 um | 1.37 um | 2.00 um | 2.33 um | 2.70 um | 3.30 um | 4.03 um | 4.30 um | 4.60 um |
|---|---|---|---|---|---|---|---|---|---|
| Earth: model | 13.9 | 18.3 | 19.4 | 16.6 | 34.1 | 23.5 | 15.6 | 45.6 | 17.7 |
| Earth: line by line | 13.9 | 18.3 | 19.5 | 16.7 | 34.3 | 23.9 | 15.6 | 45.6 | 18.1 |
| 1 bar on TRAPPIST-1 e: model | 5.5 | 17.1 | 34.6 | 23.0 | 51.2 | 34.6 | 19.4 | 64.5 | 23.8 |
| 1 bar on TRAPPIST-1 e: line by line | 5.5 | 17.2 | 34.5 | 23.2 | 51.3 | 35.2 | 19.6 | 64.3 | 24.4 |

Difference, mean ± scatter (largest): Earth -0.05 ± 0.13 (0.9) km up to 5.3 um and -0.18 ± 0.16 (0.6) beyond; TRAPPIST-1 e -0.11 ± 0.20 (1.3) and -0.24 ± 0.35 (1.8). One km is 1.7 ppm of TRAPPIST-1 e.

Against published work (`genesis_exoplanet --spectrum-checks`):

| check | model | published | |
|---|---|---|---|
| Earth: lowest ray that is not bent past the Sun | 13.3 km | 12.6, Macdonald & Cowan 2019 | pass |
| error of one visit to e, R = 30, mean of 0.6-5 um | 222 ppm | 221-244, Glidden et al. 2025 (sets the excess noise) | pass |
| error of four visits, R = 30, median | 40.9 ppm | about 50, Espinoza et al. 2025 | pass |
| 15 transits, CO2 at 4.3 um, 1 bar, 100 times Earth's CO2 | 4.5 sigma | 4.3-5.3: found at 3 sigma in 90 % and at 5 sigma in 60 % of trials, Allen et al. 2025 | pass |
| the same with the noise of planet b's transit added | 3.45 sigma | the same; unclear how much of it their test holds | known |
| photon noise, 10 transits: CO2 of a 1 bar Earth | 7.6 sigma | above 5, Lin et al. 2021 | pass |
| photon noise, 20 transits: CH4 at 24 ppm | 6.52 sigma | 3.7, Lin et al. 2021 (a retrieval) | pass |
| photon noise: transits for 5 sigma, wet 1 bar air, clear | 8  | 13, Lustig-Yaeger et al. 2019 (own air) | pass |
| the same with clouds from 0.1 bar | 20  | 23, Lustig-Yaeger et al. 2019 (own clouds) | pass |
| photon noise, 10 transits: H2O | 1.79 sigma | 1.8, Lin et al. 2021 (a retrieval) | pass |

* The noise row sets the excess factor and is not a test. The acceptance ranges
  were written after a first look at the numbers, so read the columns, not the
  word "pass".
* The Allen et al. row is the test asked for: 15 transits of an Earth-like air.
  They divide each spectrum by that of planet b, observed next to it. With b's noise
  added in full we get a third less than they do. We cannot tell from the text
  how much of it their simple band test holds.
* The other forecasts come from retrievals or other airs and clouds: agreement
  within a factor of two is what can be asked.

## TRAPPIST-1 e

The dated forecast for the running programme is in
[forecast-trappist-1e.md](forecast-trappist-1e.md). In short, with a sea and 0.7 bar:

* CO2 shows in 3 to 5 transits, the air itself in 5 to 16.
* Life differs from no life mostly by missing CO at 4.6 um: microbes eat it. It takes
  6 to 82 transits, depending on clouds and on what volcanoes give, and up to 170 if
  lifeless airs hold ten times less CO than our chemistry says.
* Oxygen and ozone do not help: the living planet of a red dwarf has little of either.

## Limits

* CO decides the comparison, and it is the least certain gas: our steady CO of CO2 airs
  is known to a factor of about ten and lies above published values
  ([lifeless.md](lifeless.md#limits)). `TenthCO` shows what that does.
* The star has CO bands of its own at 4.6 um. Spots and flares can mimic or hide the
  planet's; a parabola does not take that out. Allen et al. (2025) already see an
  unexplained feature near 4.7 um in one visit.
* No sulfur, chlorine, haze, NO2 or HNO3. SO2 absorbs at 4.0 and 7.3 um; haze
  flattens the spectrum short of 2 um and hides CH4 first.
* An expected significance of one known spectrum against another. A real analysis
  searches over many airs, clouds and spots at once and needs more transits.
* Lines are broadened by air, not CO2, and far wings are cut at 25 cm-1; the water
  continuum is left out (it adds 0.03 km on average, 0.4 at most on Earth; up to 1.3 at 11.6 um on TRAPPIST-1 e, outside the PRISM).
* One column for the whole edge of the disc; on a locked planet dawn and dusk differ.
* The deck height is assumed. PRISM throughput is assumed, its error folded into the excess factor.
* Telling the two airs apart is not finding life. It is evidence only as far as the
  list of lifeless airs is complete.

## Rebuilding the tables

```sh
git clone https://github.com/nzhagen/hitran              # par/*.par, unzip 02 03 06
git clone https://github.com/storyofthewolf/ExoRT        # data/cia/raw, data/solar/raw
python3 tools/validation/spectrum_tables.py <par> <cia> <stars> src/ExoplanetUltraviolet.h src/ExoplanetSpectrumTables.h   # 1 min
genesis_exoplanet --spectrum-case earth > earth.txt      # or trappist-1e
python3 tools/validation/spectrum_lbl.py <par> <cia> src/ExoplanetUltraviolet.h earth.txt   # 2-3 min
```

## Sources

Allen et al. 2025, [arXiv:2512.07695](https://arxiv.org/abs/2512.07695) ·
Espinoza et al. 2025, [arXiv:2509.05414](https://arxiv.org/abs/2509.05414) ·
Glidden et al. 2025, [arXiv:2509.05407](https://arxiv.org/abs/2509.05407) ·
Lin et al. 2021, [arXiv:2105.09319](https://arxiv.org/abs/2105.09319) ·
Lustig-Yaeger et al. 2019, [arXiv:1905.07070](https://arxiv.org/abs/1905.07070) ·
Macdonald & Cowan 2019, [arXiv:1908.10873](https://arxiv.org/abs/1908.10873) ·
Rathcke & Buchhave 2026, [arXiv:2609.37722](https://arxiv.org/abs/2609.37722) ·
Rustamkulov et al. 2022, [arXiv:2203.04173](https://arxiv.org/abs/2203.04173)
