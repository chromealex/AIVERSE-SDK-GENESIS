"""Cross-mode multi-star checks, custom input and published controls."""
import csv
import hashlib
import io
import math
from pathlib import Path
import subprocess
import sys

ROOT=Path(__file__).resolve().parents[1]
TOOLS=ROOT/"tools"/"reproduce"/"multiple"
OUT=ROOT/"docs"/"multiple"
sys.path.insert(0,str(TOOLS))
import report as m


def inputs(exe):
    solar="1 100 .01 10\n1 1 5772 0 0 0 0 0 0\n1 0 0 0 .0172021 0\n"
    binary=(TOOLS/"binary.txt").read_text()
    triple=binary.replace("2 960","3 960").replace("\n-1.025","\n.4 .4 3500 0 8 0 0 0 .005\n-1.025")
    for data,stars in ((solar,1),(triple,3)):
        raw=subprocess.check_output([exe,"--custom"],input=data,text=True,stderr=subprocess.PIPE)
        rows=list(csv.DictReader(io.StringIO(raw)))
        m.require(len(rows)==(11 if stars==1 else 41)*(stars+1),"incomplete custom samples")
        m.require(float(rows[-1]["day"])==(1 if stars==1 else 10),"missing final sample")
    for invalid in ("",solar+"123",solar.replace("5772","7500"),solar.replace("5772","nan"),
                    solar.replace("1 100","4 100"),solar.replace(".01 10",".01 0"),
                    solar.replace("1 0 0 0 .017","0 0 0 0 .017"),
                    solar.replace("1 1 5772","-1 1 5772"),binary.replace("3.375","-2.025"),
                    binary.replace("0.013519241","500.")):
        proc=subprocess.run([exe,"--custom"],input=invalid,text=True,capture_output=True)
        m.require(proc.returncode and not proc.stdout,"bad custom input or partial result")


if __name__=="__main__":
    raw=(TOOLS/"protocol.json").read_text()
    m.require(hashlib.sha256(raw.encode()).hexdigest()==
              "4e850e46da3d00880cc31d9f3a56d0d02eafe214a4e92947bcc96e3f28d928e2","changed protocol")
    a,b=map(Path,sys.argv[1:])
    for exe in (a,b):
        inputs(exe)
    files=m.reproduce(a,b)
    read=lambda name:(OUT/name).read_text(encoding="utf-8")
    rows=m.parse(files["scan.csv"])
    saved=m.parse(read("scan.csv"))
    m.series(read("series.csv"))
    m.series(read("custom.csv"),True)
    m.require(read("README.md")==m.render(saved),"stale report")
    for key,r in rows.items():
        for field,v in r.items():
            m.require(math.isclose(saved[key][field],v,rel_tol=1e-5,abs_tol=1e-6),
                      f"multistar archive drift {key} {field}")
    m.require(all(ok for _,_,ok in m.checks(rows)),"registered tolerances")
    solar,s,p,triple=[rows[name,192] for name in m.P["cases"]]
    m.require(s["max_r"]<s["critical_au"] and p["min_r"]>p["critical_au"],"binary boundary")
    m.require(solar["episodes"]==0 and 1360<solar["mean_flux"]<1362 and
              p["episodes"]>0 and p["mean_gross"]<p["gross_at_mean"] and
              triple["star3"]>0,"star contributions")
    m.require((p["high2"]-p["low2"])<(p["high1"]-p["low1"])<
              (p["instant_max"]-p["instant_min"]),"thermal inertia")
    print("Both SDK modes agree across all cases, spectra, eclipse histories and thermal states.")
