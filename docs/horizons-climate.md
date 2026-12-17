# Science S18. Spectral cooling, dark ice and openings

[Climate.h](../tools/reproduce/horizons/Climate.h) is an offline global
column. The engine GPU twin exemption applies to this optional reference.
See the [component registration](../tools/reproduce/horizons/protocol-climate.json)
and [joint protocol](../tools/reproduce/horizons/protocol.json). The column
accepts prescribed partial pressure. The joint experiment supplies it from
a separate reservoir calculation. No observed temperature, outgoing flux or
deglaciation threshold enters the solution.

## Radiation and domain

The vertical profile, gravity, background pressure, humidity and effective
solar albedos below are prescribed. The spectral calculation replaces the
entire S17 greenhouse and outgoing radiation closure. The switch
`spectral=false` freezes CO₂ pressure at 28 Pa on Earth or 570 Pa on Mars,
leaving the spectral solver in place so that the control isolates the
response to changing CO₂. It also freezes the pressure contribution to
broadening. No extension of the S17 fit is involved.

The clear-sky upward solver uses [Williams (2026), equations 1–9 and
Table 1](https://doi.org/10.1029/2025MS005405). In each isothermal layer,

```
τ = 1.5 Δp/g × [qCO₂ κCO₂ + qH₂O (κline + κcontinuum)]
Fout(ν) = Fin(ν) exp(−τ) + πBν(Tlayer) (1 − exp(−τ)).
```

At the bottom the thermal emissivity is one. The band-integrated result
starts from σT⁴ and adds the difference between the emergent and surface
Planck spectra in 249 midpoint bins from 10 to 2500 cm⁻¹. The tails
remain transparent. The SI Planck function per inverse metre is multiplied
by 100 for bins in cm⁻¹. Net top-of-atmosphere cooling only needs the upward
solution with a prescribed profile. There is no independent atmospheric
energy reservoir, scattering, downward flux output or layer heating model.

The 24 equal pressure layers use midpoints x = p/ps. T/Tsurface =
max(0.7, x^β), β = 0.19 on Earth and 0.23 on Mars. Earth has 70% relative
humidity below the tropopause with a saturation pressure of 611 Pa at
273.15 K and constant latent heat parameter 5420 K. Above it the vapour
pressure falls in proportion to pressure. Mars is dry. The background
pressure is 100000 or 30 Pa, with 1 to 100000 Pa CO₂ added. We treat
this sum as total pressure, ignoring the extra surface pressure of water.
Dry molar mass is the partial-pressure-weighted mean of 29 and 44 g/mol.
Water at partial pressure v has mass fraction 18v/[18v + Mdry(p − v)].
CO₂ takes its dry mass fraction of the remainder. This generalizes the
dilute mass conversion, while retaining the simple spectroscopy. Gravity
is 9.81 or 3.71 m/s².

CO₂ opacity is the exponential 667 cm⁻¹ band within 500–850 cm⁻¹.
Water has rotation and vibration–rotation bands plus a two-part continuum.
Lines scale with pressure relative to 500 hPa. The water continuum scales
with vapour pressure relative to saturated air at 260 K and with
exp[0.02(260 − T)]. Direct solutions are cached at 2 K and 0.1 dex pressure,
at most 11,322 values per thread. Linear interpolation is bounded above
by σT⁴ because interpolation of a convex transparent spectrum can exceed
that limit slightly on a near-vacuum Mars. Direct solutions are unchanged.

**1 to 100000 Pa and 140 to 360 K are computational bounds.** Williams
tested Earth-like columns. Thin atmospheres and high CO₂ are exploratory.
The solver lacks secondary CO₂ bands, collision-induced absorption,
line-mixing and detailed self-broadening, shortwave gas absorption, Rayleigh
changes, CO₂ clouds and collapse. See [Halevy et al. (2009)](https://doi.org/10.1029/2009JD011915)
and [Wordsworth et al. (2010)](https://people.seas.harvard.edu/~rwordsworth/papers/wordsworth2010infrared.pdf)
for missing high-pressure physics. Gas response near the upper boundary
is particularly uncertain. A wider numerical bracket would not validate it.

## Ice, ash and fracture budgets

Earth starts as a 4000 m ocean at the liquidus, with either zero or 25 m
of ice by volume per planetary area. Column mass M = 4.1 × 10⁶ kg/m².
Salt mass m = 0.035 M stays in the liquid. Liquid fraction is
(M − 917 h)/M, where h is mean ice thickness in metres. The freezing
point in K is

```
Tf = 273.15 − 2 × 1.86 × (m/0.05844)/(M − 917h − m)
            − 0.000753 × 917 × 9.81 × h / 10000.
```

This is an ideal fully dissociated NaCl equivalent, with a linear
[UNESCO pressure term in decibars](https://www.jodc.go.jp/jodcweb/info/ioc_doc/UNESCO_tech/059832eb.pdf#page=34)
at mean ice load. The ideal law is approximate even at seawater salinity.
Neither brines nor high-pressure phase boundaries are resolved. Ice
above 3000 m is outside the thermal bracket. There is no all-solid branch.
Persistent basal liquid is therefore conditional on this domain.

The nominal covered fraction f = min(1,h/0.5 m). Prescribed deformation e
in yr⁻¹ opens leads at r = e/[1 + (h/10 m)²]. Within f the opening fraction
l obeys dl/dt = r(1 − l) − l per year. The analytic update uses final h.
The active ice area is A = f(1 − l), so the output `leads` is fl and
`open` is 1 − A. Leads are already part of open water. The product
A × (h/A) preserves volume under ridging. Zero imposed strain or a disabled
mechanism resets the opening fraction. This closure represents cracks
and aggregate polynyas. It prescribes the work of deformation externally.
It has no stress tensor, lateral heat transport, wind or fracture map.
The 10 m scale gives an overburden of order 0.1 MPa, comparable in magnitude
to some [thin-ice strength estimates](https://doi.org/10.1029/2005JC003334).
It is a scenario choice, as are the exponent and closing time. The
[sea ice thickness distribution literature](https://doi.org/10.1029/2018JC014022)
motivates the separation of thickness and concentration.
For moons `openFraction(shellM,tidalStrain)` evaluates r/(1+r) with
dimensionless strain per event. This diagnostic is a surface opening
proxy only. Neither penetration through a thick shell nor connection to
the ocean follows from it.

For ash and dust the input J is deposited mass in kg/m²/yr per whole
column area. Retained old stock decays with 10 yr lifetime and is reduced
by min(1,Anew/Aold) for lost area. New active stock adds
10 J Anew [1 − exp(−Δt/10 yr)]. All missing mass including deposition
outside ice, flushing and burial goes to a cumulative loss ledger.
Disabling ash shuts off the input and clears remaining stock to loss.
The geometric cross section per mass is 3/(4 ρgrain R) = 30 m²/kg for
10 μm dark grains of density 2500 kg/m³. Ice albedo is
0.15 + 0.45 exp(−30 stock/A). This is an effective absorption hypothesis
inspired by the [Mudball mechanism](https://doi.org/10.1029/2009JD012007).
It omits optical mixing, snow aging and a spatially resolved dust source.
Albedo of open ocean including the shortwave atmospheric contribution
is 0.30. Mars has prescribed 0.25 following [Toon et al. (1980)](https://doi.org/10.1016/0019-1035(80)90130-X),
a ground capacity of 2 MJ/m²/K, no ocean and no retained ash. Its initial
temperature comes from absorbed sunlight alone. Its zero `waterK` is a
missing-water flag.

## Integration and checks

On cold ice, skin temperature solves OLR(Tskin) = absorbed ice sunlight +
2.03 A/h (Tf − Tskin), following the [conductive ice model](https://doi.org/10.1029/2001JC001123).
At melt the skin stays at Tf. Ice and openings are weighted separately
in albedo, mean skin temperature and OLR. The implicit heat update is

```
ΔH = M × 4000 × ΔTwater − 917 × 334000 × Δh
ΔH / Δseconds = (1 − albedo) S/4 + 0.09 − OLR.
```

The heat capacity is fixed despite the changing partition. Cold skin
storage is neglected. Mars uses only ground sensible heat and no basal
input. One year is 31557600 s. The solver searches from the old ice
state in the direction of net heating or cooling, sampling thickness
geometrically and testing the 0.5 m cover boundary before bisection.
Multiple equilibria can exist. A narrow branch between samples could
be missed. Long steps approximate terminal rather than time-averaged
radiation, opening and stock within the step. The solver rejects pressures
outside its range and exhausted heat brackets. Solar input spans
500–1500 W/m², step length (0,50000] yr and deposition and strain 0–1
in their stated units.

`verify()` exercises transparent flux, disabled mechanisms, pressure
bounds, repetition, cooling, melting, conservation and refinement.
Heat residual is scaled by absorbed sunlight, salt and water by inventories
and ash by cumulative deposition with a 1 kg/m² scale floor. The maximum
of these relative errors must be below 10⁻⁸. Additional focused diagnostics:

* Across the 72 states in the test the maximum difference between cached
  and direct OLR was 0.048 W/m². From cached 10 cm⁻¹/24 layers to direct
  5 cm⁻¹/48 layers the largest change was 0.3991 W/m² or less. Further
  refinement to 2 cm⁻¹/96 layers changed OLR by at most 0.094 W/m².
  At fixed 270 K the Earth profile emits 224.71, 191.45 and 175.99 W/m²
  at 28, 10000 and 100000 Pa respectively.
* With 94% sunlight, 25 m initial ice, 570 Pa, 0.001 kg/m²/yr ash and
  0.1/yr strain, thickness at 50000 yr was 272.37, 307.66, 330.65 and
  344.18 m for 1, 2, 4 and 8 steps. At 5 Myr all reached 425.619 m.
  Cumulative heat exchange then matched the enthalpy change to 8 × 10⁻¹¹
  relative. Early thickness and opening times remain step-sensitive.
* Holding pressure at 100000 Pa from the same 25 m start for 5 Myr,
  0.01, 0.1 and 1/yr strain gave 129.52, 1.54 and 0 m respectively.
  The nominal strain with zero ash gave 571.18 m. These are isolated
  sensitivities. The evolving carbon experiment has its own trajectory.
* With 100 and 50 yr steps over 10000 yr, Earth at 39 Pa yielded 276.15 K
  and dry Mars at 570 Pa yielded 215.22 K. Earth's temperature misses
  the registered range. OLR of 238.265 and 109.875 W/m² respectively
  follows absorbed sunlight plus basal heat at equilibrium and is a weak
  test of the spectroscopy.
