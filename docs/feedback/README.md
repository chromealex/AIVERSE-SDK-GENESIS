# S9 · Two patches with a shared atmosphere

[Methods and limits](../climate-feedback.md) · [Registered grid](scan.csv) · [Refinement](refined.csv) · [Step comparisons](steps.csv)

## End-Permian and K–Pg selectivity screens

Each count is a global loss out of two placements, one per body size. Low and high refer to initial hypoxia tolerance for warming and detritus use for darkness. Subtract the matched control loss in each class, then subtract high from low. The registered criterion requires a strictly positive difference. The diet reversal is a separate sensitivity run.

| Exposure | Diet reversed | Steps/day | Control low | Control high | Event low | Event high | Difference | Sign matches |
|---|---|---:|---:|---:|---:|---:|---:|---|
| warm | False | 4 | 0 | 1 | 2 | 2 | +0.50 | True |
| warm | False | 8 | 0 | 1 | 2 | 2 | +0.50 | True |
| warm | False | 128 | 0 | 1 | 2 | 2 | +0.50 | True |
| warm | True | 4 | 1 | 0 | 2 | 2 | -0.50 | False |
| warm | True | 8 | 1 | 0 | 2 | 2 | -0.50 | False |
| warm | True | 128 | 1 | 0 | 2 | 2 | -0.50 | False |
| dark | False | 4 | 0 | 0 | 0 | 0 | +0.00 | False |
| dark | False | 8 | 0 | 0 | 0 | 0 | +0.00 | False |
| dark | False | 128 | 0 | 0 | 0 | 0 | +0.00 | False |
| dark | True | 4 | 0 | 0 | 0 | 0 | +0.00 | False |
| dark | True | 8 | 0 | 0 | 0 | 0 | +0.00 | False |
| dark | True | 128 | 0 | 0 | 0 | 0 | +0.00 | False |

Warming and reduced oxygen remove both founders at both placements. The positive registered difference comes entirely from unequal control losses. It reverses with diet. Neither class is lost by the end of the dark year. Neither comparison gives robust historical selectivity.

## Final state, 128 steps per local day

Carbon stocks in g C/m², averaged over the two patches. The mean is over the final ten years. Returns count local recolonizations. Isolation counts living founders meeting the reversible criterion at the end. Air temperature here excludes imposed warming.

| Case | Lost | Isolation | Returns | Small | Large | Mean small | CO₂ ppm | Peak absolute ΔK |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| control | 1 | 0 | 0 | 0.065394 | 0.000000 | 0.070870 | 279.82067 | 0.0027701 |
| swapped | 1 | 0 | 0 | 0.077388 | 0.000000 | 0.083905 | 279.82061 | 0.0027686 |
| warm | 2 | 0 | 0 | 0.000000 | 0.000000 | 0.000000 | 279.82094 | 0.0027392 |
| warm_swap | 2 | 0 | 0 | 0.000000 | 0.000000 | 0.000000 | 279.82094 | 0.0027392 |
| dark | 1 | 0 | 2 | 0.089573 | 0.000000 | 0.097358 | 279.82055 | 0.0034927 |
| dark_swap | 2 | 0 | 0 | 0.000000 | 0.000000 | 0.000000 | 279.82094 | 0.0034916 |
| no_migration | 1 | 0 | 0 | 0.526741 | 0.000000 | 0.526608 | 279.81840 | 0.0027778 |
| no_symbiosis | 1 | 0 | 0 | 0.065467 | 0.000000 | 0.070956 | 279.82067 | 0.0027701 |
| algae_only | 1 | 0 | 0 | 0.064953 | 0.000000 | 0.070257 | 279.82067 | 0.0027701 |
| fixed_traits | 2 | 0 | 0 | 0.000000 | 0.000000 | 0.000000 | 279.82094 | 0.0027395 |
| random_mating | 1 | 0 | 0 | 0.064031 | 0.000000 | 0.069495 | 279.82067 | 0.0027701 |
| fixed_air | 1 | 0 | 0 | 0.065179 | 0.000000 | 0.070649 | 280.00000 | 0.0000000 |
| near | 1 | 0 | 0 | 0.687050 | 0.000000 | 0.686474 | 279.81800 | 0.0027836 |
| miller | 1 | 0 | 0 | 0.376384 | 0.000000 | 0.375555 | 279.81955 | 0.0027667 |
| control_flip | 1 | 0 | 0 | 0.074180 | 0.000000 | 0.080482 | 279.82062 | 0.0027704 |
| swapped_flip | 1 | 0 | 0 | 0.068002 | 0.000000 | 0.073627 | 279.82065 | 0.0027680 |
| warm_flip | 2 | 0 | 0 | 0.000000 | 0.000000 | 0.000000 | 279.82094 | 0.0027392 |
| warm_swap_flip | 2 | 0 | 0 | 0.000000 | 0.000000 | 0.000000 | 279.82094 | 0.0027392 |
| dark_flip | 2 | 0 | 0 | 0.000000 | 0.000000 | 0.000000 | 279.82094 | 0.0034918 |
| dark_swap_flip | 1 | 0 | 2 | 0.093573 | 0.000000 | 0.101665 | 279.82053 | 0.0034923 |

## Step sensitivity

Absolute differences in g C/m² across the seven final stocks and their ten-year means. The mean is diagnostic. The original threshold of 0.01 applies to final stocks.

| Steps | Final misses / 20 | Largest error | Largest mean error | Different founder sets |
|---|---:|---:|---:|---:|
| 4 → 8 | 20 | 0.0644993 | 0.0647295 | 0 |
| 8 → 16 | 20 | 0.0304615 | 0.0307171 | 0 |
| 16 → 32 | 9 | 0.0149439 | 0.0150814 | 0 |
| 32 → 64 | 0 | 0.00730866 | 0.00737788 | 0 |
| 64 → 128 | 0 | 0.00363424 | 0.00366858 | 0 |

Maximum absolute C, N, P or O₂ residual across 840 saved states is 9e-10 g/m². Both SDK modes give identical local CSV files.
