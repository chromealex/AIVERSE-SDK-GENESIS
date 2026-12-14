# C4 → C23/C17
Add this directory, tests, research/ms10q-sections-c17 and frozen
morphospace_sections_s11.py to the import path. verify.sh demonstrates
pinning S1.1 at c447e308. The adapter verifies source digests for S1.1 and
the C24 physical seam reader. No monkey patch, model or geometry fallback.

For the C17 matrix 945800ad call `adapter.inspect(raw, plan, meta)` on
the existing bytes after C23 export, without a second export. The result
contains plan, sha256 and mapping hashes, the authoritative S1.1 accepted
flag, error on refusal and all available planes. A physical boundary
refusal blocks local measurements. Count those slots as unmeasured.
`adapter.validate(data, plan, audit)` raises ValueError on refusal.
Standalone `adapter.export_active(vector, seed, plan, slots=slots, stats=stats)`
calls morphospace.r4.export_active once and returns data, audit, report.
Keep stats on upstream ValueError and record the failed stage.
Local diagnostics cannot qualify the object or replace the other Q1 gates.
