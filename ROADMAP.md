# GENESIS development plan

## R4.2 · C17

Verify certificates for unresolved parent contacts and retain all R4.1 controls. No admission without strict overlap. See research/ms10q-r42-c17/PROTOCOL.md. H1 closed.

## R4.1 · C17

Compare frozen adaptive contact proof with R4 in a separate package on six original probes and 109 links. See research/ms10q-r41-c17/PROTOCOL.md. H1 closed.

## R4 · C17

Isolate adaptive SDF after C23 freeze. At each stage including partial work commit a separate HANDOFF.md with code SHA, checks, failures and next step. Audit all outgoing history then push only the integration branch and verify origin SHA. Unsafe history blocks transfer. See research/ms10q-r4-c17/PROTOCOL.md. H1 closed.

## R3 / S1.1 · C17

Compare three section validators on identical exports, separately from candidate seam geometry. See research/ms10q-r3-c17/PROTOCOL.md. H1 closed.

S1 · Separate section measurement on fixed R2 bytes after the C4 lock.

R2 · Stage 1 junction repair and frozen E2 replay. No owner review.

R1 · Stage 1. Test owner repairs separately and together on the frozen Q1/E1 protocol before any review.

## 1. Morphospace 1.0 · active

Build a shared, versioned trait vector → body plan → surface and skeleton → GLB pipeline.
Python is the offline reference. The native plugin currently supplies the ECS
snapshot. Freeze the versioned schema, units, seed semantics and reference outputs
for a future native port. Manual vectors exercise the generator. They are fixtures, never targets for selection.
Keep simulation state in ECS. The exporter consumes a snapshot and a seed.
Reuse procedural growth, Origins and fauna. No external meshes, species switches or
per-reference geometry. Old gallery assets remain available separately.

**Acceptance**

- [Q1](docs/morphospace-q1.md) is mandatory before owner review. Verify
  smooth surfaces, all plan parts and dimensions, per-class triangle caps,
  procedural PBR and deterministic embedded textures. Record before/after
  metrics and time in the [report](docs/morphospace.md). No previews.
  Allow one owner session on the accepted final render set only. Substantial
  geometry changes after exposure require a different human reviewer.
- All 14 references are required. Plants include a tree, grass, shrub, fern and
  cactus-like form. Animals include a fish, quadruped, bird, arthropod, bipedal
  humanoid, serpent, medusa, cephalopod and terrestrial hexapod.
- Render each exported asset in Renderer3D with PRISMA. Freeze unlabeled views,
  shuffle them and record independent recognition per class before revealing keys.
  C13 and the human project owner each review all 14 independently. Present
  the owner with a separately shuffled set of seven anonymous sheets (two
  numbered objects per sheet, two views per object) and a blank response form.
  Withhold both answers and the mapping until the human has submitted free-text
  responses, allowing “unknown”. Commit the shuffled set and scoring rules first.
  Record both sets of responses before revealing either key. Report both
  outcomes separately. Count a class only when both C13 and the owner recognize
  it correctly. Require 14/14, with no omission of unknowns or substitutions.
  Missing evaluations remain open. One reviewer is a usability check only.
- Under [E1](docs/morphospace-q1.md), allow only declared, reversible
  part births and removals. Preserve continuous traits of surviving parts.
  Keep all original samples and test additional event boundaries.
- Exercise all 91 unordered pairs. Test endpoints, interior samples and both sides of
  topology changes. Check continuity, finite attributes, winding, normals, positive
  triangle area, self-intersections across all primitives, valid joints, inverse bind
  matrices and normalized skin. Include deliberately corrupted fixtures. Discrete
  sampling cannot prove validity for every real interpolation parameter.
- Same vector and seed produce byte-identical GLBs across processes and both
  numeric modes. Require both packaged CTest runs, recorded hashes and raw failures.
- Deliver `docs/morphospace.md` with units, ranges, seed semantics, assumptions,
  limitations, renders of references and transitions, commands and measured results.
  See [current ownership and evidence](docs/handoff.md).

## Proposed product and stages 2–6 · approval required

Only stage 1 is active. None of the following proposals authorizes development,
calibration or performance runs. No new ocean, atmosphere, radiation or oxygen
calibration is scheduled. Core 2.0/2.1 stays on separate research branches.
A Core merge needs a separate decision. Deliver Morphospace from the clean
`delivery` and `package` branches without Core commits, build targets or journals.

### Product and reporting contract

