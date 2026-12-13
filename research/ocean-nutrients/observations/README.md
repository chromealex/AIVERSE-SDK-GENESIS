# A13.5 · Observed vertical contrasts and laboratory pH

US GO-SHIP / CCHDO, Atlantic cruise [33H320240201](https://cchdo.ucsd.edu/cruise/33H320240201),
1 February–23 March 2024. [Exchange bottle file 44969](https://cchdo.ucsd.edu/data/44969/33H320240201_hy1.csv),
merged product dated 30 April 2026, accessed 13 December 2026.
CC0 under the [CCHDO cruise policy](https://learning.cchdo.io/policies_and_procedures/data_license)
(no CC BY exception marked). The related R2R voyage DOI is not the bottle file identifier.
The direct file URL and SHA-256 in section.py identify this version. bottles.csv
retains all rows, with whitespace stripped and only the cruise-local key, needed
measurements and flags. No imputation. See [protocol](PROTOCOL.md).

The [cruise methods, p. 61](https://cchdo.ucsd.edu/data/41638/33H320240201_do.pdf#page=61)
describe segmented-flow colorimetry on a Seal AA3 HR for dissolved reactive
phosphate and silicic acid. PHSPHT and SILCAT are µmol P and Si per kg
of solution. These measurements do not identify free ions or all dissolved
organic or particulate species. [WOCE flag 2](https://learning.cchdo.io/submitting_data/detailed_guide)
is an acceptance filter, with no bottle-specific error bars inferred.
The [inorganic carbon report](https://cchdo.ucsd.edu/data/44748/GO-SHIP%2520A13.5%25202024%2520Inorganic%2520Carbon%2520Technical%2520Report.pdf)
describes the laboratory pH observations. Input TA and DIC are µmol/kg
solution (TA in charge equivalents), salinity PSS-78 and pressure dbar.

[Coverage](coverage.csv) records mutually exclusive first reasons. Of 2666
bottles, 2164 pass paired nutrient checks, including 921 between the bands.
[Band means](bands.csv) pool bottles equally for a section-level diagnostic.
These differ in weighting from [within-station contrasts](contrast.csv).
Both nutrients increase with depth at all 110 matched stations. Median
deep minus shallow differences are 1.401 and 42.175 µmol/kg respectively.
Carrying shallow station medians unchanged into deep water gives MAE
1.323 and 46.630 µmol/kg. This rules out that simple control here.
Water masses, season, uptake, mixing and remineralization are confounded.
Neither the section nor its means represent a planet-wide inventory.

On 1605 common bottles, supplying **measured** pairs reduces total-scale
pH MAE from 0.009937 to 0.007101 and worsens 406 individual residuals
([lab table](lab.csv)). These measurements test the SDK response and
show how informative a correct pair could be. They do not establish the
accuracy of a forward model or of in situ deep-water pH.

## Reproduce from repository root

Use an existing external BUILD_ROOT. No network is needed for routine tests.
Both modes reuse the SDK batch harness and its mass and charge checks.

```sh
obs=research/ocean-nutrients/observations
python3 -B "$obs/test_section.py"
for mode in 0 1; do
  c++ -Wall -Wextra -Werror -std=c++20 -O2 -DAIVERSE_NUMERIC_FLOAT=$mode -Isrc tests/OceanSamples.cpp -o "$BUILD_ROOT/samples$mode"
  python3 -B "$obs/section.py" "$BUILD_ROOT/samples$mode"
done
```

To audit source extraction with the original file, run

```sh
curl -fL https://cchdo.ucsd.edu/data/44969/33H320240201_hy1.csv -o "$BUILD_ROOT/33H320240201_hy1.csv"
python3 -B "$obs/section.py" "$BUILD_ROOT/samples0" --source "$BUILD_ROOT/33H320240201_hy1.csv"
```

Append `--write` to regenerate the tables. By default the check compares
serialized results exactly at ten decimal places, stricter than the protocol.
