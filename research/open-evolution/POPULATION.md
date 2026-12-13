# C · What survives division and reunion?

These are offline controls with binary tags. They deliberately separate drift,
founder effects and exchange from the program experiments. All cells use
128 Python Random seeds, 0 to 127, paired across treatments. The unit of
replication is one complete history. Means below use all seeds except where
the statistic is undefined. SE is the sample standard deviation divided by
the square root of the number of defined histories. See [the plan](PROTOCOL.md),
[branching supplement](SUPPLEMENT.md), [code](population.py) and
[scientific references](SOURCES.md). Run via [verify.sh](verify.sh).

## Regional exchange

[Public SDK trials](../../docs/paired-sites.csv) have two adjacent ocean
sites 62 and 63, schema 20, planetary seed 42, mobility 0, with matching
map hashes. Their separate source histories record 238 and 153 wet steps.
We use this ranking to label the two environments once. These trials record
zero gross movement. Exchange below is a counterfactual intervention.
The data do not establish an open route at a particular tick. In an SDK
replay [Ecology and the SDK](../../src/Biochemistry.cpp) must supply actual
gross movements, overlap, wet connectivity and occupancy. Never infer
transfers from the net alone. No geography, flow or material stock is added.

Each site has 32 slots. Origin tag 1 starts fixed at 62 and tag 0 at 63.
Each of the 64 unique founders also has a passive parity bit, balanced
within both sites. Each generation samples parents with replacement
from the same snapshot. Equal-sized sites give local parents individual
weights 1−m and remote parents m. In one designated positive control
only, multiply the weight by 1.25 for tag 1 at the wetter site or 0
at the other. The 25% advantage is imposed, so any response indicates
preservation under a specified tradeoff. It cannot establish the origin of
local adaptation. Every copy carries its founder identity and both tags.
Random streams are keyed to destination through two draws in sorted site
order. Reversing the site loop reproduced every slot at all 64 steps of
all 768 histories.

| Arm | Exchange | Tag gap ± SE | Passive gap | Founder TV | F_ST (defined n) | Global tag losses |
|---|---|---:|---:|---:|---:|---:|
| isolated | 0 | 1.000 ± 0 | .449 | 1.000 | 1.000 (128) | 0 |
| free | .5 | .045 ± .006 | .042 | .083 | .017 (74) | 54 |
| limited | .02 | .200 ± .019 | .166 | .341 | .152 (88) | 40 |
| contact | 0 through 32, then .5 | .066 ± .007 | .044 | .088 | .016 (101) | 27 |
| refound | 0 except four draws | 0 ± 0 | .173 | .345 | undefined (0) | 128 |
| local | .02 with match weight | .840 ± .010 | .482 | .844 | .729 (128) | 0 |

At generation 64, isolation preserves the initial tag difference by
construction. The informative comparison is the passive bit, which can
diverge from a common frequency by sampling alone. After forced local
loss at site 63 in generation 32, four draws from site 62 in generation
33 seed 32 slots at generation 34. Both sites now share the same origin
tag but their distributions of founder identities can differ. The
contact arm has gap 1 through generation 32. No difference threshold
denotes a species.

* Gaps are absolute frequency differences. Match is the mean of the two
  local matching fractions. Founder TV is one half the sum of absolute
  differences over all 64 founder frequencies. It records finer ancestry
  than the origin tag. The metrics share data and need not be statistically
  independent.
* Following the variance ratio in [Isolation.h](../../src/Isolation.h),
  F_ST divides population-weighted between-site frequency variance by
  p(1−p) for pooled p. Empty sites give blank comparisons. Global fixation
  also leaves F_ST undefined. Reported F_ST is conditional and subject to
  survivor bias. A zero denominator never becomes a zero observation.
* C_space.csv records generations 32, 33 and 64. foreign_draws counts
  all external parental draws to date. founders is pooled richness and
  tag_lost indicates global absence of either original tag.

## Small populations

