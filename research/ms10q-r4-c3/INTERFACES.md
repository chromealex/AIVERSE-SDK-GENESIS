# C3 → C23 / C17
replay.inspect(raw, plan, audit, seed) takes the two R4 export_active
outputs (raw and audit), unchanged plan and uint32 seed. Returns a
memory-only comparison record. replay.compare(left,right) reports
booleans for PNG, UV, PBR and GLB equality. No resource files or
identities in stdout. Requires tests and repository root on PYTHONPATH.
Use the C23 build and export_active contract unchanged. No new state.
