# Science S10 · Atmosphere, surface seawater and the Big Five

[Geology.h](../tools/reproduce/regions/Geology.h) supplies the regional experiment with environmental conditions. The [frozen inputs](../tools/reproduce/regions/geology-protocol.json) and [overall protocol](../tools/reproduce/regions/protocol.json) separate physical forcing from scores. Every regional trial lasts one local model year. The source temperature excursions took tens to hundreds of thousands of years. Applying their full magnitude for a single year tests a response to forcing. It cannot reconstruct an extinction sequence or its pace.

GPU-TWIN: exempt — optional offline reference calculation, outside the real-time engine.

## Background and exchange

Use the paired [GEOCARB and COPSE scenarios in Table 1](https://academic.oup.com/view-large/431413523) of [Oxygen bounty for Earth-like exoplanets](https://academic.oup.com/mnrasl/article/527/1/L151/7313643). Their CO₂ estimates are 3000 ppm at 500 Ma, 2000 at 400 Ma and 1000 at 300, 200 and 100 Ma. Both branches share an imposed 0 Ma preindustrial reference of 280 ppm, 20.95% O₂ and 15 °C. Interpolate the dry-air mole fractions and model surface temperatures linearly between successive anchors. The GEOCARB branch supplies event runs. COPSE illustrates sensitivity to the oxygen scenario. Sampling every 5 Myr and at the five event ages does not increase the resolution of the original 100 Myr intervals.

Each age is an independently equilibrated, well-mixed surface parcel at one atmosphere and practical salinity 35. Model global surface temperature stands in for local seawater temperature before spatial gradients. The air trajectory is prescribed. The two different computations in `atTemperature` hold this air composition fixed when temperature changes.

* Equilibrium O₂ uses the [García & Gordon solubility fit](https://doi.org/10.4319/lo.1992.37.6.1307) in mL STP/L, multiplied by 1.42903 mg/mL and by the oxygen fraction relative to modern air. The [Sea-Bird reference table](https://www.aoml.noaa.gov/ftp/phod/instrument_calibration/Sea-Bird/CDs/2014-08-RMA-79776P2/Documentation/43%20%28Loose%29%20-%20App%20Notes/appnote64Jul12HighRes.pdf#page=8) gives a check of 6.31 mL/L at 10 °C and salinity 35. This is the atmospheric exchange target. Actual dissolved oxygen can differ under metabolism and finite ventilation.
* For pH use the mol/kg form of [Weiss CO₂ solubility K₀](https://srdata.nist.gov/solubility/sol_detail.aspx?sysID=62_68) and [Lueker et al. K₁ and K₂](https://bluemoon.ucsd.edu/publications/tim/marchem_2000.pdf#page=1). Approximate fugacity by the dry mixing ratio times one atmosphere. Set C = K₀ fCO₂, impose carbonate alkalinity A = 0.0022 mol/kg and solve A H² = K₁ C (H + 2 K₂) for positive H. Report −log₁₀ H on the total scale. This reduced equilibrium omits borate, hydroxide, nutrient alkalinity, evolving seawater chemistry and sediment buffering. The API accepts 0–40 °C. Values outside 2–35 °C extend the dissociation fit and require caution. pH is a diagnostic only, with no fitted lethality.

The geological trajectory represents a sequence of coupled gas–water equilibria. There is no 500 Myr integration of mantle degassing, weathering, circulation or ecological state between samples. Modern gas solubility and carbonate relationships need not hold unchanged in ancient oceans.

## Event drivers and fossil comparison

[Song et al. (2021), Source Data](https://doi.org/10.1038/s41467-021-25019-2) provide the signed temperature excursions. The [source workbook](https://pmc-oa-opendata.s3.amazonaws.com/PMC8338942.1/41467_2021_25019_MOESM6_ESM.xlsx) is identified by SHA-256 in the protocol. For each pre-boundary bin take B minus C for the end age, D for the temperature anomaly, E for its standard deviation and F for the excursion window. Use the summary row rather than duplicating individual proxy sites. The extinction columns in that workbook do not enter the experiment. Positive and negative anomalies are applied with their original signs. Proxy sites and temperature proxies differ among events.

| Event | Bin | Age Ma | ΔK ± SD | Window kyr | Remaining light | Marine genera lost |
|---|---|---:|---:|---:|---:|---:|
| Late Ordovician | O5 | 442.67 | −8.40 ± 2.72 | 227.29 | 100% | 60% |
| Late Devonian, Frasnian–Famennian | D4 | 372.2 | −5.24 ± 0.64 | 90.04 | 100% | 57% |
| End Permian | P5 | 251.9 | +9.45 ± 0.34 | 87.40 | 100% | 82% |
| End Triassic | T5 | 201.3 | +7.40 ± 1.39 | 374.23 | 100% | 53% |
| End Cretaceous | K8 | 66 | −5.23 ± 1.65 | 121.03 | 1% | 47% |

The K–Pg light level is an imposed severe soot case motivated by [Bardeen et al. (2017)](https://doi.org/10.1073/pnas.1708980114). Its one-year darkness and the much longer temperature window are distinct. Holding light fixed elsewhere is a control assumption. Actual transparency may have varied. A single temperature bin poorly represents multi-pulse losses, particularly the Late Devonian.

The last column uses observed marine genus losses in the historical Jablonski (1994) compilation [tabulated here](https://www.saltworkconsultants.com/downloads/46.%20Igneous%20evap_part%202.pdf#page=1). These older, sampling-sensitive values are reporting targets only. Model founder loss minus the matched background has only two global lineages before subtraction. The secondary count of empty local populations uses 512 opportunities. Neither has the taxonomic or temporal coverage of the fossil record. Report signed residuals, five-event MAE and Spearman correlation with tied ranks, leaving correlation undefined for a constant vector. Single-driver ablations describe sensitivity. All targets were visible at design time, and S9 already explored end-Permian and K–Pg selectivity. This is a descriptive check without independent blind validation.

`verify()` checks tabulated saturation, both oxygen branches, the carbonate residual, acidification when CO₂ doubles at fixed temperature and the direction of oxygen solubility change for each event.