Accept planet mass and/or radius, orbit including eccentricity, stellar type,
age and luminosity. Accept composition and atmosphere where known. Record
measurement units, uncertainty, source, prior ranges and sampling weights for
every uncertain input, including a missing mass or radius, rotation, water
fraction and atmospheric composition. Do not silently substitute Earth values.

Report a distribution across thousands of seeded runs, spanning no life through
specific forms with representative GLBs and renders. Preserve run IDs, input
draws, seed, model revision and the rule for selecting each example. Earth is a
held-out exam. No species hints, target classes, reference vectors, prescribed
appearance dates or desired outcomes may enter generation or selection.

Keep three distinct panels in every report, including null results.

1. **Conditions.** Show physical histories and uncertainties for liquid water,
   energy sources, coarse chemistry and the timing and duration of habitable
   windows. State the window definition. A run with no eligible window is valid.
2. **Appearance of life.** Require the user to supply either a probability per
   eligible window or a rate per unit time within a window. Display the units,
   window aggregation rule, duration and dependence assumptions. Never derive
   this input from physics, fit it to Earth or hide it in defaults. Run at least
   three explicit user scenarios (pessimistic, middle, optimistic) on paired
   physical histories. Keep their results separate. Show counts and fractions
   for no window, windows without emergence, and emergence. Report subsequent
   extinction separately when reporting the final census. No window means no
   emergence under this model.
3. **Conditional forms.** For each scenario, condition on life having appeared.
   Show class frequencies, size and trait distributions by epoch, uncertainty,
   sample counts and representative GLB/render links. Define whether counting
   runs, populations or individuals. Retain extinct runs and report any
   survival-conditioned summaries separately. With zero emergences the
   conditional distribution is undefined. Show this explicitly.

Tag each claim individually as **проверено на данных** (cite independent data
and error), **следует из физики** (give the law, domain and assumptions), or
**экстраполяция** (give the unsupported range or scenario dependence).
Mark emergence inputs separately as user assumptions. Model-dependent outcomes
inherit that qualification. Report observationally indistinguishable parameter
sets and sensitivity to priors. Keep the earlier examples of 12 atmospheric
histories at one pressure and 15 indistinguishable early-Earth points as
equifinality cases to reproduce, without picking one privileged history.

### Proposed performance gate for stages 3–4

Register before implementation, subject to owner approval. Target **p95 ≤ 100 ms**
per single-thread planet run on a pinned reference CPU, in each numeric mode.
Use a release build, 100 warm-ups and 1,000 fixed, stratified, measured runs
per mode. Freeze hardware, compiler, inputs, seed list, time horizon and time
resolution before timing. Use elapsed wall time from input decoding, sampling
and condition history through the first complete trait vector, or to the same
declared horizon if no form appears. Include every failed run in the report.
Exclude rendering, meshing, GLB export and process startup. Record those costs
separately. Never shorten the scientific horizon to meet the budget.

At stage 3 record the conditions-only split. At stage 4 require a packaged CTest
`planet_first_form_budget` in both modes. Report median, p95, maximum and counts
for first-form and no-form strata. Require the p95 bound independently for each,
fail on missing strata, errors or timeouts. Use a fixed reference runner for the
gate. This is a proposed threshold, with no measured baseline yet.

### 2. Physical constraints

Map body scale, gravity, fluid density and stellar spectrum to feasible trait
ranges. Review primary sources for mass scaling, support loads and bone strength
under gravity, lift and wing loading versus air density, and photosynthesis
versus spectrum. Inventory SDK equations and units against each source.
Require dimensional checks, analytic limits, stated validity ranges,
preregistered tolerances on independent measurements, sensitivity sweeps and
explicit out-of-domain results. No target species in the constraints.

### 3. Planet → conditions over time

Generate time-indexed temperature, surface illumination, water availability,
energy and coarse chemistry as the star ages. Reuse simplified, fast components
of PlanetCycle, planet-history and climate where appropriate. Do not restore
detailed atmosphere or ocean chemistry. Sample explicit priors for unknowns.
Report which inputs dominate each outcome and identify degenerate solutions.

Acceptance requires reproducible ensembles, sensitivity rankings with uncertainty,
a successful no-window control and a convergence check on time resolution.
Preregister Earth chronology sources, event definitions, dating uncertainty,
matching rules and tolerances before evaluation. Compare predicted windows and
environmental history against the geological record without fitting or injecting
observed dates. Publish misses as well as matches.

### 4. Epochs, niches and trait evolution

