#!/usr/bin/env python3
# Where the centres of Verna's city lie, out of the model of a great city (src/Metro.h) for the scene: examples/world/AbodeMetro.h.
#   ROUND=1 N=48 C=130 metro_told BODY "hand=18,ride=64,wait=90,air=1,tkm=.1,lift=1,bears=10,lamps=1" 1500000 330 6 verna.json;  metro_nodes.py verna.json examples/world/AbodeMetro.h
# The piece of a city there is 6.24 km wide and goes on for ever, as the pattern of AbodeTall.h does (kField nodes).
# GIVEN(verna-nodes): a centre is moved to the nearest node of the pattern, one every 1040 m; there are three sizes, each taking in a factor of five.
import json, sys

FIELD, NODE, STEP = 6, 1040, 5
told = json.load(open(sys.argv[1])); assert abs(told["n"] * told["c"] - FIELD * NODE) < 1, "another width than the pattern"
comes = [[0] * FIELD for _ in range(FIELD)]
for x, y, n, *_ in told["centres"]:
    comes[round(y / NODE) % FIELD][round(x / NODE) % FIELD] += n
most = max(map(max, comes)); rank = lambda n: 2 if n >= most / STEP else 1 if n >= most / STEP ** 2 else 0
rows = ",\n    ".join("{" + ",".join(str(rank(n)) for n in row) + "}" for row in comes)
open(sys.argv[2], "w").write(f"""#pragma once
// Written by tools/world/metro_nodes.py out of src/Metro.h: where many go in Verna's city. Not to be edited by hand.
namespace genesis::world::abode::grown {{
/// The node of every square of 1040 m, from the south to the north and from the west to the east: 0 what every quarter has, 1 a centre, 2 one of the great ones, where {most} come a day at the most.
inline constexpr int kMetro=6, kRank[kMetro][kMetro]{{
    {rows}}};
/// Of all houses so many have no windows, of all plots so many are one great room.
inline constexpr double kDull={told["blind"]}, kGreat={told["halls"]};
}} // namespace genesis::world::abode::grown
"""); print(sum(r.count(k) for r in [[rank(n) for n in row] for row in comes] for k in (2,)), "great", sum(rank(n) == 1 for row in comes for n in row), "small")
