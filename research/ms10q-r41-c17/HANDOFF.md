# C17 · R4.1 · contact progress, package rejected
Plan 96435b7c, native pairing bda78591, isolated package 3ff85976, candidate journals d3cbb1c3, negative controls da0d05dc, final package evidence 7740d22f. R4 delivery 4dbd97f7. SDK 8558f981, E2 641b3118, C4 S1.1 c447e308. C23 control 35cca8e9, protocol 6b7a801a, candidate ec5ac98b, freeze 25818cdad49175161173401d4ef7d0563a60438e, report 76d310e6. Checked all 17 source bindings and five replacements. No production substitution. C13 4cb2994d independently replayed and reproduced here.

Use external BUILD_ROOT containing the staged R4 package described in research/ms10q-r4-c17/HANDOFF.md, Git objects of the owners and AIVERSE_ROOT at c5e0fffd57dd87bfadba64f05ce50342fc02ab11. Run from SDK root, independent commands. Stage needs a fresh destination. Build and targeted CTest exit 8 on rejected qualification.

    d=research/ms10q-r41-c17
    sh "$d/run.sh" r4
    sh "$d/stage.sh" 25818cdad49175161173401d4ef7d0563a60438e
    (unset PYTHONPATH; export BUILD_ROOT="$BUILD_ROOT/r41"; cd "$BUILD_ROOT"; sh research/morphospace10-integration/build.sh)
    sh "$d/test.sh"
    sh "$d/peer.sh"
    python3 -B "$d/verify.py"

The last command checks archived evidence without native build. Synthetic controls repeated. Both native modes and two process seeds gave equal journals. All 109 links compared. 100 strict common interiors, including eight new ones, 92 unchanged, nine unresolved, no certified gaps. All six inputs stopped at contacts before lattice evaluation. Zero exports, zero strict passes. No decoded candidate or S1.1 measurements, timing, architecture qualification, extended matrix or H1. Targeted CTest 2/3 (paired acceptance failed). Standard CTest 12/17. Both generation and reference suites and replay failed. The default R2 tables matched exactly across modes and archive, 12 reproduced reference outputs and 18 replay refusals. C13 verification succeeded. Missing link, replaced identity and changed plan controls rejected.

Next investigate certified separation and unresolved contact bounds under a new registration. Retain the original stop rule. A strict interior witness cannot replace exterior seam inspection. Do not promote.
