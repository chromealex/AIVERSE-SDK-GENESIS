# Five nested contributions to change

This [registered algebraic check](EXTENSION.md) complements the stochastic
[two-level public-good experiment](POPULATION.md). It asks whether
opposing changes can be attributed correctly at each depth. All levels,
effects and descendant counts are constructed. No parameters are estimated.

## Construction and independent checks

Two communities each contain two populations. Each population has two
groups of two systems with two components per system. A component is a
leaf with five signs s₁,…,s₅, one for each branch on its path from the
root. Enumerate all 32 leaves once. Each carries the inherited value
z=(5+Σsᵢ)/10 and produces w=6+Σaᵢsᵢ identical copies, with integer weights
between 1 and 11. The coefficients a alternate +1 and −1 starting with +1
in the conflict case. Two controls set every coefficient to zero or
reverse every sign. Each initial leaf has equal mass. Conditional means
always use parent weights.

In the absence of transmission changes, the Price identity follows by
expanding the descendant mean E[wz]/E[w]. Its difference from E[z]
is Cov(z,w)/E[w]. Let Pᵢ denote the prefix of length i, Zᵢ=E[z|Pᵢ]
and Wᵢ=E[w|Pᵢ]. Define Cᵢ=Cov(Zᵢ,Wᵢ)/E[w] and C₀=0. Subtracting
successive C values isolates variation among siblings within the preceding
prefix, by total covariance. The five differences telescope to the
entire change. See [sources](SOURCES.md) for the selection framework.

[levels.py](levels.py) calculates each Cᵢ by grouping leaves and weighting
prefixes by their parent count. Independently, the signs have zero mean,
unit variance and zero pairwise covariance over the complete tree. At
depth i only the first i signs remain in the conditional means, so
Cᵢ−Cᵢ₋₁ = (1/10) aᵢ / 6 = aᵢ/60. Finally, expanding the 192 copies
in each case gives the descendant mean directly. Both comparisons use
exact rational arithmetic. There is no random sampling or error band.

## Measured changes

| Level | Units | Conflict | Neutral | Reversed |
|---|---:|---:|---:|---:|
| Community | 2 | +1/60 | 0 | −1/60 |
| Population | 4 | −1/60 | 0 | +1/60 |
| Group | 8 | +1/60 | 0 | −1/60 |
| System | 16 | −1/60 | 0 | +1/60 |
| Component | 32 | +1/60 | 0 | −1/60 |
| **Total** | | **+1/60** | **0** | **−1/60** |
| Descendant mean from 1/2 | | 31/60 | 1/2 | 29/60 |

All 15 computed contributions matched the analytical values. The net
change alone hides four cancelling terms. In levels.csv, contribution
and analytic give the two evaluations, cumulative is Cᵢ, and before,
after and observed_change repeat the directly counted case totals.
These outputs validate attribution under a fixed hierarchy. They do
not demonstrate community formation, autonomous group reproduction
or the emergence of any particular level of organization.
