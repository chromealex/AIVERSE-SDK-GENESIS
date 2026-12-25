# E2 · lock before any interior evaluation

Protocol 17129caf33aa9218b1df4c1241e376b8cb8f212e. Code in this commit.
lock.json pins SHA-256 for both path modules and shared dependencies.
Recompute with PYTHONPATH=. python3 -B research/ms10q-relative-c25/lock.py.
Only E1 scheduling, E2 preparation and exact endpoints were used.
For both series the schedule SHA-256 is
117c00748c5bc63bedf9d648caa875c6e33a13940efc84cf1d18653bfaec09e7.
Each endpoint witness includes vector digest, seed, original plan, slots
and Q1 D. Hash the sorted set of 14 witness digests per series with q1.digest.
Both directions agree exactly. No output-driven branch selection permitted.

CPython binary64, ordinary operations in source order. Keep E1 canonical
orientation, t14 integer ticks, round nearest ties to even, reflect by integer
subtraction. No added quantization. For each endpoint compute D as the
maximum full diameter and centreline spans. Divide each coordinate and
semiaxis directly by its D. Keep origin, all slots and E1 windows. Evaluate
the existing E1 projection and station union on normalized data. E1 mix is
x+(y−x)*u with u=k/10**14. For one-sided parts use scale 1, same attachment
transport and colour as E1. Compute S=(1−u)*D0+u*D1 in that order. Multiply
each returned point coordinate and semiaxis by S once. Return original
endpoint bodies directly. Recompute actual D through unchanged Q1.
At each event evaluate the two cohort continuations at identical u, taking
membership at canonical k−1 tick and k respectively. These diagnostics
are not added samples. Check common records exactly. Log separate physical
chord residuals over the registered guard distance.

For C17 import morphospace.relative as the E2 path provider. VERSION is
ms10q-events/3. Keep the existing E1 provider for v2 requests. Use
prepare(a,b,seed).at_tick(t14) on the ECS snapshot and pass its plan and
slots directly to the standard exporter. This commit does not reroute
package requests or alter the E1 public entry point.
