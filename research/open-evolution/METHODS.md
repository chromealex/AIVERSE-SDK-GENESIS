# C6 · Methods and reproduction

[Plan](PROTOCOL.md) · [Branching control](SUPPLEMENT.md) · [Later diagnostics](EXTENSION.md) · [Sources](SOURCES.md) · [Model audit](AUDIT.md) · [Results](RESULTS.md)

From the repository root set BUILD_ROOT to a writable directory on the
designated external build volume. Use Python with assertions and the standard
library only. Reference replay used CPython 3.15.2. The code targets 3.10+
but byte equality across interpreter versions is unverified. In particular
the seeding, sampling implementation, numeric formatting and transcendental
functions are part of the reproducibility envelope.

```sh
sh research/open-evolution/verify.sh
python3 -B research/open-evolution/study.py "$BUILD_ROOT/c6-tables"
python3 -B research/open-evolution/study.py "$BUILD_ROOT/full.csv" --pedigree dag fixed 0
```

The first command runs checks, repeats all experiments in a fresh external
directory and compares every table and SVG with [observations](observations).
The second writes a fresh result set. The third exports a complete ancestry
file for any representation, arm and integer seed. To check the unchanged
SDK package separately with the pinned engine in AIVERSE_ROOT, run the following commands.

```sh
python3 "$AIVERSE_ROOT/tools/agents/consumer_check.py" --engine "$AIVERSE_ROOT" --rev c5e0fffd57dd87bfadba64f05ce50342fc02ab11 --target native
cmake -S . -B "$BUILD_ROOT/native" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT/native" --target check0 check1 -j 5
ctest --test-dir "$BUILD_ROOT/native" --output-on-failure
```

## Model

The [two decoders](MAPPING.md) map a variable description g into a Boolean
response f(g,e). At each generation the entire opening cohort is frozen.
Each resource context e has supplied fraction h(e), summing to one. For
action a let n(e,a) count claimants. Each participant i earns

    R_i = sum_e h(e) S[f(g_i,e)] / n(e,f(g_i,e))
    w_i = max(0, R_i − c L_i)
    P(parent=i) = w_i / sum_j w_j

Here S = (48,96), L is stored instructions, c is .05, zero in free or 2 in
cost. These are hypotheses. An unclaimed pool expires. The sum of receipts
is at most 144. No fixed fitness per instruction, intelligence or discovered
mask enters the lottery. Frequency dependence can favor an uncommon action.
There is one paid occupancy interval per generation. Construction and upkeep
are combined in c (equivalently c/2 for each in this one-step lifetime).
They cannot be estimated separately here. Costs reduce tickets and cannot
become matter. Each occupied generation replaces 24 slots by independent
draws with replacement. Zero total ends a run. The population ceiling and
automatic reproduction are strong assumptions. The separate [demographic
experiments](POPULATION.md) let counts fall and recover.

Unweighted arms give every parent equal probability. Distributed and gradual
supply use two fractions evaluated by the same cohort, with no spatial
barrier. Block C handles spatial exchange separately. D uses the registered
operator probabilities. One uniform donor can include the primary parent.
A splice can preserve the original program. Count attempts separately from
actual changes. Reset discards the chosen parental record before generation
of the program. Random search also discards it and draws a complete program.
The budget matches newborn evaluations, neither random draws nor instruction
executions. Search, reset and inherited runs sample different priors.
The point arm changes both length freedom and donor availability, so its
contrast cannot identify an isolated effect size for crossover.

## Record definitions

* [runs](observations/runs.csv) stores all 576 histories, [series](observations/series.csv)
  their sampled trajectories, [summary](observations/summary.csv) means,
  sample SE and extrema, including differences paired by seed. The reuse
  of seeds pairs initial streams. Different proposal laws consume different
  numbers of draws. No test treats the two encodings as independent
  replicates of an identical random variable.
* first and last are primary-descendant shares of the second founder type,
  padded in free and cost. At the first replacement divide by .5 for
  realized relative success of that type in a balanced start. Subsequent
  shares track root ancestry, not current response or donor ancestry.
  Reset/random have no inherited root and the recorded zero shares are
  inapplicable. modal is the smallest most frequent final mask.
* novel counts first appearances of masks outside the starting set. retained
  means present at the end, including returns. sustained is an auxiliary
  five-consecutive-generation occupancy statistic. It need not follow one
  line and can include independent rediscovery. This five-step window was
  coded before the runs but was not a registered primary endpoint. losses
  counts all present→absent transitions, including founder masks and repeats.
  Divide by elapsed generations for a loss rate. q1–q4 are new masks per
  quarter. Only D has quarters of length 256. plateau is a zero last quarter.
  diversity averages concurrent distinct masks. size averages length over
  evaluated newborns. final_* averages [structural measurements](MAPPING.md)
  over the last cohort.
* copies counts untouched transmissions. edits counts actual program changes
  by the single edit after any splice or reset. neutral counts those preserving
  the mask, regardless of cost. blocked counts proposals outside size bounds.
  transfers counts splice attempts. depth is the maximum cumulative number
  of record changes along any primary path. Each changed description starts
  a new line. An unchanged child continues its primary line. Independent
  draws always start new lines. lifespan averages completed line durations
  within a run. ended is their count. censored excludes surviving lines
  from that mean and reports their number separately.
* [Ancestry extract](observations/ancestry.csv) contains generations 0–16 of
  fixed DAG seed 0. IDs are local to the run, 24t + slot. Offspring and donor
  counts refer to the next generation. Extinction is the first generation
  without an exact-line carrier, blank if still present at 1024. These fields
  use the full run. Donors and primary parents identify the two potential
  inputs. A missing edge is −1. A graph change describes the proximate
  operation, not evidence that the change was adaptive. [First discoveries](observations/discoveries.csv)
  retain the lowest-ID witness at a simultaneous appearance. [Events](observations/events.csv)
  and [ceilings](observations/ceiling.csv) follow the explicitly later plan.
* [Block C](POPULATION.md) documents all regional and demographic fields.
  [Five levels](LEVELS.md) gives the exact covariance decomposition.
  [Interfaces](INTERFACES.md) separates the proposal from SDK integration.

## Checks and boundaries

[Independent verification](independent.py) computes tables via truth strings,
allocation via rational arithmetic, parent choices via a cumulative distribution,
and discoveries and survival by inverting event logs. It checks every study
arm at seed 7 through generation 65 with reversed parent order and a JSON
restart after generation 31. The checkpoint stores population, generation,
arm, representation and random state. Archive earlier log rows for cumulative
statistics or replay the prefix. The replay is exact for this discrete model.
Subdividing the observation clock preserves reproductive events. There is
no continuous-time convergence claim. [Mapping](mapping.py) checks 20,000
program evaluations. [Population](population.py) uses a separate count-chain
calculation for drift. [Bridge](bridge.py) tests approval and replay boundaries.
All study models are offline analyses. They add no engine algorithms.
