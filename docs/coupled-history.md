# Coupling water, orbits and ice

[All scenario tables](coupled-history/README.md) · [Early water](early-water.md) · [Enceladus and Dione](orbit-history.md) · [Moon interiors](coupled-ice.md) · [Protocol](../tools/reproduce/coupled/protocol.json)

This optional SDK study asks two questions. How much does an early hot atmosphere change later water retention? How much does resonant forcing change the amount of melt in an icy moon? The two experiments have different clocks. Stellar histories run from 10 or 100 to 4,570 Myr of stellar age. The moon integrations initialize the interior over 4,500 Myr with prescribed tides. They then project forward from **t = 0** to **+100 Myr**. Only the initial state of the projection is compared with present-day measurements.

## Run both experiments

Use the [pinned engine](../AGENTS.md), CMake, C++20 and Python 3.10 or later. Set `BUILD_ROOT` to an external build directory. A single-configuration build runs as follows.

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_coupled0 genesis_coupled1 --parallel 2
ctest --test-dir "$BUILD_ROOT" -R '^coupled_history_' --output-on-failure
python3 -B tools/reproduce/coupled/report.py "$BUILD_ROOT/genesis_coupled0" "$BUILD_ROOT/genesis_coupled1" --out "$BUILD_ROOT/coupled-report"
```

For a multi-configuration generator use the same release configuration throughout and pass the executable paths for that configuration. Choose a new report directory. Each executable supports `--verify`, `--early`, `--orbit` and `--ice`. The report reads the [S1–S3 data](system-history/README.md) in this checkout, compares the new CSV outputs byte for byte between both SDK modes and writes all three histories, the comparison rows and the summary. Both builds use real-valued physics. They exercise the same algorithms. The SDK's public API and the calculations for papers A and B are unchanged.

## Atmosphere and early stellar forcing

Four analogues start with water equal to 0.1% of their mass. All have a one-bar nitrogen background and the same prescribed albedo and thermal optical depth. Their names describe the masses and orbits. These common atmospheric assumptions are especially unrealistic for present Venus and Mars.

- **Initial age.** The Earth analogue loses 0.160% starting at 10 Myr and 0.159% starting at 100 Myr. For an Earth-sized planet at 0.0485 AU around a Proxima-like star the corresponding losses are 2.742% and 0.0577%. Under this prescription an early interval containing about 7.45% of that planet's XUV dose accounts for most of its calculated loss. The earlier, warmer column supplies more water vapour.
- **Supply.** Removing the cold trap alone increases the Earth analogue's loss to 4.65%. Removing the photon constraint instead leaves Earth almost unchanged but raises the Venus analogue's loss from 7.39% to 48.76%. The earlier S1 median exhausted all three Solar System inventories. Many assumptions changed together between S1 and S4. Only paired runs within S4 isolate an individual mechanism.
- **Independent context.** The model's present Earth cold-trap minimum of 80.75 ppmv is about 23 times the [3.5 ppmv reconstructed entry value](https://doi.org/10.1029/2004JD005516). A global column and air entering the stratosphere are different quantities. This discrepancy argues for testing circulation and vertical structure before using the absolute escape rates.

The three earlier planetary inventory conditions are satisfied in all twelve comparable cases. They are deliberately weak. A large inventory exceeds a lower bound even if its distribution between vapour, ice and deep reservoirs is unrealistic. The M-star planet is hypothetical and has no observational score.

## Orbit and thermal response

The [orbital calculation](orbit-history.md) compares a pair locked in an ideal Kepler 2:1 resonance with an otherwise identical pair without resonant exchange. It supplies energy to the thermal calculation in one direction. Interior rheology does not feed back into the fixed tidal coefficients. The orbit solver operates only on the future interval. Earlier thermal initialization assumes constant present-like forcing.

| Time after initialization | Enceladus heating with lock (GW) | Without lock (GW) | Melt with lock (km) | Without lock (km) |
| ---: | ---: | ---: | ---: | ---: |
| 0 Myr | 16.61 | 16.61 | 49.81 | 49.81 |
| 1 Myr | 9.88 | 1.45 | 48.97 | 48.11 |
| 10 Myr | 9.75 | <0.001 | 42.38 | 24.54 |
| 50 Myr | 9.51 | <0.001 | 12.36 | 0 |
| 100 Myr | 9.23 | <0.001 | 0 | 0 |

Melt is integrated liquid fraction over depth. It does not establish a connected ocean. At +100 Myr the nominal shell freezes in both cases. With the lock and the alternative salt, ammonia or transport assumptions, 0.92–28.77 km equivalent may remain. The checkpoints do not date a real freeze-out. Neither resonance capture nor breakup is simulated.

## Observations and limits

The [earlier six comparisons](system-history.md#what-do-the-observations-constrain) have already been seen. The [S4 protocol](../tools/reproduce/coupled/protocol.json) retains them and adds a separate heat-based comparison. No shell thickness or water target was used for parameter fitting. All [34 comparisons](coupled-history/comparisons.csv) are reported, including overlapping controls with the same initial conditions.

| Moon | Nominal present result | Comparison |
| --- | ---: | --- |
| Europa | 5.59 km of low-pressure ice | Below [19–39 km from Juno](https://www.nature.com/articles/s41550-025-02718-0), a regional interpretation assuming pure conductive ice without convection |
| Enceladus | 40.34 km of ice | Above [18–22 km from gravity and libration](https://doi.org/10.1002/2016GL068634) and the separate [25–28 km conductive extrapolation](https://doi.org/10.1126/sciadv.adx4338) |
| Titan | 295 GW of imposed tides | Below the [3,000–4,000 GW Cassini inference](https://www.nature.com/articles/s41586-025-09818-x) even when the deep ice model changes |

The north-pole result on Enceladus starts with an inferred local conductive thickness of 20–23 km. The authors add roughly 5 km using their shape model from reference 34. A different shape model changes the polar-to-global mapping. Keep this interval separate from the gravity inversion. On Titan the high-pressure material is now part of the heat budget. The prescribed tidal source remains independent of that material. The model cannot test the feedback between internal dissipation and ocean connectivity.

## Numerical checks and next tests

The orbital energy and angular momentum residuals stay below 2 × 10⁻¹¹ of their respective transfer scales for every positive-age CSV row. The simulations check their mass and energy balances and repeat with shorter time steps. The atmospheric and ice models also report sensitivity to the numerical method. Doubling spatial resolution changes the integrated melt by as much as 5.61 km on Titan in the stiff case. A different width of the regularized phase transition shifts Enceladus's nominal present thickness by several kilometres.

The parity test checks exact repeats, all time grids, matched controls and power at every shared orbit and ice checkpoint. A separate comparison with the archived CSVs allows relative 10⁻⁷ or absolute 10⁻¹² rounding in the reported units across hosts. Observation labels must match exactly. Numerical agreement cannot resolve physical discrepancies. Next tests should use independent vertical humidity profiles, a dynamical capture model and thermal feedback on dissipation.

An independent Clang C++17 build at -O2 differed from the archived ice CSV in the last printed digit of one mass (Titan, forced, +50 Myr). The relative difference was 2.1 × 10⁻¹². Repeating that build with only `-ffp-contract=off` added, as in the SDK, reproduced the archived file byte for byte. No observational comparison uses that future epoch.
