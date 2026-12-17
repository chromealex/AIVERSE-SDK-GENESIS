# S9 · Can a changing food web buffer an environmental shock?

[Results and data](feedback/README.md) · [Inheritance and isolation](feedback-traits.md) · [Feeding and migration](feedback-web.md) · [Design](../tools/reproduce/feedback/protocol.json) · [Addendum](../tools/reproduce/feedback/addendum.json)

The solar control retains the 10 g grazer lineage after 100 model years.
Both lineages disappear when inherited trait distributions are held fixed.
In the heated, oxygen-poor treatment both disappear within one year.
The two historical comparisons give **no robust evidence of extinction
selectivity**. The first apparent match changes sign when diets are
reassigned. The second comparison is a tie.

This is an offline reference experiment. It leaves the live biosphere,
SDK API, engine, S8 and both paper exports unchanged. GPU-TWIN: exempt —
optional offline scalar calculations for a small number of water columns.

## Reproduce

Use the SDK checkout and pinned external engine described in [AGENTS.md](../AGENTS.md).
Set `BUILD_ROOT` to an external build directory. Choose a new output directory.

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_feedback0 genesis_feedback1 --parallel 2
ctest --test-dir "$BUILD_ROOT" -R '^feedback_([01]|parity)$' --output-on-failure
python3 -B tools/reproduce/feedback/report.py \
  "$BUILD_ROOT/genesis_feedback0" "$BUILD_ROOT/genesis_feedback1" \
  --out "$BUILD_ROOT/feedback-results"
