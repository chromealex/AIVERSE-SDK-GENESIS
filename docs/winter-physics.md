# Science S16. Coupled heat reservoirs and polar feedback

[Physics.h](../tools/reproduce/winter/Physics.h) is an optional offline
ecological reference, exempt from the engine GPU twin requirement.
See the [component protocol](../tools/reproduce/winter/protocol-physics.json)
for parameter choices and the [joint protocol](../tools/reproduce/winter/protocol.json)
for forcing, variants and external comparisons. No parameter was fitted
to those comparisons.

## Heat budgets

The air temperature Tₐ and ocean enthalpy E are independent prognostic
variables on the 256 equal-area cells. The [S15 phase balance](cryosphere-ice.md)
partitions E into liquid temperature Tᵥ and equivalent ice thickness h,

```
E = Cₒ Tᵥ − ρ L h
Z = E / Cₒ
```

Here Cₒ = 210 MJ m⁻² K⁻¹, ρ = 917 kg/m³ and L = 334 kJ/kg. The ocean
temperature equivalent Z includes latent energy. Consequently Z can be
well below the liquid freezing point. Consumers receive the actual liquid
temperature. At atmospheric pressure a practical salinity of 35 puts
that point at −1.9223 °C.

In the following equations a superscript 0 denotes the previous value.
The ice fraction f⁰ and h⁰ enter explicitly. All other state variables
in the thermal fluxes are at the new time level. I is S11 local annual
irradiance, d the mean dust transmission during this interval and H the
S10 geological temperature offset relative to 15 °C plus the experiment's
prescribed anomaly. The regional solar energy Q is absorbed once.

```
α = α₀ + f⁰ (0.55 − α₀)
Q = I d (1 − α)
Tₛ = Z + (ρL/Cₒ − Fᵦ/kᵢ) h⁰
J = K (Tₐ − Tₛ)
R(T) = Q − A − B (T − H)
Cₐ ΔTₐ/Δt = p R(Tₐ) − J
    ΔE/Δt = (1 − p) R(Tₛ) + J + Fᵦ f⁰ + transport(Z)
```

The two local equations have units W/m². Positive J warms the ocean.
Time is measured in seconds, using Julian years of 31,557,600 s.
The skin estimate extrapolates a linear conductive profile under the S15
basal flux Fᵦ = 2 W/m² with ice conductivity kᵢ = 2.03 W/(m K).
At unchanged h it gives Tₛ = Tᵥ − Fᵦ h/kᵢ. Because thickness changes,
the reported endpoint skin uses the updated h and can differ from Tₛ used
to integrate this block. Ice albedo also responds on the next step.
This treatment can miss rapid changes in thin ice. The previous S15
external-temperature flux is disabled so that energy is counted only here.

