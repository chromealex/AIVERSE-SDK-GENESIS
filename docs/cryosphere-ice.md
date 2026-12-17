# Science S15. Freezing, melting and drift

[Ice.h](../tools/reproduce/cryosphere/Ice.h) is an optional offline
ecological calculation, exempt from the engine GPU twin requirement.
See the [ice protocol](../tools/reproduce/cryosphere/protocol-ice.json)
and the [joint study protocol](../tools/reproduce/cryosphere/protocol.json).
This calculation uses the unclipped S12 temperature field as an external
thermal reservoir. The ice state feeds exposure and underwater light.
Ice and water do not modify the imposed climate or its albedo.

## Phase and salinity

Each equal-area column stores water temperature T, equivalent ice thickness
h in metres, liquid salinity S, ice area fraction f, and area-mean skin
temperature. At each thermal update the water either remains liquid above
its local freezing temperature or coexists with ice at that temperature.
At surface pressure the [UNESCO 1983 algorithm, p. 29](https://www.jodc.go.jp/info/ioc_doc/UNESCO_tech/059832eb.pdf#page=33)
gives

```
Tf(S) = S (−0.0575 + 0.001710523 √S − 0.0002154996 S) °C
```

The supported range is 4–40 in practical salinity, plus a separate
freshwater limit. At S = 35, Tf = −1.92230 °C. Water at −1 °C remains
liquid at this salinity. The solver rejects conditions beyond the
salinity domain. It never silently clips S to retain a frozen solution.

The S14 column has mass M = 1025 × 500 kg/m². Ice density ρ = 917 kg/m³,
latent heat L = 334,000 J/kg and conductivity k = 2.03 W/(m K) approximate
pure ice. These are standard reference values used in
[ice mass balance work](https://gmd.copernicus.org/articles/13/4845/2020/index.html).
Ice excludes all salt, so the inventory per area is (M − ρh) S / 1000.
This uses practical salinity as an approximate mass fraction and assumes
instantaneous salt mixing through 500 m. Salt trapped in brine pockets,
salinity gradients and melt ponds are unresolved.

The energy anomaly per unit area is

```
E = C T − ρ L h,       C = 210 MJ/(m² K).
```

C is the prescribed [S12](geologic-climate.md) 50 m thermal capacity.
Salt and sensible heat therefore have different effective depths. Heat
capacity remains fixed as ice grows, and the ice has no sensible heat
storage. Initial energy is C times the reservoir temperature. Setup
partitions that energy into latent and sensible stores at fixed salt.

## Thermal update

A diagnostic area law f = min(1, h / 0.5 m) gives physical thickness
H = h/f where ice exists. The 0.5 m scale follows a convention for new
ice in [Hibler-type models](https://journals.ametsoc.org/view/journals/phoc/9/4/1520-0485_1979_009_0815_adtsim_2_0_co_2.xml).
This simpler closure does not resolve separate thickness classes.

Let D be the external temperature, B = 2.09 W/(m² K) the S12 linear
response, and F = 2 W/m² a scenario basal heat supply under ice.
Ocean heat input is known to affect ice thickness and varies by season
and location, as discussed by [Maykut & McPhee (1995)](https://www2.whoi.edu/staff/mspall/wp-content/uploads/sites/162/2024/09/2extra_MaykutMcPhee95jgr.pdf#page=1).
For open water the surface temperature is T. For a partially or fully
frozen cell it is the area-weighted value

```
Tskin = Tf + f min(0, D − Tf) (B H/k) / (1 + B H/k)
Q = B (D − Tskin) + f F
E₁ − E₀ = Δt Q₁.
```

This treats conduction and reservoir exchange as resistances in series
on cooling and assumes isothermal melting. Each thermal half-step first
tests the analytic open-water solution. When that solution would freeze,
bisection finds the ice thickness satisfying the same energy balance,
recomputing S and Tf at each candidate thickness. Q is evaluated at
the endpoint. The heat ledger includes the external and basal inputs.
Positive `latentJm2` means net heat released by freezing and must not
be added to the prescribed external input a second time.

## Movement and budgets

Between thermal half-steps an imposed eastward speed 0.02 m/s moves
ice along each periodic longitude ring. This deliberately simple
velocity shares the S12 scale. It omits meridional export, wind response,
ridging and internal stress. The drift switch removes this step.

Let a = speed × Δt / local zonal cell width. Implicit upstream transport
solves (1 + a) h′ᵢ = hᵢ + a h′ᵢ₋₁ around each ring. The outgoing mass per
area across the east face is Pᵢ = ρ a h′ᵢ. Liquid moves back across that
face to keep total mass fixed. If Wᵢ = M − ρ hᵢ, dissolved salt satisfies

```
(Wᵢ + Pᵢ) S′ᵢ = Wᵢ Sᵢ + Pᵢ S′ᵢ₊₁.
```

The two closed cyclic solves conserve total ice and salt. Transport
carries latent energy with the moving ice. The fixed sensible reservoir
stays at the grid point. A second thermal update melts or grows ice in
its new environment. The fast implicit drift is diffusive for large a.

`volumeMoved` sums cubic metres crossing faces during a block. It counts
repeated crossings and cannot be interpreted as a net volume change.
`frozenM` and `meltedM` are mean local ice gains and losses from the two
thermal updates. Their difference must equal the change of mean ice
thickness. `massError` measures this discrepancy scaled by both endpoint
thicknesses and both phase changes, with a 1 m floor. `saltError` uses
initial salt with a 1 kg/m² floor. `heatError` compares the mean energy
change with `externalJm2`, scaled by mean absolute endpoint energies
and absolute net input, with a 1 J/m² floor.

## Numerical checks and limits

The runner calls `ice::verify()`. It checks freezing, rejection of salt,
complete melt, refreezing, the freshwater limit, conservative transport
across the longitude seam, the no-drift control and repeated long steps.
Starting with −1 °C liquid at S = 35 and imposing −10 °C for one year,
24, 48, 96 and 192 updates yield mean h of 0.723942, 0.727605, 0.729433
and 0.730351 m. Salinity at the finest step is 35.04580. Two successive
10,000-year steps at −10 °C from that initial liquid give 7.200451 and
7.200931 m. Physical accuracy does not follow from conservation alone.

Additional ice-only checks held the S12 fields fixed for 10,000 years
after equilibration, with the archived solar 192-step annual map, S12
transport 0.75 and albedo 0.30. The LGM scenario uses ΔT = −6 K in S12.
The entries are final area-mean equivalent thicknesses.

| Ice step, years | Modern, mm | −6 K, m | 66 Ma without dust, m |
|---:|---:|---:|---:|
| 10,000 | 0.16731 | 0.535935 | 0 |
| 5,000 | 0.16697 | 0.535889 | 0 |
| 100 | 0.13720 | 0.534097 | 0 |
| 50 | 0.11297 | 0.533731 | 0 |
| 1 | 0.00220 | 0.535498 | 0 |
| 0.5 | 0.00154 | 0.535615 | 0 |

The modern map barely crosses the freezing point. Its tiny ice inventory
is strongly step dependent. For the colder map the largest local
thickness reached 5.12 m for the single block and 4.35 m at half-year
resolution. All three histories stayed within S = 34.47–35.96.

With the S13 K–Pg forcing, 317 and 634 intervals gave peak local ice
thicknesses 10.161 and 10.211 m. A separate ice-only repeat subdivided
each potentially icy interval to at most one year while holding the
driver fixed within its original block. Intervals that started ice-free
everywhere with the reservoir above each local freezing point needed
no subdivision. Across both schedules and their repeats, S stayed
within 34.69–35.68. The paired control without dust stayed ice-free.
These checks do not refine the coupled food web or its transfer times.

An out-of-domain stress test keeps column 3 in each row at −10 °C
and every other cell at +4 °C. With drift enabled and S initially 35,
the 141st annual step requires salinity beyond 40. Repeated export of
fresh ice and return of salty liquid enrich the permanently cold source.
The solver stops. The same setup can run for 500 blocks of 12,500 years
without that warning because very long split steps suppress the localized
accumulation. Additional horizontal water mixing or a wider validated
brine model would be needed before applying this scheme to that regime.
