"""Audit S15 conservation, controls, diagnostics and the archived evidence."""
import csv
import io
import math
from pathlib import Path
import subprocess
import sys
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT/"tools"/"reproduce"/"cryosphere"
sys.path.insert(0,str(TOOLS))
import replay as s


def audit(exes):
    for name,digest in [
        ("protocol-diagnostic","cf56c6a537f34d2945b05a1c7bf2dc7607861cd7fee24be60dba1aae6026199d"),
        ("protocol-glacial","df79b113f73db5d306f2de0f6568900923ca8817ad9f9ac3555fc82fd12c2beb"),
        ("protocol-ice","c902927478de9bc5f60a33bf0d6c51bbc4d80f54ab38af553f4c5cc34ea2f0fe"),
        ("protocol-reserve","ff4f38c7a5f1f58f224a1958cddaa9695dce2e2bac5b999882b38b4c0394e9cd"),
        ("protocol-response","1d511db5b49194fded8f21ef9f2813d33aadb2071fd15763c4f3fac6172dc09e"),
        ("protocol","4d0d156382cebd524ca00814e43079a39aec931bf3ab85a7150bf16105327cb1")]:
        s.checked(TOOLS/(name+".json"),digest)
    files = s.build(exes)
    reference = {name:(ROOT/"docs"/"cryosphere"/name).read_text(encoding="utf-8") for name in files}
    s.check(s.enrich({k+".csv":reference[k+".csv"] for k in s.SECTIONS})==reference,"stale archive")
    for picture in ("winter","glacial"):
        ET.fromstring(reference[picture+".svg"])
    d = s.archive(files)
    old = s.archive(reference)
    for section,cols in (("trials","alive active links biomass export_c awakenings"),
                         ("glacial","reservoir_c water_c ice_m cover salinity"),
                         ("maps","cell year water_c transmitted gross ice_gross export_rate"),
                         ("physics","water_c ice_m cover organic_c gross export_rate"),
                         ("latitude","row basal mid top"),("paths","year alive active links biomass")):
        s.check(len(d[section])==len(old[section]),"archive row count")
        for a,b in zip(d[section],old[section]):
            s.check(all(a.get(k)==b.get(k) for k in ("variant","n","forced","seed")) and
                    all(math.isclose(a[k],b[k],rel_tol=1e-6,abs_tol=1e-8) for k in cols.split()),
                    "archive drift "+section)
    def rows(name):
        return list(csv.DictReader(io.StringIO(files[name+".csv"])))
    contrasts = rows("contrasts")
    s.check(len(contrasts)==20 and all(float(r["valid_controls"])==4 for r in contrasts),"control viability")
    s.check(all(abs(float(r["loss"])-float(contrasts[0]["loss"]))<=.05
                for r in contrasts if r["variant"]=="full"),"global loss sensitivity")
    s.check([r["alive"] for r in d["trials"] if r["variant"]=="full" and r["forced"] and
             r["seed"]==1 and r["year"]==10]==[64,63,63,64],"fuel boundary")
    s.check(all(r["status"]=="absent" for r in rows("recovery") if r["variant"]=="full"),
            "lost network recovered")
    polar = rows("seymour")[0]
    s.check(polar["forced"]=="0" and polar["control"]=="80","Seymour miss")
    scores = rows("scores")
    s.check(scores[0]["centers"]=="307" and scores[0]["cells"]=="124" and
            scores[4]["centers"]=="32" and scores[4]["cells"]=="5" and
            2<float(scores[2]["mae"])<float(scores[0]["mae"])<float(scores[3]["mae"]),"MARGO check")
    for exe in exes:
        for option,raw in (("--controls",""),("--scan","-1"),("--scan",s.old.prior.forcing()+"x"),
                           ("--scan","nan"),("--bad","")):
            p = subprocess.run([exe,option],input=raw,capture_output=True,text=True)
            s.check(p.returncode and not p.stdout,"invalid input accepted")


if __name__=="__main__":
    audit([Path(path) for path in sys.argv[1:]])
    print("Both SDK builds preserve S15 controls, diagnostics and observed discrepancies.")
