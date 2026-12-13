"""Consume finished C3 transfers once. Diagnostic shadow columns only."""
import csv
from dataclasses import replace
import json
from itertools import groupby
from math import fsum
from pathlib import Path
import sys
import experiment as ex
from column import c3, require
from coupling import records, station_sample, native, adapter


def replay(loaded):
    fixture=json.loads(Path("owners/last_interval.json").read_text())["snapshots"]
    with open("owners/transactions.csv") as f:
        edges=list(csv.DictReader(f))
    require(len(edges)==816 and len(fixture)==10,"C3 coverage")
    boxes={}
    for x in fixture:
        j,k=map(int,x["id"].split("/"))
        b=c3.ocean(500000*4*1028,4,35-int(j==101))
        boxes[x["id"]]=dict(kg=b["water"]+b["salt"],P=b["P"]*(1+(j==101)),Si=b["Si"]*(1+k))
    # A finite, slightly larger than daily river supply. No unused portion enters the sea.
    boxes.update(river=dict(kg=2e5,P=.2*loaded,Si=2.*loaded),
                 sky=dict(kg=5e7,P=0.,Si=0.),sediment=dict(kg=0.,P=0.,Si=0.))
    opening=boxes
    hours=[]
    for h,(key,group) in enumerate(groupby(edges,key=lambda r:r["interval"])):
        w=c3.Window("linked",h*3600,(h+1)*3600,1,0.,c3.YEAR,"C3-Julian-365.25d")
        require(w.key==key,"clock",h)
        moves=[]
        for i,r in enumerate(group):
            a,b,tag=r["source"],r["receiver"],r["channel"]
            require(i==int(r["edge"]) and w.start==int(r["start_s"]) and w.end==int(r["end_s"]),key,i)
            kg=float(r["water_kg"])+float(r["salt_kg"])
            packet=dict(kg=kg,P=0.,Si=0.)
            if tag in ("vertical","lateral","D_rebased"):
                st=dict(liquidSolutionKg=boxes[a]["kg"],liquid_kg=boxes[a]["kg"],T=0.)
                q=c3.parcel(boxes[a],st,kg)
                for e in ("P","Si"):
                    packet[e]=q[e]
                    if not loaded:
                        observed=float(r[e+"_mol"])
                        require(abs(observed-q[e])<=1e-10*max(1.,observed),key,a,tag,e)
            moves.append((tag,a,b,packet))
        require(len(moves)==34,key)
        boxes=c3.commit(boxes,moves)
        residual=c3.residual(opening,boxes)
        require(max(residual.values())<=1e-10,key,residual)
        hours.append([loaded,w.end,*[residual[k] for k in ("kg","P","Si")],
                      boxes["river"]["kg"],boxes["river"]["P"],boxes["river"]["Si"]])
    # Separate diagnostic namespaces while retaining C3 interval IDs on input.
    w=replace(w,run="linked-loaded" if loaded else "linked-fresh")
    samples=[]
    for x in fixture:
        b=boxes[x["id"]]
        for k,r in (("kg","liquidSolutionKg"),("P","phosphateMol"),("Si","silicateMol")):
            if k=="kg" or not loaded:
                require(abs(b[k]-x[r])<=1e-10*max(1,x[r]),x["id"],k,"endpoint")
        site=adapter.Site(w.run,x["regionId"],x["reservoirId"],w.end)
        surf=adapter.Surface(site,x["phase"],x["seaPressureDbar"],b["kg"],x["SP"],x["T"],
                            x["amount_mol"]["TA"]*1e6/b["kg"],x["amount_mol"]["DIC"]*1e6/b["kg"])
        samples.append(station_sample(surf,*records(site,x["phase"],b["P"],b["Si"]),
                                      "C3 hourly "+("loaded" if loaded else "fresh"),w,
                                      ["conditionalRiver"] if loaded else []))
    return samples,hours


if __name__=="__main__":
    ex.write="--write" in sys.argv
    a,h=replay(0)
    b,j=replay(1)
    require(len({(r["run"],r["regionId"],r["reservoirId"],r["time_s"]) for r in a+b})==20,
            "duplicate endpoint")
    ex.table("linked","loaded end_s massErrorRel PerrorRel SiErrorRel riverKg remainingPmol remainingSimol",h+j)
    ex.table("linked_surface","index run supplied pHTotal chargeError DICError",native(a+b))
    ex.record("linked_samples.json",json.dumps(a+b,allow_nan=False,indent=2,sort_keys=True)+"\n")
    for x,y in zip(a,b):
        if not x["seaPressureDbar"]:
            print(x["regionId"],*[y[k]-x[k] for k in ("phosphateUmolKg","silicateUmolKg")])