A separate neutral control starts with p=1/2. Individual draws sample
slots. An independent calculation propagates the full count distribution
from mass at N/2 through the transition matrix
P(i,j) = choose(N,j) (i/N)^j (1−i/N)^(N−j).
The martingale E[p']=p and conditional identity
E[2p'(1−p')]=2p(1−p)(1−1/N) follow from binomial moments.
We compare these expressions with matrix expectations to 1e-12 and
compute the variance of each statistic directly from the matrix.
Generation 16 illustrates how strongly size affects diversity.

| N | Mean p | Mean 2p(1−p) | Exact expectation of 2p(1−p) |
|---:|---:|---:|---:|
| 8 | .5000 | .0630 | .0590 |
| 32 | .4463 | .2747 | .3009 |

Subdividing the clock into four intervals without drawing until the
generation boundary exactly preserves all 256 frequency trajectories.
This checks scheduling only. Changing generation duration or the number
of reproductive events per unit time is a different intervention.

A 32→4→32 resampling bottleneck leaves 3.828 distinct founders on average.
The single rare tag disappears in 115/128 trials at the bottleneck, in
line with the four-draw loss probability (31/32)^4 ≈ .881. Restoring
size cannot restore missing variation here. Separate branching trials
allow total size to reach zero spontaneously. Each parent supplies two
independent Bernoulli(.5) opportunities. Extinction by t+1 from one
parent has probability q(t+1)=((1+q(t))/2)^2 by independence, q(0)=0.
Starting from N independent parents gives q(16)^N. Observed zero counts
are 108/128 at N=1 and 23/128 at N=8 against probabilities .817 and .198.
These endpoints and the eight drift means at generations 1 and 16 all
lie within two analytic SE of expectation. The registered bound was five.

C_drift.csv, C_founders.csv and C_branch.csv contain individual histories
at the reported checkpoints. C_summary.csv includes n, means, sample SE,
extrema and, where tested, expectations and analytic SE. C_ledger.csv
records a separate accounting check on [C2 data](../cohort-reconciliation/local.csv).
Across 3,633 rows, live carbon equals 4 mmol per complete C2 cohort plus
an incomplete remainder in [0,4) mmol within 5.01e-12 mmol. This is a
check of the public serialization and quota convention. Synthetic slots
in C are dimensionless. They convey no entitlement to biomass or energy.
Only C2 may authorize physical reproduction and account for costs.

## Conflict between levels

The public-good control models inherited contribution z ∈ {0,1}.
In each of 16 groups of eight with mean q, expected parental weight is
w = 1 + .6q − .2z. Parents compete globally for 128 draws. Assorted
groups start homogeneous and reform by sorting. Mixed groups each start
half contributors and reform by a random shuffle. No mutation occurs.

The expected change of contributor frequency before sampling is
Cov(z,w)/mean(w). Conditioning on group separates a negative within term
−.2 mean[q(1−q)]/mean(w) from a positive between term
.4 Var(q)/mean(w). Groups are equally sized, so use population moments.
Their sum plus initial frequency matched direct weighted frequency to
1e-12 on every step. Realized closing frequencies include finite sampling
noise. See C_price.csv for generations 1 and 16.

| Regrouping | Initial within | Initial between | Final mean ± SE |
|---|---:|---:|---:|
| Assorted | 0 | +.0833 | .9833 ± .0018 |
| Mixed | −.0417 | 0 | .1343 ± .0078 |

Contribution can spread or decline from standing variation. The game,
payoff and grouping are supplied assumptions. No spontaneous invention of
cooperation, social structure or multicellularity follows.

For future nested measurements, let z mark one inherited component and
w count descendant copies. Repeatedly apply
Cov(z,w) = E[Cov(z,w | G)] + Cov(E[z | G], E[w | G])
with G successively identifying community, population, group and system,
weighting by the number of sampled components. This gives separate terms
for differential success inside systems and between systems, groups,
populations and communities. With changed copies add the transmission
term E[w Δz]/E[w], where Δz is the average change among each parent's
copies and the product is zero for no copies. Assign each transferred
component to a single source or divide credit to sum to one. The present
game tests the group split only. A community effect requires replicated
communities with measured descendant contributions.
