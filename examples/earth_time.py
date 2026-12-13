"""Try a fixed geological clock against independent observations on Earth."""
import argparse
import json
from pathlib import Path
import subprocess


TICKS=512
AGE_MA=4540
MODERN_PPM=209500
REPORT=Path(__file__).resolve().parents[1]/"docs"/"earth-time.json"


def run(bridge,capacity=None):
    request={"interval":1}
    if capacity is not None:
        request["photoCapacity"]=capacity
    output=subprocess.check_output([bridge,json.dumps(request),"--intelligence"])
    result=json.loads(output)
    if (result["experiment"]!="intelligence" or not result["elementBalance"] or
            result["energyResidualJ"]!=0 or
            [r["tick"] for r in result["history"]]!=list(range(TICKS+1))):
        raise ValueError("Invalid Earth history")
    return result


def bracket(age):
    tick,remainder=divmod((AGE_MA-age)*TICKS,AGE_MA)
    return [tick,tick+1] if remainder else [tick]


def age_ma(tick):
    return round(AGE_MA*(TICKS-tick)/TICKS,2) if tick>=0 else None


def assess(result):
    rows=result["history"]
    oxygen=rows[-1]["oxygenPpm"]
    archaean=[rows[t]["oxygenPpm"] for t in bracket(2700)]
    # At integer ppm resolution zero is inconclusive, not a measured pass.
    contradicted=min(archaean)*1000000>=MODERN_PPM
    living=[sum(line["count"] for line in rows[t]["lines"]) for t in bracket(3480)]
    events=result["events"]
    mobile=age_ma(events["mobile"])
    return {
        "photoCapacity":result["settings"]["photoCapacity"],
        "trialEvents":[{"event":key,"tick":t,"trialAgeMa":age_ma(t)} for key,t in events.items()],
        "today":{"oxygenPpm":oxygen,"absoluteErrorPpm":abs(oxygen-MODERN_PPM)},
        "microbialProxy":{"observedByMa":3480,"bracketingTicks":bracket(3480),
                          "population":living,"presentBoth":min(living)>0},
        "archeanOxygen":{"ageMa":2700,"bracketingTicks":bracket(2700),
                         "oxygenPpm":archaean,"upperLimitPAL":1e-6,
                         "upperLimitPpm":MODERN_PPM/1000000,
                         "verdict":"contradicted" if contradicted else "unresolved"},
        "mobileConsumerProxy":{"fossilRangeMa":[558,555.3],
                               "trialLeadOverOlderEdgeMa":None if mobile is None else round(mobile-558,2),
                               "interpretation":"Different observables, fossil evidence is a minimum age"},
    }


def audit(bridge):
    raw=run(bridge)
    grid=[]
    for capacity in range(700,1101,10):
        current=run(bridge,capacity)
        if current["settings"]!=dict(raw["settings"],photoCapacity=capacity):
            raise ValueError("The sweep changed a second setting")
        o2=current["history"][-1]["oxygenPpm"]
        grid.append({"photoCapacity":capacity,"oxygenPpm":o2,"absoluteErrorPpm":abs(o2-MODERN_PPM)})
    winner=min(grid,key=lambda item:(item["absoluteErrorPpm"],item["photoCapacity"]))
    fitted=run(bridge,winner["photoCapacity"])
    if fitted["history"][-1]["oxygenPpm"]!=winner["oxygenPpm"]:
        raise ValueError("Unstable fitted run")
    return {
        "scope":"Falsification trial only. Ticks have no calibrated geological duration.",
        "clock":{"ageMa":AGE_MA,"ticks":TICKS,"trialMaPerTick":AGE_MA/TICKS},
        "fit":{"targetDryOxygenPpm":MODERN_PPM,"objective":"minimum absolute final error, then lower capacity",
               "grid":grid},
        "raw":assess(raw),"fitted":assess(fitted)
    }


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge",type=Path,help="Path to specimens0")
    parser.add_argument("--check",action="store_true",help="Compare to the committed report without writing")
    args=parser.parse_args()
    report=audit(args.bridge.resolve())
    data=json.dumps(report,indent=2,allow_nan=False)+"\n"
    if args.check:
        if data!=REPORT.read_text(encoding="utf-8"):
            raise SystemExit("Earth chronology report differs")
        print("Earth chronology reproduced across 41 candidates")
    else:
        REPORT.write_text(data,encoding="utf-8")
    print(json.dumps({k:report[k] for k in ("raw","fitted")},ensure_ascii=False))