* Cₐ = 10.2 MJ m⁻² K⁻¹ follows the hydrostatic dry-air estimate
  [cₚ pₛ/g](https://esd.copernicus.org/articles/11/1195/2020/index.html).
  Heat capacity stays fixed under the small S12 wind-removal scenarios.
* p = 78/239 approximates the atmospheric share of shortwave absorption
  in a [modern global energy budget](https://staff.cgd.ucar.edu/trenbert/trenberth.papers/ISSI_fulltext.pdf#page=3).
  Assigning this same share of linear radiative restoring to air is a
  model closure. It allocates anomalies around equilibrium and does not
  resolve the longwave spectrum. A = 203.3 W/m² and B = 2.09 W/(m² K)
  are inherited from [S12](geologic-climate.md). Linear restoring is
  an extrapolation in a deeply frozen atmosphere.
* K = 20 W/(m² K) is a representative midlatitude exchange scale
  [Barsugli & Battisti (1998), Appendix](https://atmos.uw.edu/~david/joedavid.pdf#page=15).
  The full field uses this constant. The uncoupled control sets K to zero
  and keeps the separate radiative tendencies.
* The baseline planetary albedo α₀ is 0.30. A fixed full-ice endpoint of
  0.55 tests a strong contrast. The observed Arctic planetary albedo
  [changed from 0.52 to 0.48](https://pubmed.ncbi.nlm.nih.gov/24550469/)
  in a regional study. Those observations do not measure a global
  full-ice endpoint. Neither endpoint here resolves snow, cloud or
  melt-pond variations. The no-feedback control always uses α₀, retaining
  all phase and basal terms. The biological light calculation applies
  S15 optics to d times the incoming PAR separately. It supplies no
  second source of heat.

## Horizontal heat transport and limits

Eliminating Tₐ analytically gives a banded implicit system for Z. The
[S12 finite-volume operator](../tools/reproduce/geologic/Climate.h)
uses common face fluxes, periodic longitude and closed poles. Its
two independent switches suppress upstream advection or centered
diffusion. The S12 scale multiplier is 0.75. Including the same flux with
opposite signs at the two neighbouring cells cancels horizontal transport
from the planet-wide budget. The reported transport intensity is the
mean absolute local convergence of heat, in W/m².

This is an effective flux of the **combined sensible and latent
heat anomaly**. There is no separate S15 drift sweep. Each column keeps
its 500 m water inventory and dissolved salt. Warming and cooling change
the local liquid/ice split, and hence liquid salinity. No sea-ice mass,
freshwater, salt or dissolved oxygen is carried by this energy flux.
The reported moved volume is consequently zero. The model cannot estimate
ice export or convergence of floes, brine-driven circulation, or heat
transport by explicit salinity currents. Advection and diffusion of Z can
spread an ice anomaly faster than transport of liquid sensible heat alone.
The same representation acts beneath complete ice cover.

S15 rejects a solution beyond its 4–40 saline domain. The maximum in
the individual 317-step mechanism controls was 39.62 without diffusion.
The physics API evaluates its auxiliary S10 oxygen saturation with
temperature bounded to −2…40 °C. The joint runner recomputes saturation
using the actual water temperature, which reaches about −2.19 °C in
that control. This slightly extrapolates the cold end of the fit.
S14 exchange speeds retain the 0 °C floor and carbonate fits the
5–35 °C bounds. Liquid temperatures sent to consumers retain their sign.

## Checks and adverse results

The runner calls `physics::verify()`. Tests cover radiative equilibrium,
the analytic uncoupled update, direction of exchange, a nonuniform
forcing with each transport operator alone and with neither, global heat
conservation, ice growth, feedback, complete melting and repeatability.
A one-year dimming sequence compares 24, 48 and 96 updates against 192.
The before/after S12 binaries produced byte-identical grid and scan output
on the same regression inputs (solar 192 map in both forcing slots with
1.34 nPa). The S12 default switches enable both terms.

Global heat storage is Cₐ Tₐ + E. Its change must equal absorbed shortwave
minus outgoing longwave plus basal input, with all fluxes integrated over
the interval. The code checks this identity and the two component balances
separately. Residuals use the sum of absolute endpoint ocean energies,
absorbed, absolute outgoing and basal energies with a 1 J/m² floor. The
latent release is internal. It does not enter the external ledger again.

Independent thermal checks used the actual regional dust quadrature.
All intervals of the 317-step history were also bisected, then quartered.
These checks cover the physical component only.

| Steps to 1 Myr | Peak local h, m | Final ice fraction | Peak h with fixed albedo, m | Final fraction with fixed albedo |
|---:|---:|---:|---:|---:|
| 317 | 48.6800 | 1 | 43.1524 | 0 |
| 634 | 48.8159 | 1 | 43.2631 | 0 |
| 1268 | 48.8888 | 1 | 43.3186 | 0 |

All six histories briefly or permanently reached full cover. With feedback
the final total energy was −7.15146 GJ/m² at every resolution and the
absolute net flux at 1 Myr was below 1.1 × 10⁻¹³ W/m². Without feedback
the final energy was +3.71167 GJ/m². Peak thickness changes by 0.073 m
on the last refinement with feedback. This is a persistent cold state
of the assumed energy closure. It does not establish a frozen K–Pg Earth.

For the modern map with a −6 K offset the direct initialization at
uniform S10 temperature and a separately equilibrated warm modern state
both reached complete cover after 10,000 years. At 100, 50 and 10 year
steps the final mean and maximum thicknesses were 27.379 and 36.700 m,
energy was −9.10722 GJ/m² and absolute net flux was below
2.8 × 10⁻¹³ W/m². The modern and +2 K runs were ice-free. These
sensitivity checks leave the cold result in place. Convergence of this
coarse, annually forced model cannot establish the realism of its albedo
contrast or the stability of an actual global ice sheet.
