# C6 · Evidence and reusable designs

The question is whether descendants produce an input–output relation absent from
the founders, how long it persists, and how often the same event occurs under a
null process. A change to a stored record alone cannot answer this question.
This review extends [the SDK research survey](../../docs/related-research.md).
It compares publications with publicly documented implementations. No external
simulator was run, linked, or vendored. Links to software describe design
precedents, so reproducing the C6 experiment requires no checkout of those projects.

## Digital systems and artificial life

| Evidence | What the designer supplies | What can emerge and how to measure it | What C6 can reuse and where the analogy ends |
| --- | --- | --- | --- |
| [Lenski et al. (2003), Avida](https://www.nature.com/articles/nature01568) · [configuration](https://github.com/devosoft/avida/blob/master/avida-core/support/config/avida.cfg) · [environment file](https://github.com/devosoft/avida/wiki/Environment-file) | Virtual instructions, founding replicator, task definitions and reaction rewards. | Different sequences of changes led to the EQU logic operation. Count independent origins, trace the first successful lineage and replay intermediate instructions. | Reuse ancestry and controls that remove intermediate advantages. A rewarded task can reveal alternative routes to a specified computation. It cannot establish the spontaneous origin of its value or general intelligence. Keep the novelty observer out of reproduction. |
| [Ray (1991), Tierra](https://tomray.me/pubs/alife2/Ray1991AnApproachToTheSynthesisOfLife.pdf) · [manual](https://tomray.me/pubs/doc/index.html) · [distribution record](https://www.tomray.me/tierra/source/) | Virtual machine, memory allocation, instruction scheduling, removal rules and initial copier. | Shorter programs and dependencies on other programs can arise. Track abundance by length, interaction dependence, turnover and coexistence. | Account for finite resources and test whether a smaller structure can outperform a larger one. Scheduling and memory policy change the competitive environment. CPU time has no automatic interpretation in joules. |
| [Chan (2019), Lenia](https://www.complex-systems.com/abstracts/v28_i03_a01/) · [interactive implementation](https://github.com/Chakazul/Lenia/blob/master/JavaScript/Lenia.html) | A continuous-valued field, kernel, growth law, discretization and initial pattern. Interactive search helped find examples. | Localized moving and oscillating patterns can persist. The viewer measures mass, centroid motion and rotation. | Measure behavior under perturbation and check sensitivity to numerical resolution. A stable moving pattern alone gives no parent–child transmission evidence. A field simulator would address a different question from C6. |
| [MSU BEACON](https://researchgroups.msu.edu/beacon-center-study-evolution-action) · [connection to Avida](https://engineering.msu.edu/directory/faculty/ofria) · [Empirical systematics](https://empirical.readthedocs.io/en/latest/library/Evolve/evolve.html) | BEACON is a research center. Each experiment defines its own dynamics. The Empirical library lets a researcher choose a lineage unit, for example a genotype or phenotype. | A realized branching history can produce very different counts under those groupings. Compare extant branches, ancestry depth and phylogenetic diversity. | Record ancestry independently of behavioral equivalence. Preserve secondary donor edges alongside the primary tree. A taxon label in software does not establish a species. No single outcome or metric belongs to the center as a whole. |

## Representation, function and complexity

* **Evolving mathematical graphs.** [Miller's review of Cartesian genetic programming](https://link.springer.com/article/10.1007/s10710-019-09360-6)
  and [HAL-CGP](https://hal-cgp.readthedocs.io/en/latest/) describe a graph of
  primitives with restricted connections and designated outputs. HAL-CGP
  translates a graph into an executable mathematical expression. Wiring,
  shared subexpressions and dormant nodes can vary. Count total and active
  nodes separately. A link can make a dormant part observable without increasing
  size. Reuse this distinction while keeping the search objective of a typical
  expression-fitting benchmark outside the population model. Acyclic graphs
  exclude internal feedback.
* **Register tapes.** [Banzhaf et al., §1.2.1](https://www.cs.mun.ca/~banzhaf/papers/CI-book-chapter.pdf)
  give a variable-length instruction model with indexed registers and distinguish
  effective instructions by tracing dependencies backward from the output.
  The register set and instruction language are supplied. Overwrites can
  silence earlier work and an edit can expose it again. Compare effective
  instruction counts with whole-program responses. Identical instruction
  budgets across encodings need not imply equal access to every response.
* **Many descriptions per function.** [Fortuna et al. (2017)](https://journals.plos.org/ploscompbiol/article?id=10.1371/journal.pcbi.1005414)
  fixed an instruction alphabet, length and Boolean task panel in Avida. They
  found connected sets of equivalent programs and asymmetric access to other
  phenotypes. The fraction of edits retaining behavior and transition counts
  between behaviors measure different properties. Always specify the edit
  distribution. Identical outputs on a finite panel establish equivalence only
  there, unless it exhausts the full input domain. A behaviorally silent edit
  can still change maintenance cost.
* **Information and complexity.** [Adami, Ofria and Collier (2000)](https://pubmed.ncbi.nlm.nih.gov/10781045/)
  studied information about a particular environment in evolving digital
  populations. The environment and reference ensemble matter. [Shannon's
  entropy](https://doi.org/10.1002/j.1538-7305.1948.tb01338.x) measures uncertainty
  under a specified distribution. For example, a uniform distribution on
  four symbols has two bits of entropy per draw even if the decoder ignores
  every symbol. Diversity of records, functional diversity and retained
  environmental information need distinct labels. No monotone trend follows
  for a changing environment or an arbitrary size proxy.
* **Measurement baselines.** [Cilibrasi and Vitányi (2005)](https://arxiv.org/abs/cs/0312044)
  compare objects using compressed lengths. A single compressed byte count
  depends on serialization, compressor and overhead, especially for tiny
  records. It is neither their pairwise distance nor a proof of algorithmic
  complexity. [Newman (2006)](https://doi.org/10.1073/pnas.0601602103)
  measures excess connectivity inside a partition relative to a null graph.
  A structural module count or independent output test needs its own definition.
  Neither alone establishes community modularity under Newman's null.

## Neutral and multilevel controls

**Drift.** [Kimura (1968)](https://www.nature.com/articles/217624a0) motivates
a neutral alternative to explanations based entirely on advantage. The actual
digital null uses [Spanò's haploid Wright–Fisher model, §2](https://warwick.ac.uk/fac/sci/statistics/staff/academic-research/spano/teach/popgen2021/bocconi21_wf_path_properties.pdf).
With independent uniform parental draws with replacement, label frequency
`p` and `N` offspring, the next count has distribution `Binomial(N,p)`.
Consequently the next frequency has mean `p` and variance `p(1−p)/N`.
Substitution into `H = 2p(1−p)` gives `E[H_next] = (1−1/N)H` conditional
on the current state. The probability of missing the label entirely in
`k` independent founder draws is `(1−p)^k`. Drift can erase a label even
with exact transmission. These tests require the stated update rule and no
mutation, migration or differential weighting. They do not predict extinction
of a physical population or automatically cover sampling without replacement.

**Frequency-dependent returns.** [Maynard Smith and Price (1973)](https://www.nature.com/articles/246015a0)
provide a strategic stability framework. [Traulsen and Nowak (2006)](https://pubmed.ncbi.nlm.nih.gov/16829575/)
model finite groups where interactions affect individual reproduction and
groups can split. A cost to a contributor can coexist with a benefit to its
group. Changing group composition and dispersal can change which strategy
spreads. Compare fixation probabilities, realized offspring and within-group
frequencies. The [Axelrod library's Moran example](https://axelrod.readthedocs.io/en/stable/tutorials/new_to_game_theory_and_or_python/moran.html)
selects one reproducer by score and one replacement each round. Its time
unit and variance differ from whole-generation resampling. Explicit payoffs
make cooperation a useful control, with no inference about the origin of
social behavior or multicellularity.

**Accounting.** [Price (1970)](https://www.nature.com/articles/227520a0) and
[the multilevel decomposition](https://pmc.ncbi.nlm.nih.gov/articles/PMC7133503/)
motivate measuring differential success after reproduction. For parental
trait `z`, realized child count `w`, and positive mean count, the identity is
`mean(w) Δmean(z) = Cov(w,z) + mean(w Δz)`. The second term uses the
difference between a parent's mean child trait and its own, with zero
contribution for childless parents. The covariance splits into covariance of
group means and mean within-group covariance when groups are weighted by
parent counts and covariances use population denominators. A multi-source
record needs an explicit rule for assigning reproductive credit. Opposing
signs identify competing contributions in the specified grouping. An
accounting identity alone cannot establish their cause.

## Open-ended evolution

[Taylor et al. (2016)](https://pubmed.ncbi.nlm.nih.gov/27472417/) identify
multiple possible hallmarks. [Bedau et al. (1998)](https://sfi-edu.s3.amazonaws.com/sfi-edu/production/uploads/sfi-com/dev/uploads/filer/b3/e9/b3e9317b-5798-485b-8bb1-3465cd336e0e/98-03-025.pdf)
compare diversity, new activity and cumulative activity in evolutionary
systems including Echo and a random-selection control. [Dolson et al.
(2019), MODES](https://pubmed.ncbi.nlm.nih.gov/30933626/) distinguish
change, novelty, complexity and ecological potential and discuss persistence
filters. Their choice of component and observation window affects the measured
trend. C6 borrows the distinctions. Its counts do not replicate the full
activity statistics or MODES estimators.

Count first occurrences separately from reappearances, compare retention and
loss across windows, and keep an equal-budget random search alongside the
selection-free inherited control. Random exploration can produce novelty.
Selection can preserve a useful solution while reducing diversity. Neither
observation alone establishes ongoing innovation. With `m` fixed probes and
`q` distinct response values per probe, at most `q^m` response vectors are
observable. For the C6 Boolean model all eight inputs are probed, so at most
256 functions are distinguishable, including the founder functions. The decoder may reach far fewer. A plateau can reflect sampling,
constraints or exhausted combinations. A nonzero late discovery rate in a finite
run cannot establish unbounded evolution.

All C6-specific resource laws, costs, operators, group payoffs, thresholds and
sampling schedules are synthetic hypotheses or experimental choices.
[Protocol](PROTOCOL.md) and [methods](METHODS.md) define the local tests.
No empirical biological parameter estimates are imported from these papers.
