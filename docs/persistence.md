# S8 · What persists when the stocks can change?

[Results](persistence/README.md) · [Nutrient recycling](persistence-nutrients.md) · [Competition and stress](persistence-animals.md) · [Protocol](../tools/reproduce/persistence/protocol.json)

At the near orbit, the 10 g grazer group persisted for **730,000 local
days** and the 100 g group disappeared. At the finest tested resolution,
a pulse that killed 90% of algae and grazers halfway through the run left
the smaller group about 47.5 model years from recovery. Algae crossed the
same recovery threshold in 3.34 days. The large group had already disappeared.

These are results of a closed nutrient experiment with prescribed light and
stress. It assumes a stable body of liquid water throughout. It cannot
establish whether life, an atmosphere, or the prescribed temperatures and
radiation environment would persist on either orbit.

## What changed since S7?

[S7](production.md) asked how many resting animals the assumed daily
production could maintain. Here the starting biomass changes through
production, mortality, feeding, respiration and recycling. A grazer must
produce enough offspring to replace losses. A positive S7 ceiling does
not imply that any population will persist.

The generator checks both input hashes and reuses the S6 and S7 schemas.
All patches use 1 m depth and a prescribed 300 DU ozone-only column with
resolved 280–400 nm UV and 400–700 nm photons. The [S6 archive](absorption/scan.csv)
supplies UVB and UVA. The [S7 archive](production/scan.csv) supplies PAR,
starting algal biomass, a respiration rate per gram at that initial stock,
and the two initial unstressed production checks. No unresolved spectral
interval is substituted for these bands. Other bands, including the dominant
shortwave flux at Miller, do not enter the calculation.

The [fixed design](../tools/reproduce/persistence/protocol.json) was
committed as `ff024bb9a03c618a5fdfcea8d8591b518d8ae805`.
All controls start with the same dissolved C, N and P unless specified.
An omitted grazer is removed from the initial inventory. Consequently the
single-group and animal-free runs change both initial organic mass and
competition. They are conditional comparisons.

| Case | Difference from near |
|---|---|
| near | S6 radius 1.00057, half-day light at twice mean irradiance |
| solar, miller | Substitute the solar blackbody or the S6 Miller sky |
| steady | Constant light and UV at the same daily total |
| shield | Zero input to the UV response with unchanged PAR |
| no_grazers, single | Omit both grazers or only the 100 g group |
| low_n, low_p | Start with one tenth of the dissolved N or P |
| slow_decay | Reduce the detritus processing rate to 20% |
| no_exchange | Remove external oxygen exchange |
| shock | At year 1000 transfer 90% of living algae and grazer C to detritus |

## One step of the model

Each patch contains 1 m³ of water per m². One local day is 86,400 seconds.
A model generation is defined as 365 days for the reporting clock only.
The [integrator](../tools/reproduce/persistence/Cycle.h) applies forcing
that is constant within each step. The artificial light schedule gives
no information about a real rotation period.

1. Update the [UV damage and repair state](persistence-animals.md). At
   algal biomass B in g C/m², the intercepted photon fraction is 1−0.75ᴮ.
   Dividing by 0.25 B gives a per-unit correction for the [S7 response](production-plants.md).
   The starting B = 1 recovers the S7 fraction. Apply the retained
   photosynthetic fraction. Withdraw dissolved C, N and P together at the
   common stoichiometry, limiting fixation to the available inventory.
2. Compute the oxygen requests of algae, both grazers and decomposers
   from the same pre-feeding stocks. Allocate one common fraction of
   their requests, including oxygen supplied by this step's photosynthesis.
   Decomposers process only existing [detritus](persistence-nutrients.md).
3. Algae respire throughout the cycle and transfer 10% of starting algal
   carbon per day to detritus. Both animal groups claim food simultaneously
   from the updated algae. Assimilated carbon in excess of respiration
   forms offspring. Oxidized carbon returns to the dissolved pools.
   Unassimilated carbon and deaths enter detritus. Tissue oxidation is
   recorded separately so mortality never spends the same carbon twice.
4. Update oxygen and the external exchange ledger. Check the nonnegative
   state every step. At each sample verify C, N, P, O₂, integrated
   production and both demographic budgets to 10⁻⁶ g/m². Long sums of
   carbon flows use compensated addition. The largest sampled elemental
   or oxygen residual across both archives was below 3.52×10⁻⁸ g/m².

### Oxygen through the night

