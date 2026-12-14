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

For cross-checking owner snapshots use sh research/ms10q-fix-package/probe.sh
C7_SHA C23_SHA [--native --mode 0 --seed 42]. Use at least 8 hex digits.
Only junctions.py and mesh.py come from the specified revisions. A temporary
copy under BUILD_ROOT is isolated from Git. No other owner tree is required.

For the pinned delivery set AIVERSE_ROOT to the required engine and BUILD_ROOT
to an external build directory. Run sh research/ms10q-fix-package/verify.sh.
It checks both Git sources against pins.json, executes the packaged tests,
verifies both mode logs against independent replay, checks ECS and the schedule,
then propagates CTest status. Review counts.json even on failure. Use a fresh
directory or a compatible build for this checkout, never another worktree's cache.

The quick pass defaults to three independent workers. Use --jobs 1 for
a sequential comparison. Both paths preserve the reference order and
write only aggregate counts. No effect on CTest or the acceptance rules.
