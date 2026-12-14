"""Archived E2/R2 only. Never imports the candidate."""
import json
import sys
from collections import Counter
from compare import ROOT,PAIRS,T,baseline,need,plans
sys.path[:0]=[str(ROOT),str(ROOT/"tests"),str(ROOT/"research/ms10q-sections-c17")]
import morphospace as m
from morphospace import relative,q1
import morphospace_sections_s1 as frozen


def read_vectors():
    vectors=[m.read(p) for p in sorted((ROOT/"morphospace/references").glob("*.json"))]
    need(len(vectors)==14,"vectors")
    return vectors


def inputs(k,vectors):
    scope,seed,i=k
    if scope=="reference":
        v=vectors[i]
        return v,m.plan(v,seed),None
    a,b=[vectors[j] for j in PAIRS[i]]
    row=relative.prepare(a,b,seed).at_tick(T//2)
    need(row==relative.prepare(b,a,seed).at_tick(T//2),"reflection")
    return row["vector"],row["plan"],row["slots"]


def assigned(old,grid):
    vectors=read_vectors()
    result={}
    for key,h in grid.items():
        _,p,_=inputs(key,vectors)
        need(q1.digest(p)==h,"plan drift")
        schedule=frozen.schedule(p)
        src=old[(0,)+key]
        need(not src["export"] or len(schedule)==src["slots"],"archived count")
        result[key]=schedule
    return result


if __name__=="__main__":
    old=baseline()
    grid=plans()
    schedules=assigned(old,grid)
    counts=Counter()
    for key,s in schedules.items():
        ref=old[(0,)+key]
        counts[key[0]+"_inputs"]+=1
        counts[key[0]+"_slots"]+=len(s)
        counts[ref["group"]+"_slots"]+=len(s)
        counts[key[0]+"_cross_runtime_plan_difference"]+=ref["plan"]!=grid[key]
    print(json.dumps(counts,sort_keys=True,indent=2))
