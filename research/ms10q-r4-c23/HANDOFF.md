# C23 R4 · stage 1 · frozen candidate rejected

SDK 8558f9816f8e20aeef382d0cc75a3305467a0c5e.
Protocol 462913bb27defbcab4a37680e11c94de65cb3a5e.
API b8dfa9c59e340b9f83cf07418d48de37f3808f03.
Candidate de882ba9f2a9c6991e022481ab760a46121b5694.
Freeze 35cca8e9a265993a49dbd00c06dfd8561cc1a9f1 before real probes.
Diagnostics 868835a5f431c2e9e9b519bed5a5c32dc4ffd8c1.
C17 should stage the exact paths from FREEZE.md plus C23
morphospace/r4/__init__.py. The C23 branch alone needs the sibling
objects from pins.json. All pins resolved locally. Before handoff, e0773391
and c447e308 were not confirmed reachable through locally known remote heads.
Do not substitute newer modules for the frozen trial.

## Replay

From the repository root with a dedicated external BUILD_ROOT, Python 3.10.22
and local Git objects. Native consumer check passed. Catalog searched.
No engine build or runtime algorithm. No generic GPU claim.

```sh
set -eu
d=research/ms10q-r4-c23
export PYTHONPATH="$BUILD_ROOT/r4:$BUILD_ROOT/r4/tests:$BUILD_ROOT/r4/research/ms10q-package"
python3 -B "$d/stage.py"
for s in 1 2; do
  PYTHONHASHSEED=$s python3 -B "$d/controls.py" > "$BUILD_ROOT/control$s"
  PYTHONHASHSEED=$s python3 -B "$d/trial.py" > "$BUILD_ROOT/trial$s"
done
cmp "$BUILD_ROOT/control1" "$BUILD_ROOT/control2"
cmp "$BUILD_ROOT/trial1" "$BUILD_ROOT/trial2"
python3 -B "$d/diagnose.py"
python3 -B "$d/join_control.py"
```

## Evidence and limits

Pre-freeze C7 5a5c3a29 failed import, corrected by e0773391. C2 560a38d2
requires another split at the nominal radius boundary on the synthetic
cylinder because of outward-rounded support. Tested that split and a smaller
leaf. No resolution limit relaxed. Floor, neighbours, stale slots, bad
input, signed radial probes, sample cap, thin support, missing closure and
overlap versus gap controls succeeded. Two processes matched exactly.
Synthetic single-part GLB 169932 bytes, 1932 triangles, 968 welded vertices,
248 UV copies, 6857 decisions, 3400 leaves, 7315 samples. Decoded geometry
and material checks passed. GLB SHA256
d0d543f2fec5c0c8fb8159d22fe45cb5d89d3babf70af2d9c6f3c87080c4edf5.
Control log SHA256 f01febd6acd426d847881faaa04fc31ede99dee41ddc85cf184c4365ac056096.

Six registered real probes, both seeds, archived E2 digests matched.
Both midpoint plans matched under reversal. Preflight 6/6. C7/C12
contact unknown 6/6, zero lattice samples, extraction and weld unreached,
exports 0/6, strict passes 0/6. No real decoded geometry, PBR, detail,
smoothness or S1.1 measurement possible. Replay of refusals matched exactly.
Trial log SHA256 9c218657ab2251028dcdf356e149018c42e34769fda414a15b092608c4fde1ab.
Independent recount of all mandatory parent edges with the frozen classifier
found 92 positive witnesses and 17 unknown across 109 edges, zero certified
gaps. Absence of witnesses is inconclusive. Supplemental synthetic overlapping
coaxial pair reached C18 and failed with branching boundary. Reproducer
asserts that refusal. No change to attribution, field, probes or generator.

Next step for C7/C12 is a separately registered conservative witness search,
with tangency and uncertain contacts retained as refusals. C18 should inspect
coincident-patch ties without inventing seams. C17 owns native modes, package,
architectures and full matrix. No claim beyond this Python subset. R2, E2
and validators unchanged. Human review remains closed.
