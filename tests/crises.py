"""Audit failed controls and the independent follow-up scenarios in both builds."""
import hashlib
import math
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT/"tools"/"reproduce"/"crises"
sys.path.insert(0,str(TOOLS))
import report as r


def audit(exes):
    for name,digest in [
        ("diagnostic-protocol","4b2054e8a7a57e78c60bde3aea476d9386162c730110e6094d3e82b30f6830d0"),
        ("guild-protocol","887c47b1643693c9307701a5fb62185bc4752b8fed99809b7619a21de0157bd9"),
        ("protocol-cascades","ea7d4d02698792f1a39c971c3db9c82684902f2cd37cdf50b87f7170e5e155de"),
        ("protocol-ocean","a0daecc4064245b9e3bc8c4a28886357a19b0a7686d907b603cc52b7cbd8cbb2"),
        ("protocol","88bcbee17af0f1e0682896e2d8866e5e279e42facc43306f58b8844adc6a64cb")]:
        r.checked(TOOLS/(name+".json"),digest)
    live = r.build(exes,"both")
    saved = {k:(ROOT/"docs"/"crises"/k).read_text(encoding="utf-8") for k in live}
    old = r.load(saved)
    r.audit(old)
    r.check(r.render(old)==saved["README.md"] and
            r.contrasts(old)==saved["contrasts.csv"],"stale report")
    # The first experiment is preserved with its collapsed controls.
    raw = "".join(f"[{s}]\n"+saved["lagged-"+s+".csv"] for s in ("profiles","pairs","paths"))
    r.check(hashlib.sha256(raw.encode()).hexdigest()==
            "dea0e81ac2f2707b79a678410740e28ef9feb8eff40a952f0b144e0f683f3815",
            "changed original archive")
    d = r.load(live)
    r.check(all(x["base_alive"]==0 for x in d["pairs"]), "initial failure changed")
    for e in r.EVENTS:
        for share in r.SHARES:
            a = r.values(d,e,share)
            b = r.values(d,e,share,2)
            r.check(abs(r.loss(a)-r.loss(b))<=.05, "time-step sensitivity")
            for x in a+b:
                for tier in ("bottom","mid","top"):
                    if x["grazers" if tier=="bottom" else tier]==0:
                        r.check(x[tier+"_return"] in (-3,-4),"lost tier counted as recovered")
        for share in (.1,.25):
            singles = r.values(d,e,share,variant="no_dust" if e=="kpg" else "no_carbon")
            if e!="combined":
                r.check(all(x["base_alive"]==x["alive"] and x["base_g_c"]==x["g_c"]
                            for x in singles),"forcing disabled")
    for name,cols in (("profiles",("co2_ppm","forced_c","ph","h2s_um")),
                      ("winter",("water_c","surface_c","ice_m")),
                      ("paths",("alive","organic_c")),
                      ("retention",("base_alive","alive","initial_oxygen","secondary","mass_recovered"))):
        r.check(len(old[name])==len(d[name]), "record count")
        for a,b in zip(old[name],d[name]):
            r.check(all(math.isclose(a[k],b[k],rel_tol=1e-6,abs_tol=1e-8) for k in cols),
                    "archive drift "+name)
    forcing = r.forcing()
    for exe in exes:
        for flag,raw in (("--sync",""),("--lagged",forcing+"x"),("--sync","-1\n"+forcing)):
            p = subprocess.run([exe,flag],input=raw,capture_output=True,text=True)
            r.check(p.returncode and not p.stdout,"invalid input accepted")


if __name__=="__main__":
    audit([Path(path) for path in sys.argv[1:]])
    print("Both SDK builds preserve original failures and synchronized sensitivities.")
