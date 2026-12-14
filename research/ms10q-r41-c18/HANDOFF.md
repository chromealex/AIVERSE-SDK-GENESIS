# C18 · R4.1 stage 1 · synthetic attribution passed, real attribution unreached

Base 804d1c000cb5558a358d952dff3ab2ce5443309e.
Plan caeb23c5d8a2e39bb037d761b4d693bdb19867cd.
Code bc6a8ea2f2b2fd27915d9bd5008abb814b490725.
Tests b9357f6418b47f202ba6fcdfa2c2f28e5bccb4b6.
Only morphospace/r4/attribution.py was imported from R4
1a30c1c5e6715ed628a2d2ef6daa843130738243 and revised. R4 remains
available through 35cca8e9. C23 froze this module in
25818cdad49175161173401d4ef7d0563a60438e after synthetic controls.
The 17 original hashes verified. The five patch pins match exactly.
Native consumer_check passed on c5e0fffd57dd87bfadba64f05ce50342fc02ab11.

## Reproduce from C18 with a dedicated external BUILD_ROOT

Use Python 3.10.22, Git objects available locally, and a fresh directory.

    set -eu
    d=research/ms10q-r41-c18
    base=research/ms10q-r4-c23
    python3 -B "$base/stage.py"
    PYTHONPATH="$BUILD_ROOT/r4:$BUILD_ROOT/r4/tests:$BUILD_ROOT/r4/research/ms10q-package" python3 -B "$base/join_control.py"
    for f in stage.py pins.json synthetic.py probe.py
    do
        git show "25818cda:research/ms10q-r41-c23/$f" > "$BUILD_ROOT/$f"
    done
    export PYTHONPATH="$BUILD_ROOT/r41:$BUILD_ROOT/r41/tests"
    python3 -B "$BUILD_ROOT/stage.py"
    for s in 1 2
    do
        PYTHONHASHSEED=$s python3 -B "$d/test.py" > "$BUILD_ROOT/test$s"
        PYTHONHASHSEED=$s python3 -B "$BUILD_ROOT/synthetic.py" > "$BUILD_ROOT/synthetic$s"
        PYTHONHASHSEED=$s python3 -B -c 'import sys; sys.path[0]=sys.argv[1]; from probe import cases, compare, Counter; print(sum((Counter(compare(body)[0]) for _,_,body,_,_ in cases()),Counter()))' "$BUILD_ROOT"
    done
    cmp "$BUILD_ROOT/test1" "$BUILD_ROOT/test2"
    cmp "$BUILD_ROOT/synthetic1" "$BUILD_ROOT/synthetic2"

## Evidence and limits

868835a5 reproduced the original branching refusal. An exploratory stdin
import initially resolved the local incomplete package. Removed the checkout
from that process's import search and used external scripts for replay.
In the shared band 728 raw centroid ties and 156 strict votes per side
are consistent with roundoff in interpolation of equal radii. C18 uses
exact rational support tests on binary inputs. Only the common lateral
region is partitioned by axial depth. This convention is not a unique
physical boundary. Unsupported exact ties, hidden parts and broken fans
fail closed. The C7 distinct-owner witness runs per multipart face,
with an extra scan on shared bands with more than two owners in the plan.
Large-mesh performance remains unmeasured.

7/7 local checks twice. All 5884 faces agreed with the independent
axial split, 2942 each, 90 directed edges in the sole seam. No change
to input indices. Test stdout SHA256
49a550e9e56cd8ae06cb028a0834a934f227d0641bd183e566748cba98bdcf1e.
Combined C23 synthetic stdout SHA256
facd8434479aef8ceebb94501753d83a7d9f19c0f894d589454cb97560322203.
Both repeated exactly. Decoded geometry and materials passed on the pair,
402872 bytes. This does not establish joint Q1 acceptance.

After freeze both C18 calls of C23 compare across six jobs retained 92
overlaps, added 8 and left 9 unknown out of 109 links. C23 full replay
76d310e6da2db7ac3387cb7a40bd3809a6cf519e stopped all six at contact,
before tree or attribution. Exports and strict passes 0/6. No evidence
for real attribution, S1.1, native modes or architectures. Next C12/C6
must resolve contact uncertainty under a new registration before real
mesh attribution can be assessed. Full package remains with C17.
