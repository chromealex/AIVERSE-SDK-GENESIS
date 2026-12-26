#!/usr/bin/env python3
# Where the centres of Verna's city lie, out of the model of a great city (src/Metro.h) for the scene: examples/world/AbodeMetro.h.
#   ROUND=1 N=48 C=130 metro_told BODY RIDE 1500000 330 6 verna.json;  metro_nodes.py verna.json examples/world/AbodeMetro.h
# The piece of a city there is 6.24 km wide and goes on for ever, as the pattern of AbodeTall.h does (kField nodes).
# GIVEN(verna-nodes): the pattern has a node every 1040 m, and each square round one is of the kind nearest to it: works, green, or a centre of one of three sizes, each five times the next. The greatest centre lies on a node, the others move to theirs.
import json, math, statistics, sys

FIELD, NODE, STEP, HOME = 6, 1040, 5, (5, 0)  # HOME: the node of the greatest centre, east and north
told = json.load(open(sys.argv[1])); n, c = told["n"], told["c"]; width = n * c; assert abs(width - FIELD * NODE) < 1, "another width than the pattern"
first = max(told["centres"], key=lambda q: q[2]); most = first[2]
def near(x, y): return ((x - first[0]) / NODE + HOME[0]) % FIELD, ((y - first[1]) / NODE + HOME[1]) % FIELD
comes = [[0] * FIELD for _ in range(FIELD)]
for x, y, many, *_ in told["centres"]:
    a, b = near(x, y); comes[round(b) % FIELD][round(a) % FIELD] += many
squares = {(i, j): [] for i in range(FIELD) for j in range(FIELD)}  # the cells round every node, and how far each is from it
for j in range(n):
    for i in range(n):
        a, b = near((i + .5 - n / 2) * c, (j + .5 - n / 2) * c); squares[(round(a) % FIELD, round(b) % FIELD)].append((math.hypot(a - round(a), b - round(b)) * NODE, j * n + i))
middle = {k: statistics.median(told[k]) for k in ("floor", "built")}
mean = lambda k, cells: sum(told[k][at] for _, at in cells) / len(cells)
def kind(i, j):
    cells = squares[(i, j)]; go = comes[j][i]
    if mean("blinds", cells) > .4: return 3
    if mean("built", cells) < .6 * middle["built"]: return 4
    return 2 if go >= most / STEP ** .5 else 1 if go >= most / STEP ** 1.5 else 0
kinds = [[kind(i, j) for i in range(FIELD)] for j in range(FIELD)]
of = [[q for (i, j), cells in squares.items() if kinds[j][i] == k for q in cells] for k in range(5)]
def ring(cells, far):
    w = [(math.exp(-((d - far) / 80) ** 2), at) for d, at in cells]; s = sum(q for q, _ in w); return sum(q * told["floor"][at] for q, at in w) / s / middle["floor"] if s > 1e-9 else 1
row = lambda v: "{" + ",".join(v) + "}"
rows = ",\n    ".join(row(map(str, k)) for k in kinds); price = ",".join(row(f"{ring(q, 100 * i):.3f}" for i in range(8)) for q in of)
blinds = row(f"{mean('blinds', q) if q else 0:.3f}" for q in of); full = row(f"{min(1, mean('built', q) / middle['built']) if q else 1:.3f}" for q in of)
open(sys.argv[2], "w").write(f"""#pragma once
// Written by tools/world/metro_nodes.py out of src/Metro.h: where many go in Verna's city. Not to be edited by hand.
namespace genesis::world::abode::grown {{
/// The node of every square of 1040 m, from the south to the north and from the west to the east: 0 what every quarter has, 1 a centre, 2 the great one, where {most} come a day, 3 works, 4 what lies in their smoke.
inline constexpr int kMetro=6, kRanks=5, kRank[kMetro][kMetro]{{
    {rows}}};
/// What a m2 of floor is worth there against the middle one, 0, 100 .. 700 m from the node. What share of the houses has no windows, and what share of the ground is built on, against the middle.
inline constexpr double kDear[kRanks][8]{{{price}}};
inline constexpr double kBlinds[kRanks]{blinds}, kFull[kRanks]{full};
/// Of all plots so many are one great room.
inline constexpr double kGreat={told["halls"]};
}} // namespace genesis::world::abode::grown
"""); print("kinds of nodes, 0 to 4:", [sum(r.count(k) for r in kinds) for k in range(5)])
