"""Audit S16 conservation, controls, diagnostics and the archived evidence."""
import csv
import io
import math
from pathlib import Path
import subprocess
import sys
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT/"tools"/"reproduce"/"winter"
sys.path.insert(0,str(TOOLS))
import experiment as s


def audit(exes):
    for name,digest in [
        ("protocol-diagnostics","a5a6665d6eaa5a8bdd2c6b2abf7656f4c63561b410c1c5cfa037419de3334785"),
        ("protocol-exchange","0cbc7b60f09c0206472bd3f39e68a7e33f4ec72896ad96092baeb6fe54ca0de9"),
        ("protocol-physics","5ad153d35cf3ba525cb6ba8c1e7a7cd7dc736fe48799c17233036a6279d6bae6"),
        ("protocol-prism","777c7e7d21c403778b8ddd8b7e53dec921b32ac755a3d17127864363bb7867ed"),
        ("protocol-web","7cbbb555645c5026c2edcd08b192deeded52067ffe741222a50344457852e947"),
        ("protocol","5f76789143d810fe66027881879e63d932c2e87a3a0da2fdff3b402a7473aa33")]:
        s.checked(TOOLS/(name+".json"),digest)
    files = s.build(exes)
    reference = {name:(ROOT/"docs"/"winter"/name).read_text(encoding="utf-8") for name in files}
    s.check(s.enrich({k+".csv":reference[k+".csv"] for k in s.SECTIONS})==reference,"stale archive")
    for picture in ("dust","climate"):
        ET.fromstring(reference[picture+".svg"])
    d = s.archive(files)
    old = s.archive(reference)
    for section,cols in (("trials","alive active links biomass export_c awakenings"),
                         ("glacial","legacy_c water_c ice_m cover salinity"),
                         ("maps","cell year water_c transmitted gross ice_gross export_rate"),
                         ("physics","water_c ice_m cover organic_c gross export_rate light alb"),
                         ("restart","year feedback phase water_c cover ice_m albedo"),
                         ("latitude","row basal mid top"),("paths","year alive active links biomass")):
        s.check(len(d[section])==len(old[section]),"archive row count")
        for a,b in zip(d[section],old[section]):
            s.check(all(a.get(k)==b.get(k) for k in ("variant","n","forced","seed")) and
                    all(math.isclose(a[k],b[k],rel_tol=1e-6,abs_tol=1e-8) for k in cols.split()),
                    "archive drift "+section)
    def rows(name):
        return list(csv.DictReader(io.StringIO(files[name+".csv"])))
    contrasts = rows("contrasts")
    s.check(len(contrasts)==22 and all(float(r["valid_controls"])==4 for r in contrasts),"control viability")
    for name in ("full","no_feedback"):
        a = [r for r in contrasts if r["variant"]==name]
        s.check(len(a)==3 and max(abs(float(r["loss"])-float(a[0]["loss"])) for r in a)<=.05,
                "global loss sensitivity")
    s.check(all(r["status"]=="absent" for r in rows("recovery") if r["variant"]=="full"),
            "lost network recovered")
    s.check(all(r["status"]=="sustained" and 18<float(r["first_year"])<20
                for r in rows("recovery") if r["variant"]=="no_feedback" and r["metric"]=="export_rate"),
            "food recovery")
    polar = rows("seymour")[0]
    s.check(polar["forced"]=="0" and polar["control"]=="80" and rows("fossils")[0]["last_appearances"]=="13",
            "Seymour miss")
    for label,centers,cells,high in (("prism",83,61,14),("margo",307,124,32)):
        scores = rows(label+"-scores")
        s.check(int(scores[0]["centers"])==centers and int(scores[0]["cells"])==cells and
                int(scores[5]["centers"])==high,"coverage")
        mae = {r["model"]:float(r["mae"]) for r in scores[:5]}
        if label=="prism":
            s.check(mae["liquid"]<2<mae["zero"] and abs(mae["liquid"]-mae["uniform"])<1e-8,
                    "Pliocene tied control")
        else:
            s.check(2<mae["zero"]<mae["legacy"]<mae["liquid"] and scores[0]["icy_centers"]=="307",
                    "MARGO miss")
    cold = [r for r in d["restart"] if r["phase"]==2 and r["year"]==10000]
    s.check(all(r["cover"]==r["feedback"] for r in cold),"ice hysteresis")
    h = s.subset(d["physics"],"variant n forced")
    s.check(h["full",1,1][1]["light"]>100*h["uniform",1,1][1]["light"],"regional dust")
    s.check(math.isclose(h["full",1,1][1]["light"],h["opposite",1,1][1]["light"]),"antipodal light")
    for exe in exes:
        for option,raw in (("--controls",""),("--scan","-1"),("--scan",s.old.prior.forcing()+"x"),
                           ("--scan","nan"),("--bad","")):
            p = subprocess.run([exe,option],input=raw,capture_output=True,text=True)
            s.check(p.returncode and not p.stdout,"invalid input accepted")


if __name__=="__main__":
    audit([Path(path) for path in sys.argv[1:]])
    print("Both SDK builds preserve S16 controls, diagnostics and observed discrepancies.")
