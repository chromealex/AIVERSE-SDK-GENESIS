"""Read-only joins and diagnostic exports. No population, credit or time conversion."""
import csv
from dataclasses import dataclass, replace, asdict
from hashlib import sha256
import json
from math import isfinite
import sys

from baseline import HERE, BASE, git
from kernel import read, save, model
from provenance.observer import segment, contacts

INPUTS = {
    "C1": ("ea30bea622b23c6bafd68173e127a418042c4572","atmospheric-radiation/results/fast_history.csv"),
    "C2": ("dae3dfd54cb6690d9ce321c7352c2cf41aab314a","living-matter/feedback/steps.csv"),
    "C3": ("ab2a0f51d2c6dab2e0c0d09651a5da8c8545edfc","planetary-hydrosphere/legacy/snapshot.json"),
    "C4": ("822d6b54be5b263c4bebe7dbe1fa9db8b8f37d23","ocean-nutrients/scenarios.csv"),
}
C6 = "9f54dadfb001f4eef377ab1c72a55f66da446708"
SCHEMA = {"C1":("K","end_K"),"C2":("J","stored_J"),
          "C3":("kg","liquid_kg"),"C4":("umol/kg","phosphateUmolKg")}


@dataclass(frozen=True)
class Snapshot:
    owner: str
    run: str
    version: str
    region: int | None
    reservoir: str | None
    clock: str | None
    begin: int | None
    end: int | None
    unit: str
    field: str
    amount: float | None
    origin: str

    def validate(self):
        if (self.unit,self.field) != SCHEMA.get(self.owner):
            raise ValueError("unit or quantity")
        if type(self.amount) not in (int,float) or not isfinite(self.amount) or self.amount<0:
            raise ValueError("missing or invalid amount")
        if self.owner=="C1" and self.amount==0:
            raise ValueError("temperature")
        if not all(type(v) is str and v.strip() for v in (self.origin,self.version,self.run)):
            raise ValueError("missing provenance")


def extract():
    data=[]
    for owner,(sha,path) in INPUTS.items():
        raw=git("show",sha+":research/"+path)
        if owner=="C3":
            r=json.loads(raw)["stocks"]
            address=(None,"surface","s",r["time_s"],r["time_s"])
            label="legacy"
        else:
            r=next(csv.DictReader(raw.splitlines()))
            if owner=="C1":
                label=r["test"]
                address=(None,None,"column-day",None,int(r["day"]))
            elif owner=="C2":
                label=r["case"]
                address=(int(r["region"]),r["group"],"C2-time",None,int(r["time"]))
            else:
                label=r["case"]
                address=(None,None,"modelYear",None,None)
        unit,field=SCHEMA[owner]
        s=Snapshot(owner,label,sha,*address,unit,field,float(r[field]),path+"#"+label)
        s.validate()
        data.append(dict(**asdict(s),sha256=sha256(raw.encode()).hexdigest()))
    return data


def join(views):
    if sorted(x.owner for x in views) not in (["C1","C3","C4"],["C1","C2","C3","C4"]):
        raise ValueError("incomplete or duplicate owners")
    for x in views:
        x.validate()
        if x.version not in ("fixture-v1", INPUTS[x.owner][0]):
            raise ValueError("unapproved version")
        if (type(x.region) is not int or x.region not in range(64) or
            not x.reservoir or x.clock!="s" or type(x.begin) is not int or
            type(x.end) is not int or not 0<=x.begin<x.end):
            raise ValueError("unresolved address or clock")
    if len({x.version=="fixture-v1" for x in views}) != 1:
        raise ValueError("mixed sources")
    if len({(x.run,x.region,x.reservoir,x.clock,x.begin,x.end) for x in views})!=1:
        raise ValueError("incompatible region, reservoir, run or interval")
    return tuple(sorted(views,key=lambda x:x.owner))


def observe_once(ledger, event, views):
    if type(event) is not str or not event.strip():
        raise ValueError("missing transaction")
    batch=join(views)
    signature=sha256(json.dumps([asdict(x) for x in batch],sort_keys=True).encode()).hexdigest()
    if event in ledger and ledger[event]!=signature:
        raise ValueError("conflicting transaction")
    return {**ledger,event:signature}


def contexts():
    candidates=dict(open_water="open_ocean|coast",sediment="bottom",
                    mineral_surface="land|bottom|geological",geological_cavity="geological",
                    phase_interface="atmosphere|coast|ice",geothermal="geological|deep_ocean",
                    isolated_pool="land",ice="ice",brine="ice|subice|deep_ocean")
    rows=[]
    for r in read(BASE/"environments.csv"):
        site=r["site"]
        reason=[]
        if not r["geometry"]:
            reason.append("no_geometry")
        if r["status"] in ("absent","phase_missing"):
            reason.append(r["status"])
        if not r["water_index"] and not r["ice_mg"]:
            reason.append("H2O_phase_unknown")
        if r["context"]=="alternative":
            reason.append("NH3_not_H2O")
        if not r["k"]:
            reason.append("no_region")
        if not r["P_mmol"]:
            reason.append("no_P_grant")
        if not r["work_uJ"]:
            reason.append("work_unknown")
        if r["work_uJ"]=="0":
            reason.append("zero_work")
        reason += ["no_common_clock","no_reservoir_id","no_material_grant"]
        rows.append(dict(**r,possible_domain=candidates[site],space="region_only" if r["k"] else "unknown",
                         common_interval="unknown",reservoir="unknown",material="unallocated",
                         energy="unknown" if not r["work_uJ"] else "zero",
                         applicability="unsupported" if r["status"] in ("absent","phase_missing")
                         else "geometry_only" if r["status"]=="present" else "unresolved",
                         reasons="|".join(reason)))
    return rows