Derive niches from stage 3 histories. Apply the user-supplied emergence
scenarios only to eligible windows. Evolve heritable form traits without
gene-level or molecular simulation. Record ancestry, niche occupation,
extinction and changes to morphology over time.

Require thousands of runs, seed replay, the CTest budget above, traceability
from each sampled form to a vector and GLB, closed-niche and zero-emergence
controls, time-step sensitivity and separate reports for all three scenarios.
Reject use of Earth fixtures as founders, selection targets or scheduled events.

### 5. Earth as a held-out exam

Freeze independent observations, held-out habitats and epochs, null models,
class definitions, statistical metrics and pass bounds before opening results.
Use general rules and Earth inputs only. Evaluate emergence of recognizable
terrestrial classes, size distributions and convergent traits across seeds.
Do not infer the emergence parameter from the fact that life exists on Earth.
Check cognition separately from bipedal posture. Require registered bounds,
uncertainty intervals, equifinality analysis and a full record of failures.
Do not tune on this exam.

### 6. Other planets, native runtime and Studio

**Mandatory C++ port.** Inside the GENESIS plugin, implement the complete
ECS snapshot → plan → surface → skeleton and skin → GLB pipeline. The game
and Studio must regenerate geometry over time without Python, subprocesses
or prebaked reference assets. Keep Python as the offline oracle. Preserve the
portable C17 contract and C18 schema, including scalar widths, units, ordering,
rounding, random stream and byte encoding. No NumPy-specific semantics.

Require **byte-for-byte identical GLB output to Python** for equal schema,
vector and seed across both numeric modes, repeated processes, all 14 fixtures,
the transition suite and held-out vectors. Pin oracle and toolchain versions.
Compare bytes directly and record hashes. Geometric tolerances cannot waive
a mismatch. Require CTest in both modes, deterministic save/restore and measured
runtime and memory against budgets approved before testing.

Verify identical plugin entry points in both hosts, InputFlow controls, time
scrubbing, rig motion and photorealistic Renderer3D/PRISMA output. Compare
multiple planets under paired inputs, including lifeless outcomes. Require
all three reporting layers, reproducible example selection and an Earth
regression run. Label speculative forms explicitly.

## Historical work · retained for reference

Original numbering below is independent of stages 1–5. Prior results, code,
negative findings and links remain available. Outstanding work in entries 23–57
is paused because the immediate priority is a testable link from traits to visible
form. Earlier next steps do not authorize new calibration.

1. **Prototype · Gravity experiment.** Package a native AIVERSE plugin, compare
   two inherited traits in tree, quadruped and human reference
   populations, and test identical starting conditions at 0.5, 1 and 2 g. The offline baker produces three textured GLB variants per lineage and matching PNG captures. See [measurements](docs/gallery.md).
2. **Planet inputs.** Model orbital forcing, trophic transfers, digestion and cellular cost. Connect existing planetary and climate data. Introduce
   explicit light and water budgets, environmental history and saved branches.
3. **In progress · Traits and morphology.** Build a 10 + 10 + 10 reference collection. Add separate deformation regions, a material profile and independent dimension checks. Add correlated traits, branching plant development,
   then animal skeletons, locomotion and human reference rigs. Check physical
   limits separately from the selection model.
4. **Ecology.** Connect existing resource and population owners. Test competition,
   isolation, extinction and divergence across habitats.
5. **Genesis Lab.** Compare histories and inspect ancestry in Studio. Separate
   calibrated Earth scenarios from exploratory runs. Track uncertainty in both.

6. **Prototype · Tree development.** Generate a crown and trunk from energy and inherited traits. Compare three orbits at a fixed camera and seed.
7. **Atmospheric selection.** Track gas fractions and partial pressures, compare two inherited crown strategies and propagate primary production through diets.

8. **Biosphere experiment.** Combine planetary forcing, moisture storage, cell
   resource costs and alternative metabolic strategies with competing populations.
   Track inherited divergence, extinction and ancestry. Render the resulting
   morphology from the same history and compare six scenarios with equal founders.

9. **Procedural fauna.** Generate a grazer from the living community on each world, use explicit historical snapshots for extinction, and verify articulated anatomy and real captures.

10. **Origins experiment.** Select alternative consumer body plans without a vertebrate ancestor. Compare topology and extinction across six planets against the shared grazer control.

11. **Consumer physiology.** Couple inherited internal functions and movement costs to survival, selection and the community food stocks. Compare all six worlds with each mechanism disabled separately.

12. **Real planetary data.** Compare physical conditions across documented planets and use compatible data for controlled experiments with explicit limits.

