"""Audit held-out scores, paired recovery and archived S14 histories."""
import csv
import io
import math
from pathlib import Path
import subprocess
import sys
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT/"tools"/"reproduce"/"refugia"
sys.path.insert(0,str(TOOLS))
import study as s


def exercise_recovery():
    def rows(values):
        return [{"year":t,"links":n} for t,n in zip((0,10,20,30,35),values)]
    a = rows([10]*5)
    for values,expected in (([10,7,9,10,10],"sustained"),([10,7,9,10,6],"absent"),
                            ([10,3,9,7,7],"relapsed"),([10,3,7,9,9],"censored"),
                            ([10]*5,"no_dip")):
        s.check(s.recovery(a,rows(values),"links")[0]==expected,"recovery status")
    s.check(s.recovery(rows([10,7,0,9,9]),a,"links")[0]=="missing","empty control")


def audit(exes):
    for name,digest in [
        ("fossil-protocol","ffd6d834ca50701e15ef0977fe0143c328b33d8433e2c5610ba891f31ce8db21"),
        ("protocol-movement","ca7571c9f595d8b24761a23de2d0084213874ea8ea1be899aa2743dbfa829632"),
        ("protocol-temperature","cbc80c6730a18c8713cbce3f3decf169a20249cf1498e1b3ea79d65582e29558"),
        ("protocol-ocean","61d7fe08fa6a1f3a917c6d421e178cbfcc73d925dda7a5cd9dc0b36104f13bb2"),
        ("protocol-web","9583b9f6c46c04d5880253a10625002cd864972fc1eca00b3320b17a597f0c59"),
        ("protocol","c47baf8858033f359f11616686e0ff6a1a58ff2210e53f4cdd24d1ae89a6a59c")]:
        s.checked(TOOLS/(name+".json"),digest)
    exercise_recovery()
    files = s.build(exes)
    reference = {name:(ROOT/"docs"/"refugia"/name).read_text(encoding="utf-8") for name in files}
    s.check(s.enrich({k+".csv":reference[k+".csv"] for k in s.SECTIONS})==reference,"stale archive")
    ET.fromstring(reference["refuges.svg"])
    d = s.archive(files)
    old = s.archive(reference)
    for section,cols in (("trials","alive occupied links biomass moved_c export_c established restored"),
                         ("ocean","deep_o2 surface_o2 surface_ph deep_ph organic_c total_carbon redox"),
                         ("latitude","row basal mid top"),("trajectory","alive links biomass year"),
                         ("winter","water_c deep_c par export_rate")):
        s.check(len(d[section])==len(old[section]),"archive row count")
        for a,b in zip(d[section],old[section]):
            s.check(all(a.get(k)==b.get(k) for k in ("event","variant","n","forced","seed")) and
                    all(math.isclose(a[k],b[k],rel_tol=1e-6,abs_tol=1e-8) for k in cols.split()),
                    "archive drift "+section)
    for e in s.EVENTS:
        loss = s.loss(s.pair(d["trials"],e))
        for v,n in s.designs(e):
            a,b = s.pair(d["trials"],e,v,n)
            s.check(s.valid(a),"nonviable control")
            if n==2:
                s.check(abs(loss-s.loss((a,b)))<=.05,"loss resolution")
    samples = list(csv.DictReader(io.StringIO(files["fossils.csv"])))
    s.check([(r["last_appearances"],r["denominator"]) for r in samples[:4]]==
            [("13","25"),("12","24"),("9","20"),("9","20")],"range reduction")
    polar = list(csv.DictReader(io.StringIO(files["spatial.csv"])))[0]
    s.check(polar["forced"]==polar["control"]=="80" and float(polar["loss"])==0,"held-out miss")
    for exe in exes:
        for option,raw in (("--controls",""),("--scan","-1"),("--scan",s.prior.forcing()+"x"),
                           ("--scan","nan"),("--bad","")):
            p = subprocess.run([exe,option],input=raw,capture_output=True,text=True)
            s.check(p.returncode and not p.stdout,"invalid input accepted")


if __name__=="__main__":
    audit([Path(path) for path in sys.argv[1:]])
    print("Both SDK modes agree on the original experiment and two additional diagnostics.")
