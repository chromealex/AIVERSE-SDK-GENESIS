# Independent geological constraints and observable quantities

No archived project holdout was accessed. The following are external
literature constraints, not target dates or fitted parameters. No raw proxy
database is redistributed. A measurement is local. Reconstructing the ocean
requires a preservation model and a sampling model.

| Setting | Published observation or estimate | What could be compared and what remains unknown |
|---|---|---|
| Early crust and persistent water | [O isotopes and rare earth elements in ancient zircons](https://www.sciencedirect.com/science/article/pii/S0016703701007116), including material as old as 4.4 Ga, suggest water–rock interaction. [Meteoric water evidence](https://doi.org/10.1038/s41561-024-01450-0) constrains a hydrological cycle by about 4 Ga | Compare duration of liquid contact from C3 and weathering opportunity. A single zircon cannot date the first stable global ocean or determine pCO₂ and dissolved inventories. |
| Anoxic Archean and Fe-rich waters | [Atmospheric synthesis](https://pubmed.ncbi.nlm.nih.gov/32133393/) discusses climate estimates of 0–40 °C under a fainter Sun. [Iron formation δ⁵⁶Fe](https://www.sciencedirect.com/science/article/pii/S0016703711007228) constrains local deposition and Fe supply | Test spatial Fe mineral burial and aqueous O₂ coexistence, separating hydrothermal and porewater input. These thermal and mineral proxies do not identify a unique atmospheric gas mixture, Fe concentration or flux. |
| Atmospheric oxidation | [Sulfur isotope review](https://doi.org/10.1002/9781119382508.ch3) places a transition in a broad interval about 2.45–2.32 Ga. [Fe cycle evidence](https://doi.org/10.1111/gbi.12571) allows later ferruginous regions | Compare onset of persistent oxidant surplus to a separate photochemical prediction of mass-independent sulfur fractionation. No ozone or UV isotope model here. O₂ inventory alone cannot date atmospheric oxidation. |
| Proterozoic restricted seas | [Mo enrichment in sediments](https://doi.org/10.1038/nature06811) was interpreted as a mid-Proterozoic ocean reservoir below 20% of the modern one | Compare sulfide removal and independently measured Mo supply. The bound depends on burial efficiency and restricted circulation. A point measurement cannot prescribe global dissolved Mo. |
| Global ice and thaw | [Cap carbonates](https://pmc.ncbi.nlm.nih.gov/articles/PMC11053170/) can draw on stored alkalinity. [Deposition models](https://pubmed.ncbi.nlm.nih.gov/39147785/) distinguish mixing stages | Compare DIC and TA immediately before thaw and integrated sediment deposition. Gas isolation, meltwater stratification, Ca supply and mixing duration remain unknown in the reduced test. |
| Diversification interval | [Shelf to basin Fe, trace-element and N isotope measurements](https://doi.org/10.1038/s41598-017-07904-3) indicate heterogeneous oxygenation | Compare conditional regional redox gradients. Neither a uniform transition nor a biological cause follows from this transect. |
| Modern comparison | The [global carbon synthesis](https://doi.org/10.1073/pnas.2409333121) estimates 24–31 Tmol/yr carbonate sedimentation. Modern bottle observations are in the separate C4 section assessment | Compare absolute global flux only after independent area, inventory and burial scaling. Present gas composition and productivity cannot be transferred to ancient conditions by assumption. |

## Observation operator

From surface.cpp report the three C species summed as DIC, surface TA
residual and signed exchange. From the geological ledger report inventories,
cumulative precipitation, dissolution and organic burial. [cases.csv](cases.csv)
contains grossOrganicFraction = burial / (burial + precipitation) using
integrated mol C. It is undefined at zero gross export. This quantity is
an observable candidate for gross deposition. Ancient rock composition
requires later dissolution, exposure, lithification, subduction, erosion,
sediment age and sampling depth. The corresponding retained stocks and
transfers are in [stocks.csv](stocks.csv) and [fluxes.csv](fluxes.csv).
No fractionation factor is assigned.

For separately resolved isotope amounts H and L use R = H/L.
For conventional stable isotope systems compute δ = 1000 (R/Rstd − 1)
in ‰ as defined by [IUPAC](https://goldbook.iupac.org/terms/view/12551).
Use the laboratory's stated reference, sample matrix and analytical
uncertainty. For radiogenic ⁸⁷Sr/⁸⁶Sr use the direct ratio. The function
`carbon.isotope` tests this conversion on synthetic inputs. It returns
unknown without requisite inventories or a usable denominator. Bulk
element inventories do not carry isotope information. Mixing, if isotope
stocks are available, must sum each isotope separately before division.

| Measured channel | Diagnostic use and ambiguity |
|---|---|
| Organic and carbonate δ¹³C | [Rock record](https://doi.org/10.1038/s41396-021-00971-5) supports paired comparisons but alteration and abiotic fractionation hinder interpretation. Organic burial share cannot determine this isotope contrast alone. |
| Sulfide and sulfate δ³⁴S and anomalies in ³³S | [Sulfur cycle synthesis](https://doi.org/10.1038/s43017-024-00615-0) motivates separate deposition and diagenesis budgets. Mass-independent anomalies need additional isotope ratios and photochemistry. |
| Sedimentary δ¹⁵N | [Marine nitrogen synthesis](https://doi.org/10.1038/s43017-024-00591-5) emphasizes metamorphic effects. Compare fixed N burial and N loss independently of atmospheric N₂. |
| Oxide and sulfide δ⁵⁶Fe | [Iron formation measurements](https://www.sciencedirect.com/science/article/pii/S0016703711007228) require source mixtures, local redox and extent of precipitation. |
| Carbonate or barite ⁸⁷Sr/⁸⁶Sr | [Radiogenic Sr review](https://doi.org/10.1016/j.chemgeo.2019.01.017) considers continental lithology, recycling and hydrothermal exchange. No resolved Sr isotope inputs here. |

All isotope outputs for planetary runs remain undefined. Independent
analyses of sample age, alteration and source isotope composition are a
prerequisite to assigning fractionation or claiming a predictive match.
