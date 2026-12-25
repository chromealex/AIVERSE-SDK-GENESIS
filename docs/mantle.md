# Science S20 · Ice circulation and dark-ocean budgets

[Results, controls and archive](mantle/README.md) · [Initial design](../tools/reproduce/mantle/protocol.json) · [Diagnostic additions](../tools/reproduce/mantle/diagnostics.json)

The optional native reference extends [S19](abyss.md) for a 100 Myr
sensitivity experiment. The computations are offline, exempt from the
engine GPU twin requirement. There is no new runtime API or life classifier.

## Reproduce

From the SDK checkout with the pinned engine and an external build folder:

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_mantle0 genesis_mantle1
ctest --test-dir "$BUILD_ROOT" -R '^mantle_' --output-on-failure
python3 -B tools/reproduce/mantle/infer.py "$BUILD_ROOT/genesis_mantle0" "$BUILD_ROOT/experiment"
python3 -B tools/reproduce/mantle/plot.py "$BUILD_ROOT/experiment"
```

These are single-configuration paths. Both numeric modes use the same
double precision reference. With no arguments the native CLI writes
the grid. `--flow` produces the local refinement suite, `--volume` the
velocity fields and `--verify` internal checks. No external data download.

## 1 · Rheology at the orbital frequency

[Model.h](../tools/reproduce/mantle/Model.h) uses the homogeneous
[Maxwell response](https://academic.oup.com/mnras/article/457/2/1233/967500)
in the existing [S19 secular equations](abyss-orbits.md). For radius R,
mean density ρ, gravity g, shear modulus μ and orbital angular frequency n,

```
A = 19 μ / (2 ρ g R)
x = n η / μ
−Im(k₂) = 1.5 A x / (1 + (1 + A)² x²)
```

The loss replaces 0.01 in each body's tidal power before the orbital
step, including the initial epoch. It is constant within that step. The
frequency power law in the orbital solver is retained. The energy comes
from orbits and planetary spin, with the original imposed locks. Io uses
50 GPa and η = 1, 3 or 10 × 10¹⁵ Pa s. All icy bodies share a 3.5 GPa
effective rigidity and a common η at 260 K of 10¹⁴, 10¹⁵ or 10¹⁶ Pa s.
Multiply by exp[(60000/8.314)(1/T − 1/260)] with T at the shell base
floored at 180 K. Dione closes the resonance with T held at 260 K.
This is one effective material. Layers still divide heat as in S19.
It cannot distinguish a soft mantle from local flexure in the shell.

## 2–3 · Ice convection and ocean currents

[Flow.h](../tools/reproduce/mantle/Flow.h) resolves three velocity
components in a local unit box per existing layer of case 18. The box
has periodic sides, impermeable free-slip top and bottom, a cold roof
and a unit mean basal heat flux modulated by 1 + 0.8 cos(2πx) cos(2πy).
Initial θ = 1 − z. Use the infinite-Prandtl
[Boussinesq approximation](https://web.math.princeton.edu/~const/nwF.pdf).
The velocity is the double curl of ψ times the vertical unit vector.
Solve (−∇²)² ψ = Ra θ on vertical faces. Horizontal Hartley transforms
and two vertical tridiagonal solves impose zero ψ and Laplacian there
at both boundaries. This construction cancels face divergence exactly
in real arithmetic. The temperature equation is conservative, explicit,
upwind in advection, centred in diffusion with a per-step stability bound.

Depth H and mean incident heat flux F come from the column endpoint.
F is rocky plus ocean heating divided by surface area, an imposed
through-flux proxy even above deep ice. Depth, diffusion time H²/κ,
velocity κ/H and temperature contrast FH/k set the units, where κ is
thermal diffusivity and k conductivity. Specified Ra = 3000 for ice
and 6000 for ocean are dimensionless tests. The standalone patterns
therefore coincide for different moons at equal Ra. The integrated
column still uses its S19 heat loss, with no second withdrawal.
The local runs stop at 0.03 diffusion times on 8³, 12³ and 16³ grids,
with a second run halving the allowed step. Ra = 0 disables circulation.
Vertical power density is the mean face flux, recorded both upwind and
centred. The difference measures numerical diffusion.

The additional Europa volume uses the 16³ finer-time calculation,
passing the spatial variation of ocean heat loss into the ice once
after normalizing its mean. Cell x,y,z locations are (index+0.5)/16.
The two units of time differ. These local solutions omit rotation,
salinity gradients, turbulent mixing and lateral variations in viscosity.
They cannot predict a global current map or a time to cross the shell.

## 4 · Experimental liquidus sections

[Oakes et al. (1990)](https://doi.org/10.1016/0016-7037%2890%2990356-P),
[tabulation 2.25](https://geomuseu.ist.utl.pt/BIMineral/Bibliografia%20Mineral%20BI/Handbook%20of%20Lithium%20and%20Natural%20Calcium%20Chloride/sdarticle3.pdf#page=158)
give measured freezing depressions for NaCl–CaCl₂–H₂O. Interpolate
selected points along two sections (NaCl mass fraction of dry salts
0.195 and 0.593). Salt input is 3.5 or 15 g per kg water inventory.
For g grams per kg liquid water, use 100g/(1000+g) weight percent of
solution. The common limit is 18 wt%. Excess salt is sequestered, and
its peak fraction is recorded, including 100% in a solid column.
The [S19 ocean solver](../tools/reproduce/abyss/Ocean.h) accepts an
optional curve. Its default remains unchanged. The low-pressure
temperature shift is uniform along the pressure profile, so it cancels
from the deep ice intersection at fixed lid thickness. This is not a
phase diagram for high-pressure hydrates. Beyond the data there is no
extrapolation of the liquidus or prediction of specific precipitates.

## 5–6 · Transport and reactions without oxygen

[High-pressure salty ice](https://doi.org/10.1038/s41467-022-30796-5)
motivates a transfer test. Where a basal barrier exists, 1% of a
hypothetical reducing-equivalent supply enters storage. Its release
constant is 0.01 m/yr divided by barrier thickness (minimum 1 m), zero
when dry. A competing sink removes 10⁻⁷ per year. The step integrates
constant input and both first-order rates analytically. The tracer is
in moles of H₂ equivalent. No specific permeability of hydrogen or
bottom liquid layer is inferred. The source behind basal ice uses 10%
of rock power divided by 420 kJ/kg to scale a hypothetical fluid rate.
At direct contact the S19 circulation rate applies instead. In both
cases the donor content is an external 0.001 mol/kg. Direct and delayed
sources share no input. This scenario transfers tracer, not heat.

[Enceladus plume hydrogen](https://doi.org/10.1126/science.aai8703)
motivates a CO₂ reduction bound with four H₂ per methane. CO₂ is
supplied independently at 0.001 mol/kg times the equivalent fluid rate.
The 30 kJ/mol affinity is a scenario, not an observed composition.
A second [sulfate reduction](https://doi.org/10.1029/2002JE001966)
scenario allocates up to half of the same hydrogen to sulfate first
(0.0001 mol/kg, four H₂, 40 kJ/mol sulfate), then the remainder to
methane. These two scenarios are alternatives. Never add their energies.
The CSV reports end rates, cumulative joules and time with positive
primary power. No ambient oxygen, organisms, conversion to biomass or
habitability threshold enters the estimate.

## 7 · What the data can constrain

[Inference script](../tools/reproduce/mantle/infer.py) assigns each
of 36 cases equal prior mass. Weights are proportional to
exp(−0.5 Σ ((prediction−centre)/scale)²), normalized in log space.
The effective count is 1/Σw². Quantiles invert the discrete weighted
CDF. A single set of shared ice parameters couples the moons.
Both planned fits use initial [Io heat](https://doi.org/10.3847/PSJ/ad4346)
105 ± 12 TW and the [Juno Europa](https://www.nature.com/articles/s41550-025-02718-0)
regional interpretation of 29 ± 10 km. One uses
[Cassini libration](https://doi.org/10.1016/j.icarus.2016.05.025)
20 ± 6 km and scores [Galileo Callisto](https://doi.org/10.1029/2025GL120812)
10–120 km separately. The other uses Callisto 65 ± 55 km and holds
out Enceladus. After seeing the two results we added an exploratory
`all_four` comparison that keeps the Callisto term fixed while adding
Cassini. This makes each omission a single change from a common baseline.
It provides no independent test. Scales are modelling choices from S19 ranges, not
instrument likelihoods. Errors are treated as independent. Present
inversions compared with terminal thickness test only the scale
of a putative persistent state. They cannot validate a 100 Myr prediction.
