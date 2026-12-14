# R4.1 C2 · Stage 1 · before implementation
Base 804d1c000cb5558a358d952dff3ab2ce5443309e.
R4 freeze 35cca8e9a265993a49dbd00c06dfd8561cc1a9f1.
Start from C2 560a38d228cf65481e418e44923d958e4eee1633,
SHA256 f1979b3c7358d8e2f7e2d7539fabadcdace1abda2b994792c7d9b66ffdf85fff.
Contract C23 6b7a801ac564ffe65ec90ff69ef4e0775548a0ef.

Hypothesis: a flat short segment can fit between lattice planes even
at R4 radial resolution. Keep every R4 support and transverse constraint.
On cells intersecting the closed axial slab between endpoints, require
side <= segment length / 4 as well. Use outward interval projection
with endpoints from pinned C6. At target resolution a cell containing
the axis midpoint must have a negative corner. Otherwise refuse.
Identical signs never allow skipping support. No field slope assumption.
Depth, samples, node, leaf and triangle limits unchanged. No retries.

Compare frozen R4 and C2-only overlay on a synthetic short cylinder
centred between layers, on and near end planes, tilted and reversed.
Require strict interior sample and mixed cells or explicit refusal,
test C19 separately. Include all-positive, mixed and negative corners,
zero, invalid metadata, insufficient depth, budget, unchanged ordinary
segment and replay. Metres binary64, closed bounds, zero outside,
no sign tolerance. Decisions and repeated lists identical.
No real measurements before C23 R4.1 FREEZE.md. If available use only
the same six registered jobs and 109 links, R4 control 92 confirmed,
17 unknown, zero exports. No tuning. C23 owns candidate and C17 package.
R2, R4 replay, E2, S1.1 and Q1 unchanged.
