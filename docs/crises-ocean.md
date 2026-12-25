# Science S13. Marine stress from carbon and oxygen demand

[Ocean.h](../tools/reproduce/crises/Ocean.h) is an offline ecological
exposure calculation. See the [predeclared checks](../tools/reproduce/crises/protocol-ocean.json)
and [crisis design](../tools/reproduce/crises/protocol.json). The CPU-only
reference is exempt from the engine GPU twin requirement.

## Boundaries and units

Each of the 256 S12 parcels represents a 50 m column, 50,000 L and
51,250 kg per square metre at the assumed density 1025 kg/m³. The receiving
water uses the local bounded S12 temperature and oxygen saturation, including
the S12 atmospheric mass correction. The incoming carbonate equilibrium
uses prescribed CO₂ in ppm at one atmosphere. Age enters through the supplied
S10/S12 boundary conditions. It is checked here but applies no further forcing.

A five-year renewal time τ is a scenario choice for a poorly flushed habitat.
There is no explicit circulation of dissolved constituents between parcels.
The same exchange time applies to all dissolved inventories. Incoming water
contains no sulfide. Exported organic matter from the food web supplies F
in g C m⁻² yr⁻¹, already removed from food available to consumers. It is
fully remineralized once here. The same carbon appears in the respiration
ledger and the dissolved carbon ledger as two views of that transfer.
Initial gas equilibrium is followed by 10,000 years of preconditioning
with baseline export. Subsequent blocks use the previous export rate.
Atmospheric carbon and outflow are external boundary reservoirs. The global
emission scenario receives no additional carbon flux from this local model.

## Acidification and aragonite

The incoming water follows the [S10 carbonate approximation](regions-geology.md)
at salinity 35, constant carbonate alkalinity A = 0.0022 mol/kg and temperature
bounded to 5–35 °C, the common range of the reference fits. The state reports
the fraction of cells requiring this bound. Dissolved inorganic carbon D
in mol/kg evolves under constant forcing over each block,

```
dD/dt = (D_in − D)/τ + F/(12 × 51250)
D_in = [CO₂*] (1 + K₁/H_in + K₁ K₂/H_in²)
A H² + K₁(A − D) H + K₁ K₂(A − 2D) = 0
pH = −log₁₀ H
[CO₃²⁻] = A K₂/(H + 2K₂)
Ω_arag = 0.01028 [CO₃²⁻] / K*sp
```

