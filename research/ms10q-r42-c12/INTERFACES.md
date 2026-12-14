# C12 → C7, C23, C25 · binding 7c3a6032
morphospace/r4/contacts.py prepare(primitives,distance=None) returns
classify((parent,child)). Same kind, point, indices, values. Only overlap
has non-null witness and permits admission. gap, tangent and unknown
refuse. All results include proof={reason:str,nodes:int,depth:int,sha256:str}.
verify(primitives,owners,record) returns True or raises ValueError.
Accept JSON array equivalents and optional matching owners. Recompute
with C6, including missed or uncertified R4.1 probes. No substitute field.

SHA256 stream of ASCII JSON arrays with LF per event, ensure_ascii=True,
separators comma and colon without whitespace. Floats become float.hex()
strings, tuples become arrays. Events in order
- ["owners",owners]
- ["source",index,owner,lo,hi,radius,_data] for selected owners in
  original primitive order. _data null when absent.
- ["scan" or "extra",indices,point,values,accepted] for each original
  or additional R4.1 probe. Boolean accepted requires strict C6 sign.
- ["root",indices,lo,hi] for each nonempty closed intersection in
  tuple order if unresolved. Other combinations excluded by supports.
- ["cell",indices,depth,lo,hi,lowers,action,detail] in pop order.
  lowers contains all C6 lower bounds. Actions exclude, tangent, inside,
  split, depth, collapse. Detail null except tangent (three reduced
  Fraction strings), inside ([point,values]), split ([axis,midpoint]).
- ["end",kind,reason,nodes,depth,pending] where pending counts queued
  cells. Reasons scan, extra, cell, supports, cover, exact, budget,
  depth, collapse. First unresolved leaf reason unless queue still pending.

C23 limits override proposal. 16384 FIFO pops across roots, depth 48.
Per cell try strict exclusion, strict centre, exact cylinder tangent
identity on root only, then longest axis split per 7c3a6032. Require
all roots resolved before tangent or gap. General equality stays unknown.
No loss concealed. Same six trials only after C23 freeze.
