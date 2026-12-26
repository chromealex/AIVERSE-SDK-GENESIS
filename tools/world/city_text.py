#!/usr/bin/env python3
"""A plan of city_told as text for city_homes.h.  city_text.py PLAN.json ROW HEIGHT KG G WARM RAIN SHORE.ground [YEAR]"""
import json, os, sys

plan, row, height, kg, g, warm, rain, shore = sys.argv[1:9]
plans = json.load(open(plan))["plans"]
p = min(plans, key=lambda q: abs(q["year"] - float(sys.argv[9]))) if len(sys.argv) > 9 else plans[-1]
print(row, height, kg, g, warm, rain, os.path.abspath(shore))
for name in ("blocks", "streets", "squares"):
    print(len(p[name]))
    for q in p[name]: print(*(f"{float(v):g}" for v in q))
print(len(p["walls"]))
for w in p["walls"]:
    print(len(w))
    for q in w: print(q[0], q[1])
print(len(p["gates"]))
for q in p["gates"]: print(q[0], q[1])
joins = p.get("joins", [])
print(len(joins))
for q in joins: print(*(f"{float(v):g}" for v in q[:7]), int(q[7]), int(q[8]))
