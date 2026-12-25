# Stage 1 Q1 · checkpoint before E1

8666103b (C7 9909073a, C23 324cbd2a), evidence cc40315a under
research/ms10q-fix-package/8666103b. From this revision with the pinned
engine and fresh external BUILD_ROOT, run sh research/ms10q-fix-package/verify.sh
(expected 8), then sh research/ms10q-fix-package/architecture.sh.
8/13 CTest, 56 calls, two exports and one accepted per seed per mode.
First refusal back-facing corner normal. V1 wire 18×2 and 5455 grid passed.
The rejected export has excessive normal jumps and missing section.
Cross-architecture GLB mismatch on 48def5c1 retained as a regression.
Four identical cross-architecture exports on 8666103b despite plan roundoff
do not establish portable plan equality. The independent group inventory
uses b6e4d09a, outside these package results. No human review.
