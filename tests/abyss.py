"""Audit S19 protocols, both numerical modes and archived results."""
import csv
import io
import math
from pathlib import Path
import subprocess
import sys
import xml.etree.ElementTree as ET

ROOT=Path(__file__).resolve().parents[1]
TOOLS=ROOT/"tools"/"reproduce"/"abyss"
sys.path.insert(0,str(TOOLS))
import study as s


def audit(exes):
    for name,digest in [
        ("protocol-additions","4af5dfb799671b703e8a81ebeb58d5701351db85ee5aa1af47533afc8125c3c0"),
        ("protocol-diagnostics","d4cb441edb5f05ce37c3970f4ca06261838fd5956a58957fed4dec5f1e5f12c8"),
        ("protocol-edge","8b92aefbd234e2ee3688a934cde60df63a4bdb64e5075397123b2d29bd0392e5"),
        ("protocol-orbits","9243092b6cb64dbdf1bd168de551adf4b0db7ae3ecf63f6152683abacf3a4fb6"),
        ("protocol-path","994b3b6d4231575b12b9902993c718fff8c96f388cc7e74595fbf56f28ef5b06"),
        ("protocol-vents","1c70582d005e70c08a81b4d3d1011e84e7b85bea58071e3c4086443ca579700d"),
        ("protocol","45f16ff99dd5829c38c07a938f1f940e580198bdae0f89aa03252215cda0895d")]:
        s.checked(TOOLS/(name+".json"),digest)
    files=s.build(exes)
    for k,v in s.build(exes,True).items():
        lines=files[k].splitlines(keepends=True)
        s.check(v==lines[0]+"".join(line for line in lines[1:] if line.startswith("full,1,")
                    or ",full,1,1024," in line),"nominal subset")
    ref={k:(ROOT/"docs"/"abyss"/k).read_text(encoding="utf-8") for k in files}
    s.check(s.enrich({k+".csv":ref[k+".csv"] for k in s.SECTIONS})==ref,"stale archive")
    ET.fromstring(ref["columns.svg"])
    for name,fields in [
        ("paths","year axis_m tidal_w radio_w wet contact powered liquid_m ice_m deep_ice_m powered_years usable_w"),
        ("orbits","year moon_heat_j available_j jupiter_spin saturn_spin dione_axis_m"),
        ("edge","n liquid_m contact_years"),
        ("transport","path_m power_ratio usable_w")]:
        a,b=(list(s.parse(table[name+".csv"])) for table in (files,ref))
        s.check(len(a)==len(b),"row count "+name)
        for x,y in zip(a,b):
            s.check(all(x.get(k)==y.get(k) for k in ("body","variant")) and
                    all(math.isclose(x[k],y[k],rel_tol=1e-6,abs_tol=1e-8) for k in fields.split()),
                    "numerical drift "+name)
    rows=list(csv.DictReader(io.StringIO(files["holdouts.csv"])))
    s.check(len(rows)==16 and {r["test"] for r in rows if r["pass"]=="1"}==
            {"HST_depth","Galileo_depth"},"observed discrepancies")
    pairs=list(s.parse(files["convergence.csv"]))
    s.check(len(pairs)==135 and all(r["pass"] for r in pairs),"duration refinement")
    for exe in exes:
        p=subprocess.run([exe,"--bad"],capture_output=True)
        s.check(p.returncode and not p.stdout,"invalid input accepted")


if __name__=="__main__":
    audit([Path(path) for path in sys.argv[1:]])
    print("Both builds reproduce S19 budgets, controls and observed misses.")
