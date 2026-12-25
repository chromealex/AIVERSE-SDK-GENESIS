"""One seed/mode, original reference set, no asset I/O or presentation."""
import argparse
from collections import Counter
import json
from pathlib import Path
import sys
import morphospace as m
from morphospace.q1 import export_q1
from gates import CAPS, check


def category(reason):
    if reason.startswith("join "):
        return "join: "+reason.partition(": ")[2]
    if reason.startswith("face ") and reason.endswith("has back-facing corner normal"):
        return "back-facing corner normal"
    for prefix in ("thickness","face ","missing section","radius ","length ","intersection ",
                   "invalid or duplicate","smoothness","section correspondence","attachment"):
        if reason.startswith(prefix):
            return prefix.strip()
    return reason.split(":")[0][:100]


def one(item):
    path,args=item
    v=m.read(path)
    if args.native:
        row=check(v,args.seed,args.mode,CAPS[path.stem])
        error=row.get("reason") or row.get("issues",{}).get("joint")
        label="pass" if row["status"]=="pass" else category(error or "other failed gate")
    else:
        try:
            export_q1(dict(vector=m.traits.validate(v),seed=args.seed))
            label="export only"
        except ValueError as exc:
            label=category(str(exc))
    return label


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--native",action="store_true")
    parser.add_argument("--seed",type=int,choices=[42,43],default=42)
    parser.add_argument("--mode",type=int,choices=[0,1],default=0)
    parser.add_argument("--jobs",type=int,choices=range(1,9),default=3)
    args=parser.parse_args()
    files=sorted((Path(m.__file__).parent/"references").glob("*.json"))
    if {p.stem for p in files}!=set(CAPS) or len(files)!=14:
        raise ValueError("roster")
    counts=Counter()
    if args.jobs==1:
        counts.update(one((path,args)) for path in files)
    else:
        from multiprocessing import get_context
        with get_context("spawn").Pool(args.jobs) as pool:
            counts.update(pool.imap(one,((path,args) for path in files)))
    print(json.dumps(dict(scope="native" if args.native else "offline",seed=args.seed,
                          mode=args.mode if args.native else None,first=counts),sort_keys=True))
    return int(counts["pass" if args.native else "export only"]!=14)


if __name__=="__main__":
    sys.exit(main())
