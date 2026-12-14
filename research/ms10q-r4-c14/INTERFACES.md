# R4 C14 → C23 and C17
C23 export_active(vector, seed, plan, *, slots=None, stats=None) follows
the opt-in contract 462913bb. Do not retry or use R2 as a fallback.
C14 compare.py --baseline reads the pinned R2 journals. compare.py
--candidate FILE --freeze SHA consumes JSONL with C17 numeric mode,
scope (reference or midpoint), seed, index, plan (digest), status.
Status rejected requires stage and reason. Status exported requires
sha256, mapping, checks, slots. checks names are preflight, geometry,
materials, smooth, legacy, boundary, s11, cap, skin, joint. Values are
pass or exact rejection messages. Omitted checks stay unknown. Optional
planes lists measured, failed or unknown for each scheduled slot, in
sorted schedule order. Only compare identical plan hashes. Output
aggregates only. Exit 2 invalid, 1 incomplete or failed, 0 clean journal
comparison, never a package release. C17 retains authority over replay,
native checks, combined validation, architecture and full acceptance.
