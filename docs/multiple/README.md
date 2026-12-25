# S10b · Four stellar configurations over ten Julian years

[Methods and custom systems](../multiple.md) · [Both time steps](scan.csv) · [Per-star samples](series.csv) · [Custom example](custom.csv)

Fine grid at 192 steps per day. Stellar columns are mean visible bolometric fluxes in W/m² normal to each source. A missing star contributes zero. The weighted radiation test is only one possible climate screen.

| System | Star 1 | Star 2 | Star 3 | Sum | Eclipse episodes | In radiation band |
|---|---:|---:|---:|---:|---:|---:|
| solar | 1361.1632 | 0.0000 | 0.0000 | 1361.1632 | 0 | 100.000% |
| S | 1380.1431 | 3.1691 | 0.0000 | 1383.3123 | 9 | 100.000% |
| P_Kepler16 | 421.8248 | 16.6451 | 0.0000 | 438.4699 | 145 | 91.660% |
| triple | 1380.1486 | 3.1701 | 0.0104 | 1383.3290 | 21 | 100.000% |

## Thermal and production comparisons

Temperatures in K. The two capacities are in J m⁻² K⁻¹. Production is potential gross carbon fixation in g C m⁻² per local day using unfiltered PAR divided by four.

| System | Instantaneous equilibrium | Mean flux control | C = 10⁷ | C = 2×10⁸ | Mean production | At mean PAR |
|---|---:|---:|---:|---:|---:|---:|
| solar | 288.072–288.072 | 288.072 | 288.072–288.072 | 288.072–288.072 | 1.9199992 | 1.9199992 |
| S | 287.718–291.703 | 289.237 | 288.038–291.255 | 289.082–289.419 | 1.9199994 | 1.9199994 |
| P_Kepler16 | 192.306–230.424 | 217.025 | 214.094–220.493 | 216.893–217.251 | 1.8086368 | 1.8161169 |
| triple | 287.719–291.705 | 289.238 | 288.042–291.257 | 289.083–289.419 | 1.9199994 | 1.9199994 |

## 96 versus 192 steps per day

Energy and angular momentum are maximum relative drifts for massive stars. For a single star both internal invariants vanish and zeros are placeholders. Δr is the final radial difference in AU. Heat measures relative energy imbalance.

| System | Energy | Momentum | Δr | ΔF/F | Max ΔK | Heat | Band fraction shift | Within limits |
|---|---:|---:|---:|---:|---:|---:|---:|---|
| solar | 0 | 0 | 4.44e-14 | 1.2e-08 | 1.61e-06 | 1.89e-12 | 0 | True |
| S | 2.53e-11 | 1.13e-13 | 6.7e-09 | 1.22e-08 | 4.91e-05 | 3.48e-14 | 0 | True |
| P_Kepler16 | 4.79e-07 | 9.9e-14 | 3.17e-06 | 1.89e-07 | 9.88e-05 | 1.4e-13 | 2.92e-05 | True |
| triple | 2.3e-11 | 5.87e-14 | 6.68e-09 | 1.23e-08 | 4.92e-05 | 2.8e-14 | 0 | True |
