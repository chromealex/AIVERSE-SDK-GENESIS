# S24 · Inverting the Enceladus–Dione power budget

[Results](migration/README.md) · [Code](../tools/reproduce/migration/invert.py) · [Checks](../tests/migration.py)

This offline analysis reuses the [S23](locking.md) native calculation.
It changes no runtime or orbital integrator. It evaluates a steady 2:1
resonance with fixed eccentricities and no third moon. The drift is common
in fractional units. No new astrometric observations were fitted.

## Design

Use the 9 Gyr reference discussed by [Nimmo et al., Table 1](https://doi.org/10.1007/s11214-023-01007-4)
and bracket it by 5 and 20 Gyr as in S23. These are characteristic migration
times a/ȧ, not ages or durations of a lock. Translate to cm per year from
the S19 semimajor axes 238400 km and 238400 × 4^(1/3) km. Dione consumes
0, 5 or 25 GW. The upper scenario is motivated by the heat-loss scale in
that review. Heat loss need not all be tidal.

For each of the S22 groups the original S23 selection and order are used.
The zero-based index in thresholds.csv counts rows within the filtered
group. The groups contain 40 rigid cases, 36 rock cases whose basal
budget closes, and 14 members of a separate rock scan. They can share
initial conditions. Their union is not a statistical sample.

## Torque inversion

Let Jᵢ be the circular angular momentum, nᵢ the orbital angular frequency,
τᵢ the direct Saturn torque and t the common migration time in seconds.
The external torque is T = ΣJᵢ/(2t). Write f = τ_E/T and f₀ = J_E/ΣJᵢ.
Orbital work and steady heat satisfy

```
P = Σ nᵢ τᵢ − Σ nᵢ Jᵢ/(2t) = (n_E − n_D) T (f − f₀)
f_min = f₀ + (P_E + P_D) / [(n_E − n_D) T]
```

The program recovers the slope and intercept from two 9 Gyr S23 rows
and checks all 23 reference rows. A minimum share above one would
require negative torque on Dione. Keep this value in the output and
mark it impossible. A feasible share supplies enough power without
explaining its deposition in the ice, ocean or silicates.

## Conditional inverse Q bounds

Use [Lainey et al., submitted version, Table 1](https://arxiv.org/pdf/2006.06854#page=7)
at the four imposed Enceladus powers, with fixed k₂ = 0.382. Each reported
inverse Q is allowed to vary by its own quoted error down to a floor of zero.
The joint box is a sensitivity assumption. The four columns are alternative
fits to overlapping observations. Each is tested only at its imposed heat.

For each heat pair require exact steady balance. Set Δ = (P_E + P_D)/(n_E − n_D).
The torques are τ_E = J_E/(2t) + Δ and τ_D = J_D/(2t) − Δ.
Convert each inverse Q interval to torque using the S23 conversion for that
moon. Intersect both resulting intervals in 1/t with positive inverse time,
then invert their endpoints. Empty intervals have blank times and zero
flags. The central time and remainder use only the two central torques
and the imposed Enceladus power, before assigning a Dione sink.

## Reproduction

From the checkout with the pinned engine and an external build folder:

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_locking0 genesis_locking1
ctest --test-dir "$BUILD_ROOT" -R '^(locking_|migration_parity)' --output-on-failure
python3 -B tools/reproduce/migration/invert.py docs/locking/locking.csv docs/core "$BUILD_ROOT/migration"
```

The test compares both native modes and regenerates the analysis from
live S23 output. It independently computes orbital work and torque from
S19 masses and axes, checks the two sides of each finite interval endpoint,
and compares all tables to the archive. Tests of the formulas cannot
validate the chosen orbital model.
