# S10 marine production holdout

**The calibrated response overpredicts all nine held-out report means.** It reduces mean absolute error from 1.658 to 0.756 compared with the original scale. A simple training median does better at 0.418. The fitted scale therefore remains an experimental sensitivity parameter in the regional calculation. Its transfer to other environments, animal persistence or fossil loss has no direct validation here.

## Data and precommitted groups

The [frozen protocol](../tools/reproduce/regions/observations-protocol.json) precedes fitting. Credit M. Amirian, E. Devred, S. Clay, Z. Finkel and A. Irwin, [A Compilation of Marine Photosynthesis–Irradiance Data from ¹⁴C Incubation Experiments, Zenodo v1](https://doi.org/10.5281/zenodo.21908199), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The [derived sample](../tools/reproduce/regions/observation-sample.csv) retains the same attribution and licence. Changes include geographic filtering, sampling one profile per cell and retaining only cell indices, a profile digest, report identifier, irradiance and measured rate. This source is separate from the S7 study of laboratory rate scales. The current SDK had no match for this archive identifier or file before S10.

The [script](../tools/reproduce/regions/observations.py) uses the raw measurement file alone. It removes every 1° cell shared between reports, then chooses one profile per remaining cell by a hash of coordinates, date and depth. The label never selects the profile. Keep finite measurements with nonnegative irradiance, including 84 negative measured rates. Sorting hashed report identifiers reserves entire reports and cells before fitting.

| Partition | Reports | Observations | Role |
|---|---:|---:|---|
| Training | 11 | 4522 | Capacity, constant irradiance and median baseline |
| Calibration | 9 | 8620 | Forecast errors and interval widths |
| Test | 9 | 5280 | Final scoring only |

The sample covers 452 cells. None crosses a partition. Nearby cells, related cruises, laboratory methods or years may still correlate across the split. Report labels can combine multiple surveys. Precision is limited by the number of held-out groups.

## Link to GENESIS

Use the [S7 hyperbolic tangent response](production-plants.md) for a nominal layer of 1 g carbon/m². Assume a carbon to chlorophyll-a mass ratio of 50 (20 mg chlorophyll-a/m²). This ratio [varies in the ocean](https://www.frontiersin.org/journals/marine-science/articles/10.3389/fmars.2023.1191216/full). The [sunlight conversion](https://ceac.arizona.edu/sites/default/files/thimijan_-_photmetric_radiometric_and_quantum_light_units.pdf#page=4) of 4.57 µmol photons/J is approximate for experimental lamps. With 25% interception and ten absorbed photons per fixed carbon, the weak-light slope is 4.57×10⁻⁶ × 3600 × 0.25 × 12/10 × 50 = 0.24678.

For experimental irradiance I (W/m²), the estimate in mg C per mg chlorophyll-a per hour is P tanh(0.24678 I/P). At S7 capacity P = 0.08 × 50 = 4. Minimise training mean squared error, weighting reports equally and rows equally within each report. The optimum on the frozen grid is **capacityScale = 0.61**, P = 2.44. The regional run scales maximum capacity alone. Incubation uptake, gross fixation and daily field production can differ. This comparison tests a proxy under fixed conversion assumptions.

## Predictions and uncertainty

Predict a new report's mean across its trial irradiances by averaging row predictions. Observations and predictions use the same trial set. The nine signed calibration residuals (truth minus point prediction), added individually to the new point estimate, give nine equally weighted forecast draws. Score this distribution by the [continuous ranked probability score](https://sites.stat.washington.edu/people/raftery/Research/PDF/Gneiting2007jasa.pdf#page=9), mean absolute draw error minus half the mean pairwise absolute difference. Lower is better. These draws account for calibration bias, so their centre can differ from the original point prediction.

The separate [90% split conformal prediction interval](https://arxiv.org/abs/1604.04173) uses the ninth ordered absolute calibration error, ceil(0.9 × 10), on either side of the original prediction. It is symmetric and unclipped. Coverage relies on exchangeability of reports, a strong assumption in this heterogeneous sample. Intervals in the training and calibration rows illustrate the same rule. Only test rows measure out-of-sample coverage. There is no individual-trial or regional survival coverage claim.

| Report-mean predictor | MAE | RMSE | CRPS | Covered | Mean width |
|---|---:|---:|---:|---:|---:|
| Fitted capacity | 0.756 | 0.834 | 0.218 | 9/9 | 3.491 |
| Median of training report means | 0.418 | 0.463 | 0.278 | 9/9 | 1.488 |
| Fixed training median light | 1.371 | 1.447 | 0.278 | 9/9 | 4.152 |
| Original capacity | 1.658 | 1.694 | 0.233 | 9/9 | 5.709 |

The full response beats the median on absolute error in 2 of 9 test groups. The paired mean absolute error difference is +0.338 with a 95% bootstrap confidence interval of [+0.041, +0.605]. The full signed mean residual is −0.756 with interval [−0.980, −0.514]. These confidence intervals describe mean test statistics conditional on the fitted scale. They use 5000 resamples of whole test groups. With only nine reports the interval estimates are exploratory. Full coverage with wide intervals does not show that the predictive distribution is well calibrated.

## Reproduction

```sh
python3 -B tools/reproduce/regions/observations.py --out "$BUILD_ROOT/observed"
```

For independent reduction, download the [original measurements](https://zenodo.org/records/21908199/files/pi-14C-raw-data.csv?download=1) and append `--raw "$RAW_CSV"`. The command checks the source SHA-256 and reproduces the sample byte for byte. It checks group separation, rejects fitting on test reports, perturbs all test responses and verifies predictions and intervals stay unchanged. `observations.csv` contains per-report predictions and paired differences. `observations.json` includes the fitted multiplier, calibration residuals, confidence intervals, holdout metrics and secondary report-balanced row-level scores.

GPU-TWIN: exempt — offline calibration and statistical reporting on a fixed sample.
