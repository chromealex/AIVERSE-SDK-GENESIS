# C3 · Morphospace R4 stage 1 · partial evidence

SDK 8558f9816f8e20aeef382d0cc75a3305467a0c5e.
Registration fdb3b8785c023d1830cb549e308f5aee776e50ea, observer
87299e4d41705e08253c5e0554d43659dd218bcd, pre-freeze evidence and separate
analytic registration b6bb152ddc1c70e769e29999b819ca28c4d4b545.
Final code and counts daa3754be88fbe7991a6e37463698b9676840a04.
C23 freeze 35cca8e9a265993a49dbd00c06dfd8561cc1a9f1, stage.py with committed
pins and unmodified trial.cases. C17 contract 945800ad573bef43d9f0d39a76610192efeb2977.
Files in research/ms10q-r4-c3/ only. PROTOCOL.md, INTERFACES.md, ANALYTIC.md,
replay.py, test.py, pins.txt, verify.sh, frozen.sh, results.csv and this handoff.
Git worktree isolated, Desktop attachment unavailable.

## Reproduce

External BUILD_ROOT, PY312 set to CPython 3.12.0, MORPH_NATIVE pointing to
both existing native snapshot drivers. Reused C3 f160647e72a9e6fba3ffcb30c3b258730f47a940
drivers with unchanged driver.cpp and Morphospace.h. Pinned engine
c5e0fffd57dd87bfadba64f05ce50342fc02ab11 passed native consumer check.
From root run each command separately. Expected refusals return 1.

    d=research/ms10q-r4-c3
    sh "$d/verify.sh" q1
    sh "$d/verify.sh" early
    sh "$d/verify.sh" r4
    sh "$d/frozen.sh" analytic
    sh "$d/frozen.sh" bicone
    sh "$d/frozen.sh" r4
    sh "$d/frozen.sh" frozen

## Observed

Two fresh processes per numeric mode, distinct Python hash seeds.
Native admission for vectors and seeds, native E2 packets both directions
for midpoint cases. Each comparison uses actual payload bytes in memory,
separately UV and tangents, material settings and assignment, complete GLB.
Q1 material validation uses plan-derived maps. All 12 covers tested across
both seeds. UV-only and factor-only changes localized. Altered metallic
factor, wrong seed, external URI, damaged PNG and removed map rejected.

Q1 smoke 4/4. Preliminary C7 5a5c3a29 had invalid indentation at line 111.
Earlier C7 a72b9dc8 and corrected e0773391 smoke both failed 4/4 at extraction.
Corrected diagnostic was collapsed or folded dual triangle.
Staging initially refused overlapping scratch directories, then a missing
fixture import affected the bicone harness. Both harness issues resolved.

Frozen synthetic smoke failed 4/4 on leaf budget. Independently, the C8
analytic plan passed the complete R4 route twice (one per seed). C5 bicone
passed all four combinations from attribution onward. Both fixtures supply
their own plans. In total 24 embedded maps per worker across these controls,
12 within-mode and 12 between-mode comparisons of exports, zero differences
in any of the four layers. No geometry or visual quality conclusion.

Frozen registered subset 0/6 exports. All 24 invocations across four workers
refused with contact unknown. No texture, UV or material evidence on those
inputs. C23 804d1c000cb5558a358d952dff3ab2ce5443309e independently agrees.
Keep rejection. C7/C12 should resolve contact evidence before a separately
frozen candidate rerun. No texture fix indicated. No real trials before
freeze, fallback, full matrix, S1.1 qualification or cross-machine claim.
C17 retains package responsibility. No later stage or human review.