13. **Coevolution.** Test an initially lifeless environment with changing resources, alternative modes of life and oxygen accounting. See the [experiment and controls](docs/coevolution.md).

14. **Scientific calibration.** Compare against independent profiles, distinguish water activity from bulk abundance, and track redox energy and elemental stocks with explicit units.

15. **Earth to cumulative culture.** Compare an Earth reference to dark, sterile, resource-limited and alternative-solvent controls. Record biological and behavioral transitions separately from the geological reference.

16. **Element inventory.** Index all 118 elements by atomic number and symbol. Allocate accessible stocks to solvents and a finite chemical box, and report unmodeled inventories. Include property coverage and mineral and cofactor controls.

17. **Earth checks.** Compare climates with field productivity estimates held out by country. Report when geological observations disagree with simulated histories.

18. **Chemistry coverage.** Validate published aqueous equilibria and isolated atomic charge transitions. Report gaps separately for every element.

19. **Earth geochemistry.** Couple finite oxygen sinks, carbon and phosphorus cycling and element transport to the unseeded Earth experiment. Audit mass closure and evaluate the proposed chronology against observations. [Results from 105 experiments](docs/earth-geochemistry.md) show that the full oxygen history remains unresolved.

20. **Earth chronology.** Test variable volcanic gas fluxes and carbon burial using constraints independent of the atmospheric oxygen record. Reserve multiple eras for evaluation.

21. **External disturbances.** Isolate heat, aerosol dimming and material inputs from impacts and eruptions in controlled Earth histories. Check the fate of volcanic gases and nutrients. [18 controlled runs](docs/pulses.md) verified timing effects and material balances. A physical time scale for short events remains open.

22. **Planetary history.** Couple core and mantle cooling, plate motion, dynamo evolution, stellar forcing, atmospheric loss, endogenous disturbances, ice feedback and population collapse diagnostics to the Earth experiment. Separate model assumptions from observations. [53 trajectories](docs/planet-history.md) reproduced in both numeric modes. Heat flow, glacial duration and free oxygen disagree with the Earth record.

23. **Open work paused · morphology first.** **Independent calibration.** Test thermal and atmospheric parameters on observations, resolve short disturbances separately, then check held-out ice and oxygen trajectories.

24. **Open work paused · morphology first.** **Spatial and temporal Earth controls.** Couple moving continental geography and short event integrals to the geological clock. Publish calibration inputs and evaluate independent Earth epochs and numerical convergence. [Results](docs/earth-reconstruction.md) include 76 histories, three time-resolution controls and an atlas. All 34 thermal candidates miss the Archean temperature and Cryogenian glaciations.

25. **Open work paused · morphology first.** **Source and sink constraints.** Test crustal and mantle heat inventories separately. Evaluate gas sources alongside escape against withheld pressure observations.

26. **Open work paused · morphology first.** **Regional Earth system.** Connect a separate crust and mantle, finite gas sources and regional land/ocean climates to the Earth history. Test thermal, gas and habitat budgets and compare with earlier controls. [Results](docs/earth-system.md) include 64 histories, three-layer thermal audits and a climate atlas. All 158 modern thermal candidates overheat the Archean mantle. Twelve atmospheric histories fit the same modern pressure.

27. **Open work paused · morphology first.** **Independent Earth constraints.** Test evolving crustal heat production, atmospheric mass per unit area and meridional heat transport against separate observations before evaluating oxygen accumulation.

28. **Open work paused · morphology first.** **Circulation and regional ecosystems.** Couple atmospheric heat and moisture, ocean exchange through open passages, regional population dynamics and evolving crustal inventories. Compare each process with the same Earth control. [Results](docs/circulation.md) include 48 histories, a circulation atlas and a schema 13 control. The default evolving crust reaches its thickness limit in five states.

29. **Open work paused · morphology first.** **Regional constraints.** Test latitude profiles against temperature and precipitation observations. Resolve isolated land masses within a latitude band and distinguish oceanic from continental crust.

30. **Open work paused · morphology first.** **Evolutionary transitions.** Connect regional phosphorus supplies, inherited population markers, oxygen production and sinks, and competition between solitary and collective strategies. Distinguish model thresholds from the geological record and test matched counterfactuals. [Results](docs/transitions.md) include 44 transition trials and 25 oxygen sensitivity trials. The default persistent oxygen rise is about 1.09 billion years late relative to the selected reconstruction.

