"""Audit S18 model inputs, independent targets and numerical diagnostics."""
import csv
import io
import math
from pathlib import Path
import subprocess
import sys
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT/"tools"/"reproduce"/"horizons"
sys.path.insert(0,str(TOOLS))
import study as s


def audit(exes):
    for name,digest in [
        ("protocol-climate","9e8ca613712c91bc77447cda788c44b0ac3b0ed07b77f3ca9d9da23762eb483c"),
        ("protocol-inputs","4738e411de54a17d31cf2d00befeaa0dac5dbfee388a72dc8fd7a339a5a87516"),
        ("protocol-isolated","1b55b00f3582cececc851b47a84ef0332b38b33b8be09f22d56b097895248545"),
        ("protocol-pulse","6737376045f3a64c9a572902fad2ed751bedaef30a7a0d90b404bbea6e379095"),
        ("protocol-refinement","1990e6cd9cb1e0b0ceae6a7ae4279359a76f8159b84a0bdb88ec3e43d5f6e40c"),
        ("protocol-web","f1d51a4b97c2b17b6cfd3b1c24e566774035e1c1131d3abafa996d24d1e60a5c"),
        ("protocol","6ace60a332fb2b43d7ac214e84461b0460be4fdf607f52c0bd8764045d78c41c")]:
        s.checked(TOOLS/(name+".json"),digest)
    files = s.build(exes)
    s.check(s.build(exes,True)["environments.csv"]==files["environments.csv"],"inconsistent habitat CLI")
    ref = {k:(ROOT/"docs"/"horizons"/k).read_text(encoding="utf-8") for k in files}
    s.check(s.enrich({k+".csv":ref[k+".csv"] for k in s.SECTIONS})==ref,"stale archive")
    ET.fromstring(ref["forcing.svg"])
    for name,fields in [
        ("benchmark","n year pa surface_k olr"),
        ("planets","n year limit source sink ash pa surface_k open liquid wet_years mild_years"),
        ("moons","n tidal_factor initial_ice year ice_m water_m instant_radio_w heat_w"),
        ("environments","year wet temp_k export_c geo_w_m2"),
        ("pulse","n year pa surface_k open ice_m"),
        ("isolated","dt_years first_frozen_year demand_ratio ice_m liquid_m"),
        ("web","seed year active filled chain reference_rate stock_c apex_c")]:
        a,b = (list(s.parsed(table[name+".csv"])) for table in (files,ref))
        s.check(len(a)==len(b),"row count "+name)
        for x,y in zip(a,b):
            s.check(all(x.get(k)==y.get(k) for k in ("body","variant")) and
                    all(math.isclose(x[k],y[k],rel_tol=1e-6,abs_tol=1e-8) for k in fields.split()),
                    "numerical drift "+name)
    def rows(name):
        return list(csv.DictReader(io.StringIO(files[name+".csv"])))
    screening = {(r["body"],r["test"]):int(r["pass"]) for r in rows("holdouts")}
    s.check(screening=={("earth","OLR"):1,("earth","temperature"):0,("mars","OLR"):1,
                         ("mars","temperature"):1,("europa","Juno"):0,("enceladus","libration"):0,
                         ("enceladus","north_pole_proxy"):0,("enceladus","upper_bound"):1},
            "observational discrepancies")
    pairs = rows("convergence")
    s.check(len(pairs)==90 and {(r["body"],r["variant"]) for r in pairs if r["pass"]=="0"}==
            {("earth","no_source"),("snowball","no_source")},"unreported step sensitivity")
    for x in s.parsed(files["isolated.csv"]):
        s.check(x["demand_ratio"]>30 and x["liquid_m"]==0 and 29e6<x["first_frozen_year"]<32e6,
                "energy-limited orbit")
    for exe in exes:
        for option,raw in (("--environments",""),("--scan","-1"),("--scan",s.forcing()+"x"),
                           ("--scan","nan"),("--bad","")):
            p = subprocess.run([exe,option],input=raw,capture_output=True,text=True)
            s.check(p.returncode and not p.stdout,"invalid input accepted")


if __name__=="__main__":
    audit([Path(path) for path in sys.argv[1:]])
    print("Both builds reproduce S18 budgets, controls, records and observed misses.")