```

The [driver](../tools/reproduce/feedback/report.py) checks the S8 archive
SHA-256 after newline normalization and runs the upstream S8 validator,
including the S6 and S7 provenance checks. Native `--verify` exercises
individual mechanisms. `--scan` uses four and eight steps per day.
`--refine` repeats the 20 cases at 16, 32, 64 and 128 steps per day.
The driver runs both binaries for every resolution and compares their CSV
output byte for byte before writing anything. Routine CTest reruns the
registered grid in both modes and audits all archived refinements.

## Initial conditions and interventions

The two 1 m² patches each have 1 m³ of water. At the end of day one of
[S8](persistence.md), take the eight-step solar state, including all
stocks, UV damage and irradiances. Copy it to both patches and reset the
diagnostic counters. Repeat the same initialization from the near and
Miller archives for those two light controls. The left patch receives
the full mean PAR, UVA and UVB. The right receives one quarter. Both use
12 hours of light at twice their mean and 12 hours of darkness. This
schedule assumes liquid water and adequate conditions for life regardless
of orbit. It omits heat loads and the short-wavelength radiation excluded
upstream. The resulting stocks cannot establish habitability.

The experiment runs for 36,500 local days. Each 365-day interval counts
as one opportunity for trait updating and migration. Survival and
reproduction within that interval remain continuous biomass flows.
Annual selection changes the distribution of 64 inherited profiles.
Annual exchange then moves animals and can carry inherited differences.
A local stock below one individual per hectare is lost. Count disappearance
of a founder only when both of its stocks reach zero. Recolonization does
not add founders. A reversible isolation candidate needs 20 consecutive
annual observations with both patches occupied, relative compatibility
at most 0.1 and effective gene flow at most 0.005. None met this criterion
at the final checkpoint. Contrasting synthetic selection in the unit test
does cross the threshold. It provides a check of the algorithm only.

| Case | Intervention relative to solar control |
|---|---|
| control, swapped | Assign the initially weak and strong trait profiles to 10 and 100 g consumers in either order. |
| warm, warm_swap | Add 8 K to local conditions and halve the oxygen equilibrium target for the first 3650 days. |
| dark, dark_swap | Multiply PAR and both UV bands by 0.001 for 365 days. |
| *_flip | Repeat each of those six cases with only initial diet reversed. |
| no_migration | Prevent animal exchange but retain shared air. |
| no_symbiosis | Remove microbial assistance, payment and enzyme costs. |
| algae_only | Allow only algal feeding. |
| fixed_traits | Skip selection and mutation. Both patches start with identical trait frequencies. |
| random_mating | Accept all profile pairings. |
| fixed_air | Keep atmospheric mixing ratios fixed while recording transfers. |
| near, miller | Change S8 source to the indicated orbit. |

## Water, air and climate

The [coupler](../tools/reproduce/feedback/Climate.h) advances both patches
against the same previous air state. Gases move first. Production, UV
damage and respiration follow S8 with an updated consumer network.
Reducers act before consumers. New detritus from deaths during this step
becomes available next step. Dissolved C, N and P limit photosynthesis.
The two patches share no nutrients directly except those carried by animals.
They exchange carbon indirectly through air.

For an interval h in days, dissolved C and oxygen relax toward their targets
by fractions 1 − exp(−h/30) and 1 − exp(−h/2), respectively. Write x and y
for atmospheric C and O₂ relative to their initial stocks. The initial air
contains 280 × 4.16 g C and 2.3 million g O₂ per m². These round numbers
represent an Earth-scale air column. All gases transferred into either
water column are removed from air using an area-weighted average.

* Target dissolved carbon is 24[1 + (x−1)/10] g C/m². The factor 10 is
  an illustrative linear buffer, inspired by the
  [Revelle factor](https://doi.org/10.1029/2008GB003407). Alkalinity,
  acidification and carbonate speciation are absent.
* The CO₂ feedback temperature relaxes over 365 days toward
  0.8 × 5.35 × ln(x) K. The logarithmic forcing follows
  [Myhre et al. (1998)](https://doi.org/10.1029/98GL01908).
  Sensitivity and response time are scenario parameters. Local ΔT adds
  the externally imposed anomaly when active.
* Target oxygen is 8y exp(−0.02 ΔT) g O₂/m² before the warm treatment's
  additional factor of 0.5. The direction follows the measured
  [temperature dependence of oxygen solubility](https://doi.org/10.4319/lo.1992.37.6.1307).
  The exponential approximation, exchange times and consumer uptake
  ceiling min(1, dissolved oxygen / 4 g m⁻³) are illustrative.
* The new temperature and gas inventories affect the next step's gas
  targets, consumer demand and thermal stress. O₂ changes through net
  organic production at 32/12 g O₂ per g C. In the fixed-air control
  external transfers still enter the conservation ledger.

At 128 steps per day the solar control ends at **279.821 ppm** and
−0.00274 K, with air oxygen up 1.344 g/m². Part of this exchange reflects
the initial S8 disequilibrium. With fixed air the small consumer ends at
0.06518 g C/m² averaged over the patches, versus 0.06539 with feedback.
This difference is smaller than the absolute resolution tolerance.
It establishes a working coupling without resolving a large climate effect.
The externally imposed 8 K anomaly is a separate input.

## Two historical checks

The [frozen rules](../tools/reproduce/feedback/protocol.json) and
[pre-run correction](../tools/reproduce/feedback/addendum.json) were
committed locally before calculating outcomes. The correction identifies
the end-Permian source as DOI **10.1130/G32230.1**, replacing the
transcription error in the original protocol. No measured extinction
fractions enter the model.

* [Clapham & Payne (2011), Fig. 1A](https://doi.org/10.1130/G32230.1)
  report elevated extinction risk for genera with poorly buffered
  respiratory physiology during the Changhsingian. Here hypoxia
  tolerance is a proxy for one part of that physiology. It reduces
  scarcity stress by construction. The test asks whether the whole
  lineage actually disappears more often after accounting for control
  losses. At day 3650 warming removes both low and both high placements.
  Control losses are zero and one respectively. Excess loss therefore
  favors the expected direction by 0.50 solely through the control.
  Reversing diet changes that difference to −0.50.
* [Ying et al. (2026)](https://doi.org/10.1038/s41586-026-10541-4)
  describe multiple energy pathways among surviving marine plankton
  at the K–Pg boundary. The proxy here is greater access to detritus.
  Day 365 solar stocks fall from 0.05891 and 0.01271 g C/m² in the
  matched control to 0.00217 and 0.00609 under darkness, respectively,
  for 10 and 100 g lineages in the original assignment. Both remain.
  The registered extinction contrast is zero with either diet assignment.
  Later losses cannot be substituted for that endpoint.

These comparisons test the sign of a modeled contrast. A pair of
hypothetical consumer lineages with swapped traits does not sample the
diversity of marine fossil genera or plankton. Exposure duration,
irradiance, heat, gas supply and body sizes are stylized. The model omits
dormancy, recolonization from outside, carbonate stress and direct impact
mortality. Matching a sign would give no estimate of the actual extinction
fraction or historical cause.

## Archive guide

Each row identifies a case, steps per day and elapsed day. Stocks, transfers
and integrated fluxes are g C/m² except oxygen (g O₂/m²), `error_n` and
`error_p` (g N and g P per m²). Air CO₂ is ppm. Temperatures give the
CO₂ feedback alone in K. `min_o2` and `max_abs_k` accumulate since the start.
Lowercase l/r suffixes identify patches. Other stocks and gross production,
respiration, microbial transfers and detritus eaten are area means.
`migrated` sums transferred grams C across both patches. `returns` counts
recolonizations. The two sets of trait frequencies and compatibility refer
to each original size after the last annual update. Empty patches retain
the last profile as bookkeeping. Flow is the larger of the two inherited
shares. Values before the first exchange use compatibility one and flow zero.
`mean_*` summarizes all end-of-step samples over the final ten years and is
−1 elsewhere. Tests require aggregate C, N, P and O₂ residuals under 10⁻⁶
g/m². The observed largest residual was 9 × 10⁻¹⁰.

All 20 original and sensitivity cases missed the final stock tolerance
of 0.01 g C/m² at four versus eight steps per day. All met it at 32 versus
64 and again at 64 versus 128. Ten-year averaging showed comparable errors.
The discrepancy thus includes systematic time discretization. Founder
survival agreed across all final time steps. See the [complete step
table](feedback/steps.csv) for each case.
