# S26 · How long can Dione retain a liquid layer?

A deficit at today's assumed interface can produce **a thinner ocean that
survives**. As the ice thickens, the spherical shell leaks less heat. In the
most permissive [S25 case](README.md), keeping tidal heating at 14.64 GW
and the core at its steady temperature leaves 16.73 km of water at 4.5 Gyr,
starting from 30.4 km. At the 9 Gyr migration clock, even the largest tidal
power available in any fit, 5.04 GW, exhausts this initial ocean in about
73 Myr with the same core.

These are conditional experiments starting from an assumed liquid state.
The 4.5 Gyr horizon measures forward elapsed time. The 9 and 20 Gyr clocks
label the assumed orbital migration rates. Neither clock dates an ocean.

## Why the core matters

For an initial 120 km shell and the fit imposing 10 GW on Enceladus, each
entry below gives either the first complete freeze in Myr or the depth of
water remaining at 4.5 Gyr. The column labels are initial mean rock temperatures.

| Power scenario | Tide on Dione | 270 K | 370 K | 570 K |
|---|---:|---:|---:|---:|
| Radiogenic heat only | 0 GW | 41.1 Myr | 46.8 Myr | 64.3 Myr |
| 9 Gyr maximum | 5.04 GW | 59.8 Myr | 72.5 Myr | 124.7 Myr |
| 20 Gyr maximum | 13.36 GW | 364.7 Myr | 8.42 km | 8.88 km |
| Maximum over all positive clocks | 14.64 GW | 16.52 km | 16.73 km | 17.13 km |

The cold core initially retains its radiogenic heat. At the 20 Gyr maximum
the ice can reach the rock before the core delivers enough heat. An eventual
steady solution alone misses that first freeze. The calculation ends at first
contact and makes no prediction of later melting in a frozen body.

Across all 117 cases, 80 reach first freeze. All 36 runs at the 9 Gyr
maximum freeze, 10 of 36 at the 20 Gyr maximum retain liquid, and 27 of 36
under unrestricted clocks retain liquid. All nine zero-tide controls freeze.
These counts give no probabilities. The four orbital fits overlap, persistent
heating at an upper endpoint is optimistic, and the 5 Gyr intersection is
empty for every fit. A zero-tide control is a separate thermal experiment.

[117 outcomes](lifetime.csv) · [435 checkpoints](evolution.csv) · [Parameters](../../tools/reproduce/dione/evolution.json)

## Model

