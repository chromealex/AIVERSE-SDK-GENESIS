"""Recount all archived decisions, reject missing, reordered or substituted links."""
from collections import Counter
import copy
import json
from pathlib import Path
from score import compare


def verify():
    folder=Path(__file__).parent
    old,new,summary=[json.loads((folder/(s+".json")).read_text()) for s in ("control","candidate","summary")]
    for item in (old,new):
        cases=item["cases"]
        counts=Counter(r["kind"] for case in cases for r in case["links"])
        if len(cases)!=6 or sum(counts.values())!=109 or counts!=item["counts"]:
            raise ValueError("coverage")
        if any(c["result"]["reason"]!="contact unknown" or c["result"]["status"]!="rejected"
               or c["result"]["stats"]["stage"]!="contacts" for c in cases):
            raise ValueError("refusal drift")
    if compare(old,new)!=summary:
        raise ValueError("summary")
    for field in ("plan","edge","links"):
        bad=copy.deepcopy(new)
        case=bad["cases"][0]
        if field=="plan":
            case["result"]["plan"]=""
        elif field=="edge":
            case["links"][0]["edge"]=""
        else:
            case["links"].pop()
        try:
            compare(old,bad)
        except ValueError:
            continue
        raise ValueError("mutation accepted")
    print(json.dumps(summary,sort_keys=True))


if __name__=="__main__":
    verify()
