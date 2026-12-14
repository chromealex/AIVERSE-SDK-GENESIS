# C25 · R4.2 · independent contact audit · stage 1

Base 76d310e6da2db7ac3387cb7a40bd3809a6cf519e.
Plan 4fb7df2b5d4d516d90fc8f214366b8b0aae90974.
Proofs 2fd36ebd271af55367b927db0d2042a9772b99e2.
Replay b190b85805135d93ac5cfd58ced64bc72bf5c905.
Peer check and results f6485b4096a75c2ad9127a31fc5e54cee09fce09.
Real runs followed C23 freeze a671a602201e57dca8bfc03adfbf071d0acd683f.
Use the pinned R4 and R4.1 manifests and only the three frozen replacements
listed there. Engine consumer check native passed at
c5e0fffd57dd87bfadba64f05ce50342fc02ab11. No catalog match for this
offline certificate test. No engine code or generator edits.

## Reproduction

Python 3.10.22, repository root, dedicated external BUILD_ROOT, local
Git objects including C23 evidence 817a032ae037895a2455183b1dc7fa4b282c65ad.

```sh
set -eu
d=research/ms10q-r42-c25
bash "$d/paired.sh"
cmp "$BUILD_ROOT/new1.json" "$d/results.json"
root="$BUILD_ROOT/r42"
PYTHONHASHSEED=1 PYTHONPATH="$root" python3 -B "$root/peer.py"
```

Six unit tests passed on each version. Synthetic transcripts covered both
tangencies, nesting, skew, thin overlap, disjoint supports, subdivided
separation and a hidden positive. Corrupt evidence rejected. One ulp
of separation stayed unknown. In 255 directed probes of the 0.1 to 1.1
taper, one rounded proxy was negative outside the strict interior.
C6 interior correctly refused it. Raw distance alone is insufficient.

## Independent checks

The reference domain is the prepared binary64 coefficients with the
C6 support clamp. Cartesian products enumerate every pair. Intersect
closed supports first. Exact rational projections and a degree 32 Taylor
polynomial with absolute remainder |t|^33/33! enclose rotation at a point.
Over a cell add the half angular width by the unit derivative bound.
The upper squared normalized radius including caps must be below one
with open planar ends for overlap. A strict lower bound above one or
a strict planar separation excludes a closed cell. Tangency proof is
restricted to parallel coordinate-axis circular cylinders with flat ends.
Other undecided cases refuse. These sufficient tests need not be complete.

C6 calls reconstruct numeric stream values and R4.1 supplies extra probe
order. Independent sign and exclusion tests guard positive claims.
Reconstructed FIFO splits conserve the closed cover. All 109 transcripts
and the C23 multiset with duplicates matched. Both process pairs produced
byte-identical summaries within each version including full ledger hashes.
All six archived plans matched. The 12046-entry grid was checked as input,
only the six registered plans were evaluated.

## Outcome and limits

Of 5200 primitive pairs, 3266 had disjoint supports and 1934 remained.
All 100 earlier overlaps retained identical evidence. Two new strict
points appeared at nodes 394 and 8730. No losses, invalid evidence, gaps
or tangencies. Of 123812 visited cells, 24304 were excluded, 99506 split
and two proved overlap. Seven queries exhausted 16384 nodes each at depths
21 to 24 with 69690 queued cells combined. Another 5781 queued cells
belong to the two successful queries. In results.json, verified on unknown
confirms the refusal transcript only. Identical classes retain counts.
Global coverage.depth sums per-query depths.

Five of six plans remain blocked by contacts. C25 ran no extraction or
export. C23 report 424d7ad9cebef058fd33f48be50c6960e3632c51 records the
remaining plan blocked at the leaf budget and zero exports or acceptances.
No seam or surface conclusion follows. Keep refusals. For a separately
registered follow-up, test tighter correlated bounds on synthetic oblique
near contacts before any real evaluation. Preserve budgets and geometry.
