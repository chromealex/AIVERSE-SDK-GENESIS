# C11 → C12 / C23
budget.py Meter().event(*fields) consumes C12 transcript arrays from
owners through end, before serialization. finish(record) returns integer
work counts, kind and admission flag or raises ValueError. Use one meter
per query. No changes to classifier signatures. Bind through a separate
observer of the C12 transcript writer in the audit process. Check proof
digest and replay separately via C12 verify. A rejected transcript is
invalid evidence. A valid unresolved search yields unknown and blocks.
Run python3 -B research/ms10q-r42-c11/test_budget.py from repository root.
