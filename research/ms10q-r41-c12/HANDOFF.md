# C12 · R4.1 stage 1 · contact gain, candidate rejected

Base 804d1c000cb5558a358d952dff3ab2ce5443309e.
Plan a49a5347e1239ae258ccae254778a3ece6c3c682.
Module 34d7d4ffd438eae62f904fa209878eb396064c9b.
Tests 8371cc8f50ff9e55fb4b0ca1a61846b703a2cc9e, replay driver
7178cab4ce3ef3666ffe79ff4d1fe6a86c5a4b40.
C23 freeze 25818cdad49175161173401d4ef7d0563a60438e pins C12 and C7
faf202f1617e9cdbff60a20873ebebb574fce68f plus frozen C6
c4d85e082c7330b2c6a12dafb2de27aa9dd0a215.
Independent C25 proof 27cd1c1801bdb2437ca95818cca703b05f906601.
Use a writable external BUILD_ROOT and the pinned Git objects.

```sh
sh research/ms10q-r41-c12/verify.sh
sh research/ms10q-r41-c12/replay.sh 25818cdad49175161173401d4ef7d0563a60438e
```

Synthetic Python 3.11 runs used both frozen C6 and separately
7fe30d6477a5b68bef4d27c850233fb3185c14a6 with interval guards.
Six C25 controls passed per field. Repeated C12 runs covered nesting,
triple intersection, indirect separation, tangent refusal, thin intersection
(previously unknown, now −0.01 and −0.75 m), hidden dyadic overlap,
adjacent floats, Morton order and exactly 4096 extra probes shared across
two tuples on exhaustion. Initial test compared C7 tuple to list and
failed. Corrected the test to compare length and entire record.

Paired replay under Python 3.10.22 verified 17 R4 files and five overlays,
both hash seeds, six frozen E2 jobs and all 109 edges. C7 rows matched C12
and passed C25 verification. All 92 previous witnesses retained exactly,
8 of 17 unknown resolved, 9 still unknown, zero proven gaps.
Combined record digest for both runs
ddc93d53660c82a1d3d76eb5f97001b3d33788ad73ba6fc7a3674ff931ff7252.
The optional C6 interval extension was excluded from the frozen candidate.
No clearance or exterior seam inferred from signed proxy values.

C23 76d310e6da2db7ac3387cb7a40bd3809a6cf519e reports all six stopped
at contact, exports 0/6, strict passes 0/6. No package or export rerun here.
Next step requires a separately approved geometric investigation of
unresolved pairs. Preserve these refusals, R4, E2, S1.1 and Q1 unchanged.
