# Core 2.1 / core21/1 · C17

C++20. Each owner supplies src/Core21<Suffix>.h (capitalize first letter),
includes only Core21Types.h and standard headers, namespace
`aiverse::genesis::core21::<suffix>`. **All** step functions have signature
`inline void apply(const State& s, Step& t)`. Write only assigned fields.
Throw std::invalid_argument on invalid local input. No own state, no IO,
no dependency on another owner's header. Use key(s,id,label) for draws.
C17 alone commits one ECS State, creates t.rows in s.nodes order (ascending id)
with id, patch, damage and sleep from parallel life/node. t.lots=s.lots.
s.index starts at 0. Birth ID = 2+capacity*index+parent row index.
Newborn active, damage and age 0, patch inherited. Each lot 1 mg.
Founder 0,1 at 50 J, bits zero, age/damage 0, patch id%2. One bound
lot each, rest free. No external conversion of J, mg or model seconds.

## Exact call order and ownership

Always implement baseline below. Deviations only when enabled(s.config,
"group") for the stated group, including joint. Register your deterministic
alternative and bounds before seeing outcomes. C17 will pin submitted SHA.
No future signals. One decision per 900 s, even step_s=450.

1. forcing C15 fills t.light_J=min(s.solar_J,80) if index%16<8 else 0,
   t.chemical_J=min(s.chemical_J,20). No cumulative debit.
2. climate C24 t.stress (0 baseline, 0..4 environment), environment C3
   t.patches_J split light equally in 10 J units, odd extra to patch 0,
   alternative split only environment. patches C14 fills row.patch (0/1,
   alternative local reassignment only environment). transport C8 may
   redistribute patches_J in 10 J units only competition, sum unchanged.
3. damage C25 row.damage (0 baseline, 0..100 lifecycle, no forced age cutoff).
   survival C18 row.sleep (baseline false, lifecycle local).
   metabolism C1 row.upkeep_J (4 active, 1 asleep, metabolic variant
   "metabolism" bounded 1..10). maintenance C2 adds 1 per sleep transition,
   optionally damage penalty only lifecycle, sets paid_J=min(energy_J,due)
   and dead=(energy_J<due), no free recovery.
4. demand C10 row.demand in **number of packets**, 0 dead/asleep,
   otherwise 1 baseline, 0..4 competition. allocation C7 row.light and
   row.chemical in packets, total <= demand, source 10 J per packet,
   credit 8 light or 6 chemical. Respect post-maintenance cap 100 J.
   Prefer light then chemical, ascending ID baseline. Pooled light unless
   environment or competition enabled, then enforce patch totals.
   Alternative fair distribution only competition.
5. cost C19 sets threshold_J, cost_J, child_J (45/20/14 baseline,
   1<=child_J<=cost_J<=threshold_J<=100, alternative reproduction).
   reproduction C20 row.lot and row.child (-1 both if denied), one per
   awake solvent parent with opening energy >=threshold_J and after upkeep
   >=cost_J, first free opening lot in ID order, no new credits used for
   eligibility. Alternative priority only reproduction. No forced birth,
   require key(s,id,"birth")[0]<'8' for any proposal.
6. inheritance C5 row.bits for accepted children (copy parent bits baseline,
   possible change only metabolism, binary fields). ancestry C6 t.births
   in row order from accepted rows (born=index, parent.depth+1).
7. ledger C4 sets row.debit_J=paid_J+birth cost if accepted else paid_J,
   credit_J=8*light+6*chemical, heat_J=paid_J+2*light+4*chemical+
   (birth?cost_J-child_J:0), close_J=energy_J+credit_J-debit_J.
   Sets t.solarUsed_J, chemicalUsed_J (gross), heat_J and spill_J =
   light_J-solarUsed_J. Unused chemical retained. No lot writes.
   lifecycle C12 sets t.lots from opening, accepted free to bound,
   dead bound to waste(owner=-1), opening waste to free after one window.
   cause string for changes. No further spending.
8. bounds C23 checks completed proposal (no mutation). C17 validates,
   derives next nodes/life and balances, encodes and swaps once.
   C9 selection, C11 turnover, C16 report optional readers
   `inline void check(const State&,const Step&,const State&)` without writes.
   C22 checkpoint `inline std::string save(const State&)`,
   `inline State restore(const std::string& bytes,const Config& expected,I index)`,
   digest verified externally. C13,21 external runners.

## Bridge

Method core21, request fields exactly Config, all optional.
`{"pairId":"v19p00","variant":"joint","capacity":16,"windows":2048,"step_s":900,"solar_J":81920,"chemical_J":960}`.
Variants baseline, metabolism, competition, reproduction, lifecycle,
environment, joint. Baseline is new minimal scaffold. Historical control
remains method core20 full unchanged. Script
`sh research/core21-integration/run.sh 0 docs/core21/input.json` emits JSONL.
Rows with schema "core21/1", type "step", runId, pairId, variant,
index, begin_s, end_s, nodes (opening), life, lots (opening), rows,
births, closing, closingLife, closingLots, light_J, chemical_J, stress,
patches_J, solarUsed_J, chemicalUsed_J, heat_J, spill_J (increments),
solarRemaining_J, chemicalRemaining_J, maxDepth, liveDepth (-1 empty).
Field names inside arrays as in Core21Types.h. End type "summary" with
windows, births, deaths, maxDepth, liveDepth, alive, coexist,
lastBirth (one based, 0 absent), heat_J and spill_J cumulative.

key returns 64 lower-case hex characters of SHA256 of
`C21/<pairId>/<index>/<id>/<label>`. The original declaration returned
a byte array by mistake. Use this corrected header. Config accepts four keys
v19p00..03, capacity 2..16, windows 1..16384, step_s 450 or 900, bounded
solar_J 0..655360 and chemical_J 0..960, either stock in multiples of 10.
Primary output research/core21-integration/results/journal.jsonl.gz
in variant order above, v19p00..03 inside variant, followed by separate
long.jsonl.gz for baseline and joint. Each trajectory ends in a summary.

Before execution, validation keys v19p40..43 also accepted by core21 for
the independent C13 protocol 1c24398. C17 does not add them to the
registered sample. Closing Life.age increases by one per surviving
opening node, newborn 0. Threshold for birth is on opening energy.
If fewer than 10 J remain in the chemical offer no packet is awarded.
Summary adds firstExtinct (one based, 0 absent), cumulative heat/spill,
and residuals energyResidual_J and massResidual_mg. Driver accepts "-" as
JSONL stdin. Early sample results/first.jsonl = joint v19p00, 16 windows
with the same initial budgets as the primary experiment.
