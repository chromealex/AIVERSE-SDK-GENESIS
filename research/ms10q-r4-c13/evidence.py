from peer import *
from collections import Counter,defaultdict


def contacts_check():
    counts=Counter()
    os.chdir(ROOT)
    sys.path.insert(0,str(ROOT/"research/ms10q-package"))
    with stage(locked(PIN)["pins"]):
        from morphospace.r4 import field,contacts
        trial=module(CODE,C+"trial.py")
        for _,_,p,_,_ in trial.cases():
            primitives=field.prepare(p)
            classify=contacts.prepare(primitives,field.distance)
            owners=defaultdict(list)
            for x in primitives:
                owners[x["owner"]].append(x)
            first=None
            for part in p["parts"]:
                if part["parent"] is None:
                    continue
                a,b=part["parent"],part["id"]
                proof=classify((a,b))
                kind=proof["kind"]
                disjoint=all(any(x["lo"][k]>y["hi"][k] or y["lo"][k]>x["hi"][k] for k in range(3))
                             for x in owners[a] for y in owners[b])
                need(disjoint==(kind=="gap"),"box separation")
                if kind=="overlap":
                    chosen=[primitives[i] for i in proof["indices"]]
                    need([x["owner"] for x in chosen]==[a,b],"owner")
                    need(max(field.distance(x,proof["point"]) for x in chosen)<0,"witness")
                else:
                    need(kind in ("gap","unknown") and proof["point"] is None,"unproven")
                    first=first or kind
                counts[kind]+=1
            need(first=="unknown","first refusal")
        module("868835a5f431c2e9e9b519bed5a5c32dc4ffd8c1",C+"join_control.py")
    return dict(counts)


def read(name):
    return (Path(os.environ["BUILD_ROOT"])/(name+".jsonl")).read_bytes()


def summarize():
    rows=list(map(json.loads,(read("reference")+read("midpoint")).splitlines()))
    need(read("peer")==read("repeat"),"replay")
    peer=list(map(json.loads,read("peer").splitlines()))
    def keyed(items):
        d={(x["scope"],x["index"],x["seed"]):x for x in items}
        need(len(d)==len(items)==6,"sample")
        return d
    trial=hashlib.sha256("".join(json.dumps(x["stats"],sort_keys=True)+"\n" for x in peer).encode()).hexdigest()
    need(trial in blob("804d1c000cb5558a358d952dff3ab2ce5443309e",C+"HANDOFF.md").decode(),"trial mismatch")
    local,other=keyed(rows),keyed(peer)
    need(local.keys()==other.keys(),"different sample")
    matches=Counter()
    for key,x in local.items():
        y=other[key]["stats"]
        need(x["status"]=="rejected" and x["stats"]["stage"]==y["stage"]=="contacts","stage")
        need(x["reason"]==y["reason"]=="contact unknown","outcome")
        if x["plan"]==y["planSha256"]:
            need(all(v==y[k] for k,v in x["stats"].items()),"stats")
            matches[key[0]]+=1
    return dict(locked=PIN,reader=ADAPTER,pairedE2=6,refused=6,exports=0,
                reason="contact unknown",attemptsWithSamePlan=dict(matches),
                trialSHA256=trial,processReplay=True,contacts=contacts_check(),
                evidenceSHA256={f:hashlib.sha256(read(f)).hexdigest() for f in ("reference","midpoint","peer","repeat")})


if __name__=="__main__":
    result=summarize()
    Path(sys.argv[1]).write_text(json.dumps(result,sort_keys=True,indent=2)+"\n")
