"""Cross-country checks of the terrestrial productivity part of an Earth model."""
import argparse
import csv
from hashlib import sha256
import io
import json
import math
from pathlib import Path
import sqlite3
import subprocess
from statistics import mean

ROOT=Path(__file__).resolve().parents[1]
TABLE=ROOT/"data/earth-sites.csv"
REPORT=ROOT/"docs/earth-sites.json"
PREDICTIONS=ROOT/"docs/earth-predictions.csv"
SOURCE="https://doi.org/10.6084/m9.figshare.29085488.v1"
HASH="a9504958afa23e0a6ae9911403c38ea1d607124f32f64741f6d288fa3e1ce5fe"


def csv_text(rows):
    buf=io.StringIO()
    writer=csv.writer(buf,lineterminator="\n")
    writer.writerows(rows)
    return buf.getvalue()


def extract(path):
    if sha256(path.read_bytes()).hexdigest()!=HASH:
        raise ValueError("Expected the original NetPrimaryProduction.db from Figshare v1")
    with sqlite3.connect(path.resolve().as_uri()+"?mode=ro",uri=True) as db:
        records=db.execute("""
            SELECT site_ID, biome_code, bio1, bio12, COUNT(NPP_tot1), AVG(NPP_tot1)
            FROM site_information JOIN NPP_estimates USING(site_ID) JOIN BioClim USING(site_ID)
            WHERE type_study='FA' AND NPP_tot1 IS NOT NULL AND biome_code IS NOT NULL
              AND bio1 IS NOT NULL AND bio12 IS NOT NULL
            GROUP BY site_ID,biome_code,bio1,bio12 ORDER BY site_ID
        """).fetchall()
        data=[["site","biome","meanC","annualMm","replicates","nppGm2Yr","activeMonths","warmC","waterPermille"]]
        for site,code,t,rain,n,y in records:
            months=db.execute("SELECT tavg,prec,pet FROM WorldClim WHERE site_ID=? ORDER BY month",(site,)).fetchall()
            assert len(months)==12 and all(None not in row for row in months)
            warm=[row for row in months if row[0]>0]
            wet=sum(min(1,p/max(1,pet)) for _,p,pet in warm)
            data.append([site,code,round(t,6),rain,n,round(y,6),len(warm),
                         round(mean(m[0] for m in warm)) if warm else 0,
                         round(1000*wet/len(warm)) if warm else 0])
    return csv_text(data)


def miami(t,rain):
    """Fixed climatic productivity benchmark in g dry matter / m² / year."""
    if not math.isfinite(t) or not -100<=t<=80 or not 0<=rain<=100000:
        raise ValueError("Invalid terrestrial climate")
    return min(3000/(1+math.exp(1.315-0.119*t)), -3000*math.expm1(-0.000664*rain))


def proxy(bridge,row):
    # Modern atmosphere, no excess heat. Extra oxygen atoms cover free O2.
    args=dict(generations=192,interval=1,interiorPermille=0,temperatureC=int(row["warmC"]),
              waterPermille=int(row["waterPermille"]),pressurePa=101400,
              oxygenPpm=209500,elements={"O":2219000})
    run=json.loads(subprocess.check_output([bridge,json.dumps(args),"--intelligence"]))
    assert run["elementBalance"] and run["energyResidualJ"]==0
    return mean(h["fixedMmol"] for h in run["history"][-24:])*int(row["activeMonths"])/12


def observations(bridge):
    rows=[]
    with TABLE.open() as file:
        for r in csv.DictReader(file):
            rows.append((r["site"],r["biome"],miami(float(r["meanC"]),float(r["annualMm"])),
                         float(r["nppGm2Yr"]),proxy(bridge,r)))
    return rows


def fit(rows):
    # Least squares with one common multiplier and zero intercept.
    return (mean(y for _,_,x,y,n in rows),
            sum(x*y for _,_,x,y,n in rows)/sum(x*x for _,_,x,y,n in rows),
            sum(n*y for _,_,x,y,n in rows)/sum(n*n for _,_,x,y,n in rows))


def holdouts(rows):
    predictions=[]
    for country in sorted({s[:2] for s,*_ in rows}):
        other=[r for r in rows if r[0][:2]!=country]
        baseline,scale,factor=fit(other)
        for site,biome,x,y,n in rows:
            if site[:2]==country:
                predictions.append((site,biome,y,baseline,x,scale*x,factor*n))
    return sorted(predictions)


def evaluate(rows):
    def metrics(subset):
        errors={}
        for i,key in enumerate(("trainMean","miami","scaledMiami","genesis"),3):
            residual=[r[i]-r[2] for r in subset]
            errors[key]=dict(mae=round(mean(map(abs,residual)),1),
                             rmse=round(math.sqrt(mean(v*v for v in residual)),1),
                             bias=round(mean(residual),1))
        return dict(sites=len(subset),countries=len({r[0][:2] for r in subset}),
                    observedMean=round(mean(r[2] for r in subset),1),errors=errors)
    pred=holdouts(rows)
    report=dict(source=SOURCE,sourceSha256=HASH,units="g dry mass m^-2 yr^-1",
                records=sum(int(r["replicates"]) for r in csv.DictReader(TABLE.read_text().splitlines())),all=metrics(pred),
                biomes={b:metrics([r for r in pred if r[1]==b]) for b in sorted({r[1] for r in pred})})
    table=csv_text([["site","biome","observed","trainMean","miami","scaledMiami","genesis"]]+
                   [[s,b,*[round(v,4) for v in vals]] for s,b,*vals in pred])
    return json.dumps(report,indent=2,allow_nan=False)+"\n",table


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge",type=Path)
    parser.add_argument("--db",type=Path,help="Original Figshare SQLite file for source verification")
    parser.add_argument("--write",action="store_true",help="Regenerate checked-in tables")
    args=parser.parse_args()
    def check(path,content):
        if args.write:
            path.write_text(content,encoding="utf-8")
        if path.read_text(encoding="utf-8")!=content:
            raise ValueError("Reference mismatch in "+path.name)
    if args.db:
        check(TABLE,extract(args.db))
    samples=observations(args.bridge.resolve())
    assert len(samples)==len({r[0] for r in samples})==278
    assert miami(10,0)==0 and miami(10,100)<miami(10,1000)
    # Mutating all observations in a held-out country must leave its predictions unchanged.
    country=samples[0][0][:2]
    altered=[(s,b,x,0 if s.startswith(country) else y,n) for s,b,x,y,n in samples]
    def withheld(rows):
        return [r[3:] for r in holdouts(rows) if r[0].startswith(country)]
    assert withheld(samples)==withheld(altered)
    report,table=evaluate(samples)
    check(REPORT,report)
    check(PREDICTIONS,table)
    parsed=json.loads(report)
    for name,q in [("all",parsed["all"]),*parsed["biomes"].items()]:
        print(name,q["sites"],q["countries"],q["observedMean"],[v["mae"] for v in q["errors"].values()])


if __name__=="__main__":
    main()