def replay(mode):
    s=model.start("open",42)
    dynamics=model.Dynamics(s)
    previous=None
    log=[]
    hashes=[]
    saved=json.loads((BASE/"example.json").read_text())["history"]
    for k in range(513):
        if k:
            dynamics.advance(s)
        if k==248 and mode=="restart":
            assert s.cells==saved[31]["state"]
            s.cells=saved[31]["state"]
            s=model.State.load(s.dump())
            dynamics=model.Dynamics(s)
        raw=s.dump()
        if k%8==0:
            assert s.cells==saved[k//8]["state"]
            if mode!="alone":
                frame=segment(k//8,tuple(tuple(row[1:]) for row in s.cells))
                events=contacts(previous,frame) if previous else ()
                if mode in ("export","restart"):
                    for arc in frame.arcs:
                        refs=[e for e in events if e.right==arc.key]
                        links=[f"open42/{k//8-1}/{e.left}" for e in refs if e.left is not None]
                        log.append(dict(source_id=f"open42/{k//8}/{arc.key}",version="C5/1",
                            experiment="open42",region_ids=sorted({i//8 for i in arc.cells}),
                            reservoir="abstract-ring",time=k//8,clock="C5",cells=arc.cells,
                            origin="overlap" if links else "first_observation",
                            history=links,composition=arc.mix,connected=True,
                            similarity=[1-e.d for e in refs if e.d is not None],
                            contacts=[asdict(e) for e in refs],common_cause="fixed_forcing_possible",
                            uncertainty="identity_unresolved",evidence="spatial_only",
                            retained=None,representation=None,program=None,
                            status="diagnostic",reasons=["no_transmission_evidence",
                            "no_encoding","no_C2_slot","no_physical_clock"]))
                previous=frame
        assert raw==s.dump()
        hashes.append(sha256(raw.encode()).hexdigest())
    return hashes,log


def boundary_check():
    a=tuple(Snapshot(k,"synthetic","fixture-v1",46,"surface","s",0,3600,
                     *SCHEMA[k],value,"fixture/"+k) for k,value in zip(("C1","C3","C4"),(280.,8.,0.)))
    assert join(a)==a
    c2=Snapshot("C2","synthetic","fixture-v1",46,"surface","s",0,3600,*SCHEMA["C2"],0.,"fixture/C2")
    first=observe_once({},"id",a+(c2,))
    assert observe_once(json.loads(json.dumps(first)),"id",(c2,)+a)==first
    rejected=[]
    for delta in (dict(begin=1),dict(end=3601),dict(unit="J"),dict(clock="modelYear"),
                  dict(origin=""),dict(amount=None),dict(amount=-1),dict(region=47),
                  dict(reservoir="deep"),dict(run="other"),dict(version=""),dict(version="v2"),dict(amount=288.)):
        try:
            observe_once(first,"id",(replace(a[0],**delta),*a[1:],c2))
        except ValueError as exc:
            rejected.append(str(exc))
        else:
            raise AssertionError(delta)
    for inputs in (a[:2],a+(a[-1],)):
        try:
            join(inputs)
        except ValueError:
            continue
        raise AssertionError("invalid batch")
    return len(rejected)+2


def main(write, owners):
    if owners:
        save("upstream.csv",extract(),write)
    views=[]
    for r in read(HERE/"upstream.csv"):
        assert r.pop("version")==INPUTS[r["owner"]][0] and len(r.pop("sha256"))==64
        for key in ("region","begin","end"):
            r[key]=int(r[key]) if r[key] else None
        r["amount"]=float(r["amount"])
        view=Snapshot(version=INPUTS[r["owner"]][0],**r)
        view.validate()
        views.append(view)
    assert [s.owner for s in views]==list(INPUTS)
    try:
        join(tuple(x for x in views if x.owner!="C2"))
    except ValueError:
        pass
    else:
        raise AssertionError("unrelated inputs were joined")
    save("contexts.csv",contexts(),write)
    result=[]
    ref,_=replay("alone")
    for mode in ("alone","observer","export","restart"):
        hashes,log=replay(mode)
        assert hashes==ref
        result.append(dict(mode=mode,states=len(hashes),digest=sha256("".join(hashes).encode()).hexdigest(),
                           observations=len(log)))
        if mode=="export":
            original=log
            path=HERE/"diagnostics.json"
            body=json.dumps(log,ensure_ascii=False,separators=(",",":"),allow_nan=False)+"\n"
            if write:
                path.write_text(body)
            assert path.read_text()==body
        if mode=="restart":
            assert log==original and len(log)==len({r["source_id"] for r in log})==63
    save("observer_replay.csv",result,write)
    print("denied conflicts and invalid batches",boundary_check())


if __name__=="__main__":
    main("--write" in sys.argv,"--owners" in sys.argv)
