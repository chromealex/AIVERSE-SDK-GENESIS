# Science S12 · Generations, drift and adaptation budgets

[Generations.h](../tools/reproduce/geologic/Generations.h) couples a
256-species consumer assemblage to time-varying water temperature,
oxygen and light. The [cohort protocol](../tools/reproduce/geologic/protocol-generations.json)
and [drift addendum](../tools/reproduce/geologic/drift-addendum.json)
separate the original tests from a correction for absorption under coarse
time steps. The known genus-loss fractions enter the report only.

## Which clocks change?

Reuse the [S11](diversity.md) founders, four-cell ranges, thermal breadths,
oxygen requirements, diet classes and initial 0.05 g of consumer carbon
per species. The starting water temperature in each cell sets the local
thermal reference. The three active S9 characters are thermal tolerance,
hypoxia tolerance and detrital diet. S12 carries their marginal frequencies
p separately. This discards associations among traits. The other S9
characters have no effect here.

Species repeat generation lengths T of 1/12, 1 and 6 years. These scenarios
span the order of magnitude of fast [copepod development](https://www.fao.org/4/W3732E/w3732e0t.htm),
[annual marine copepod cycles](https://doi.org/10.1086/705160)
and [herring generation times](https://doi.org/10.3390/fishes8040205)
around six to eight years. Time to maturity and average parental age are
different measures. These are illustrative life histories with the same
feeding model, with no species-specific calibration.

A block lasting Δ years covers Δ/T demographic generations. The inheritance
clock covers g = speed × Δ/T generations. The slow and fast alternatives
change only that clock by factors 0.5 and 2. At fixed environment the
deterministic update integrates

    dp/dg = s p (1 − p) + m (1 − 2p).

Here m = 10⁻⁴ per character per generation is a symmetric **effective**
switching rate, an explicit assumption below S11's 0.001. Individual
quantitative changes can be frequent and small. For example,
[Lynch et al. (1998)](https://doi.org/10.1111/j.1558-5646.1998.tb03697.x)
reported at least 0.6 changes per character per generation in Daphnia
with effects below 2.5% of the mean. As a scale illustration, a rate
of 0.6 with independent centred fractional changes of about 1.3% gives a
second moment near 10⁻⁴ per generation. Neither this conversion nor the
binary representation establishes the switching rate of marine animals.
The zero-mutation control probes dependence on continued variation.

The selection gradient s is the derivative of log recruitment at the
reference phenotype (0.5, 0.5, 0.5) with competitors' grants held fixed.
Water temperature anomaly, respiratory demand and the two rations vary
across a species' four cells. A thermal anomaly D in kelvin changes
metabolic demand by 2^(D/10). Recruitment uses the S11 Gaussian thermal
and oxygen-shortfall responses. The expression fee below contributes
−0.04/0.94 to each marginal gradient. A fixed reference prevents unstable
feedback of a single end-of-block phenotype into the same block.

Exponentiating the two-state growth matrix with diagonal entries
(s − m, −m) and off-diagonal entries m gives the end frequency.
The log growth of summed weights divided by s gives the integrated
frequency. The code uses the analytic neutral limit and a short-step
average for |s|g below 10⁻⁷. The deterministic block averages determine
food and costs. Noise acts on the endpoint. Selection strength, resource
shares and effective sizes are approximated as constant within each
stage. This omits within-block feedback of random losses and can miss
early extinction or rescue. Strong directional selection can drive a
frequency to floating-point fixation even without a random event.

## Finite populations

At each block start, effective size is max(2, N₀ B/K), with live carbon B,
ceiling K = 0.05 g C and founding N₀ strata of 100, 1,000 or 10,000.
These effective sizes are scenario parameters independent of body mass.
For an isolated neutral population with no mutation the
[Wright–Fisher moment](https://pmc.ncbi.nlm.nih.gov/articles/PMC5068858/)
is E[H(g)] = H(0) (1 − 1/(2Nₑ))^g, where H = 2p(1 − p).
The report averages H equally over three traits of each surviving
species. It returns zero if none survive.

The first bounded two-point draw matched this moment but could not
reach either absorbing boundary in one finite step from p = 0.5.
Matching a variance alone leaves fixation timing undetermined.
After recording that problem, the addendum required neutral path equality
for every tested seed and block count.

The revised sampler advances a Poisson clock. At each event take 16
independent Bernoulli draws with probability p and replace p by the
fraction of successes. One jump multiplies expected H by 15/16.
With κ = −log(1 − 1/(2Nₑ)) and a Poisson mean of 16κg jumps, this gives
E[H(g)] = H(0) exp(−κg) exactly. Retaining the wait to the next jump and
the random draw counter makes a neutral path independent of the block
partition. The counter key includes seed, species, trait and draw index.
Losing another species cannot shift the stream. Sixteen is a numerical
packet size. Fixation fractions depend on this approximation and should
not be interpreted as exact Wright–Fisher probabilities.

For nonzero selection or mutation use the effective exposure

    δ = sqrt(s² + 4m²)
    V = κ [1 − exp(−(κ + 2δ)g)] / (κ + 2δ)
    exposure = −log(1 − V).

This damps the conditional drift variance to p(1 − p)V on a relaxation
timescale. This closure for concurrent selection, mutation and drift has
no exact neutral-path guarantee outside the neutral limit.

| Nₑ | Analytic mean H | Simulated mean H | Absorbed out of 4,096 |
|---:|---:|---:|---:|
| 20 | 0.065969 | 0.063730 | 3,366 |
| 2,000 | 0.490098 | 0.489496 | 0 |

Start at 0.5 and advance 80 generations. The 1-, 16- and 256-block paths
gave **identical final frequencies in every replicate**. Both errors
are below the precommitted 0.02 limit. The earlier sampler's mean H at
Nₑ = 20 was 0.065969, 0.065917 and 0.067940 respectively.

## Where the carbon goes

The prescribed layer receives half the local mean PAR. S7 uses a half-day
light fraction and the frozen S11 surface response (capacity 1, slope
multiplier 0.85), retaining its failed report-mean calibration as a
sensitivity assumption. Of the yearly surplus, 70% is fresh and 30%
enters a detrital reservoir with one-year exponential turnover. The code
integrates its discharge analytically. Each guild allocates at most 10%
of its available carbon. Each live species reserves food against its
ceiling K, shared over four cells. Unused allocations leave the system.
This conservative choice allows depleted species to reserve more than
they consume until the next block.

Let A be granted intake per unit live carbon per demographic generation.
Maintenance of tolerance and diet traits consumes a fraction
f = 0.04 (heat + hypoxia + diet) of intake. The remaining carbon is
weighted locally by thermal and aerobic viability to give viable recruitment
R. This is a food-carbon equivalent for energetic expenditure. There is
no independent estimate of ATP or the cost of individual mutations.
The fixed control retains this fee, identical founders, life histories,
resource shares at initialization and environmental histories. Only the
no-cost control removes both expenditure and its selective penalty.

With x = B/K and demographic time t in generations, dx/dt = x(R − 1 − x).
The analytic logistic step integrates J = ∫ B dt up to the end of the
block or first disappearance below 0.001 K. The stock cannot reappear.
For the active interval the ledger records

- assimilated carbon A J and expression cost f A J,
- stress losses [(1 − f) A − R] J and baseline turnover J,
- crowding ∫ B²/K dt and the small remaining stock removed at extinction.

All are in g C. The accumulated check is intake minus cost, other losses
and the change in live stock since initialization. This is an open food
budget. No discarded consumer mass is also credited as detrital food.

## Checks and interpretation

`geologic::gen::verify()` exercises the neutral ensemble, absorbing states,
mutation recovery, deterministic composition, carbon turnover, identical
seed replay, starvation, irreversible disappearance and the cost of
unchanged traits. Under constant 15 °C, 8 mg/L oxygen and 3 × 10²⁰ PAR
photons m⁻² s⁻¹, the fixed one-year 12- and 24-step solutions agreed within
10⁻¹⁰ g C in biomass and cost. With evolution, seed 1 gave 11.9887 and
11.9898 g C and diversity 0.37462 and 0.37453. These differences include
noise acting on successive selected states.

The coupled run's 5,800 records had maximum absolute budget residual
divided by max(1 g C, intake) below 6 × 10⁻¹⁵. The largest shift in paired
loss under 64 versus 128 blocks was 0.01172, below 0.05. Replacing the
initial sampler changed any reported loss by at most 0.01954. At the
nominal event durations and 64 blocks, mean absolute deviations from
the five known historical fractions were as follows.

| Branch | Five-event MAE |
|---|---:|
| Full | 0.1894 |
| Fixed | 0.0846 |
| No mutation | 0.1589 |
| No expression cost | 0.2146 |
| No drift | 0.1894 |
| Slow | 0.1886 |
| Fast | 0.1894 |

The fixed branch again sits closer to these known fractions, as in S11.
Removing drift did not change nominal event losses here. This does not
negate the neutral experiment. Selection, mutation and the surviving
species mix all influence the reported diversity. The full model's mean
cost fraction across nominal forced runs was 2.16%, compared with 6.20%
under fixed traits. The full branch can select cheaper traits during
long intervals before the peak stress. The coarse biological clocks
and million-year forcing differ from S11's one-year shock. Neither
comparison validates real historical adaptation rates.

GPU-TWIN: exempt — optional offline reference and ensemble checks.
