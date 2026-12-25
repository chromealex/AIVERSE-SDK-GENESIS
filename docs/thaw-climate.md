# Science S17. Seasonal and radiative climate inputs

[Climate.h](../tools/reproduce/thaw/Climate.h) supplies the radiative
boundary to the [S16 heat solver](winter-physics.md). The optional offline
reference is exempt from engine GPU twins. See the [component protocol](../tools/reproduce/thaw/protocol-climate.json)
and [joint protocol](../tools/reproduce/thaw/protocol.json) for fixed
assumptions and separate checks. No external climate or fossil observations
were used to select coefficients.

## Sun angle and seasonal resolution

The latitude bands are uniform in μ = sin(latitude). Orbital phase zero
is the northward equinox. A circular orbit with obliquity ε uses the
[daily mean illumination geometry](https://doi.org/10.1029/2007PA001436)
at each band centre. With phase t in years,

```
sin δ = sin ε sin(2πt)
a = μ sin δ
b = √[(1 − μ²)(1 − sin² δ)]
H = arccos(−a/b)
day fraction = H/π
illumination = (a H + b sin H)/π.
```

H is π during polar day and zero during polar night. A sun on the horizon
all day gives zero flux and a conventional day fraction 0.5. The seasonal
multiplier divides midpoint-averaged illumination by the annual mean for
the same latitude at 23.44°. This preserves the spatial details of the
S11 reference map. A common normalization restores the prescribed total
power on the coarse grid before dust attenuation. PAR receives the same
multipliers. With 23.44° tilt an annual step preserves the input map
apart from the solar multiplier. The zero-tilt control changes the annual
latitudinal distribution. The no-seasons control keeps the specified tilt
and averages over an orbit.

Only calls shorter than a year with seasons enabled and positive
`stepsPerYear` resolve part of an orbit. This argument sets the number of
illumination quadrature samples per year. The caller must pass short
steps to evolve the heat stores seasonally. One call advances heat once.
At or above one year the annual mean applies for the whole interval,
including any remaining fraction, and phase still advances. Dust is a
prescribed interval mean so correlations between within-step dust and
sunlight are unresolved. Long geological blocks cannot resolve summer
openings or the timing of a threshold within a year.

## Greenhouse anomalies and limits

CO₂ enters in ppm and CH₄ in ppb. The reference composition is 280 ppm
and 700 ppb. [Byrne & Goldblatt (2014), Table 2](https://doi.org/10.1002/2013GL058456)
give the high-CO₂ and low-CH₄ fits. For C ≥ 200 ppm and methane M,

```
x = ln(C/278)
F(C) = 5.32 x + 0.39 x²
y = √(M × 10⁻⁹) − √(715 × 10⁻⁹)
G(M) = 1173 y − 71636 y².
```

The added forcing is F(C) − F(280) + G(M) − G(700), in W/m².
Between 180 and 200 ppm the incremental forcing relative to 200 ppm
uses [Etminan et al. (2016), Table 1](https://doi.org/10.1002/2016GL071930),
with fixed N₂O at 270 ppb. This makes the value continuous at 200 ppm.
The two studies use different definitions of forcing. The splice is an
approximation, and there is no spectral treatment of cold dry atmospheres
or indirect methane effects. The accepted domains are 180–10,000 ppm
and 340–2500 ppb. Exceeding the upper bound censors a geological run
without a prediction beyond that boundary.

At 190, 560 and 10,000 ppm the CO₂ anomalies are respectively −2.0202,
+3.8788 and +24.0279 W/m². At 380 ppb the CH₄ anomaly is −0.2621 W/m².
The gas switch removes both anomalies. The S17 runs with explicit
historical concentrations use the modern S10 thermal reference so that
no separate S10 or S13 greenhouse increment is added for the same gases.
The ± temperature experiments explicitly shift the thermal reference.

## Water vapour and clouds

S16's restoring slope of 2.09 W/(m² K) was already an effective value.
To separate vapour, S17 **replaces** this slope by the approximate
[Planck response](https://www.ipcc.ch/report/ar6/wg1/chapter/chapter-7/)
of 3.2 W/(m² K). The intercept pivots at 15 °C plus the specified climate
offset. Let T₀ be this reference in kelvin and T the previous air
temperature in kelvin. The [constant latent heat approximation](https://www.eoas.ubc.ca/books/Practical_Meteorology/prmet/Ch04-Moist.pdf#page=2)
gives the relative saturation pressure r. The forcing closure is

```
r = exp[5420 (1/T₀ − 1/T)]
V = 2 (3.2 − 2.09) T₀² / 5420 × ln[(1 + r)/2].
```

V is zero at T₀ and its derivative there is 1.11 W/(m² K). Thus uniform
small equilibrated changes recover the S16 local slope before cloud
feedback. The formula has a finite dry limit. It assumes fixed relative
humidity and uses the liquid-water approximation even over ice. This is
a sensitivity experiment without a resolved water cycle. Turning vapour
off retains the dry restoring law.

The cloud fraction c and ice-dependent shortwave mask use prior air
temperature and ice fraction f, plus the current daylight fraction D,

```
c = 0.65 + 0.12 (r − 1)/(r + 1) + 0.12 (D − 0.5)
Δα = 0.20 (c − 0.65) (1 − 0.8 f)
ΔLW = 40 (c − 0.65) W/m².
```

Δα adds to the S16 planetary albedo. The shortwave anomaly is incident
power after dust times −Δα. The thermal solver subtracts ΔLW, V and
the two gas anomalies from outgoing radiation **once**. Suppressing
dynamic clouds sets both cloud anomalies to zero, preserving the
background cloud effect implicit in S16. Suppressing ice feedback sets
f = 0 only for the albedo terms. The biological PAR pathway uses S15
ice optics separately, without reapplying a planetary energy correction.

All cloud coefficients are prescribed hypotheses. Positive cloud changes
warm by longwave retention and reduce absorbed sunlight. Bright ice
masks most of the shortwave contrast. Negative longwave anomalies mean
less retention than the background. [Abbot et al. (2012)](https://climate.fas.harvard.edu/sites/g/files/omnuum11466/files/climate/files/abbot_et_al_2012.pdf)
show substantial variation across snowball simulations, including
strong longwave warming in the summer hemisphere. This proxy lacks
cloud condensate, height, inversions and microphysics. It cannot
establish the sign and magnitude of a real snowball's net cloud forcing.
For example, after 100 steps of 10,000 years starting with 25 m ice,
94% solar input and 280 ppm CO₂, the diagnostic anomalies relative to
the baseline were −4.12 W/m² longwave and +1.30 W/m² shortwave.

## Numerical checks

The runner calls `thaw::climate::verify()`. It checks the equinox,
polar day and night, global power normalization, hemispheric symmetry,
concentration limits, the vapour derivative, cloud masking, component
and total energy budgets and repeatability. With a uniform 340 W/m²
reference map and no phase crossing, one-year northern peak water
temperature was 26.571, 26.915, 26.996 and 27.043 °C at 12, 24, 48
and 96 steps. The test checks decreasing discrepancy against the
finest result. The S16 reference checks also run with the original
radiative boundary.

A separate phase-boundary check used the S11 192-step solar map, the
+2 K shift, 100 updates of 100 years and then ten seasonal years.
The last year's northern cell 240 illustrates the importance of resolving
summer even when annual forcing agrees closely.

| Steps/year | Peak water °C | Mean water °C | Mean incident W/m² |
|---:|---:|---:|---:|
| 12 | −1.923 | −1.930 | 197.896 |
| 24 | −1.764 | −1.918 | 197.899 |
| 48 | −1.359 | −1.864 | 197.899 |
| 96 | −1.113 | −1.820 | 197.899 |
| 192 | −0.986 | −1.794 | 197.899 |
| 384 | −0.921 | −1.780 | 197.899 |
| 768 | −0.887 | −1.773 | 197.899 |

Monthly resolution understates the peak by about 1 K relative to 768
steps. Agreement between annual means alone cannot justify a prediction
of local summer water availability. In the 317-step regional dust test
across the seven physical variants the largest scaled air, ocean or
total heat residual was below 1.3 × 10⁻¹⁵. All retained complete final
ice cover except the control with fixed ice albedo. The ice model still
has the [S16 heat-transport limitations](winter-physics.md).
