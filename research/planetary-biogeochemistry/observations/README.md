# C4 · Independent ocean sections

[Protocol](PROTOCOL.md) · [Header amendment](HEADER.md) · [Screening](coverage.csv) · [All scores](scores.csv) · [Matched stations](stations.csv)

I07N and P18 are out-of-section tests for these C4 models. Neither was
used in parameter selection. A13.5 was known in advance. No combined
ocean atlas or derived data product enters the evaluation. The source
key is EXPOCODE / STNNBR / CASTNO / SAMPNO. All keys are unique and
the sections do not share sampling dates. All 2666 A13.5 rows reproduce
the common fields of the [earlier extract](../../ocean-nutrients/observations/bottles.csv).
The old experiment used station medians and a closed upper boundary at
100 dbar. This experiment uses station means and excludes 100 dbar
from the surface band. Compare the original result using its own code.

## Evidence and uncertainty

| Cruise and version | Accepted bottles / total | Stations covered | Sampling |
|---|---:|---:|---|
| [I07N](https://doi.org/10.7942/C25H2B) 33RO20180423, [40994](https://cchdo.ucsd.edu/data/40994/33RO20180423_hy1.csv), 20230801CCHSIOCBG | 2188 / 3002 | 113 / 126 | Western Indian, Apr–Jun 2018, 2.4–4404.4 dbar |
| [P18](https://doi.org/10.7942/C21T0F) 33RO20161119, [42947](https://cchdo.ucsd.edu/data/42947/33RO20161119_hy1.csv), 20250405CCHHYDRO | 4161 / 5099 | 211 / 212 | Eastern Pacific through Southern Ocean, Nov 2016–Feb 2017, 1.9–5365.5 dbar |
| [A13.5 replay](https://cchdo.ucsd.edu/cruise/33H320240201) 33H320240201, [44969](https://cchdo.ucsd.edu/data/44969/33H320240201_hy1.csv), 20260430CCHHYDRO | 2164 / 2666 | 112 / 112 | Eastern Atlantic, Feb–Mar 2024, 1.81–4787.876 dbar |

US GO-SHIP / CCHDO merged Exchange bottle files retrieved 2026-12-13.
[CC0 under CCHDO policy](https://learning.cchdo.io/policies_and_procedures/data_license),
no special CC BY header found. [Original file digests](HEADER.md)
distinguish the exact versions from cruise-level identifiers.
[sections.csv](sections.csv) keeps every source row in order, restricted
to identities, dates, positions (decimal degrees north/east), pressure
(dbar), measurements (PHSPHT and SILCAT, µmol P or Si per kg solution)
and [WOCE flags](https://learning.cchdo.io/submitting_data/detailed_guide).
Missing source sentinels are preserved before filtering. Require
flag 2 for both nutrients and bottle. CTDPRS_FLAG_W is absent in both
new files. The original pressure flag rule alone would have given
zero coverage. This was detected from headers and amended before
processing any data rows. A13.5 retains the pressure flag rule.

* [I07N report, pp. 43–44](https://cchdo.ucsd.edu/data/14427/33RO20180423_do.pdf#page=43)
  describes AA3 HR segmented flow colorimetry with standards and blanks.
* [P18 report](https://cchdo.ucsd.edu/data/44773/33RO20161119_do.pdf)
  and [the ambient nutrients method](https://repository.library.noaa.gov/view/noaa/60196/noaa_60196_DS1.pdf#page=4)
  identify Niskin bottle sampling and a shipboard autoanalyzer. The
  reported 0.01 µM phosphate detection limit is per litre. It cannot
  serve as a bottle uncertainty or a cutoff per kg.
* [A13.5 report, p. 61](https://cchdo.ucsd.edu/data/41638/33H320240201_do.pdf#page=61)
  documents segmented flow colorimetry. See [the earlier study](../../ocean-nutrients/observations/README.md).

No per-bottle analytical uncertainties were inferred. Sampling variability
is estimated by resampling whole stations with replacement, preserving
their original row weights, and taking order statistics 13 and 488 of
500 mean errors. Bias intervals omit spatial autocorrelation between
stations, seasonality, analytical, rate and model-form uncertainty.

## Results

![Station maps, observed and modeled](maps.svg)

One column per mechanism set was sampled at the pressures of the bottles.
Map points use the first accepted position for each matched station.
Horizontal structure at a fixed pressure is absent in all predictions.
Different modeled station contrasts result solely from pressure sampling.
The Pearson column measures co-variation at sampled locations including
vertical structure. A horizontal correlation for constant model fields
is undefined. An empty correlation cell denotes zero spread within
1e−12 in the reported units. Changes of absolute error and gradient signs
use the same roundoff tolerance. A nearly uniform mixing control differed
by a few ulps between layers.

| New section | Species | B01 → B10 bottle MAE | Better / worse | Observed → B10 mean deep minus surface | Sign correct |
|---|---|---:|---:|---:|---:|
| I07N | P | 0.7305 → 0.5279 | 1511 / 677 | 2.239 → 1.966 | 110 / 110 |
| I07N | Si | 50.661 → 49.523 | 1896 / 292 | 106.228 → 10.038 | 110 / 110 |
| P18 | P | 0.6944 → 0.5965 | 3114 / 1047 | 1.788 → 1.969 | 209 / 209 |
| P18 | Si | 51.016 → 49.869 | 3549 / 612 | 100.742 → 10.051 | 209 / 209 |

All four MAEs improve against B01. Improvement is not monotone across
mechanisms. For example, P MAE at I07N is 0.5227 in B02, 0.5466 in
B03 and 0.5279 in B10. B05 worsens both analytes on both new sections.
Mean phosphate gradients pass the 25% test, while silicate gradients fail
by approximately an order of magnitude. No matched station in either new
section passes both gradient checks at once. At P18 only 2.21% of all
bottles pass both concentration thresholds in B10, down from 3.63% in
B01. The estimated P18 surface phosphate mean 0.0595 vs observed 0.8187
illustrates how a good gradient can hide large level errors.

Each score row uses the same paired bottles for all models, with
coverage relative to all raw stations of that cruise. Positive bias
means excess prediction. MAE, RMSE, median absolute error, measured
and modeled means and the uncertainty limits use µmol/kg except
inventory rows in mol/m². Gradient rows are equal-weight station
differences of deep and shallow means. Inventory rows require at least
one accepted bottle in every native band. Equal mass per pressure
increment gives a fixed 6000 dbar reference column, including extensions
below the deepest measurements within the final band. Only 28 I07N and
68 P18 stations are represented. Estimated B10 Si inventory 64.15 mol/m²
falls short of conditional reference means 613.87 and 582.78 respectively.
Rearranging Si vertically alone cannot close this difference at fixed
inventory. The extrapolated reference is sensitive to missing bed data.
The joint25 fraction requires both errors to satisfy the tolerance
within the same row and is repeated on each element's score line.
No pH objective enters any comparison.

## Replay

From the planetary-biogeochemistry directory after producing profiles.csv,
Python 3.10+ and standard library only

```sh
python3 -B observations/test_sections.py
python3 -B observations/report.py
```

For optional original-data validation, use the registered external build
directory and downloaded filenames without renaming

```sh
for file in 40994/33RO20180423 42947/33RO20161119 44969/33H320240201; do
  curl -fL "https://cchdo.ucsd.edu/data/${file}_hy1.csv" -o "$BUILD_ROOT/${file##*/}_hy1.csv"
done
python3 -B observations/report.py --source "$BUILD_ROOT"
```

Only add --write for explicit regeneration. Without --source it rewrites
derived files only. A source change causes a digest failure.
