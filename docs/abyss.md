# Science S19 · Dark ocean interfaces and satellite resonances

[Findings, diagram and data](abyss/README.md) · [Orbits and heating](abyss-orbits.md) ·
[Circulation and chemical energy](abyss-vents.md)

How long can a dark ocean receive both reducing material and oxidant?
S19 follows heat and water, direct contact with silicates, then a single
potential energy pathway. The pressure calculation allows basal ice to
cut off contact while retaining liquid higher in the column. The power
criterion measures environmental supply. No inhabitants, minimum ecosystem
size or origin of life are inferred.

## Reproduce

Use the engine revision from the SDK instructions, an external release
build and new output directories. Both C++20 builds run the same double
precision reference calculation. Python requires only its standard library.

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_abyss0 genesis_abyss1 --parallel 2
ctest --test-dir "$BUILD_ROOT" -R '^abyss_(0|1|parity)$' --output-on-failure
python3 -B tools/reproduce/abyss/study.py "$BUILD_ROOT/genesis_abyss0" "$BUILD_ROOT/genesis_abyss1" --nominal --out "$BUILD_ROOT/abyss-nominal"
python3 -B tools/reproduce/abyss/study.py "$BUILD_ROOT/genesis_abyss0" "$BUILD_ROOT/genesis_abyss1" --out "$BUILD_ROOT/abyss-study"
```

The nominal run extracts the five main trajectories at 50 kyr and their
orbital ledger. The full command adds all controls, refinement and scores.
The native flags are `--verify`, `--full` for the fully enabled nominal
model and `--scan` for the complete grid. [The test](../tests/abyss.py)
checks protocol and S18 archive digests, exact parity on one host, derived
reports and selected archived numerical fields at relative tolerance 10⁻⁶
or absolute 10⁻⁸. All profiles, endpoints and comparisons are plain CSV.

GPU-TWIN: exempt — optional offline scientific reference calculations.
No change to the engine, runtime plugin API or article calculations.

## Design

The [main registration](../tools/reproduce/abyss/protocol.json) and
[additional screens](../tools/reproduce/abyss/protocol-additions.json)
precede the water calculations. The [orbital](../tools/reproduce/abyss/protocol-orbits.json)
and [transport](../tools/reproduce/abyss/protocol-vents.json) specifications
record assumptions at each interface. Integration begins at present-like
orbital geometry and a rock age of 4.5 Ga. The initial chemical stores are
empty. No comparison selects a favorite sensitivity or adjusts parameters.

1. Compute coupled secular orbits with prescribed mean motion ratios for
   Io, Europa and Ganymede, and for Enceladus and Dione. Callisto evolves
   freely. Dione contributes to the ledger only. The locked groups do
   not simulate the probability or stability of resonance capture.
2. Split the mean dissipated power among rock core, mantle, ocean and
   ice. The nominal proportions 10%, 40%, 10%, 40% are assumptions.
   Assign the ocean share to ice when the column starts the step frozen.
   Io receives rock heat only. Add [S2 radiogenic power](moon-history.md)
   averaged over the step. One column receives all this heat without delay.
3. Compute the closing ice and water state. Use the share of the same
   budget deposited in rock to estimate magma and circulation. Account for
   externally supplied donors, radiolytic O₂, exchange, reaction and losses.
   Chemical power represents a separate source of free energy.
4. Count an interval when the closing state has liquid at rock, positive
   circulation, donor source and O₂ transfer, 240–320 K water, allowed
   salinity and mean reaction power ≥10⁻¹⁰ W/m² of total body area.
   The 150 g/kg screening limit exceeds the 35 g/kg solution cap and is
   never active. Report the first qualifying sample, cumulative duration
   and longest uninterrupted sequence. Processes inside a step may be
   unresolved. The last census at 100 Myr ends observation.

## Hydrostatic column and phase transitions

[Ocean.h](../tools/reproduce/abyss/Ocean.h) uses JPL radius and mass from
the [orbital module](abyss-orbits.md) and the [S4](coupled-ice.md)
two-density column, ρ = 1000 kg/m³ for water in every phase and
ρᵣ = 3300 kg/m³ for rock. This sets the silicate radius rᵣ from total
mass and volume. Ganymede and Callisto start with 110 and 134 K prescribed
surfaces, approximate scales from [JPL D-99657](https://science.nasa.gov/wp-content/uploads/2024/02/rtg-study-d-99657-final-report-june-2017-export-marking-updated1.pdf#page=142).
Europa and Enceladus retain S18 temperatures 100 and 75 K. Io is the dry
control. At radius r and outer radius R,

```text
p(r) = 4πGρ/3 × [ ρ(R²−r²)/2 + (ρᵣ−ρ)rᵣ³(1/r−1/R) ].
```

Gravity includes only material interior to r. Pressure at the
rock boundary remains an input to the magmatic calculation even when
pressure dependence of melting is switched off. Initial lid thickness is
half the shallower of the rock depth and the 208.566 MPa surface in the
column. In the zero-pressure phase control the entire depth is available.

The [IAPWS](https://iapws.org/documents/release) melting curves for Ih,
III, V and VI use S4's inverse relations. Start at the lid base on the
liquidus. Follow an assumed 10 K/GPa temperature gradient to the first
intersection with a rising melting curve, or to rock if shallower.
High-pressure ice occupies the remaining depth. Continue the gradient
in this deep solid for sensible heat. The calculation does not assign
low-temperature polymorphs, resolve multiple oceans or permit chemical
transport through basal ice. [More detailed models](https://doi.org/10.1002/2017JE005341)
illustrate sensitivity to salt composition, convection and compressibility.

Salt starts at 3.5 g/kg of the entire water inventory, with 0 and 10
g/kg controls. For liquid mass L and total salt M, dissolve at most
0.035 L and keep the remainder in an inactive inventory. It becomes
available again upon melting. A NaCl-equivalent ideal depression
2 × 1.86 × S/58.44 K for S g/kg water lowers the whole liquidus uniformly.
It also lowers the anchored adiabat, so pressure intersections at a given
lid depth remain unchanged. Concentration alters stored heat and cooling.
For zero liquid, the frozen branch uses the limiting melting temperature
and the archive reports zero dissolved salt. This cap avoids extending
a dilute law to concentrated brines. It cannot predict mineral equilibria
or [actual salt precipitation](https://pmc.ncbi.nlm.nih.gov/articles/PMC8493616/).

## Energy and refinement

Integrate sensible energy by four-point Gauss quadrature separately
in lid, liquid and deep ice. Use the S2 sensible heat curve for all three
phases and add 333535 J/kg latent heat in liquid. In the upper lid,
log temperature varies linearly with reciprocal radius. Conductive cooling
uses 566.8/T W/(m K) and the S4 ice convection multiplier. When fully
frozen, allow the profile to cool toward the surface temperature.
Interpolate between profiles in stored energy to solve

```text
E_new + Δt × loss_new = E_old + Δt × (tides + radioactive heating).
```

The lid table uses 1024 intervals spaced quadratically toward thin ice
and 64 more intervals on the frozen branch. Check that the implicit left
side increases at both 0 and 50 kyr. Loss alone can decrease where
convection wanes. The initial state uses a directly evaluated profile.
Each step rechecks water depth, salt and energy. The [direct Enceladus
test](../tools/reproduce/abyss/protocol-edge.json) solves by depth bisection
without this interpolation. The resulting 2.50 km liquid remnant survives
refinement within the same assumptions, including the salt cap.

The main duration criterion requires identical final liquid, contact and
energy classes and changes ≤5% of the horizon. Compare 50 and 25 kyr,
then 1024 and 2048 intervals at 25 kyr. The [extra controls](../tools/reproduce/abyss/protocol-diagnostics.json)
preserve the initial 0.1× and 10× surface forcing runs under stress labels.
The registered 0.5× and 1.5× controls use the intended range. Extra
runs compare matched initial energy with suppressed melting pressure and
test magma and circulation separately at 10× dissipation. The
[path sensitivity](../tools/reproduce/abyss/protocol-path.json) uses
observation-scale lengths after scoring. It changes no primary outcome.
The [S18 comparison](abyss/s18.csv) uses the archived half-frozen nominal
cases. S19 also changes the deep ice model, salinity and orbital geometry.

## What the observations can test

All checks target quantities withheld from the calculations. Several use
shared or previously examined measurements. They are conditional consistency
tests, with no combined success rate. The [score table](abyss/holdouts.csv)
shows both the start and end to expose sensitivity to initial conditions.

| Body | Quantity and interpretation |
|---|---|
| Io | Initial steady heat proxy against [105 ± 12 TW endogenic power](https://doi.org/10.3847/PSJ/ad4346). Compare total heat. Identified volcanoes account for only a subset. Host torque is inferred from astrometry of the same system. |
| Europa | Repeat [Juno's 29 ± 10 km estimate](https://www.nature.com/articles/s41550-025-02718-0) for a regional pure-ice interpretation. [Surface O₂ production](https://doi.org/10.1038/s41550-024-02206-x) is a forcing input. |
| Ganymede | [Hubble auroral interpretation](https://doi.org/10.1002/2014JA020778) gives a depth scale of 330 km for an ideal conductor. Test only whether liquid could be shallow enough. |
| Callisto | [Galileo magnetic observations](https://www.sciencedirect.com/science/article/pii/S001910350096456X) favor a conductor shallower than 300 km. A [2026 gravity and induction reanalysis](https://doi.org/10.1029/2025GL120812) suggests an upper ice layer of roughly 10–120 km for an assumed interior and basin correction. |
| Enceladus | Repeat [libration-based 14–26 km](https://doi.org/10.1016/j.icarus.2016.05.025) and compare [Cassini gravity and shape estimates](https://doi.org/10.1029/2023JE008054) of 25–29 km shell and 26–30 km water. Their structural assumptions differ from the S2 volume estimate. |

Icy body checks require residual liquid and compare global model endpoints
with present-day inferences only as a test of scale. No globe-average
column reproduces local hydrothermal geography. The induction screens
exclude neither alternate conductors nor other routes to energy.
