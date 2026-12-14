"""Paired independent process. Only anonymous counts leave memory."""
from collections import Counter
import hashlib
import json
import sys
import trial
from morphospace import q1, r4
import adapter
from compare import baseline,plans,need,ROOT
from gates import geometry,materials,detail,smooth,textures
import morphospace_boundary as boundary


def invoke(job,candidate):
    v,seed,body,slots,cap=job
    original=q1.digest([v,body,slots])
    stats={}
    try:
        try:
            if candidate:
                data,a=r4.export_active(v,seed,body,slots=slots,stats=stats)
            else:
                data,a=q1.export_active(v,seed,body,slots=slots)
        except ValueError as exc:
            return dict(export=False,stage=stats.get("stage","R2"),
                        reason=hashlib.sha256(str(exc).encode()).hexdigest())
        sha=hashlib.sha256(data).hexdigest()
        need(sha==a["sha256"] and a["planSha256"]==q1.digest(body),"binding")
        mapping=q1.digest(a)
        expected=materials.expectations(body,seed,textures.build)
        gates={}
        for name,fn in (("geometry",lambda:geometry.validate(data)),
                        ("materials",lambda:materials.validate(data,body,a,expected=expected)),
                        ("smooth",lambda:smooth.validate(data,body,a)),
                        ("legacy",lambda:detail.validate(data,body,a)),
                        ("boundary",lambda:boundary.validate(data,body,a,expected_map_sha256=mapping)),
                        ("joint",lambda:geometry.validate_q1(data,body,a,cap,expected=expected))):
            try:
                fn()
            except ValueError as exc:
                gates[name]=str(exc)
            else:
                gates[name]="pass"
        sections=adapter.inspect(data,body,a)
        gates["s11"]="pass" if sections["accepted"] else sections["error"]
        need(mapping==q1.digest(a),"mapping changed")
        return dict(export=True,sha=sha,mapping=mapping,gates=gates,
                    scheduled=sections["scheduled"],observed=len(sections["planes"]),
                    measured=sum("measured" in v for v in sections["planes"]),
                    accepted=sum(v["accepted"] for v in sections["planes"]))
    finally:
        need(q1.digest([v,body,slots])==original,"input mutation")


def run():
    old=baseline()
    grid=plans()
    jobs=list(trial.cases())
    need(len(jobs)==6,"frozen jobs")
    by_digest={h:k for k,h in grid.items()}
    need(len(by_digest)==210,"ambiguous plan")
    seen=set()
    counts=Counter()
    records=[]
    for i,job in enumerate(jobs):
        h=q1.digest(job[2])
        k=by_digest[h]
        need(k not in seen and k[1]==job[1],"duplicate or wrong input")
        seen.add(k)
        base=old[(0,)+k]
        a,b=invoke(job,False),invoke(job,True)
        records.append([h,a,b])
        counts["matched_inputs"]+=1
        counts["historical_plan_drift"]+=base["plan"]!=h
        counts["R2_export"]+=a["export"]
        counts["R4_export"]+=b["export"]
        counts["R2_archive_glb_match"]+=a["export"] and a["sha"]==base.get("sha256")
        counts["lost_export"]+=a["export"] and not b["export"]
        counts["new_export"]+=not a["export"] and b["export"]
        counts["changed_refusal"]+=not a["export"] and not b["export"] and a["reason"]!=b["reason"]
        if not b["export"]:
            counts["refusal_"+b["stage"]]+=1
        group=base["group"]
        count=len(adapter.frozen.schedule(job[2]))
        counts[group+"_required"]+=count
        for label,r in (("R2",a),("R4",b)):
            if not r["export"]:
                counts[label+"_"+group+"_no_export"]+=count
                continue
            need(count==r["scheduled"],"planes")
            counts[label+"_"+group+"_measured"]+=r["measured"]
            counts[label+"_"+group+"_unobserved"]+=count-r["observed"]
            for gate,v in r["gates"].items():
                counts[label+"_"+gate+"_pass"]+=v=="pass"
            counts[label+"_all"]+=set(r["gates"].values())=={"pass"} and r["accepted"]==count
        if a["export"] and b["export"]:
            for name,value in a["gates"].items():
                counts["new_error_"+name]+=value=="pass" and b["gates"][name]!="pass"
        print("checked",i+1,file=sys.stderr,flush=True)
    print(json.dumps(dict(binding=q1.digest(records),counts=counts),sort_keys=True,indent=2))


if __name__=="__main__":
    run()
