"""Evaluate the oxygen time series without targeting geological transition dates."""
import argparse
import csv
import io
import json
from pathlib import Path
import subprocess

ROOT=Path(__file__).resolve().parents[1]
REFERENCE=next(p["oxygenPpm"] for p in json.loads((ROOT/"data/solar.json").read_text()) if p["id"]=="earth")
AGE=4540
STEPS=512


def trial(bridge,case,capacity,iron,**overrides):
    args=dict(photoCapacity=capacity,ferrousMmol=iron,interval=1,
              elements={"Fe":1000+iron,"O":1800000+iron},**overrides)
    test=json.loads(subprocess.check_output([bridge,json.dumps(args),"--geochemistry"]))
    history=test["history"]
    assert test["schema"]==10 and test["elementBalance"] and len(history)==STEPS+1
    assert test["energyResidualJ"]==test["sinkResidualMilliJ"]==0
    oxygen=[row["oxygenPpm"] for row in history]
    firstFix=next((h["tick"] for h in history if h["fixedMmol"]>0),-1)
    first=test["events"]["firstOxygen"]
    if case=="legacy-control":
        legacy=json.loads(subprocess.check_output([bridge,'{"interval":1}',"--intelligence"]))
        assert test["events"]==legacy["events"]
        assert [{k:v for k,v in row.items() if k!="geology"} for row in history]==legacy["history"]
    assert first==next((i for i,n in enumerate(oxygen) if n),-1)
    consumed=sum(r["geology"]["ironSinkMmol"] for r in history)
    assert consumed*4==iron-history[-1]["geology"]["ferrousMmol"]
    # Two bracketing ticks under the same linear clock as earth_time.py.
    tick=(AGE-2700)*STEPS//AGE
    # A snapshot can miss early transient oxygen. Register both the first
    # positive sample and the first tick of uninterrupted O2 until the end.
    lastZero=max(i for i,v in enumerate(oxygen) if not v)
    continuous=lastZero+1 if lastZero<STEPS else -1
    # Secondary checks, never used in parameter selection. Coarse age windows.
    cambrian=[v for i,v in enumerate(oxygen) if 485<=AGE*(1-i/STEPS)<=540]
    pc=[v for i,v in enumerate(oxygen) if 252<=AGE*(1-i/STEPS)<=360]
    final=oxygen[-1]
    return dict(case=case,capacity=capacity,ferrousMmol=iron,firstFix=firstFix,
                firstO2=first,continuousO2=continuous,earlyMaxPpm=max(oxygen[:tick+2]),
                firstO2TrialMa=round(AGE*(1-first/STEPS),1) if first>=0 else None,
                archeanLoTickPpm=oxygen[tick],archeanHiTickPpm=oxygen[tick+1],
                cambrianMinPpm=min(cambrian),cambrianMaxPpm=max(cambrian),
                permoCarboniferousMaxPpm=max(pc),ironO2Mmol=consumed,finalO2ppm=final,absErrorPpm=abs(final-REFERENCE),
                buriedCarbonMmol=history[-1]["geology"]["buriedCMmol"],
                finalDissolvedPMmol=history[-1]["geology"]["dissolvedPMmol"],
                culture=test["events"]["cumulativeCulture"])


def suite(bridge):
    rows=[trial(bridge,"legacy-control",1000,600000,cycles=0,ironRate=0),
          trial(bridge,"cycles-only",1000,600000,ironRate=0),
          trial(bridge,"sinks-only",1000,600000,cycles=0),
          trial(bridge,"coupled",1000,600000),
          trial(bridge,"previous-fit",900,600000)]
    assert rows[0]["finalO2ppm"]==242909 and rows[0]["firstO2"]==64
    for iron in (200000,400000,600000,800000):
        scan=[trial(bridge,"scan",cap,iron) for cap in range(800,2001,50)]
        best=min(scan,key=lambda r:(r["absErrorPpm"],r["capacity"]))
        best["case"]="min-modern-error"
        rows.extend(scan)
    assert len(rows)==105
    early=[r for r in rows[5:] if r["earlyMaxPpm"]==0]
    print("No early O2 through tick 208:",len(early))
    print("Smallest final error among those:",min(early,key=lambda r:r["absErrorPpm"]))
    peaks=[r for r in rows[5:] if r["permoCarboniferousMaxPpm"]>250000]
    print("Above 25% in 360-252 Ma window:",len(peaks))
    print("Of which decline by present:",sum(r["permoCarboniferousMaxPpm"]>r["finalO2ppm"] for r in peaks))
    print("Of which with no early oxygen:",sum(r["earlyMaxPpm"]==0 for r in peaks))
    print("Positive pulse before zero snapshot:",sum(r["earlyMaxPpm"]>0 and
          r["archeanLoTickPpm"]==r["archeanHiTickPpm"]==0 for r in rows[5:]))
    out=io.StringIO()
    table=csv.DictWriter(out,fieldnames=rows[0].keys(),lineterminator="\n")
    table.writeheader()
    table.writerows(rows)
    for row in rows:
        if row["case"]!="scan":
            print(*(str(x) for x in row.values()))
    return out.getvalue()


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge",type=Path)
    parser.add_argument("--write",action="store_true")
    args=parser.parse_args()
    output=ROOT/"docs/oxygen-trials.csv"
    data=suite(args.bridge.resolve())
    if args.write:
        output.write_text(data,encoding="utf-8")
    if data!=output.read_text(encoding="utf-8"):
        raise ValueError("Oxygen comparison differs from the checked-in report")
