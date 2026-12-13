# Secondary predictive diagnostic, locked after A13.5 band scores

We already know the observed-pair and no-terms pH scores and the
failure of year 1 to match the two band means. Test whether a uniform
modeled pair hides that failure in laboratory pH. Use all 1605 paired
lab rows from observations/PROTOCOL.md, at their observed SP, TA, DIC
and measurement temperature. Compare no terms, the unchanged year-1
pair at 64 steps, the uniform-input variant at 256 steps and measured
pairs. Use exactly the same surface batch solve, both modes, no refit
or new filtering. Record total pH bias, MAE, RMSE and improved/tied/worse
vs no terms. Expect modeled MAE above measured-pair MAE. Compare models
descriptively even if this hypothesis fails. Retain the original charge
and carbon thresholds and require both modes to agree exactly. Do not
interpret a pH improvement alone as validation of a concentration.
