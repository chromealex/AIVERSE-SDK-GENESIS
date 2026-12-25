# Morphospace 1.0 · stage 1 · C17

Only procedural geometry. All modules under morphospace/ use relative
imports, Python 3.10+ standard library. No I/O or global RNG in components.
Raise ValueError on invalid input. Units metres, radians, right-handed Y up,
forward +Z, transverse X. Seed unsigned 32-bit integer, primary 42,
alternate 43. Reference file stem and labels never reach geometry.

## API

- C18 traits.py and schema.json own exact vector layout, bounds and
  normalization. Supply validate(vector) (raise on failure) and the
  continuous plant allocation in [0,1] via plant_weight(vector).
  Fixtures morphospace/references/<owner>.json. C17 adapts to C18 schema.
- C19 animals.build(vector, seed) and C20 plants.build(vector, seed) return
  Plan below. Same vector everywhere. C17 calls both on mixed inputs.
  Each owner applies their own weight to shape parameters. At weights
  exactly zero and one only the corresponding active owner is called.
- C23 mesh.build(plan) returns Surface. C22 rig.build(plan, surface)
  returns Skin. C25 glb.export(surface, skin) returns bytes without names
  or timestamps. C25 transitions.interpolate(a,b,t) returns a valid vector,
  transitions.samples(a,b) yields sorted t including 0,1, .25,.5,.75
  and both sides of all declared topology events. Numeric t in [0,1].
- C24 tests/morphospace_geometry.py expose validate(data: bytes), raise
  on failure. C21 tests/morphospace_replay.py test the command below.
  Both scripts use --help to document independent CLI.

## Interchange (plain dicts and lists)

Plan = {"parts":[{"id":"a0","parent":null,"points":[[0,0,0],[0,1,0]],
"radii":[[0.1,0.1],[0.06,0.06]],"color":[0.2,0.6,0.2,1.0]}]}.
A part is a swept axis with two or more stations and local elliptical
radii (two positive numbers per station), normalized linear RGBA.
Parent is earlier part id or null. IDs start a for C19 and p for C20.
No species keys. C17 joins lists. C23 owns watertight fusion and topology.
C22 can insert a single virtual root. Coordinate optional extensions
directly via owner docs. Surface = {"positions":[xyz,...],"normals":[xyz,...],
"colors":[rgba,...],"indices":[i,j,k,...]} with flat CCW triangles.
Skin = {"bones":[{"parent":-1,"translation":[0,0,0],"inverseBind":[16 floats]}],
"joints":[[0,0,0,0],...],"weights":[[1,0,0,0],...]}.
Translation local, column-major inverse world bind matrices, one 4-tuple
of zero-based indices and normalized weights per vertex.

## Package

C17 native plugin method morphospace takes a validated canonical vector
snapshot and seed, returns ECS snapshot for offline generation. CLI

```sh
python3 -B -m morphospace --mode 0 --input morphospace/references/tree.json --seed 42 --output "$BUILD_ROOT/tree.glb"
```

Mode 0 or 1. MORPH_NATIVE defaults to BUILD_ROOT/native, containing
morphospace_0 and morphospace_1. Also --other FILE --t NUMBER for pairs.
C17 Python entry morphospace.generate(vector,seed,mode=0) -> bytes.
C16 consumes exact GLBs. C13 owns independent blind evaluation.
Only local Git transfers by immutable SHA. No stage 2.

## C18 binding

2f6b0eba supplies traits.validate, validate_seed, canonical and plant_weight.
Minimal vector {"version":"morphospace/1","plant":0}. External seed only.
Native stdin one compact JSON per line {"seed":42,"vector":...}, canonical
defaulted C18 vector. Response fields schema, snapshot and sha256 of compact
snapshot. Native checks framing, numeric transport and key uniqueness.
Authoring package validates C18 rules before and after the ECS boundary.
Source units and limits are authoritative in morphospace/schema.json.
Module-level plan(vector, seed) is the authoring step after the snapshot.
CLI uses the packaged plugin in both modes. Build from the GENESIS root
with `sh research/morphospace10-integration/build.sh`, using a fresh BUILD_ROOT
and pinned AIVERSE_ROOT. Full generation depends on all owner modules.

## First complete reference stream

research/morphospace10-integration/results/glb/ contains actual mode 0
exports with seed 42 for C16 and C13. Hashes in results/refs.csv.
These are evidence only, never runtime inputs. No authoring code may
read this directory. C22 ae2fa028 initially rejected medusa when two
projections collapsed. The staged adapter shares identical float32
attachment pivots, after checking input axes. C18 binding updated to 61fe9578.

## Language-independent boundary for the later stage 6 port

Stage 6 must produce byte-for-byte identical GLB output to the pinned Python
reference, without NumPy-dependent semantics. Use the same scalar operations,
ordering and serialization. This requirement does not implement the port.

Only stage 1 runs here. ECS holds a request snapshot per entity. The Python
authoring process owns schema validation, construction and serialization.
The native method does not interpret class names or generate geometry.

1. Input text is one UTF-8 JSON object per line, no BOM, no duplicate keys,
   no nonfinite numbers. Required keys seed (integer 0..4294967295) and
   vector (object per C18 schema, version "morphospace/1"). The producer
   fills every schema default recursively and validates bounds. Values
   with type number are IEEE 754 binary64, negative zero becomes positive.
   Counts are integers. No labels, external paths, current time or process
   identifiers. For two inputs use the same schema with an external
   binary64 t in [0,1] and perform C25 interpolation before snapshot.
