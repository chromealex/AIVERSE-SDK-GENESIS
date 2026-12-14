from cases import part
from check import PAIR, omitted, roster, analytic, faults, reject, rounded
from pinned import control, install
from compare import candidate
from morphospace.q1 import require


def exhausted(r):
    # Flat ends meet at y=1. Noncircular sections exclude the exact disk shortcut.
    plan = dict(parts=[part(0),part(1,lo=1.,hi=2.)])
    for p in plan["parts"]:
        p["radii"] = [[.125,.0625]]*2
    prim = r.field.prepare(plan)
    row = r.contacts.prepare(prim)(PAIR)
    proof = row["proof"]
    require(row["kind"]=="unknown" and proof["reason"]=="budget" and
            proof["nodes"]==16384 and proof["depth"]<=48,"budget")
    require(r.contacts.verify(prim,PAIR,row) is True,"budget replay")
    report = []
    reject(lambda:r.union.checked(plan,prim,report=report))
    require(len(report)==1 and report[0]["kind"]=="unknown","lost refusal")
    print("exhausted",proof["nodes"],"nodes, depth",proof["depth"],"refused")


if __name__=="__main__":
    r = install(candidate(control()))
    rounded(r,True)
    faults(r)
    omitted(r)
    roster(r)
    exhausted(r)
    analytic(r,True)