31. **Open work paused · morphology first.** **Independent checks of oxygen history.** Constrain the reactive share of crustal iron and primary production independently of oxygen chronology. Compare multiple intervals and local habitat records before applying the model beyond Earth.

32. **Open work paused · morphology first.** **Inheritance, organisation, food webs and ancient Earth.** Test linked heritable traits, changing cell roles and tissue and organ functions. Couple local feeding and selection through Ecology. Fit oxygenation ages and report withheld checks and seed sensitivity. [Results](docs/complexity.md) include 40 trials and [60 parameter combinations with eight additional histories](docs/ancient-earth.md). Predators appeared in five of sixteen paired trials. The selected parameter set produced one oxygen rise and underestimated modern oxygen.

33. **Open work paused · morphology first.** **Independent constraints on oxygen cycling.** Check volcanic reducing fluxes and organic burial against independent time series. Test whether the resulting dynamics recover repeated oxygen drops and modern oxygen without fitting those observations.

34. **Open work paused · morphology first.** **Carbon and respiration.** Track living and detrital carbon, couple evolving respiratory phenotypes to actual oxidation and food supply, and vary volcanic fluxes within finite inventories. Compare matched Earth histories and check conservation on every step. [Results](docs/carbon.md) cover 60 runs, including 16 paired histories. The new source lowers final oxygen in all pairs. Repeated drops occur in some histories, far later than the selected Earth chronology.

35. **Open work paused · morphology first.** **Primary productivity without light.** Separate chemical energy release from carbon incorporated by primary producers. Test the dark control without atmospheric oxygen, close all carbon and energy balances and quantify sensitivity to the supply of reducing gases.

36. **Open work paused · morphology first.** **Dark primary production and early ecosystems.** Connect finite hydrothermal supplies, light-independent carbon fixation, nitrogen and sulfur cycles, ocean oxygen exchange and membrane selection. Test the budgets, compare with earlier histories and evaluate ancient Earth evidence. [Results](docs/origins-cycle.md) include 52 histories and a [15-point early Earth screen](docs/early-ecosystems.md). All 15 points met the minimum age criterion, which left the parameters unconstrained. The modern oxygen target was missed throughout.

37. **Open work paused · morphology first.** **Local constraints on early ecosystems.** Compare reducing flux and primary production in distinct habitats using independent observations. Separate fluid supply, carbon uptake and maintenance losses before extrapolating beyond Earth.

38. **Open work paused · morphology first.** **Prebiotic selection.** Separate spontaneous assembly, parent-dependent copying, inheritance and decay in an abstract finite population. Compare the transition into regional ecology against loss of assembly, copying, fidelity, material or energy. Audit conservation and test earlier Earth modes. [Results](docs/prebiotic.md) cover 107 histories and a [sensitivity audit](docs/prebiotic-gaps.md) of 96 inputs at two reference settings. All 16 default populations died out. At half tectonic mobility all survived, with a different first habitat.

39. **Open work paused · morphology first.** **Where the first population survives.** Test alternative founding regions under identical geology, sensitivity to rounding and spatial resolution, local resource closure and migration before attributing survival to tectonics. Track the ancestry of subsequent guilds and separate copying time from geological time.

40. **Open work paused · morphology first.** **Coupled Earth processes.** Test aqueous speciation, local thermodynamic limits, region-specific finite chemical resources and separate chemical and inheritance updates within a geological interval. Compare controls, conservation and sensitivity to time resolution. [Results](docs/earth-processes.md) include 143 runs. At fixed geology, 24 of 64 source sites crossed the recruitment threshold, with 18 populations still present at the final step. [Paired controls](docs/process-regions.svg) separate two source locations from changes in tectonic mobility.

41. **Open work paused · morphology first.** **Gas exchange, source geography and independent validation.** Test finite gas and water inventories against measured regional ranges, follow changing alkalinity and compare multiple simultaneous sources with alternative locations under matched forcing.

42. **Open work paused · morphology first.** **Marine chemistry and independent origins.** Couple salinity and finite air–water CO₂ exchange to regional chemistry. Share one throughput budget across simultaneous sources and isolate constraints on multicellular organisation. [Results](docs/earth-ocean.md) include 161 runs and [704 diagnostics](docs/multicell-limits.md). Two sources recruited independently in six trials. No population persisted through the final step.

43. **Open work paused · morphology first.** **Independent checks of climate and ocean chemistry.** Validate conversion of atmospheric inventory to greenhouse forcing, salinity-dependent freezing, measured water chemistry and the interval of local liquid water. Evaluate evidence and migration before changing the multicellularity criteria.

