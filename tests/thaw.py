"""Audit S17 conservation, controls, diagnostics and the archived evidence."""
import csv
import io
import math
from pathlib import Path
import subprocess
import sys
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT/"tools"/"reproduce"/"thaw"
sys.path.insert(0,str(TOOLS))
import deglaciate as s


def audit(exes):
    for name,digest in [
        ("protocol-climate","106916912cf711ffe6a15df4d5d1149cba7a116c282801dcb42aa3346f81184c"),
        ("protocol-data","617dfcfaffc2caad1ea17a1766f6d690386d98021efcaa7b7a518a76396f65bb"),
        ("protocol-exchange","b3cb7c695d9af45dce95128a4a27c0a6fa40e79e68905aa2f5c2d4827d6a7220"),
        ("protocol-polar","9c3ee81fd163d34ae2f6dae27f5b450dcf5c5b0ceb31aa47f5933106d34a40aa"),
        ("protocol-web","ab4fdb42cfdfb668f9ccfb8f98cef860c0892a31d64877c30c25235c3d4e2f18"),
        ("protocol","194fed8174cc6ac19ccd70409f9442bd8f44af41b61849c9661e854b6cd7975b")]:
        s.checked(TOOLS/(name+".json"),digest)
    files = s.build(exes)
    reference = {name:(ROOT/"docs"/"thaw"/name).read_text(encoding="utf-8") for name in files}
    s.check(s.enrich({k+".csv":reference[k+".csv"] for k in s.SECTIONS})==reference,"stale archive")
    for picture in ("seasons","climate"):
        ET.fromstring(reference[picture+".svg"])
    d = s.archive(files)
    old = s.archive(reference)
    for section,cols in (("trials","alive active links biomass export_c awakenings"),
                         ("glacial","legacy_c water_c ice_m cover salinity"),
                         ("maps","cell year water_c transmitted gross ice_gross export_rate"),
                         ("physics","water_c ice_m cover organic_c gross export_rate light alb"),
                         ("snow","year sun ppm cover ice_m thaw censored"),
                         ("seasons","delta step row sun_w air_c water_c cloud"),
                         ("transition","bin cell water_c cover ppm ppb"),
                         ("meals","habitat prey predator first_year gross_c_year"),
                         ("polar","year peak_open local_open polar_open ice_m"),
                         ("latitude","row basal mid top"),("paths","year alive active links biomass")):
        s.check(len(d[section])==len(old[section]),"archive row count")
        for a,b in zip(d[section],old[section]):
            s.check(all(a.get(k)==b.get(k) for k in ("variant","n","forced","seed")) and
                    all(math.isclose(a[k],b[k],rel_tol=1e-6,abs_tol=1e-8) for k in cols.split()),
                    "archive drift "+section)
    def rows(name):
        return list(csv.DictReader(io.StringIO(files[name+".csv"])))
    contrasts = rows("contrasts")
    s.check(len(contrasts)==19 and all(float(r["valid_controls"])==4 for r in contrasts),"control viability")
    for name in ("full","no_feedback"):
        a = [r for r in contrasts if r["variant"]==name]
        s.check(len(a)==2 and max(abs(float(r["loss"])-float(a[0]["loss"])) for r in a)<=.05,
                "global loss sensitivity")
    s.check(all(r["status"]=="absent" for r in rows("recovery") if r["variant"]=="full"),
            "lost network recovered")
    s.check(all(r["status"]=="sustained" and 12<float(r["first_year"])<14
                for r in rows("recovery") if r["variant"]=="no_feedback" and r["metric"]=="export_rate"),
            "food recovery")
    polar = rows("seymour")[0]
    s.check(polar["forced"]=="8" and polar["control"]=="48" and rows("fossils")[0]["last_appearances"]=="13",
            "Seymour miss")
    for label,centers,cells,high in (("prism",83,61,14),("margo",307,124,32)):
        scores = rows(label+"-scores")
        s.check(int(scores[0]["centers"])==centers and int(scores[0]["cells"])==cells and
                int(scores[4]["centers"])==high,"coverage")
        mae = {r["model"]:float(r["mae"]) for r in scores[:4]}
        if label=="prism":
            s.check(mae["liquid"]<2<mae["zero"] and mae["uniform"]<mae["liquid"],
                    "Pliocene control")
        else:
            s.check(2<mae["zero"]<mae["liquid"]<mae["legacy"] and scores[0]["icy_centers"]=="99",
                    "MARGO miss")
    climate = rows("core-scores")
    s.check(len(climate)==10 and climate[0]["records"]=="35" and climate[0]["pairs"]=="308" and
            float(climate[0]["mae"])<float(climate[4]["mae"])<2,"deglacial score")
    s.check(all(r["peak_open"]==0 for r in d["polar"] if r["variant"]=="full"),
            "seasonal cold restart")
    s.check(all(r["peak_open"]==1 for r in d["polar"] if r["variant"]=="no_feedback" and r["year"]==100),
            "fixed-albedo restart")
    for (v,n),group in s.subset(d["snow"],"variant n").items():
        t = group[-1]
        if v=="full":
            s.check(t["censored"] and abs(t["year"]-318000)<1e-5 and t["cover"]==1,"CO2 ceiling")
        elif v=="no_source":
            s.check(t["ppm"]==280 and t["cover"]==1 and not t["thaw"],"zero source")
        elif v=="fixed_no_source":
            s.check(t["thaw"],"fixed-albedo sensitivity")
    for r in d["trials"]:
        if r["year"]==1e6 and r["forced"] and r["variant"]=="full":
            s.check(r["primary_rate"]>0 and r["apex_rate"]>0
                    and math.isclose(r["primary_rate"],r["chemical_rate"],rel_tol=1e-13)
                    and math.isclose(r["bypass_rate"],r["apex_rate"],rel_tol=1e-13)
                    and r["top"]==2 and r["mid"]==0 and r["persistent_extra"]==3,"diet trace")
    for exe in exes:
        for option,raw in (("--controls",""),("--scan","-1"),("--scan",s.old.prior.forcing()+"x"),
                           ("--scan","nan"),("--bad","")):
            p = subprocess.run([exe,option],input=raw,capture_output=True,text=True)
            s.check(p.returncode and not p.stdout,"invalid input accepted")


if __name__=="__main__":
    audit([Path(path) for path in sys.argv[1:]])
    print("Both SDK builds preserve S17 controls, diagnostics and observed discrepancies.")
