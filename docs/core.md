# S22 · Can the rock below the ocean or the planet's tides close the S21 gap?

[Results and data](core/README.md) · [Initial design](../tools/reproduce/core/protocol.json) · [Follow-up check](../tools/reproduce/core/diagnostics.json)

[S21](shell.md) found that conductive shells on Europa and Enceladus need
extra power at their base, and that the Enceladus–Dione chain cannot pay
for it at the S19 torque. S21 assumed a rigid interior and one planetary
k2/Q. S22 keeps the S21 shells, orbits, salts and ice viscosities and
relaxes those two assumptions separately.

## Reproduction

Use the engine revision in the SDK instructions and an external build folder.
The calculation runs offline and adds no simulation or rendering API.

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_core0 genesis_core1
ctest --test-dir "$BUILD_ROOT" -R '^core_' --output-on-failure
mkdir -p "$BUILD_ROOT/s22"
"$BUILD_ROOT/genesis_core0" > "$BUILD_ROOT/s22/interior.csv"
"$BUILD_ROOT/genesis_core0" --resolution > "$BUILD_ROOT/s22/resolution.csv"
"$BUILD_ROOT/genesis_core0" --torque > "$BUILD_ROOT/s22/torque.csv"
"$BUILD_ROOT/genesis_core0" --ceiling > "$BUILD_ROOT/s22/ceiling.csv"
python3 -B tools/reproduce/core/summary.py "$BUILD_ROOT/s22"
```

The main grid takes about a minute on one core.
[Radial model](../tools/reproduce/core/Interior.h) · [Study](../tools/reproduce/core/Study.cpp) · [Summary](../tools/reproduce/core/summary.py) · [Tests](../tests/core.py)

To audit a shell, run `"$BUILD_ROOT/genesis_core0" --probe interior 1858`.
The table is `interior` or `resolution`. The zero-based decimal row index
excludes the header. Each line gives the central shell residual in K for
one iteration. The trace ends on rejection or the 1200-step cap, or one
step after convergence if the cap permits. The extra step is diagnostic
only. The CSV always reports the first solution below 1 nK.

Rounding near 1 nK can move the first crossing by one step between
platforms. The parity test permits this only for valid solutions when
both final residuals are strictly below 1 nK, the earlier success lies
within 2 pK of the threshold and the replay at the archived iteration
agrees with the archived residual within 10 pK. Both numeric modes
must give identical traces and CSVs. The physical outputs retain their
original tolerances and the three derived tables must match exactly.

## 1. Planetary torque per member

S19 gives each chain member the torque
τ = 1.5 (k₂/Q) G m² / a (R_p/a)⁵ and S21 compares the moon's needs with
the steady chain excess Σ(nᵢ − n̄)τᵢ. Here each member's τ is rescaled
to k₂/Q at its own frequency. For Saturn the [astrometric
solution](https://arxiv.org/abs/1510.05870) gives one-sigma values of
(20.70 ± 19.91) × 10⁻⁵ at Enceladus and (16.02 ± 12.72) × 10⁻⁵ at Dione,
and a merged (15.9 ± 7.4) × 10⁻⁵. S19 used the merged centre. For Jupiter
the [Io solution](https://www.nature.com/articles/nature08108) gives
(1.102 ± 0.203) × 10⁻⁵, applied to all three Laplace members.

Dione is outside the chain mean motion, so its torque lowers the excess.
A larger Dione k₂/Q makes the Enceladus budget worse. The bounds are
rectangular, clipped at zero and ignore correlations between the fitted
values. Resonance locking and other frequency dependence are not modelled.

The orbital requirement of a case is ice plus rock dissipation plus any
remaining positive basal shortfall. A negative shortfall means melting
and is not paid by the orbit. With a rigid interior this equals the S21
quantity Pout − Pradio.

## 2. Radial tide with a deformable interior

The S21 membrane assumes a rigid mantle. S22 solves the degree-2
quasi-static tide of an incompressible, self-gravitating body with three
parts: a homogeneous Maxwell rock sphere, an inviscid ocean of uniform
density and the S21 shell cells, each a homogeneous Maxwell layer at its
own temperature. Rock radius and mass come from the S20 geometry. Ocean
and ice have 1000 kg/m³, as in S21. Gravity follows the enclosed mass.

The six radial functions are the radial and tangential displacement,
radial and shear traction, the perturbing potential φ and
Q = φ′ + (l+1)φ/r + 4πGρU, with exp(i n t) time dependence:

```
U' = (−2U + L V)/r                     (incompressible, L = l(l+1))
V' = (−U + V)/r + S/μ*
R' = −6μ* U'/r + L S/r + ρ(φ' + g' U + g U')
S' = −3S/r − R/r + μ*(−6U + (4L−2)V)/r² + ρ(φ + gU)/r
φ' = Q − 4πGρU − (l+1)φ/r
Q' = (l−1)Q/r + 4πGρ(−(l+1)U + L V)/r
```

In the rock the three regular analytic solutions of a homogeneous sphere
are used. On the ocean floor the shear traction vanishes and the normal
traction equals ρ_w(φ + gU). The ocean potential is harmonic, so only
φ and φ′ + (l+1)φ/r are carried across it. The ice is integrated with
fourth-order Runge–Kutta, four steps per cell. At the surface both
tractions vanish and Q = (2l+1)/R for a unit external potential, giving
k₂ = φ(R) − 1. A rigid interior keeps only the potential solution in the
rock.

Each layer dissipates in proportion to Im(μ*)∫ε:ε̄ dV. With unit-normalised
harmonics the angular integral is

```
|U'|² + (L/2)|S/μ*|² + [2|U|² − 2L Re(U V̄) + L(L−1)|V|²]/r²
```

The sum over all layers must equal −Im(k₂)(2l+1)R/(8πG). That identity
holds to better than 2.2 × 10⁻⁹ in every run and is checked on each one.
Total tidal power is 10.5 (nR)⁵ e² (−Im k₂)/G as in S21 and is split by
these shares. Ice power is deposited in its cell. Rock power reaches the
base of the ice together with radiogenic power. Conduction, relaxation,
convergence and rejection follow S21 unchanged.

The rock grid is shear modulus 10⁷, 10⁸, 10⁹, 10¹⁰ and 6 × 10¹⁰ Pa and
viscosity 10¹², 10¹⁴, 10¹⁶ and 10²⁰ Pa s, plus the rigid limit. The
low values stand for porous or partly molten rock, the high ones for
cold silicate. [Choblet et al.](https://www.nature.com/articles/s41550-017-0289-8)
report more than 10 GW in an unconsolidated Enceladus core. Their model
has Darcy flow and a granular rheology, so the comparison here is a scale
only.

## 3. Checks

- The analytic rock solutions satisfy the equations above by central
  differences, and a homogeneous sphere reproduces
  k₂ = 1.5/(1 + 19μ*/(2ρgR)) to 10⁻¹².
- A fluid ocean over rigid rock gives ξ/(1 − ξ), stiff rock tends to the
  same value, and rock with the ocean's density and no rigidity gives
  the fluid sphere value 1.5.
- A thin elastic shell over rigid rock approaches the S21 membrane as d/R
  falls: 4.4 %, 0.7 % and 0.1 % at 20, 5 and 1 km on Enceladus.
- Zero excitation, step doubling inside the ice and the energy identity.
- Rigid rows against the S21 archive at 128 cells, and 64/256 cells for
  the rigid limit and two rock cases.

The Python test reruns all four outputs in both numeric modes, requires
identical text, rebuilds the S19 Enceladus–Dione torques from the
published constants, recomputes every energy and freezing ledger and
regenerates the summary tables.

## 4. Limits

This is an instantaneous single-frequency eccentricity tide. The rock is
homogeneous, has no porous flow and does not change with heating. The
ocean has no tides of its own, the shell has no lateral structure and
there is no obliquity tide. A rock that closes a basal budget shows that
such an interior is possible in this model. It does not show that it
exists. The chain excess is credited to the tested moon alone, as in S21.