44. **Open work paused · morphology first.** **Independent checks.** Freeze [PS94 metrics](docs/ps94-protocol.md) before scoring. Separate migration opportunities, crowding, gross flow and positive net influx. Preserve the seasonal reference for future forcing tests. Keep geological evidence out of fitting. [Independent report](docs/independent-benchmarks.md) includes the PS94 comparison, opposite climate biases, 48 migration histories and 288 paired source trials.

45. **Open work paused · morphology first.** **Physical controls before fitting.** Relate atmospheric inventories to partial pressure, compare radiative fluxes under matched boundary conditions and establish an independent cruise for evaluation of expanded ocean alkalinity.

46. **Open work paused · morphology first.** **Independent scientific diagnostics.** Integrate coordinator controls. Examine dry atmospheric partial pressures and bounded greenhouse forcing, extended marine alkalinity on a separate cruise, seasonal insolation and liquid refugia without changing legacy evolution. [Schema 22](docs/earth-season.md) adds explicit column, seasonal and seawater diagnostics. The Atlantic comparison covers 1,565 independent bottle samples. Planetary and biosphere coordinator audits are included.

47. **Open work paused · morphology first.** **Boundary conditions and coupled time scales.** Validate CO₂ forcing against independent radiation data and the seasonal model against observed temperatures. Define reference area, atmospheric composition, pressure and thermal substeps before coupling seasonal diagnostics to long-term evolution.

48. **Open work paused · morphology first.** **Radiation and population resolution.** Replay the CERES and demographic controls, compare automatic and fixed source regions under matched ice feedback, and reconcile local loss with temperature and water access. [Results](docs/radiation-population.md) cover six matched climate pairs and three local extinction histories. With ice feedback off the temperature gap persists. One baseline-resolution population disappears while liquid water is still present when exchange is disabled.

49. **Open work paused · morphology first.** **Closing coupled budgets.** Define the physical unit of abundance, time interval and biomass cost before rerunning resolution controls with feedback. Test independent outgoing thermal flux, separating optical effects from ice extent.

50. **Open work paused · morphology first.** **Coupled ocean experiment.** Isolate salinity-dependent freezing and extended alkalinity in the Earth history runner. Compare liquid availability, chemistry coverage and population loss with the legacy simulation. [Schema 23](docs/coupled-ocean.md) covers 24 matched variants and six legacy controls per mode. A wet source crosses the chemistry limit five ticks before its first zero count.

51. **Open work paused · morphology first.** **Cold ocean coverage.** Test carbonate equilibrium and gas transfer against independent subzero measurements. Report unresolved exposure before interpreting population outcomes and compare the numerical population controls at fixed physical biomass.

52. **Open work paused · morphology first.** **Cold ocean experiments.** Test cold carbon speciation, surface brine partition and finite air–sea transfer. Retain the schema 23 reference, distinguish observations from extrapolations and audit the region 47 energy boundary. [Schema 24](docs/cold-ocean.md) includes two independent pH samples, twelve cold histories, a separate brine and wind flux reference, and 32 local cohort trajectories.

53. **Open work paused · morphology first.** **Scale and population controls.** Reconcile the first zero at 297 with the separate cohort budget. Test atmospheric area and inventory invariance against the [recorded discrepancy](research/planetary-validation/scale.csv). Keep the original controls and unresolved cases.

54. **Open work paused · morphology first.** **Atmospheric column audit.** Reproduce the isolated radiative-convective column, separate clear-sky and cloud contributions and check the area assumptions against the planetary reference. [Results](docs/atmosphere-audit.md) cover four seasonal configurations and a dry area control in two numerical builds. Keep runtime histories unchanged pending fixed-profile validation.

55. **Open work paused · morphology first.** **Clear and cloudy columns.** Pre-register independent profile comparisons at fixed temperature, humidity, geometry and cloud settings. Track separate reflected solar and outgoing thermal errors, surface fluxes and vertical heating before testing any changes in the coupled histories.

56. **Open work paused · morphology first.** **[Surface chemistry across freezing](docs/ocean-equilibrium.md) (schema 25).** Test continuity of scale-consistent dissociation constants, nutrient alkalinity on measured samples, and coupled carbon transfer against schema 24. Reconcile the independent cohort and area controls.

57. **Open work paused · morphology first.** **Ocean nutrient budgets.** Separate dissolved phosphate and silicate from total elemental stores, reconcile liquid mass and sediment and biomass fluxes, and test independent concentration observations before coupling.
