# C6 boundaries for the central team

This is an isolated Python study. No new SDK endpoint, C++ state, persistence
schema, gameplay, UI, geography or simulation owner is installed. Numerical
tokens have no conversion to joules or biomass. The [adapter](bridge.py) is
a tested proposal for joining observations, separate from the experiments.

| Producer | Information at a common tick | C6 use and failure boundary |
|---|---|---|
| C5 | Stable source ID, origin record, retention evidence, encoding and immutable digital description | Accept a Source only with retained information, valid addresses and bounded storage. Do not equate a persistent pattern or class alone with documented copying. Actual C5 decoding remains to be agreed. |
| C3 | Existing region key, environment, connectivity and allowed gross flows | Use the SDK indices 0–63. Require an agreed mapping from physical inputs to synthetic channels before coupling. A–B–D use 47 as a fixed provenance label only. C uses the public 62/63 pair and hypothetical exchange. |
| C4 | Component limits and existing resource transaction IDs | Pass availability to the shared budget owner. No independent withdrawal, transport or extra resource stock. Missing inputs must remain unresolved. |
| C2 and Ecology | Viability, available work and live carbon, feasible births with globally unique IDs, losses and movement | Only committed birth slots can receive annotations. C2 owns the physical conversion, construction, maintenance and residuals. Disable the synthetic lottery and cost law when attaching to actual births. Do not infer slots from the number of copies requested. |
| C6 | Proposed description and parental provenance, responses, costs as separate requests, descendant history | Publish immutable information per approved slot. Send storage length once for proposed construction and once per occupied step for upkeep only if requested by C2. Never bill a cost already covered. Keep the primary parent and any secondary source. |

`annotate(ledger, Allocation(tick,region,slots), proposals)` joins one batch
by ID. Output is a new mapping of birth ID to tick, region, source and response.
Exact replay is idempotent. Surplus, missing, duplicate and conflicting IDs,
missing retention, invalid code or invalid region fail. An empty approved batch
adds nothing. C2 is trusted to supply only authorized slots. The join has no
write access to stocks and cannot itself confirm feasibility or authenticate
an upstream record. [C2 reconciliation](../cohort-reconciliation/HANDOFF.md)
uses 4 mmol C per complete cohort in one diagnostic. The [ledger check](observations/C_ledger.csv)
validates this convention and carry. No equivalence to a C6 slot is assumed.

## Future expression and ancestry

A development consumer can read `(representation, program, environment, tick,
region, owner ID)` and return a request with the mask, current action,
dependency graph, active subset, input sensitivity, construction and upkeep
units. The executable interface today consists of `mapping.signature`,
`scalar`, `metrics` and the annotation join. A future host can bind validated
channels to morphogenesis, anatomical constraints and behavior separately,
reject contradictory demands and report which were feasible. No organs or
motor commands are inferred from the current Boolean output.

For a new integration retain a single ECS authority. Bind snapshots and
event logs to the same committed tick and version. Supply the actual mapping
of region, generation, substep and resource transaction before comparing
with Earth histories. First replay with the observer on and off and require
identical physical ledgers and counts. No reserved observation is needed.
