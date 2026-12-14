# C17 · R4 · rejected
Registration 7ed92254, adapter 945800ad, frozen loader f95931b2. C23 protocol 462913bb, candidate de882ba9, freeze 35cca8e9, owner delivery 804d1c00. SDK 8558f981, E2 641b3118, C4 c447e308. External BUILD_ROOT and AIVERSE_ROOT at c5e0fffd57dd87bfadba64f05ce50342fc02ab11. Stage from local Git objects in a fresh external directory. Commands from SDK root, run independently to retain nonzero results.

    d=research/ms10q-r4-c17
    sh "$d/stage.sh"
    (unset PYTHONPATH; export BUILD_ROOT="$BUILD_ROOT/r4"; cd "$BUILD_ROOT"; sh research/morphospace10-integration/build.sh)
    sh "$d/peer.sh"
    sh "$d/grid.sh"
    sh "$d/run.sh" reference reference.jsonl
    sh "$d/run.sh" midpoint midpoint.jsonl
    PYTHONHASHSEED=123 sh "$d/run.sh" reference reference-repeat.jsonl
    PYTHONHASHSEED=123 sh "$d/run.sh" midpoint midpoint-repeat.jsonl
    sh "$d/run.sh" events events.jsonl
    sh "$d/test.sh"
    python3 -B "$d/verify.py"

Stage originally refused a loader in its destination. The loader now runs outside that directory. Initial targeted CTest lacked the working directory for the E2 table, see initial.txt. Final runs 61556f2c, 340ba2a2, af2bd97a, f258cd78. C13 af09c9e3 reproduced. CTest package 12/17, unchanged R2 controls including 12 identical replay outputs, 18 refusals. Both generation and reference suites plus replay failed. The separate R4 tests passed two synthetic controls and failed both qualification checks on the actual matrix. Build and targeted CTest exit 8. Each real matrix exits 1. Reference and midpoint journals repeat exactly. Events checked in both modes, no extra process replay of events.

Per mode 0/28, 0/182 and 0/878 exports. See docs/morphospace.md and verify.py for counts. All 12046 E2 admission probes matched the control in both directions. No full-grid export, decoded real S1.1 surfaces, architecture qualification, timing claim or H1. Preserve R2. Next compare bounded contact search in R4.1 on the same six probes before extending coverage. Earlier R3 owner objects except C4 require local Git history for live reassembly.
