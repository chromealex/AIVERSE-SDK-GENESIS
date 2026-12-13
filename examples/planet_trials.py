"""Reproduce the 512-step planetary history controls and a seed ensemble."""
import argparse
import csv
import io
import json
from pathlib import Path
import subprocess

DOCS=Path(__file__).resolve().parents[1]/"docs"


def run(bridge,options):
    payload=dict(options,interval=1)
    result=json.loads(subprocess.check_output([bridge,json.dumps(payload),"--planet-history"]))
    if not result["elementBalance"] or result["energyResidualJ"] or result["sinkResidualMilliJ"]:
        raise ValueError(f"Budget failed for {options}")
    if len(result["history"])!=513:
        raise ValueError("Incomplete trajectory")
    return result


def scenarios():
    yield "reference",{}
    for key in ("mobilityPermille","dynamoPermille","iceFeedbackPermille","escapePermille",
                "bombardmentPermille","eruptionPermille"):
        yield key+"=0",{key:0}
    yield "quiet",dict(bombardmentPermille=0,eruptionPermille=0)
    for key,values in (("orbitMilliAu",[900,1030,1100]),("gravityMilliG",[300,2000]),
                       ("interiorPermille",[0,1000]),("temperatureC",[10,20])):
        for value in values:
            yield f"{key}={value}",{key:value}
    # Synthetic stress test of habitat interruption, not an impact chronology.
    for count in (1,19,21,24):
        pulses=[dict(tick=440+2*i,kind="impact",heatMilliK=200000) for i in range(count)]
        yield f"heat-test-{count}",dict(pulses=pulses)
    for seed in range(32):
        yield "ensemble",dict(seed=seed)


def trial(label,result):
    series=result["history"]
    last=series[-1]
    end=last["planet"]
    events=result["events"]
    return dict(case=label,seed=result["settings"]["seed"],
                coreK=end["coreK"],mantleK=end["mantleK"],surfaceHeatGW=end["surfaceHeatGW"],
                pressurePa=end["pressurePa"],lostPa=end["lostPa"],
                dynamoSteps=sum(r["planet"]["magneticPermille"]>0 for r in series[1:]),
                impacts=end["impactCount"],eruptions=end["eruptionCount"],
                glaciations=end["glaciations"],deglaciations=end["deglaciations"],
                glaciatedSteps=sum(r["planet"]["glaciated"] for r in series[1:]),
                firstLife=events["firstLife"],firstO2=events["firstOxygen"],
                collapses=end["collapses"],extinctions=end["extinctions"],
                population=end["population"],oxygenPpm=last["oxygenPpm"],
                photoLost=last["lines"][0]["extinctAt"],chemicalLost=last["lines"][1]["extinctAt"],
                grossO2=sum(r["fixedMmol"] for r in series),
                oxidized=sum(r["oxidizedMmol"] for r in series),
                ironSink=sum(r["geology"]["ironSinkMmol"] for r in series),
                hydrogenSink=sum(r["geology"]["hydrogenSinkMmol"] for r in series),
                surfaceMilliK=last["temperatureMilliK"],
                clippedSteps=sum(r["planet"]["temperatureClipped"] for r in series))