The [Dione gravity analysis by Zannoni et al. (2020)](https://www.douglashemingway.com/publications/Zannoni2020.pdf#page=12)
gives an example with a 411 km core of density about 2300 kg/m³, a 120 km
shell and approximately 30 km of ocean. Holding the outer radius at 561.4 km
and the core fixed, the three [S25 thicknesses](../../tools/reproduce/dione/protocol.json)
of 90, 120 and 150 km give initial water layers of 60.4, 30.4 and 0.4 km.
The end members have no separate gravity fit.

[Kamata (2018), table 3 and equations 29–30](https://doi.org/10.1002/2017JE005404)
provides the material values and the moving-interface energy balance. Here a
fixed melting point simplifies that balance. Use latent heat 333 kJ/kg, ice
density 920 kg/m³ as the common effective phase density, and rock specific
heat 1000 J/(kg K). Keeping the density equal across the interface removes
expansion on freezing. The ocean stays at 270 K, the surface at 87 K.
In SI units, for outer radius R, core radius a, interface radius r, core
temperature T, latent heat H, and heat capacity C of the entire core,

```
ice thickness = R − r                 ocean thickness = r − a
C = (4π/3) a³ ρrock cp               Q = G (T − 270 K)
C dT/dt = Prad − Q                    Prad = 2 GW
L(r) = 4π × 651 × ln(270/87) × R r / (R − r)
4π r² ρice H dr/dt = Ptide + Q − L(r)
```

All tidal power enters the ocean and all radiogenic power enters the rock.
The assumed exchange coefficient G = 0.02 GW/K gives 2 GW at a 100 K
contrast. This scenario choice yields a core heat capacity of 6.69 × 10²³ J/K
and a relaxation time C/G of 1.06 Gyr. Starting temperatures 270, 370 and
570 K deliver 0, 2 and 6 GW initially. The one-temperature reservoir omits
internal diffusion, porosity and fluid flow. Neither the exchange coefficient
nor the initial temperatures are measured for Dione.

The shell follows [S25 conduction](README.md) instantaneously. Slow thermal
diffusion in thick ice could invalidate this assumption, especially during
the short freezing runs. The calculation neglects ice heat storage and
convection, salinity, pressure dependence, variable orbit and radiogenic
decay. It cannot determine whether a present ocean exists.

## Reproduce and check

Use the S24 build with the two locking executables. The offline calculation
uses only the Python standard library.

```sh
cmake --build "$BUILD_ROOT" --target genesis_locking0 genesis_locking1
python3 -B tools/reproduce/dione/ocean.py docs/locking/locking.csv "$BUILD_ROOT/dione"
ctest --test-dir "$BUILD_ROOT" -R '^(locking_[01]|locking_parity|migration_parity|dione_parity)$' --output-on-failure
```

[The solver](../../tools/reproduce/dione/ocean.py) evaluates the core
exponential exactly and advances the radius and integrated outgoing power
with classical fourth-order Runge–Kutta. It bisects the step containing the
first encounter with the rock and integrates losses only to that time.
Checkpoints at 0, 100, 500, 1000, 2000 and 4500 Myr stop at this event.

In `evolution.csv`, cumulative energies use GW Myr, with one Julian year
equal to 31,557,600 s. The signed residual adds the changes in core energy
and liquid latent energy to integrated losses, subtracts supplied energy,
and divides by the larger of loss, supply and 1 GW Myr. Its maximum absolute
value on the fine trajectories is below 9 × 10⁻¹⁰.

In `lifetime.csv`, `coarse_difference` compares 10 and 5 Myr steps and
`fine_difference` compares 5 and 2.5 Myr steps. Each is an absolute
difference in freeze time (Myr) for frozen cases or terminal ocean depth
(km) for survivors. The last halving changes freeze times by less than
12 years and survivor depths by less than 2 × 10⁻¹⁰ km. All three grids
agree on the outcome. These differences measure numerical sensitivity only.

[The checks](../../tests/dione.py) regenerate both tables from the two
matching native exports, reconstruct energy from spherical volumes, integrate
an independent constant-core freeze time over 4096 radial intervals, and
exercise exact equilibrium, melting, invalid input and time-step refinement.

## S27 · How does the timing of heat delivery affect first freeze?

The [36 histories](transfer.csv) use the 120 km starting shell and all
three S26 rock temperatures. The largest S25 ceiling at the 9 Gyr clock
is 5.0433 GW. A constant source at that ceiling reproduces the S26 case
when delivery is instantaneous. To test timing at a matched mean, three
other sources supply half the ceiling on average. Two vary sinusoidally
between zero and the ceiling over an illustrative 100 Myr period.

| Source at 370 K | Instantaneous | 10 Myr response | 100 Myr response |
|---|---:|---:|---:|
| Constant ceiling | 72.54 | 67.93 | 50.88 |
| Constant half ceiling | 56.84 | 54.96 | 48.66 |
| Starts at maximum | 54.84 | 55.08 | 49.41 |
| Starts at minimum | 59.97 | 54.76 | 47.90 |

Entries are elapsed Myr to first freeze. The two periodic runs end partway
through a cycle, so equal long-run means do not imply equal integrated
energy. With instantaneous delivery the run starting at minimum power
receives more heat near first freeze. The ordering reverses with lag.

The transit reservoir starts empty. For source P and response time τ,
its energy E obeys dE/dt = P − E/τ. The interface receives E/τ.
For τ = 0 all power arrives immediately. The exact sinusoidal response
enters each stage of the existing moving-boundary integrator. The ledger
subtracts heat still in transit from cumulative input. The test integrates
the exponential response independently over the actual time to freeze.
Step lengths of 0.5, 0.25 and 0.125 Myr agree within 0.000001 Myr.
All 36 paths froze. These are imposed histories with an assumed empty
reservoir. They cannot establish Dione's past heating or current ocean state.
