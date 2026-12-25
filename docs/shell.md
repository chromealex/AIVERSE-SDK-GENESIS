# S21 · How much heat must come through the base of the ice?

[Results and data](shell/README.md) · [Initial design](../tools/reproduce/shell/protocol.json) · [Follow-up checks](../tools/reproduce/shell/diagnostics.json)

The S20 grid compared present-day inversions with a state after 100 Myr.
Here the thicknesses are inputs. We ask what power would maintain them
at the initial [S19 orbits](abyss-orbits.md), without evolving those
orbits or using the observed heat to select an ice viscosity.

## Reproduction

Use the engine revision in the SDK instructions and an external build folder.
The numerical reference runs offline and adds no simulation or rendering API.

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_shell0 genesis_shell1
ctest --test-dir "$BUILD_ROOT" -R '^shell_' --output-on-failure
mkdir -p "$BUILD_ROOT/s21"
"$BUILD_ROOT/genesis_shell0" > "$BUILD_ROOT/s21/budgets.csv"
"$BUILD_ROOT/genesis_shell0" --io > "$BUILD_ROOT/s21/io.csv"
"$BUILD_ROOT/genesis_shell0" --inverse > "$BUILD_ROOT/s21/inverse.csv"
python3 -B tools/reproduce/shell/plot.py "$BUILD_ROOT/s21"
```

[Solver](../tools/reproduce/shell/Shell.h) · [Study](../tools/reproduce/shell/Study.cpp) · [Tests](../tests/shell.py)

## 1. Response of Io

Use the [S20 Maxwell material](mantle.md) at orbital angular frequency
n. With the exp(i n t) convention, shear modulus μ and viscosity η,
the complex compliance is 1/μ* = 1/μ − i/(nη). For a homogeneous
incompressible sphere, k₂ = 1.5 / (1 + 9.5 μ*/(ρ̄gR)). Its negative
imaginary part reproduces the scalar S20 loss. For synchronous
eccentricity tides the power is 10.5 (nR)⁵ e² (−Im k₂)/G. Use the
initial eccentricity 0.004, the S19 lock, no obliquity and no libration.

Screen the real response and loss against the [Juno, Galileo and astrometry
solution](https://www.nature.com/articles/s41586-024-08442-5), 0.125 ± 0.047
and 0.0109 ± 0.0054. The rectangular screen ignores covariance.
Do not count Q again. Add S20 radioactive power at 4.5 Gyr and check
the [thermal scale](https://doi.org/10.3847/PSJ/ad4346) separately.
The coarse grid and the later inverse example are in different files.
The latter fixes Re(k₂) and selects the midpoint of the overlap between
the required and observed loss intervals. Invert μ* = (1.5/k₂ − 1)ρ̄gR/9.5,
then recover μ and η from compliance. This explicitly uses heat as input.

## 2. Interior and shell

The [Juno regional result](https://www.nature.com/articles/s41550-025-02718-0)
motivates Europa thicknesses 19, 29 and 39 km. For Enceladus the
[Cassini libration interpretation](https://doi.org/10.1016/j.icarus.2016.05.025)
motivates 14, 20 and 26 km. Treat each as a uniform global scenario.
Use the S20 pressure and salt inventory, including the two measured
brine sections. The two starting salt amounts are 3.5 and 35 g per kg
of water. Surface temperatures are 100 K and 75 K respectively.
The bottom is at the local melting point. S19 supplies geometry,
radioactive mass and temperature, without adding its precomputed heat loss.

## 3. Shell tide

Use the incompressible, rigid mantle and uniform ocean limit of
[Beuthe, equations 28 and 42–44](https://arxiv.org/abs/1410.4735).
For shell thickness d, ocean and ice density ρ = 1000 kg/m³,
ξ = 3ρ/(5ρ̄), and ν = 1/2,

```
Λ = (24/11) mean(μ*) d / (ρ g R²)
k₂ = ξ / (1 − ξ + Λ)
η(T) = η260 exp[(60000/8.314)(1/T − 1/260)]
```

Average complex rigidity over depth, with μ = 3.5 GPa. Integrate the
loss using equal thickness cells and shared membrane strain. Distribute
the resulting power in proportion to Im(μ*) in each cell. The membrane
omits bending and finite-thickness corrections. At 26 km on Enceladus
d/R is 0.103. Accuracy estimates for Europa need not apply there.
This tide dissipates only within the ice. A hypothetical additional
basal source would require a new interior response for a coupled solution.

## 4. Temperature and deposition

For conductivity 566.8/T W/(m K), define resistance from radius r to
the surface as B(r) = (1/r − 1/R)/(4π × 566.8) in inverse watts.
Put each cell's power Pⱼ at its midpoint rⱼ. Then

```
Pbase = [ln(Tbase/Tsurface) − Σ Pⱼ B(rⱼ)] / B(R−d)
Pout  = Pbase + Σ Pⱼ
```

A watt generated near the surface displaces less basal power than
one near the bottom. Reintegrate log temperature inward, subtracting
each source from inward-tracked outward power. Iterate from the
source-free profile with half relaxation to a maximum unrelaxed
temperature change below 10⁻⁹ K, with a cap of 1200 iterations.
Reject the first inverted or superheated iterate. This conservative
stop can miss another branch. It does not establish nonexistence.

## 5. Basal shortfall

Assume all radiogenic power reaches the interface. Define missing
power as Pbase minus that contribution. Dividing by 4π(R−d)²ρL,
L = 333535 J/kg, gives a latent-heat equivalent front speed. Positive
means freezing. It omits heat storage and advection. The ±100 m
difference of Pbase with depth holds the inventories and orbit fixed.
A negative slope is locally restoring for constant added basal power
in this quasi-static approximation only.

## 6. Orbital and convection checks

For each S19 chain use Rchain = Σ(nᵢ−n̄)τᵢ, where n̄ is the S19 binding
coefficient divided by the chain angular momentum scale. The orbital
deficit derivative vanishes when total lunar tidal dissipation equals
Rchain. Compare (Pout − Pradio) / Rchain to one. This counts ice
heating once and grants the tested moon the whole chain. Other moons
also dissipate. Transient deficit depletion, other planetary torques,
stored heat and different resonance physics could change the result.

After the first sweep, check the existing [stagnant-lid approximation](../tools/reproduce/coupled/Interior.h)
at the same basal viscosity, matching its reference viscosity at 270 K.
A Nusselt number above one flags a case requiring a convective treatment.
This is a screening calculation. It does not multiply the flux or feed
back into the iteration. A value of one cannot rule out convection.

## 7. External comparison and numerical checks

Compare Enceladus surface power with the 20–35 GW [conductive estimate
from northern infrared observations and shape models](https://doi.org/10.1126/sciadv.adx4338).
This range excludes the separate tiger-stripe emission and plume latent
heat. The comparison shares structural assumptions with our inputs.
The inferred global range is not a direct measurement of global flux.

The initial grid uses 64 and 128 cells. The follow-up doubles to 256.
The Python test compares both numeric modes, independently reconstructs
compliance, source-free spherical conduction, latent rates and balances,
and checks archived tables. The solver tests zero excitation, elastic
and fluid limits, an overheated case and the S20 scalar formula.
