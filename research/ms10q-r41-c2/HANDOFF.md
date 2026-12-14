# R4.1 C2 · Stage 1 · axial guard

Base 804d1c000cb5558a358d952dff3ab2ce5443309e.
Plan 04d0f3eed2bfd0cfd182c84624bec1c0a8fade04.
C2 code afcb89c9c0d4eb67274864f8ed5f16acf065d85e, tests and evidence
ef86c8deb804d2fb08bc2d384de663646667e112.
C23 freeze 25818cdad49175161173401d4ef7d0563a60438e includes that
exact refine.py. This overlay starts from 560a38d2 as verified against
35cca8e9. All unmodified R4 dependencies staged outside the checkout.
No change to R4 replay, E2, S1.1, Q1 or budgets.

## Commands

Use external BUILD_ROOT, Git objects from both freezes and engine
c5e0fffd57dd87bfadba64f05ce50342fc02ab11. Native consumer check passed.
Catalog intent had no relevant hit. Desktop attachment failed, isolated
Git worktree retained.

```sh
python3 "$AIVERSE_ROOT/tools/agents/consumer_check.py" --engine "$AIVERSE_ROOT" --rev c5e0fffd57dd87bfadba64f05ce50342fc02ab11 --target native
d=research/ms10q-r41-c2
x=0f0e564bb5a19f90acc805c68fcc3be5ca968541
PYTHONHASHSEED=1 sh "$d/verify.sh"
PYTHONHASHSEED=2 sh "$d/verify.sh" "$x"
PYTHONHASHSEED=1 sh "$d/verify.sh" "$x" 619a049c4c33608cb50ddb0b2a17f80963f19f0c
sh "$d/replay.sh"
```

## Results

Python 3.11 synthetic runs with frozen tree/extractor, frozen tree and
R4.1 extractor, and diagnostic C1 plus R4.1 extractor. Six legacy tests
passed in each run. See synthetic.txt for the second combination.
For a .064 m radius segment with flat ends at 1/4096 and 63/4096 m
the R4 classifier returned 1100 leaves, zero mixed, no mesh.
The original extractor refused empty dual vertices. New C19 detected
a hidden sign on that same coarse control. C2 axial guard returned
35848 leaves, 8584 mixed, 17164 extracted triangles, both ends exact.
Identical traversal on repeat and axis reversal. Tilted segment had
interior samples. Long control leaves matched R4. Checked signs on
both sides of ends, equality and next float at resolution, zero,
bad metadata, depth, node and midpoint refusals. C23 synthetic .125 m
radius and .002 m length hit the unchanged 250000 leaf limit after
314934 samples. No fallback. Extraction is not full decoded validation.

The frozen C6 tuple supplies end points, direction and length. Projection
bounds round outward. For a cube containing the axis midpoint the
diagonal is below half the length and below the smaller semiaxis at
target resolution. Absence of a negative corner there contradicts
the interior witness. This guards sampling only. It cannot certify
an exposed patch, separation of owners or topology after union.
Ownerless analytical boxes without a segment retain R4 behaviour.

Python 3.10.22 replay.sh verifies pinned driver digests and calls C23
cases and measure directly from the external overlay. All 17 originals
and five replacements checked. Same full record digest across hash
seeds 1 and 2. See aggregate.txt. Of 109 contacts, 92 retained, eight
new witnesses, nine unknown and zero gaps. All six stopped at contacts
before tree entry. Zero exports, matching C23 76d310e6. No evidence
for the axial guard on real candidate meshes or either native mode.
Next C12/C7 must address the remaining unknowns before a new frozen
candidate can exercise C1/C2/C19 on those inputs. C17 owns packaging.
