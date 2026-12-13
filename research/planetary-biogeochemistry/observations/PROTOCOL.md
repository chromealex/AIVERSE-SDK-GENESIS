# C4 · section protocol locked before processing

Use only the unaggregated CCHDO merged Exchange bottle files
[40994 I07N](https://cchdo.ucsd.edu/data/40994/33RO20180423_hy1.csv)
and [42947 P18](https://cchdo.ucsd.edu/data/42947/33RO20161119_hy1.csv)
as new checks. These are distinct western Indian and eastern Pacific
occupations. Include [44969 A13.5](https://cchdo.ucsd.edu/data/44969/33H320240201_hy1.csv)
as a known replay only. Keep cruises separate, no training data, model
selection, gridded products or station borrowing. Verify EXPOCODE and
unique (cruise, station, cast, sample) keys, check for overlapping
station locations at the same date across sections. Fail on ambiguity.
Only cruise metadata were used to select these sections.

Include only rows with WOCE flags 2 on bottle, CTD pressure, phosphate
and silicate, valid date and position, sea pressure in [0,6000) dbar and
both concentrations in [0,10000] µmol/kg solution. Record first failures
and station coverage against all source stations. Same paired rows for
B01–B10. Fail on absent model values or gaps in pressure support.
Use profiles.csv model,layer,top_dbar,bottom_dbar,phosphateUmolKg,silicateUmolKg,
left-closed right-open. Score separately in [0,100), [100,1000),
[1000,6000), the full sample and the five native bands delimited by
0,50,100,1000,3500,6000 dbar. Pressure is not geometric depth.

Report n, station count, bias (prediction minus observation), MAE, RMSE,
median absolute error, Pearson correlation across paired bottle locations
and changes in absolute error relative to B01. Horizontal correlation
at one fixed pressure has zero model variance. Mark any constant series
undefined. Report deterministic 95% station-cluster bootstrap intervals
for mean error, 500 draws at seed 944 per group. These assess sampling
variability, not instrumental or structural uncertainty.

Compute deep minus shallow differences of within-station means only at
paired stations. Report mean gradient, sign agreement, errors and fraction
with both predicted analytes within 25% of observed at once, accounting
for exact zeros. Also check a conditional integrated inventory on stations
with all five native bands sampled. Multiply their band means by
10⁴ Δp_dbar / 9.81 kg/m² and 10⁻⁶ mol/µmol, then sum across bands and
report errors in mol/m². This assumes hydrostatic constant g, fixed
reference column and representative sampling throughout each band. It
does not estimate actual local bottom depth or basin inventory. Report
lack of coverage, never impute missing bands.

Hypotheses: B10 improves MAE vs B01 for both species, predicts positive
mean gradients in both and matches both observed gradients to 25% on
each new section. Retain all failures and report each metric separately.
No pH or survival objective. Require exact replay of serialized summaries
on the same runtime. Any unsupported chemistry remains outside this score.
