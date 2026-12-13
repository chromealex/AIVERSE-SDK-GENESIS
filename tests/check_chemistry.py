"""Audit chemical data coverage through both packaged API bridges."""
import argparse
import csv
import io
import json
from pathlib import Path
import subprocess


def call(bridge,method,**fields):
    return json.loads(subprocess.check_output([bridge,json.dumps(fields),"--"+method]))


def report(bridge):
    rows=call(bridge,"elements")["elements"]
    assert len(rows)==118 and len({r["symbol"] for r in rows})==118
    data=io.StringIO()
    table=csv.writer(data,lineterminator="\n")
    table.writerow(["Z","symbol","name","earthModel","minteq","llnl","ionization","ionizationMilliEv",
                    "oxidationStates","electronegativity","meltingK","boilingK","standardState"])
    equations=set()
    covered=0
    for z,item in enumerate(rows,1):
        symbol=item["symbol"]
        sample=call(bridge,"chemistry",symbol=symbol,atoms=19,energyMilliEv=100000,recombine=1)
        assert z==item["Z"]==sample["Z"]
        gas=sample["isolatedAtoms"]
        assert gas["neutral"]+gas["ions"]==19 and gas["ions"]==gas["electrons"]
        if gas["quality"]!="known":
            assert gas["ions"]==gas["absorbedMilliEv"]==0
        lines=sample["aqueous"]
        assert len(lines)==sample["aqueousCount"]
        covered+=bool(lines)
        counts=[sum(l["source"]==source for l in lines) for source in ("minteq.v4.dat","llnl.dat")]
        assert sum(counts)==len(lines)
        equations.update((l["source"],l["equation"]) for l in lines)
        table.writerow([z,symbol,item["name"],int(item["modeled"]),*counts,
                        gas["quality"],gas["thresholdMilliEv"],item["oxidationStates"],
                        item["electronegativity"],item["meltingK"],item["boilingK"],item["standardState"]])
    print(bridge.name,len(equations),"equilibria for",covered,"elements,",118-covered,"without aqueous rows")
    assert sum(r["modeled"] for r in rows)==11
    return data.getvalue()


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native",type=Path)
    parser.add_argument("--write",action="store_true")
    args=parser.parse_args()
    outputs=[report(args.native/f"specimens{mode}") for mode in (0,1)]
    assert outputs[0]==outputs[1]
    path=Path(__file__).resolve().parents[1]/"docs/element-coverage.csv"
    if args.write:
        path.write_text(outputs[0],encoding="utf-8")
    assert path.read_text(encoding="utf-8")==outputs[0]
