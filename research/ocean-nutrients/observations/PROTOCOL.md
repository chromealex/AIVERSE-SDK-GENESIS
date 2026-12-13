# A13.5 independent section protocol

Locked before processing observations (2026-12-13). Only the header, units,
cruise metadata and methods were consulted in designing this test.
Use the CCHDO merged Exchange bottle file 44969, cruise 33H320240201.
No A16N, reserved cruise or geological archive. No fit or model selection.

1. Require unique station/cast/sample keys, documented units, bottle,
   CTD pressure, PHSPHT and SILCAT flags exactly 2, pressure >= 0 dbar
   and both concentrations in [0,10000] µmol/kg solution (SDK input range).
   Reject missing, nonfinite or negative inputs without replacement.
   Report first exclusions by category and pairs retained.
2. Within each station having data in both [0,100] and [1000,∞) dbar,
   take the median in each band for each analyte. Hypothesis H1 predicts
   a positive deep minus shallow median across matched stations for both
   analytes. Count positive, zero and negative paired differences and report
   median, minimum and maximum. These bands are diagnostic choices. Use
   direct pressure, no conversion to metres. Quantify a simple failure
   control by predicting each deep median with its shallow counterpart,
   reporting bias (prediction minus observed), MAE and RMSE.
3. For pH require in addition WOCE flags 2 on SALNTY, TCARBN, ALKALI,
   PH_TOT, SP in [33,40], TA and DIC in (0,10000] µmol/kg, pH in (0,14)
   and PH_TMP = 25 °C. All pressures allowed since the comparison is
   at lab conditions, zero sea pressure and 25 °C, **total** scale.
   Use the same rows for schema 25 continuous chemistry without nutrient
   terms and with both measured values. Fail on any invalid solve or
   charge or DIC residual >= 1e-8 µmol/kg in absolute value. Report bias,
   MAE, RMSE and improved/tied/worse counts. H2 predicts lower MAE with
   measured nutrients, with no minimum effect. Keep failures.
4. Require nonempty cohorts, exact integer counts and agreement of
   reported diagnostics to 1e-8 in the printed units. H1/H2 are descriptive
   comparisons on clustered samples. Neither estimates chemical rates
   or validates a simulated nutrient concentration.
