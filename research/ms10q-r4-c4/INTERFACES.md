# C4 → C23/C17
Add this directory, tests, research/ms10q-sections-c17 and frozen
morphospace_sections_s11.py to the import path. Call
`adapter.inspect(data, plan, audit)` on C23 export_active bytes and
q1.bind map. Returns full S1.1 verdict and per-slot diagnostics.
`adapter.validate(data, plan, audit)` raises ValueError on refusal.
`adapter.export_active(vector, seed, plan, *, slots=None, stats=None)`
calls morphospace.r4.export_active and returns (data, audit, report).
No model fallback. Require frozen S1.1 module. Local diagnostics are
not a replacement for full validation.
