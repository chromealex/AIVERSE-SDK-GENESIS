# S10b · Radiation and thermal storage under multiple stars

[Results](multiple/README.md) · [Dynamics](multiple-orbits.md) · [Spectra and shadows](multiple-light.md) · [Protocol](../tools/reproduce/multiple/protocol.json)

The [Kepler-16](https://doi.org/10.1126/science.1210923) test particle
receives an average **438.47 W/m²**. It passes the spectral radiation
screen during **91.66%** of the ten-year trajectory. The simple
radiative model yields 214.09–220.49 K with the smaller heat capacity.
These diagnostics make different assumptions about atmospheric warming.
Neither value establishes surface liquid water.

## Run a custom system

Use the engine revision from [AGENTS.md](../AGENTS.md) and a separate build
directory. The example uses two stars and one massless object.

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_multiple0 genesis_multiple1 --parallel 2
"$BUILD_ROOT/genesis_multiple0" --custom < tools/reproduce/multiple/binary.txt
```

Change a copy of the [sample](../tools/reproduce/multiple/binary.txt).
Each number uses a decimal point. Supply whitespace-separated values
on standard input in this order.

```text
2 960 0.010416666666666666 24
1.0 1.0 5772  -2.025 0 0  0 -0.003682858 0
0.6 0.6 4200   3.375 0 0  0  0.006138096 0
-1.025 0 0  0  0.013519241 0
```

1. Number of stars (1 to 3), integration step count, step duration in
   days, output stride in steps. This sample covers ten days with a
   15-minute integration step and six-hour output.
2. One row for each star, in order. Supply mass in solar masses, radius
   in solar radii, effective temperature in K, three Cartesian position
   components in AU and three velocity components in AU/day.
3. For the massless object provide only the three position and three
   velocity components in the same inertial frame at the same epoch.
   Offset systems and inclined orbits are allowed.

Input limits are 1 to 4,000,000 steps, 0 < step ≤ 1 day and a stride
from 1 through the step count. The integer number of complete output
intervals must be at most 100,000. Star temperature must be 2600–7200 K
for the spectral fits. Photospheres must remain disjoint and the object
must stay outside them. The integrator rejects poorly resolved
encounters. Halve the step and double the step count and stride to
test convergence at the original sample times. The user controls
physical plausibility and initial binding. No orbital fit is inferred
from arbitrary positions. Invalid data produce a nonzero exit without
a partial CSV.

The [sample output](multiple/custom.csv) starts at time zero and includes
the last step. Rows with `star=1,2,3` give each star's distance from the
object, unblocked fraction, bolometric and UV flux in W/m², PAR photons
per m² per second and relative inner and outer spectral contributions.
The `star=0` row gives their sums and the temperature and production
diagnostics. Flux is normal to each incident direction. The thermal model
uses the global mean. Object coordinates use the supplied frame.
`r_au` measures distance to the first star in custom mode. For the
built-in P case it measures distance to the stellar barycentre.

## Replay the four reference trajectories

```sh
ctest --test-dir "$BUILD_ROOT" -R '^multiple_([01]|parity)$' --output-on-failure
python3 -B tools/reproduce/multiple/report.py \
  "$BUILD_ROOT/genesis_multiple0" "$BUILD_ROOT/genesis_multiple1" \
  --out "$BUILD_ROOT/multiple-results"
```

Choose a fresh output directory. Both numeric modes replay all cases.
Native `--scan` covers the solar control, a circumprimary S orbit,
a circumbinary P orbit with Kepler-16 parameters and a hierarchical
triple. It integrates 3652.5 days at 96 and 192 steps per day.
`--series` saves the finer run every 30 days, at the end and on
changes in the eclipse flag. Statistics use every step with trapezoidal
weights. Counting episodes includes an eclipse in progress at launch.
An episode starts when any star loses more than 10⁻¹⁰ of its visible
fraction and ends when all are visible again. Brief events can fall
between samples. Custom series follow the requested stride.

The [Holman–Wiegert fits](https://arxiv.org/abs/astro-ph/9809315)
put the S critical radius at 1.687 AU and the P critical radius at
0.646 AU. The S maximum is 1.004 AU and P minimum is 0.654 AU in the
finer run. These are empirical screens for specific orbital assumptions.
A short integration alone cannot establish long-term stability, especially
for the triple. The observed Kepler-16 planet is a giant. This experiment
uses its approximate initial orbital scale with a massless object and
assumed radiative properties.

## Heat and light

Following the variable-irradiation question studied by
[Haqq-Misra et al.](https://arxiv.org/abs/1911.05577), compare the
instantaneous radiative equilibrium and the equilibrium at mean flux to
two idealized surfaces with thermal memory. The [implementation](../tools/reproduce/multiple/Thermal.h)
uses a constant albedo 0.30, emissivity 0.61 and areal capacity C of
10⁷ or 2×10⁸ J m⁻² K⁻¹.

```text
C dT/dt = 0.70 F(t) / 4 − 0.61 σ T⁴
```

Start both surfaces at the equilibrium temperature for mean flux over
the requested interval. Average incoming flux between adjacent samples
and use the end temperature for outgoing radiation. Solve the resulting
implicit equation by Newton iteration. This initialization uses the
whole interval in advance. A different duration can change even the
first temperature. The two capacities illustrate short and long thermal
memory. The model has no atmospheric transport, climate-dependent
greenhouse effect, ice or clouds.

The independent radiation screen combines temperature-dependent
contributions as in [Müller and Haghighipour (2014)](https://arxiv.org/abs/1401.0601).
Both inner ≤1 and outer ≥1 must hold. The screen does not determine the
thermal model parameters. S7 supplies a saturating carbon fixation
curve using total PAR divided by four at unit nutrients, assuming no
optical losses. Applying it before averaging gives 1.80864 g C/m²/day
on the P trajectory versus 1.81612 at the mean photon flux. This is a
light-only potential under artificial growth conditions.

GPU-TWIN: exempt — optional offline reference calculation. The experiment
adds no live SDK command or public response field.