H is the positive root on the S10 total hydrogen scale. The solver uses
the [Lueker et al. (2000)](https://doi.org/10.1016/S0304-4203(00)00022-0)
constants through S10, the [C-CAN calcium approximation](https://www.c-can.info/reference/OAGuidanceManual.pdf#page=9)
and the [Mucci (1983) aragonite fit](https://ajsonline.org/article/60282.pdf)
at one atmosphere. Holding carbonate alkalinity fixed assumes external
buffering even during sulfate reduction. There is no alkalinity feedback,
sediment compensation, precipitation, mineral dissolution, borate or
explicit sulfide contribution to alkalinity. The pH and saturation changes
are conditional on those assumptions and the fixed modern calcium level.

Calcifier stress is max(0, 1 − Ω_arag). Undersaturation is a thermodynamic
indicator. This stress curve is a hypothesis, with no universal mortality
threshold or taxon-specific calcification response.

## Oxygen depletion, sulfide and recovery

O is mg O₂/L and S is total dissolved sulfide in mg **S**/L. With idealized
organic matter CH₂O, aerobic recycling consumes one mole of oxygen per mole
of C. Sulfate reduction oxidizes two moles of C per mole of sulfide sulfur.
Full reoxidation of each mole of sulfide consumes two moles of oxygen.
The model uses rounded atomic masses C = 12, O = 16 and S = 32.

```
q = (32/12) F / 50                                  mg O₂/(L yr)
R = O − 2 S                                         mg O₂/L
dR/dt = (O_in − R)/τ − q
R(t) = R∞ + (R₀ − R∞) exp(−t/τ),  R∞ = O_in − τ q
O = max(R, 0),  S = max(−R/2, 0)
```

Rapid oxidation excludes simultaneous oxygen and sulfide. At most one
zero crossing occurs in each constant-input block. The solver locates
it analytically and integrates both portions separately. While anoxic,
incoming oxygen first meets current demand. Any unmet demand produces
sulfide at half the oxygen-equivalent deficit. Any oxygen surplus pays
down the existing sulfide before dissolved oxygen accumulates. Renewal
also exports sulfide. [Jørgensen et al. (2019)](https://pmc.ncbi.nlm.nih.gov/articles/PMC6492693/)
describe the sulfur cycle and a modern sulfate concentration around 28 mM
at salinity 35. This calculation assumes a continuously supplied sulfate
reservoir. Even at the protocol ceiling F = 500 the maximum steady sulfide
is about 2.08 mM. Ancient sulfate levels can be lower. Nitrate, iron,
methane, burial, delayed reactions and spatial mixing fronts are absent.

The molecular H₂S diagnostic uses only the first dissociation,
[Millero, Plese & Fernandez (1988)](https://doi.org/10.4319/lo.1988.33.2.0269).
It is total sulfide in μmol/L divided by 1 + 10^(pH − pK₁). The pK₁
temperature is bounded separately to 5–25 °C. Above 25 °C this combines
a boundary value with the warmer carbonate pH and is approximate.

The stress passed to consumers is S/(S + 0.32 mg S/L), so a conditional
10 μmol/L of total sulfide gives half response. This is separate from the
molecular H₂S diagnostic and cannot be interpreted as a lethal dose.
Hypoxia stress is max(0, 1 − O/2). The common 2 mg/L screen can miss
susceptible taxa, as discussed by [Vaquer-Sunyer & Duarte (2008)](https://pmc.ncbi.nlm.nih.gov/articles/PMC2556360/).
Stress fields describe block endpoints. The anoxic fraction separately
integrates time without oxygen. The three mechanism switches suppress
only the respective stress. The no-anoxia food web also receives the
S12 oxygen boundary. At identical prescribed inputs all physical stocks
remain unchanged by the switches. Subsequent export can change through
the food web.

## Budgets and checks

The state exposes area means per block. In g/m² of the indicated element
or gas, with positive outward export and positive inward ventilation,

```
organic C = aerobic C + sulfate-reduced C
ΔDIC C = organic C − net exported DIC C
ΔO₂ = net ventilated O₂ − (32/12) aerobic C − 2 oxidized S
ΔS = (32/24) sulfate-reduced C − oxidized S − exported S
```

Reported residuals are maxima over parcels, normalized by throughput
with unit floors in mg/L for oxygen and sulfur, g C/m² for DIC, and
mg O₂/L equivalents for the split of organic carbon. Sulfur closes
for the reduced inventory with an open sulfate boundary.

The runner invokes `ocean::verify()`. At 25 °C and salinity 35 the
calculated K*sp is 6.48176 × 10⁻⁷ (mol/kg)², within the published
[6.48 ± 0.20 × 10⁻⁷](https://doi.org/10.1016/j.dsr.2005.03.010).
This checks the parameterization against its source. With no organic
export, increasing CO₂ from 280 to 15,000 ppm lowers pH and Ω while
leaving oxygen unchanged. The separate prescribed pulse below starts
at 25 °C, 280 ppm and 8 mg O₂/L.

| Exposure | pH | Ω_arag | O₂ mg/L | Sulfide mg S/L | H₂S μmol/L |
|---|---:|---:|---:|---:|---:|
| Initial | 8.169 | 4.221 | 8.000 | 0 | 0 |
| 8 yr at F = 54 | 7.095 | 0.457 | 0 | 1.746 | 11.553 |
| Next 8 yr at F = 0 | 8.011 | 3.169 | 5.680 | 0 | 0 |
| Next 100 yr at F = 0 | 8.169 | 4.221 | 8.000 | 0 | 0 |

Splitting each eight-year interval in half preserves concentrations to
1e−9. For a one-year linear ramp of F from 0 to 54, midpoint forcing at
24, 48 and 96 steps gives end oxygen 6.6514613, 6.6514047 and 6.6513905
mg/L. These checks cover the parcel equations. The coupled event tests
separately address time resolution of ecological responses.