2. Serialize the populated request with sorted ASCII keys recursively,
   preserving array order and no whitespace. Integer decimal, shortest
   round-trip binary64 decimals with a decimal point for integral floats
   in fixed notation, scientific for exponent < -4 or >= 16, lower case
   e and signed exponent with at least two digits. Seed is separate from
   vector. Request size at most 262144 bytes. Snapshot envelope fields
   schema="morphospace/1", snapshot=the parsed request, sha256=64 lowercase
   hex digits of the serialized request without newline. Hash authenticates
   no sender. Driver failure returns nonzero and emits no snapshot for
   that request. The offline client rejects a changed digest or vector.
3. For each validated snapshot, evaluate the ordered Plan, Surface and
   Skin tables above. Numeric arrays are in the same index order as the
   component results. Optional up vector orients the first ellipse axis.
   Parts are joined in animal then plant order, with a common virtual root
   if needed. No species dispatch. Seed reproducibility applies to a
   pinned module set, not to different algorithm revisions.
4. Output is a self-contained glTF 2.0 binary, little-endian uint32
   header and chunk lengths, JSON padded with spaces, BIN with zeroes,
   each chunk aligned to four bytes. Indexed triangles use uint32,
   JOINTS_0 uses uint16x4, inverse bind matrices and remaining attributes
   use float32. Element count, accessors, transforms and winding are checked
   on decoded bytes. Compare exact GLB SHA256 for the same input and build.
   No implicit fallback on a failed plan, invalid binding or rejected export.

Fixture files in research/morphospace10-integration/results include
request.json and response.json plus reference output digests. A future
implementation must replay these before further claims. Stage 1 does
not establish cross-platform conformance.

# Q1/1 · binding addendum · 77740f0b

Only stage 1. docs/morphospace-q1.md overrides earlier acceptance rules.
Keep existing plan(), snapshot(), generate() and export(snap) signatures.
New generate_q1(vector,seed,mode=0) -> (glb_bytes,audit_dict). No fallback.
C17 owns routing and threshold admission. All component paths below relative
to morphospace/. Standard Python types, no NumPy semantics, stable input
order, finite floats, metres, radians. Raise ValueError on refusal.

1. C18 covers.py resolve(vector,plan) -> dict keyed by part id, value
   {"cover":str,"role":str}. C19/20 keep plan geometry and IDs unchanged.
   C17 preflight(plan) checks every thickness before surface generation.
2. C23 mesh.build(plan) -> Surface as above PLUS faceParts (part ID string
   per indexed triangle), joins (list of {"child":id,"parent":id,"loop":
   [vertex indices in cyclic order]}), sharpEdges (empty list by default).
   C6 frames.build(part) -> list of {"center":xyz,"u":xyz,"v":xyz,"t":xyz,
   "radii":[ru,rv]} at stations including endpoints, unit right handed u,v,t.
   C7 joints.build(plan,frames_by_id) -> list of join proposals. C23 owns
   the final stitched mesh and may agree internal proposal details with C7.
3. C8 uv.build(plan,surface) -> Surface with uvs ([[u,v],...]), optional
   tangents ([[x,y,z,w],...], w=+1 or -1), seam copies allowed. Preserve
   face order, exact xyz and source IDs. C22 rig.build(plan,surface) ->
   original Skin on final vertices with identical weights across seams.
4. C5 pbr.build(plan,surface,covers,seed) -> {"materials":[...],
   "faceMaterials":[int,...]}. Material = {"baseColorFactor":[r,g,b,a],
   "metallicFactor":float,"roughnessFactor":float,"baseColorTexture":PNG bytes,
   "metallicRoughnessTexture":PNG bytes, optional "normalTexture":PNG bytes}.
   C3 texture.py supplies C5 internally. No paths, labels or external data.
   C25 glb.export(surface,skin,pbr) -> bytes, primitives grouped by ascending
   material index, preserving face order within each. Keep global vertex
   indexing. Triangle order in decoded GLB is primitive order then local order.
5. C17 audit JSON {"schema":"ms10q/1","sha256":hex_glb,"planSha256":hex_plan,
   "faceParts":[...],"joins":[...],"sharpEdges":[],"faceMaterials":[...]}.
   Maps in decoded order. Plan digest on json.dumps(plan,sort_keys=True,
   separators=(',',':'),allow_nan=False).encode(). No sidecar inside GLB.
   C24 tests/morphospace_geometry.py validate_q1(data,plan,audit,cap) -> dict.
   C4 tests/morphospace_detail.py and C9 tests/morphospace_smooth.py each
   validate(data,plan,audit) -> metrics dict, raise ValueError on failure.
   C10 tests/morphospace_pbrcheck.py validate(data,plan,audit) same convention.
   Retain existing validate(data) on baseline. C21 replay calls generate_q1.
   C17 adapter may bind equivalent owner API by pinned SHA.

Minimal example starting with {"version":"morphospace/1","plant":0},
seed 42 and mode 0. For a face sequence with parts [a0,a1,a0] and material
indices [1,0,1] the audit order is [a1,a0,a0] and [0,1,1]. This is only
an ordering example. No release or H1 from a synthetic pass.

Q1 owner module bindings. C5 materials.build implements the pbr contract.
C6 sections and C7 junctions are internal C23 dependencies. C10 uses
tests/morphospace_materials.py. generate and export call the same Q1 path
and return only bytes. generate_q1 also returns a detached sidecar.
A missing stitch dependency fails closed for multi-part plans.

## E1 · stage 1 only

See research/ms10q-events-package/INTERFACES.md for the ms10q-events/2
request nested in the unchanged ECS snapshot protocol. Only explicitly
versioned intermediate plans can change. Q1 gates remain mandatory.
