# C23 R4.2 · stage 1 · contact progress, candidate rejected

Base 76d310e6da2db7ac3387cb7a40bd3809a6cf519e.
Protocol 7c3a60329d424ff3d750e6d21baeb5900441642d.
Assembler ae4c5073452a53492efc8f0d9ddd39b3452c1824.
Code and driver c4a231fd6f940b8644b3bbc8493716ec40d8b611.
Freeze a671a602201e57dca8bfc03adfbf071d0acd683f before real trials.
Evidence 817a032ae037895a2455183b1dc7fa4b282c65ad.
No changes to code after freeze. C17 use pins.json and FREEZE.md
with the exact sibling objects. Only C6 7abcc3ba, C12 5c26b993 and
C7 c32e1709 overlay frozen R4.1. R4.1 and R4 paths remain unchanged.

## Replay

From repository root, dedicated external BUILD_ROOT, Python 3.10.22,
local pinned Git objects. Engine consumer check passed for native
at c5e0fffd57dd87bfadba64f05ce50342fc02ab11. No matching catalog
intent for offline interval certification. No engine build or runtime change.

```sh
set -eu
d=research/ms10q-r42-c23
sh "$d/run.sh" synthetic
sh "$d/run.sh" frozen
cmp "$BUILD_ROOT/formerUnknown.jsonl" "$d/formerUnknown.jsonl"
cmp "$BUILD_ROOT/formerOverlap.jsonl" "$d/formerOverlap.jsonl"
```

Synthetic logs matched in separate processes, hash seeds 1 and 2.
SHA256 6ea907caf15e49d077a3c30b1dd4cb2824034f288524b8833b6c7f6888f8e97f.
Strict positive, disjoint supports, 527-box exclusion, exact circular
tangency and 16384-box unresolved elliptic equality behaved as registered.
Altered digests rejected. Short axial support split. Both synthetic GLBs
preserved the R4.1 byte digests and passed decoded geometry and materials.

## Paired real evidence

Isolated R4.1 and R4.2 Python processes twice, identical logs per version.
Both seeds, all six jobs, original archived plan digests, reflected E2
midpoints and all 109 edges matched. summary.json records both journal
hashes, transitions and stage counts. The two JSONL files contain one
row per edge, sorted by evidence, without identity or source order.
Duplicate proofs retained. Each proof digest binds the replay transcript
per C12 94af10aa. Full paired logs stay external. A digest alone does
not certify a contact. C7 replayed C12 and C23 checked the point, open
bounds, exact values and C6 negative upper bounds for every positive.

- 100 previous overlaps kept identical primitive indices, points and
  values. 92 initial scan and eight extra-probe witnesses.
- Nine former unknowns yielded two certified overlaps after 394 and
  8730 boxes. Seven exhausted 16384 boxes each at depths 21 to 24.
  No tangent, gap, invalid record or lost positive. Aggregate reasons
  agree with C7 62dafa07.
- Six jobs passed preflight, covers and field. Five refused contact
  unknown. Three of these had one unresolved edge and two had two.
  One job passed contacts and entered the unchanged tree. It refused
  the 250001st leaf after 304571 node decisions and 288686 samples.
- Extraction, attribution, weld, UV, rig, materials and GLB unreached.
  Exports 0/6, strict passes 0/6. Decoded geometry, material, detail,
  smoothness, cap, S1.1 and joint checks unmeasured on real inputs.

Seven unresolved queries establish neither separation nor tangency.
Next investigate conservative bounds and leaf demand separately under
a new registration. Keep the existing budgets, no automatic retry or
coarsening. Native modes, architectures and full package remain with C17.
No human review or later stage.
