# R4 C2 · Stage 1 · synthetic module handoff

Branch codex/genesis-ms10q-r4-c2 from 8558f9816f8e20aeef382d0cc75a3305467a0c5e.
Plan 2cca91902451e5725e89178a073ed47f4e185612.
Early API 6c0457ca780a09e3365e726ee78cb617ee7deb6c.
Use code and tests 560a38d228cf65481e418e44923d958e4eee1633.
C1 and C23 take morphospace/r4/refine.py. See INTERFACES.md for proof
and assumptions. No package registration or edits to shared files.

## Reproduce

External BUILD_ROOT and pinned Git objects required. Native consumer check
passed on engine c5e0fffd57dd87bfadba64f05ce50342fc02ab11. No matching
engine intent for this offline Python criterion. Desktop attachment failed,
Git isolation preserved.

```sh
python3 "$AIVERSE_ROOT/tools/agents/consumer_check.py" --engine "$AIVERSE_ROOT" --rev c5e0fffd57dd87bfadba64f05ce50342fc02ab11 --target native
sh research/ms10q-r4-c2/verify.sh
```

verify.sh pins C1 1fce98fc, C6 c4d85e08, C7 a72b9dc8 and C23 b8dfa9c5.
C1 tree unchanged in 9db4e525. C7 5a5c3a29 failed import at line 111.
Repeat with the following substitution from repository root passed after
the C7 fix and reproduced all counts.

```sh
sed 's/a72b9dc875d5506e3b87bf96513d5ea9323abfb3/e07733912c66c909793f4c527ddfd26bccb855a4/' research/ms10q-r4-c2/verify.sh | sed 's@^cd .*@:@' | sh
```

## Evidence and refusals

Python 3.11, smoke and 6 tests passed. 4096 dyadic queries against 21
boxes in both input orders matched exhaustive intersection and local
scale decisions. Hidden off-centre sphere with all corners and centre
positive, proxy scaled by 1e8, retained 1000 leaves with interior
samples on repeated traversal. Same-sign negatives, equality, adjacent
floats, optional short length, tangent boxes and invalid inputs tested.
Depth exhaustion and one-leaf budget shortfall raised ValueError.
The tighter ellipse also exhausted depth 8, as required by the smaller
transverse curvature scale. No coarsening. Q1 floor and next higher
float passed C6, next lower refused.

Synthetic sweeps with major .0625 m and minor .0625 or .046875 m
each produced 11016 leaves, 18211 cached samples on C23 config/lattice
through C6/C7/C1. Same leaf count and 18309 samples on the independent
depth-8 grid. Equal counts are possible due to dyadic thresholds.
No changes to R2, E2, S1.1, plans, budgets or acceptance criteria.

## Remaining work

C23 had no FREEZE.md at b8dfa9c5. No real candidate, GLB, decoded
geometry, 12046-point replay, package mode or cross-host acceptance
tested here. Support retention is not an extraction guarantee.
Very short flat-ended segments without public length, cavities, grazing
cuts and hidden unions may still have no sign-changing edge at the
target resolution. All supported volume counts, so elongated boxes
and high aspect ratios may exhaust depth or memory budgets early.
C1 must propagate failure. C19/C18 must verify crossings and exterior
coverage independently. After freeze C23 and C17 should measure actual
refusals and full package gates without retries or threshold changes.
