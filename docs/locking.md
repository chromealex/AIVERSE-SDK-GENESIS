# S23 · How much does Saturn pay Enceladus under resonance locking?

[Results and data](locking/README.md) · [Initial design](../tools/reproduce/locking/protocol.json)

[S22](core.md) showed that the Enceladus orbital shortfall of S21 depends on
one assumption: a constant Saturn k₂/Q shared by Enceladus and Dione. Under
[resonance locking](https://arxiv.org/abs/1601.05804), the moons migrate
on a time set by Saturn's interior, not by a fixed Q. [Titan's measured
migration](https://arxiv.org/abs/2006.06854) and the inner moons are
within a factor of two of 10 Gyr. S23 asks what steady excess the
Enceladus–Dione pair releases when its migration time is set this way.

## Reproduction

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_locking0 genesis_locking1
ctest --test-dir "$BUILD_ROOT" -R '^locking_' --output-on-failure
"$BUILD_ROOT/genesis_locking0" > "$BUILD_ROOT/locking.csv"
python3 -B tools/reproduce/locking/summary.py "$BUILD_ROOT/locking.csv" docs/core "$BUILD_ROOT/coverage.csv"
```

[Study](../tools/reproduce/locking/Study.cpp) · [Summary](../tools/reproduce/locking/summary.py) · [Tests](../tests/locking.py)

## 1. Migration time

The S19 orbits, masses and 2:1 resonance are kept. The locked pair
migrates together with a/ȧ = t_tide, so the total torque is
T = (J_E + J_D)/(2 t_tide), with J = m√(GMa). The migration times are

- 5, 10 and 20 Gyr, the observed band;
- 3t_p/2 with t_p = 6 Gyr for inertial-wave locking, as in Lainey et al. 2020;
- Fuller et al. Eq. 12 with t_p infinite and t_α = 50 Gyr at the
  Enceladus frequency: t_tide = 1.5 t_α / (Ω_p/Ω_E − 1) = 35.3 Gyr.

For comparison the merged S19 k₂/Q gives the pair 11.9 Gyr.

## 2. Who receives the torque

The excess Σ(nᵢ − n̄)τᵢ depends strongly on the split. Enceladus lies
inside the pair's mean motion and Dione outside it, so torque on Dione
reduces the excess. Three splits are used:

- **All on Enceladus.** Fuller et al. Eq. 19: Enceladus holds the lock and
  pushes Dione through the resonance. This gives the largest excess.
- **Equal k₂/Q** at both frequencies, the S19 ratio. Enceladus gets 13.5 %.
- **Lainey et al. 2020 astrometric 1/Q.** The ratio depends on the heat
  assumed for Enceladus in their fit: 3 GW gives 11.0 %, 55 GW gives 46.8 %.
  The 55 GW solution assumes the heat it is tested against and is circular.

The same astrometric values are also used directly, with Saturn's
k₂ = 0.382, as fixed k₂/Q rows.

## 3. Checks

The merged k₂/Q reproduces the S19 excess of 9.810864 GW. Fuller Eq. 2 per
moon equals the S19 torque law. The all-on-Enceladus Q equals Fuller Eq. 13
reduced by 1/(1 + J_D/J_E), as Eq. 19 requires. The excess is linear in
1/t_tide. The Python test rebuilds every torque, k₂/Q, excess and Saturn
power from the published constants and regenerates the coverage table.

## 4. Limits

Steady excess at fixed eccentricity. There are no locking dynamics, no
mode spectrum, no Tethys or Rhea and no Jupiter. If Dione received no
torque at all, its own astrometric k₂/Q, 1.26σ from zero, would be hard to
explain. A scenario that covers the requirement shows that the orbital
objection to S21 can be removed. It does not show that it is.
