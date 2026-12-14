from check import *
from collections import Counter


def summarize(files):
    need(len(files)>=2 and len({f.read_bytes() for f in files})==1,"independent replay")
    result=json.loads(files[0].read_text())
    rows=result.pop("cases")
    need(len(rows)==6 and len({x["result"]["plan"] for x in rows})==6,"six plans")
    unknown=Counter()
    for x in rows:
        result_row=x["result"]
        need(result_row["status"]=="rejected" and result_row["stats"]["stage"]=="contacts" and
             result_row["reason"]=="contact unknown","unexpected stage")
        need(len(x["links"])==len({e["edge"] for e in x["links"]}),"duplicate link")
        unknown[sum(e["kind"]=="unknown" for e in x["links"])]+=1
    result.update(unknownPerPlan=dict(unknown),replay=True,contactProgress=result["changes"].get("unknown_overlap",0)>0)
    return result


if __name__=="__main__":
    print(json.dumps(summarize(list(map(Path,sys.argv[1:]))),indent=2,sort_keys=True))
