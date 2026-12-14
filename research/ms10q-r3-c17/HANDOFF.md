# C17 · R3 / S1.1 · technical rejection
Control f49127bf, archived 303d29cd and 811d0035, implementation base 8558f981. Plan 7b00e589. Stage b8a735a4 pins C7 5a4545e3 ordinary stitch, C23 f162f57d, C6 3d19a5d6 and C9 f19c61b1 in an isolated candidate. C4 c447e308 after freeze, C24 8479b95f. No production edit. C13 d7dda761 verification reproduced synthetic and archived evidence. It does not certify the C17 geometry.

With external BUILD_ROOT containing retained R2 package and AIVERSE_ROOT at c5e0fffd57dd87bfadba64f05ce50342fc02ab11, from SDK root run

    d=research/ms10q-r3-c17
    sh "$d/stage.sh"
    sh "$d/peer.sh"
    (unset PYTHONPATH; export BUILD_ROOT="$BUILD_ROOT/r3"; cd "$BUILD_ROOT/source"; sh research/morphospace10-integration/build.sh)
    sh "$d/grid.sh"
    sh "$d/paired.sh" r2
    sh "$d/check.sh"
    python3 -B "$d/compare.py"

Run independently. Build exits 8 on CTest, grid exits 1 on refused exports. First grid readiness check preceded mode 1, first comparison request preceded all 28 reference rows. Both stopped before scoring. Completed runs use both packages. Initial direct index comparison failed because the replay suite numbers its own roster from one. Resolving each roster entry against the reference table confirmed every emitted digest.

Evidence 51186d64, 797cca88, 192ee7f4. Same E2 compressed admission rows for 12046 samples in both directions and modes. No thickness failures. Per mode 12/28 exports and 2 passes on references, unchanged bytes. On midpoints 15/182 exported vs 13, eight common outputs changed, none lost, zero accepted. One candidate intersection, all 15 fail smoothness. Four processes reproduced each emitted midpoint. Three reference bytesets differ by CPU. Both diagnostic suites 6/6 for pairing only. Legacy, S1 and corrected S1.1 have no real pass gain. The synthetic isolated tangency now fails. CTest 12/17, both generation and both reference suites plus replay fail. Twelve emitted reference hashes match, 18 replay refusals. No full-grid export or H1. Preserve R2. Next investigate physical cut closure and intersections separately from the reader.
