# Q1 · stage 1 · first failure triage

Base 7a14478c2dc28c1b5c7461be575b57961d991ed2. No changes to Q1
thresholds, plans, reference vectors, grid, validators or exposure gate.
Compare both owner updates jointly to 1/14, with 42 and 43 in modes 0 and 1.
Acceptance requires all 14, both packaged builds, CTest and the original gates.

Run sh research/ms10q-fix-package/quick.sh from the repository root.
Set Q1_ROOT to the checkout to probe, including local owner edits.
Without flags this starts at the validated vector and reports first export
refusals only. No native driver is needed. An export is not acceptance.
With --native --seed 42 --mode 0 use MORPH_NATIVE or BUILD_ROOT/native
and the unchanged gates.check, including the combined C24 validator.
Exit 1 for incomplete coverage. No GLB output or review. H1 closed.
