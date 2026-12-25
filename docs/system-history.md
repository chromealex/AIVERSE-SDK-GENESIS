# Six Solar System histories

[Scenario tables and time series](system-history/README.md) · [Solar equations](stellar-history.md) · [Moon equations](moon-history.md) · [Comparison protocol](../tools/reproduce/history/protocol.json)

The simple escape model dries Earth, Mars and Venus in five of seven original scenarios. No original moon run reaches its chosen present-day comparison interval. These discrepancies identify assumptions worth changing. The calculations alone cannot reconstruct a unique early water inventory or show whether liquid water forms a global ocean.

## Reproduce the experiment

From the SDK checkout, use the [pinned engine](../AGENTS.md) and a build directory on the designated build volume. The tools use C++20 and the Python standard library. The following commands assume a single-configuration CMake build. For a multi-configuration generator, select the same configuration for build and test and pass the actual executable paths to Python.

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_system_history0 genesis_system_history1 --parallel 2
ctest --test-dir "$BUILD_ROOT" -R '^system_history_' --output-on-failure
python3 -B tools/reproduce/history/report.py "$BUILD_ROOT/genesis_system_history0" "$BUILD_ROOT/genesis_system_history1" --out "$BUILD_ROOT/history-report"
```

Choose a new output directory for each run. Each executable supports `--verify`, `--solar` and `--ice`. The latter two write CSV to standard output. The Python command verifies both modes, checks equality of the raw outputs and writes the two histories, [comparison rows](system-history/comparisons.csv) and a Markdown summary. The calculations use real-valued physical quantities in both builds. Equality on one host tests integration in the two SDK modes. It does not test agreement between independent numerical solvers.

This optional offline experiment is separate from the SDK `history` method and the paper A and B calculations. It changes no catalogues, public response schemas or paper data.

## Which numbers enter the models?

| Role | Solar histories | Icy moons |
| --- | --- | --- |
| Inputs | Catalogue masses, radii and orbits, stellar fits, initial water fraction and prescribed H availability | Masses, radii, orbital elements, rock fraction inferred from bulk density, radiogenic decay and initial melt |
| Assumptions under test | Energy and diffusion constraints, fixed efficiency and prescribed atmospheric supply | A common tidal loss factor, externally maintained or prescribed eccentricity, conductive heat removal |
| Calibration | Literature fits set the solar tracks. None of the comparison values sets an initial water mass or tunes escape. | Fixed parameter choices. No adjustment of the heat sources or transport to match the measured shells or dissipation. |
| Withheld quantities | Modern ocean volume, southern polar deposits and detected water vapour | Regional ice depth, global mean shell thickness and inferred dissipation |

The observations were withheld from parameter fitting. They share background quantities such as radii with the models. The exercise tests consistency against selected independent estimates, with no claim of statistical independence between all datasets. The [first-run record](../tools/reproduce/history/first-run.md) separates the seven proposed water cases from the four follow-up cases. The scenario ranges carry no probabilities. They omit many uncertainties, including the distribution of accessible hydrogen and heat transport through deep ice.

Each table uses 100, 1,000 and 4,500 Myr as common ages. Solar age starts here at **100 Myr**, after early accretion, with zero accumulated dose. Each moon starts at its own idealized warm state at **0 Myr**. Equal ages in these experiments do not specify simultaneous events. Present-day comparisons use the solar endpoint at 4,570 Myr and the nominal moon endpoint at 4,500 Myr.

## What do the observations constrain?

- **Earth.** [Charette and Smith](https://tos.org/oceanography/assets/docs/23-2_charette.pdf) estimate an ocean volume of 1.332 billion km³. At a reference water density of 1,000 kg/m³ this gives approximately 1.332 × 10²¹ kg. Only a lower inventory check is meaningful. Excess retained water could be stored elsewhere.
- **Mars.** [Plaut et al.](https://pubmed.ncbi.nlm.nih.gov/17363628/) found enough ice-rich material at the south pole for about 11 m of global water equivalent. This gives an approximate floor for a model that pools all reservoirs. The global equivalent depth is mass divided by 1,000 kg/m³ and the planet area 4πR². It does not specify the local ice depth.
- **Venus.** [Venus Express VIRTIS](https://doi.org/10.1029/2009GL041770) detected 22–35 ppmv of water at 30–40 km, with an uncertainty of ±4 ppmv. The model tracks pooled water. Its only test here is whether any remains. Even a very large reservoir satisfies this weak condition. The model cannot infer a vapour mixing ratio.
- **Europa.** [Juno microwave measurements](https://www.nature.com/articles/s41550-025-02718-0) give 29 ± 10 km along the 2022 flyby swaths under a pure-water, conductive interpretation without convection. A salinity of 15 mg/kg would reduce the estimate by about 5 km. We retain the original 19–39 km interval and report the offset as a regional comparison. The model has no latitude dependence.
- **Enceladus.** [Čadek et al.](https://doi.org/10.1002/2016GL068634) obtained a mean 18–22 km crust from Cassini gravity, shape and libration using ocean densities of 1,030–1,050 kg/m³. The south polar thickness and power are different observables. Our idealized density and spherical geometry also differ from this inversion.
- **Titan.** [Petricca et al.](https://www.nature.com/articles/s41586-025-09818-x) infer approximately 3–4 TW of dissipation from Cassini tracking and find the tidal response inconsistent with a global subsurface ocean. The comparison uses the tidal source alone, excluding radiogenic heat. Their interpretation allows efficient convective heat removal. Our conductive model resolves only the upper 154 km of the water layer. About 551 km of deeper material has no assigned phase. A positive melt equivalent carries no information on connectivity.

The [comparison file](system-history/comparisons.csv) marks three other estimates as **context**. The D/H reconstruction by [Villanueva et al.](https://pubmed.ncbi.nlm.nih.gov/25745065/) gives early Mars at least 137 m of water equivalent under its assumptions. The model's initial epoch is different. The [MAVEN extrapolation](https://doi.org/10.1016/j.icarus.2018.05.030) includes a 23 m water-equivalent loss estimate based on other channels and a different integration interval. The early [Pioneer Venus interpretation](https://doi.org/10.1126/science.216.4546.630) suggests outgassing of at least 0.003 terrestrial oceans. That quantity measures neither the starting inventory at 100 Myr nor subsequent loss. These rows have no pass criterion.

## How to read the discrepancies

The median track empties the prescribed reservoirs by about 2,912 Myr on Earth, 1,385 Myr on Mars and 1,397 Myr on Venus. Reducing the available H fraction to 10⁻⁴ in the follow-up retains about 99.65% on each planet. Under the active diffusion limit both the available mass and loss rate scale with planet mass. The common retention fraction follows from those assumptions. Normalizing the solar tracks to common modern X-ray and EUV levels leaves about 7.905 × 10²⁰ kg on Earth in the slow case, still below the ocean estimate. The next comparison needs time-dependent atmospheric supply, exchange with other water reservoirs and escape channels beyond this H-only budget.

For maintained eccentricity, Europa gives 3.93 km of ice and Enceladus 30.52 km. Forcing the orbit to circularize freezes both active layers. An intermediate eccentricity or extra heat source should be tested independently before attributing the difference to one mechanism. Titan reaches 295 GW of tidal power, roughly a tenth of the lower observational estimate. Tripling heat removal suppresses its nominal 80.4 km of melt equivalent even with maintained forcing. This illustrates sensitivity to transport. It cannot resolve the geometry or rheology favoured by Cassini.

## Numerical acceptance

`system_history_0` and `system_history_1` check the physical and numerical invariants in each native build. `system_history_parity` checks repeated output, byte equality across modes, complete age coverage, finite values, mass conservation, monotonic dose and loss, shell bounds and comparison provenance. It rejects corrupted histories. The CSV regression comparison to this archived run permits a relative 10⁻⁷ or absolute 10⁻¹² in the reported units for cross-host rounding. Observation labels must match exactly. CTest success covers numerical integrity and faithful reporting, including the recorded discrepancies.
