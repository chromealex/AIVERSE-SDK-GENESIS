# C12 · R4.2 stage 1 · contact progress, seven unresolved

Base 76d310e6da2db7ac3387cb7a40bd3809a6cf519e.
Plan 3d506e130f1dcda7f63d3748b3421e42d7880767.
Binding API 94af10aa5fa61d1270ad097f0c6451595a08c525 follows C23
7c3a60329d424ff3d750e6d21baeb5900441642d including tangent spelling.
Code 5c26b99337bec28ab9bbeb1a44c3f8051b2883e5.
Tests and audit c8b36aa1457986b9634fcecfe9b3b72652f09107.
Frozen C23 a671a602201e57dca8bfc03adfbf071d0acd683f includes C6
7abcc3ba93534bb20768c7809ca859dbc6ba7fed and C7
c32e170928d0958d89f301014850a8e201a5ffe8.
Control 25818cdad49175161173401d4ef7d0563a60438e includes C12
34d7d4ffd438eae62f904fa209878eb396064c9b.
Independent proof checker C25 2fd36ebd271af55367b927db0d2042a9772b99e2.

Run from repository root with these Git objects, Python 3.10.22 and
a writable external BUILD_ROOT.

```sh
sh research/ms10q-r42-c12/verify.sh
sh research/ms10q-r42-c12/replay.sh a671a602201e57dca8bfc03adfbf071d0acd683f
```

Native consumer check passed for engine c5e0fffd57dd87bfadba64f05ce50342fc02ab11.
Synthetic runs identical for hash seeds 1 and 2. Initial old-module
import failed outside package, fixed test staging. Covered disjoint
supports, full cover (235 nodes), radial and cap tangent, containment,
mixed pairs, altered records, strict extra probe and cell overlap
(354 nodes). Old negative near equality lost certification and stayed
unknown after 16384 pops. Tangent identity limited to parallel coordinate
circular cylinders with flat ends. Other equalities may stay unresolved.

Paired contact replay on six original jobs, both hash seeds in isolated
processes per revision. Verified 17 R4 files, five R4.1 and three R4.2
overlays. All 109 C7 records passed C25 verification including refusal
format for unknown. Both R4.2 ledger digests equal
9e72e3b992d23ad4bafe23b7681830d5ae8075a4745dad98cad08ebac3e47f91.

| R4.1 | R4.2 | Count |
|---|---|---:|
| overlap | overlap, unchanged indices, points and values | 100 |
| unknown | overlap by cell | 2 |
| unknown | unknown after 16384 pops each | 7 |

Total 102 strict interiors (92 scan, 8 extra, 2 subdivision), zero
certified gaps or tangencies. Unknown is no evidence for separation.
C7 results at 62dafa07 agree and report one job through contact and five
blocked. Only C23 owns export assessment. No package, exterior seam,
geometry or acceptance claim. E2, S1.1 and Q1 unchanged. Next step
requires independent review of residual covers before any separate
experiment. No retries or budget changes.