def table(rows):
    out=io.StringIO()
    writer=csv.DictWriter(out,fieldnames=rows[0].keys(),lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    return out.getvalue()


def compact(r):
    planet=r["planet"]
    return dict(tick=r["tick"],temperatureMilliK=r["temperatureMilliK"],oxygenPpm=r["oxygenPpm"],
                co2Mmol=r["co2Mmol"],**{k:planet[k] for k in (
                    "coreK","mantleK","surfaceHeatGW","magneticPermille","longitudeA","longitudeB",
                    "luminosityPermille","xuvPermille","pressurePa","generatedImpacts",
                    "generatedEruptions","icePermille","population","livingLines")})


def chart(reference,control):
    """Fixed axes make differences between paired controls directly comparable."""
    parts=['<svg xmlns="http://www.w3.org/2000/svg" width="1160" height="858" viewBox="0 0 1160 858" role="img" aria-labelledby="title desc">',
           '<title id="title">Земной опыт GENESIS. Влияние льда на климат и биосферу</title>',
           '<desc id="desc">Сравнение двух прогонов с одинаковыми событиями. При постоянном альбедо популяции появляются раньше и к концу расчёта есть свободный кислород.</desc>',
           '<rect width="1160" height="858" fill="#faf9f5"/>',
           '<g font-family="DejaVu Sans, Arial, sans-serif" fill="#142d33">']
    def label(x,y,text,size=16,align="start",weight=400):
        parts.append(f'<text x="{x}" y="{y}" text-anchor="{align}" font-size="{size}" font-weight="{weight}">{text}</text>')
    def line(x,y,end,height,color,width=1):
        parts.append(f'<path d="M{x} {y} L{end} {height}" fill="none" stroke="{color}" stroke-width="{width}"/>')
    label(45,40,"GENESIS   /   ИСТОРИЯ ПЛАНЕТЫ                                      ЗЕМНОЙ ОПЫТ     •     SEED 42",16,weight=600)
    label(45,88,"Как отражение света льдом меняет результат",33,weight=700)
    colors=["#126a70","#bb4e1f"]
    for x,text,color in zip((50,525),("Альбедо зависит от льда","Постоянное альбедо 0,29"),colors):
        line(x,128,x+43,128,color,4)
        label(x+55,134,text,19)
    panels=[("Температура поверхности, °C","temperatureMilliK",-40,180,(-40,0,80,160)),
            ("Покрытие льдом, %","icePermille",0,100,(0,50,100)),
            ("Численность всех групп","population",0,2500,(0,1250,2500)),
            ("Свободный кислород, ppm","oxygenPpm",0,20000,(0,10000,20000))]
    for n,(title,key,low,high,ticks) in enumerate(panels):
        top=197+n*152
        def y(v):
            return round(top+103*(high-v)/(high-low),1)
        def x(t):
            return 125+1.9*t
        label(45,top-12,title,18,weight=600)
        for t in (0,128,256,384,512):
            line(x(t),top,x(t),top+103,"#dedfda")
            if n==3:
                label(x(t),top+130,t,15,"middle")
        for v in ticks:
            line(x(0),y(v),x(512),y(v),"#cbd4d2")
            label(110,y(v)+5,v,15,"end")
        for rows,color in ((control,colors[1]),(reference,colors[0])):
            points=[]
            for row in rows:
                value=row[key]
                if key=="temperatureMilliK":
                    value=(value-273150)/1000
                if key=="icePermille":
                    value/=10
                if value<low or value>high:
                    raise ValueError(f"{key} outside chart bounds")
                points.append(f'{x(row["tick"]):.1f},{y(value):.1f}')
            parts.append(f'<polyline points="{" ".join(points)}" fill="none" stroke="{color}" stroke-width="2.6" stroke-linejoin="round"/>')
    label(610,815,"Шаг модели",16,"middle",600)
    label(45,842,"Две расчётные траектории. Длительность биологических процессов в годах не откалибрована.",15)
    return "\n".join(parts+["</g>","</svg>",""])


def report(bridge,write):
    trials=[]
    for label,options in scenarios():
        result=run(bridge,options)
        trials.append(trial(label,result))
        if label=="reference":
            reference=[compact(r) for r in result["history"]]
        if label=="iceFeedbackPermille=0":
            control=[compact(r) for r in result["history"]]
    data={"planet-trials.csv":table(trials),"planet-reference.csv":table(reference),
          "planet-history.svg":chart(reference,control)}
    for name,value in data.items():
        path=DOCS/name
        if write:
            path.write_text(value,encoding="utf-8")
        if value!=path.read_text(encoding="utf-8"):
            raise ValueError(f"Planet history differs from {name}")
    ensemble=[r for r in trials if r["case"]=="ensemble"]
    print(f"{len(trials)} histories, {len(ensemble)} seeds in ensemble")
    print(trials[0])
    for key in ("impacts","eruptions","glaciations","extinctions","collapses","firstLife","firstO2","oxygenPpm"):
        values=[r[key] for r in ensemble]
        print(key,min(values),max(values),"positive",sum(v>0 for v in values))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge",type=Path)
    parser.add_argument("--write",action="store_true")
    args=parser.parse_args()
    report(args.bridge.resolve(),args.write)
