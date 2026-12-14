# C11 · R4.2 stage 1 · search budget

Base 76d310e6da2db7ac3387cb7a40bd3809a6cf519e.
Registration fc8cf3da082dffcd9cc2f3d2bbed5184bf486307.
Observer 350a259d77ee051c01860de6c3e3a9875c495e49.
Tests and replay ccdd12690ec6419040517ad7dca1298c1bf640bc.
Journal check and results c7bc2c5b99631116d9f8f0ec37076d78bf18add0.
C23 freeze a671a602201e57dca8bfc03adfbf071d0acd683f over
25818cdad49175161173401d4ef7d0563a60438e and
35cca8e9a265993a49dbd00c06dfd8561cc1a9f1.
The assembler verifies the 17 original files, five control overlays
and three frozen replacements, including C12 5c26b993 and C6 7abcc3ba.
C23 journals 817a032ae037895a2455183b1dc7fa4b282c65ad.

Run from repository root with external BUILD_ROOT, Python 3.10.22
and the listed Git objects available locally.

    D=research/ms10q-r42-c11
    sh "$D/verify.sh"
    sh "$D/frozen.sh"
    python3 -B "$D/journal.py" "$D/result.json"

All three checks ran successfully. Five unit tests cover FIFO, total
pop and extra limits, depth, false completion and final-pop success.
Four synthetic pairs gave strict overlap, support gap, exact tangency
and budget unknown (6561 pending). Only the first admits generation.

After freeze six archived-plan cases ran twice per version in separate
processes. Byte comparisons passed for both versions and result.json.
Both complete anonymous evidence streams matched C23 by SHA256.
100 prior strict witnesses unchanged, two new strict interiors, seven
unknown after 16384 pops each, zero gaps or tangencies. Five cases
blocked by contacts. C23 reports the sixth exceeded max_leaves and
zero exports. This audit stops before tree construction.

Per replay 25706 scan and 38636 extra probes plus 99508 centre probes.
123812 pops, 247624 primitive bounds, peak queue 10650 and depth 24.
Pending includes work after early success. Counts describe one search
per parent query, excluding verification repeats. Meter checks accounting
and transcript integrity. Strict geometry relies on C12 replay and C6,
not the meter alone. No changes to production code or limits.

Next review unresolved covers and tree capacity separately with C23.
No evidence of separation from exhaustion. No package or Q1 acceptance.
