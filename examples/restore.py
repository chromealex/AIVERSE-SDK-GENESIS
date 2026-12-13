"""Rebuild gallery GLBs from pinned CC0 inputs and recorded Earth recipes."""
import argparse
import hashlib
import json
from pathlib import Path

from bake import bake, require
from fetch import CATALOG, source


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("selection",choices=["all","plants","animals","people",*CATALOG])
    parser.add_argument("output",type=Path)
    parser.add_argument("--cache",type=Path)
    args=parser.parse_args()
    reports=json.loads((Path(__file__).resolve().parents[1]/"docs/collection/results.json").read_text())
    for key,item in CATALOG.items():
        if args.selection not in ("all",key,item["group"]):
            continue
        report=reports[key]
        recipe=report["recipe"]
        require(recipe["specimen"]==key,"Unexpected specimen")
        data=source(key,args.cache)
        require(hashlib.sha256(data).hexdigest()==recipe["sourceSha256"],"Source mismatch")
        glb,_=bake(data,recipe)
        digest=hashlib.sha256(glb).hexdigest()
        args.output.mkdir(parents=True,exist_ok=True)
        with (args.output/(key+".glb")).open("xb") as f:
            f.write(glb)
        # Numerical libraries may round float attributes differently across hosts.
        print(key,digest,"identical" if digest==report["glbSha256"] else "different bytes")


if __name__=="__main__":
    main()
