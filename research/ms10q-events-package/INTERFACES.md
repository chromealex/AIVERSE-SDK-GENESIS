# Q1 E1 · C17 · stage 1 · interface before V2 trials

Protocol 32832b9b6413bfc4fa3f3621848d9fb64c5978f8, control 8666103b.
E1 changes only the intermediate path. Default generate, transitions.interpolate,
references, both endpoint plans and all Q1 tests stay intact.

## Single native request

C17 morphospace.events.snapshot(a,b,t,seed,mode=0) -> decoded snapshot.
Use the existing morphospace ECS envelope. Keep schema morphospace/1,
a new tagged vector carries two defaulted C18 endpoint vectors and t in
integer units of 1e-14 (0..100000000000000). No precomputed plan or class ID.
Example before expanding endpoint defaults and canonicalizing JSON:

    {"seed":42,"vector":{"a":{"version":"morphospace/1","plant":0},"b":{"version":"morphospace/1","plant":1},"t14":50000000000000,"version":"ms10q-events/2"}}

C17 verifies digest, exact canonical bytes and fresh endpoint validation.
Only the returned snapshot feeds the path. C25 canonicalizes orientation
by endpoint bytes, reflection uses integer subtraction, ties independent
of traversal. Pure stdlib, no NumPy semantics.

## Owner calls and registration

C25 owns morphospace/transitions_v2.py. Proposed prepare(a,b,seed) -> path,
events(path) -> sorted t in [0,1], sample(path,t) -> {"plan":{"parts":[...]},
"vector":validated vector for material intent,"slots":ordered semantic IDs}.
Use the endpoint owner modules directly. C18 identity.py owns stable slots
with role and parent semantics. C19/C20 publish animals_v2.py/plants_v2.py
metadata or hooks for C25. C25 publishes the exact rules and function names,
C17 adapts only invocation and packaging. Endpoints equal unmodified m.plan
including IDs and metadata. No changes driven by preflight or export results.
Ambiguous identity is an explicit refusal. The event path may be prepared
once per exact ordered endpoint byte pair and seed. No mutable trajectory.

Before V2 trials C17 pins owner rules and the complete schedule separately.
For seeds 42 and 43, 91 original pairs in baseline order. Union all 5455
legacy points with every event and each valid neighbour at ±100000000
integer ticks. Verify reciprocal events and plans, including ties. Keep
original/additional strata and explicit first failures. Recompute diameter
on every active plan, test every station, report extent and count jumps
at event boundaries. Separate plan preflight from export and full validation.
Both numeric modes, local checks first. No hiding, inflation, retry, fallback,
gate changes or H1. C7/23 contacts tested as independent changes.
