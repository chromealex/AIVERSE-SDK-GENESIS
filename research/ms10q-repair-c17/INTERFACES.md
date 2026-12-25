# Q1/E1 R1 · C17 package binding

Base a6201108. Retain q1.export_active(vector,seed,body) and the existing
E1 request. C17 will forward the complete semantic map as optional keyword
slots to mesh.build for E1 only. Non-event calls unchanged. Reject stale
or ambiguous metadata before triangulation. No intent-only reconstruction.
For independent staging supply code at morphospace/*.py on the owner branch
and a note in research/ms10q-repair-cN/INTERFACES.md (files, calls, exceptions,
dependency SHAs). C17 reads blobs by commit. No package writes by observers.

* C6 sections.py → C23 sweeps(plan,slots=None).
* C12 contacts.py helpers → C7 junctions.py stitch(plan,surface).
* C7 returns one welded indexed surface with unchanged source map contract.
* C9 optional smoothing helper → C23 mesh.py before finish. Do not edit
  mesh.py on a helper branch. Publish exact caller snippet and failure rule.
* C21 portable arithmetic must preserve frozen endpoint plans in each runner.
  Isolated diagnostics only if it changes plans. No replacement snapshots.
* C17 → existing UV, rig, materials and GLB, original validation independently.

Use exceptions for rejected contacts. Do not fall back after failure or
change mandatory controls. Stage individual proposals with only declared
dependencies, then test the pinned joint set. Distinguish isolated APIs,
admission and packaged qualification. Missing dependencies remain explicit.
The manifests store exact source commits and SHA256 by file. No runtime
branch choice, mode-dependent patches or accepted-case selection.
