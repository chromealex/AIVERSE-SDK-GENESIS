# Inherited programs and response measurements

[Implementation](mapping.py) · [Prospective design](PROTOCOL.md)

## Representation choices

Fixed numerical vectors provide a control for parameter changes at fixed
dimension. They impose a predetermined number of traits. A synthetic sequence
allows growth, loss and reordering. A graph additionally permits reuse and
explicit wiring. Hierarchies can package common subexpressions, at the price
of a grammar and a rule for crossing module boundaries. We test two combinations
of these choices. Numerical fields are discrete. Modularity is observed from
dependencies. No operation requests a particular module or function.

* **DAG**. Row `(op,a,b)` reads inputs 0–2 or the results at addresses
  `3+j` for earlier rows j. The last row supplies the action. Multiple readers
  may share a result. The graph may contain inactive subgraphs.
* **Tape**. Row `(op,a,b,d)` reads two of four registers before writing register
  d. Registers start at the three inputs and zero at each evaluation. The final
  value of register 0 supplies the action. Overwriting allows earlier results
  to disappear. There are no loops or persistent machine registers.

Both use 0 = copy a, 1 = AND, 2 = OR, 3 = XOR, 4 = NAND. Copy ignores b.
One evaluation of an environment e produces one bit, so mutually exclusive
actions cannot both occur. Nonlinear effects in Boolean algebra arise even at
one AND gate. An edit to one shared node can alter several downstream results
and several environmental responses. Deliberately, only one binary action
per environment is exposed to resource allocation. No observation here can
infer the existence of multiple independently functioning organs.

The action table is the integer **M = Σ 2ᵉ action(e)** over e = 0,…,7.
Inputs are the bits of e, least significant first. Their masks are 170,
204 and 240. `signature` evaluates all columns in parallel and caches at most
32,768 programs. `scalar` is a separate Boolean interpreter. The mask is a
complete behavioral identifier over this declared domain. Novelty anywhere
in the table can be invisible in the current environment. Changing a program
without changing M can still alter its cost and its future edit distribution.
A fourfold increase in program size does not increase the upper bound of
256 distinct tables.

One program is an immutable tuple of integer tuples. Exact transmission can
reuse the tuple. Store the representation, cap and nested arrays as JSON with
the lineage record. On loading, restore tuples with `tuple(map(tuple, rows))`
and require `validate(rep, g, limit)` before evaluation. This checks nonempty
bounded length, integer types, arity, operators, addresses and acyclic order.
The mapping alone never creates matter, budgets or descendant identifiers.
The experiment debits programmed length externally. For coupling, construction
and maintenance would require separate offers to C2, with no second local charge.

## Proposal laws

All operators and distributions are experimental assumptions. None inspect
a response, environment or reproductive outcome.

* Uniform variation samples a family with probability 1/5. Point-only samples
  opcode or wiring with probability 1/2 each. Both first pick a row uniformly.
  An opcode is replaced uniformly among alternatives. Wiring chooses a
  non-opcode field uniformly and then an alternative legal value uniformly.
  This includes destinations on tape and ignored fields in copy rows.
* Insertion picks one of n+1 gaps and samples a valid row with independent
  uniform fields. Deletion picks a uniform row. Swap picks a uniform pair of
  distinct positions. At a length boundary a forbidden move records a
  `-blocked` attempt. Swapping equal rows can also leave a program unchanged.
* Crossover concatenates the leading rounded-up half of the first program
  and the trailing rounded-up half of the donor. Reserve one donor row, then
  reduce the donor suffix as needed to fit the cap. A cap of one permits
  only the donor. Identical odd-length parents can yield an extra row.
* Addresses are positional. After structural edits a DAG address at row i
  becomes its residue modulo 3+i. This avoids cycles but can change the
  interpretation of several rows and favors some early addresses. Tape
  addresses remain unchanged. These encodings have different proposal priors.
  Independent search draws length uniformly from 1 to cap and then draws
  each legal field uniformly. This gives unequal probabilities to functions.

## Complexity measurements

These are descriptive diagnostics. They do not enter the parent lottery.

| Field | Definition and caveat |
| --- | --- |
| size, bits | Rows and payload bits for flattened fields of common width max(3, bit length of largest field). Both framing and Python object overhead are excluded. |
| entropy, diversity | Empirical [Shannon entropy](https://doi.org/10.1002/j.1538-7305.1948.tb01338.x) in bits per integer field, pooling field roles, and distinct instruction count. Both depend on encoding. |
| compressed | [LZ78](https://doi.org/10.1109/TIT.1978.1055934) style phrase cost in bits. Each new phrase pays ceil(log₂ dictionary size) for a prefix, a presence bit and one fixed-width literal. The dictionary begins with the empty phrase. A terminal existing prefix omits the literal. Short payloads often expand. |
| edges, active | Count distinct sources read per row, including external inputs, summed over all rows. Active rows lie on backward paths from the output, tracing the last preceding writer for each tape read. Boolean cancellation can make active rows ineffective. |
| modules, modularity | Count weak components among instructions, including isolates. For this partition every internal edge lies within a component. [Newman–Girvan Q](https://arxiv.org/abs/cond-mat/0308217) on the undirected graph reduces to 1 − Σ (component edge share)². Assign zero for no internal edges. Inactive disconnected code can raise Q. |
| sensitive | Number of input bits whose inversion affects at least one entry of M. |
| essential, rank | Force each row result to all zeros and then all ones. Count rows changing M under at least one intervention. Compute GF(2) rank of the resulting XOR differences from M. Rank measures independent response perturbations up to eight, with as many as two directions per row. |
| robustness | Exact probability of retaining M under the point proposal, enumerating all opcode and wiring alternatives with the conditional weights above. |

## Constructive checks

`controls(out)` writes `mapping.csv`. These are designed comparisons.
Starting from bit 0 (170), using (bit 0 AND bit 1) XOR bit 2 (120)
increases active size from one to two and input sensitivity from one to
three. The inverse loses both. Copying gives stasis. Padding the founder
with two ignored rows triples storage at unchanged output. One AND row
alone gives 136 at unchanged size. The alternate founder gives 204.

Crossover can recruit an ignored AND row from a program projecting bit 0.
The donor originally feeds bit 1 into XOR with bit 2 (60). Reuse of that
suffix after the AND produces 120, absent from both contributing programs.
This demonstrates an architectural possibility. Only the stochastic runs
measure the frequency of discoveries.

A separate implementation check in `controls` uses seed 100, both encodings,
caps 1, 2, 3, 4 and 12 and 500 trials per combination. For the random program,
its crossover, uniform variation and point variation it checks valid code and
all eight scalar responses against the mask. Every tenth trial also checks
metric bounds. These 20,000 evaluations are software checks outside the
population statistics.