Following the mass balance of the [USGS diel oxygen method](https://pubs.usgs.gov/twri/05a04-1977/report.pdf#page=281),
we separate metabolic sources and sinks from exchange. The imposed
8 mg/L reference and 0.5/day exchange rate are scenarios. They are
independent of the spectral gas column and do not predict solubility.
For step duration h in days and realized net biological carbon increment
ΔC, oxygen in this volume obeys the following equations.

```text
dO/dt = (32/12) ΔC/h + k (8 − O)
q = (1 − exp(−k h))/(k h)      with q = 1 when k = 0
O₁ = O₀ + q [(32/12) ΔC + k h (8 − O₀)]
```

The realized respiratory fraction keeps O₁ nonnegative. At constant
forcing oxygen is monotone within each step, so the two endpoints
determine its minimum. Time below 5 mg/L uses the analytic crossing time,
with linear interpolation at k = 0. The calculation records separate
dark-interval minima. None of the sampled runs crossed 5 mg/L. The lowest
value after the imposed mortality pulse was 6.94 mg/L at 64 steps/day.
The animal losses in this grid therefore cannot be attributed to an oxygen
shortfall.

## Why did the solar control lose both groups?

The unweighted UVA plus UVB flux in the solar case is 25.01 W/m² compared
with 16.91 W/m² at the near orbit. Here all UV joules receive the same
arbitrary weight. Higher PAR cannot make photosynthesis increase indefinitely.
The [saturating response](https://doi.org/10.4319/lo.1976.21.4.0540)
and finite nutrients constrain new food. The imposed UV response also
reduces feeding and increases mortality.

In the first solar year at 64 steps/day the 10 g group allocated 0.0716
g C/m² to offspring and lost 0.0991 through mortality. The 100 g group
allocated 0.0436 and lost 0.0858. An extra diagnostic, `solar_shield`,
disabled the UV response at unchanged PAR. The 10 g group then allocated
0.314 and lost 0.163 in the first year and persisted through the full run.
The larger group still disappeared by year 9.86. This sensitivity to an
uncalibrated UV law, an ideal solar spectrum and a shared pool of food
precludes a real-world inference about survival on Earth.

## Reading the trajectories

The [main archive](persistence/scan.csv) has 12 scenarios at 4 and 8 steps
per day. The last 500 years give a common comparison window. The
[predeclared step test](persistence/steps.csv) compares four means using
the finer value with a floor of 0.001, and requires identical survivor
sets. Five cases exceeded 5% on mean 10 g carbon. The result is sensitive
to when recycling and grazing become available within a cycle. The
[additional runs](persistence/refined.csv) use 16, 32 and 64 steps per day
for solar, near, Miller and all the cases outside the original tolerance.
Near changed by 32.67% from 4 to 8 and by 2.92% from 32 to 64.
All five cases now pass the comparison between 32 and 64 steps. The
largest remaining change in the small grazer mean is 4.58% in the
single-grazer run. A pass on the means gives no error bound for extinction
or recovery time.

Stocks and cumulative births, deaths and catabolism use g C/m². Instantaneous
densities divide group carbon by 1 g for the small grazer or 10 g for the
large one. Turnover sums offspring carbon divided by parent carbon each
step. At the finest near-orbit resolution the small group generated 576.08
g C/m² in offspring, equivalent to 2247.1 cumulative replacements of its
varying parent stock. This statistic cannot identify individual genealogical
generations or establish adaptive evolution.

The CSV uses local days for observation time and span. Mean stocks and
daily rates refer to the interval since the preceding sample. Cumulative
flows start at day zero. Dissolved C, N and P and organic carbon stocks
are g element/m². Oxygen is mg/L, numerically equal to g O₂/m² here.
Exchange is positive inward. A night minimum of −1 denotes continuous
forcing. Disappearance time −1 means still present and 0 means omitted.
Recovery time −1 means not reached or no pulse yet, and −2 means already
absent when the pulse occurred. Recovery is the first return to 90% of
the pre-pulse stock. We do not require a sustained crossing. No migration,
stochastic survival, speciation, selection or recolonization is included.

## Reproduce

Use the SDK engine pin, an external Release build directory and a fresh
destination for the report. The native `--verify` checks exercise component
controls. The generator supplies the validated spectra to `--scan` and
`--refine` over standard input. Both SDK modes must agree byte for byte
on the same host.

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_persistence0 genesis_persistence1 --parallel 2
python3 -B tools/reproduce/persistence/report.py "$BUILD_ROOT/genesis_persistence0" "$BUILD_ROOT/genesis_persistence1" --out "$BUILD_ROOT/persistence-results"
ctest --test-dir "$BUILD_ROOT" -R '^persistence_' --output-on-failure
```
