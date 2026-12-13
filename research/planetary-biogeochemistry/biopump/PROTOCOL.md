# C2 transactions and settling · protocol before comparison

Use only synthetic parcels. Retain every outcome, no survey access,
fitting, calibration of rates to survival, or geological dating. The
ordinary C2 competition and stoichiometry controls were read before
design. Start every run from a new explicitly specified allocation.

## E matrix

Hypotheses: no uptake without a funded living carrier, P competition
constrains grants, lost biomass funds only later returns, finite oxygen
bounds oxidation, and burial sequesters part of the closing inventory.
No imposed recovery. The physical clock uses 31,557,600 s per Julian year.
One C2 window here is assumed equal to that duration for a synthetic
sensitivity experiment only. Integrate 4 yr in 64 equal steps. No water
motion in E. C3 mixing and sensitivity to export depth belong to block B.

E1 and E3–E10 use committed C2 living.step with defaults except no
reserve capacity, no C2 burial and recycle disabled unless specified.
Five cells span 50, 50, 900, 2500, 2500 m. Each opens with C=16,
W=1000, O=16, N=10, P=1 mmol in C2's formal units, no other stocks,
288 K, liquid. These are independent reactive aliquots, not a bulk
water composition. Cell 0 has one existing continuous 8 mmol C
work-fed group with C2's default quotas, 500 J/yr input, except below.
Absent downstream groups cannot grow. Each interval first settles
opening D, DN and DP to the adjacent layer using f=1−exp(−w dt/dz),
w=50 m/day. The final layer retains particles unless burial is
active. C2 then resolves simultaneous demands, turnover, death and
optional processing of old detritus in one snapshot per layer.
No new detritus can settle or be remineralized in this interval.

| ID | Change |
|---|---|
| E1 | No groups, zero work, no detritus |
| E2 | Separate conditional export test below |
| E3 | Baseline actual C2 uptake and losses |
| E4 | Two groups, identical except second requires P/C=0.02, surface mobile P=0.02 mmol |
| E5 | Work ceases after year 1, resumes after year 2, test for persistent loss |
| E6 | Surface pulse at opening, D=8 DN=0.8 DP=0.08 mmol, no producers |
| E7 | E6 with explicit decomposer activity, aerobic recycling k=w/L, L=500 m |
| E8 | E6 with bottom isolation, no recycling, extend to 100 yr at same dt |
| E9 | Surface P=0, no replenishment |
| E10 | Surface P=0.02 mmol, E6 pulse plus original producer, recycling as E7 |

E2 uses an externally requested tracer export, independent P and Si
requests from cell 0 with no stoichiometry or assigned cells. Initial
aqueous 0.001 mol P and 0.01 mol Si, deeper and particle stocks zero.
Integrate at 1 per yr for 1 yr, time split into 1, 4 and 16 calls,
L=500 m, remineralization and bottom capture enabled. Test exponential
survival from 50 m to 6000 m. Also test L=100, 2000 m, no remineralization,
no burial, zero request, isolated dry column and 1-, 2- and 5-cell
partitions for equal opening concentration at equal total mass. Compare
explicitly depth-dependent termination modes. No inferred biological Si
requirement. This same instantaneous approximation is available for B.

## Diagnostics

Report terminal stocks, integrated uptake by group, return, deaths,
settled, buried, heat, unused work and peak balances. Independently
count C, H, O, N, P and chemical energy before and after each window
and from the initial state. Tolerances 1e-7 mmol atoms and 1e-6 J
as in C2 verification, no negative or nonfinite stocks. E2 amount
tolerance 1e-12 mol. Check permutation invariance, checkpoint restart
and rejection of replayed/stale transactions. Stop on invalid numerical
inputs or contract failure and preserve the first failing case.
Uncertainty of all scenario coefficients is unknown.
