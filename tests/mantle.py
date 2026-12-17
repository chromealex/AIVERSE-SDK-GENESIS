"""Audit S20 modes, archived outputs, controls, balances and inference."""
import math
from pathlib import Path
import sys

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"/"reproduce"/"mantle"))
import infer


def audit(exes):
    data = infer.run(exes[0])
    assert data == infer.run(exes[1])
    for name,text in data.items():
        ref = infer.rows((ROOT/"docs"/"mantle"/name).read_text(encoding="utf-8"))
        actual = infer.rows(text)
        assert len(ref)==len(actual)>0
        for a,b in zip(ref,actual):
            assert a.keys()==b.keys()
            for k,v in a.items():
                if v!=b[k]:
                    assert math.isclose(float(v),float(b[k]),abs_tol=1e-8,rel_tol=1e-6),(name,k,v,b[k])
    endpoints=infer.rows(data["endpoints.csv"])
    index={(int(row["case"]),int(row["n"]),row["body"]): row for row in endpoints}
    for r in endpoints:
        assert all(math.isfinite(float(v)) for k,v in r.items() if k!="body")
        assert 0<=float(r["error"])<1e-8
        assert 0<=float(r["separated_max"])<=1.00000001
        used = 4*(float(r["sulfate_mol_s"])+float(r["methane_mol_s"]))
        assert math.isclose(used+float(r["unused_h2_mol_s"]),float(r["rate_mol_s"]),abs_tol=1e-11,rel_tol=1e-9)
        if r["case"]=="41" or float(r["liquid_m"])==0:
            assert float(r["metabolic_cap_w"])==0
        if r["case"]=="40":
            assert float(r["delivered_mol"])==0
        if r["case"] in ("36","42"):
            assert float(r["loss"])==.01
        assert 0<=float(r["metabolic_cap_w"])<=7500*float(r["rate_mol_s"])+1e-5
    for n in (1,2):
        for moon in infer.NAMES:
            for k in ("tidal_w","liquid_m","ice_m","water_k"):
                assert index[18,n,moon][k]==index[40,n,moon][k]==index[41,n,moon][k]
        for moon in ("ganymede","callisto"):
            assert float(index[18,n,moon]["delivered_mol"])>0
            assert float(index[40,n,moon]["metabolic_cap_w"])==0
        for fit in ("prior","all_four","hold_galileo","hold_cassini"):
            w=[float(r["weight"]) for r in infer.rows(data["weights.csv"])
               if int(r["n"])==n and r["fit"]==fit]
            assert len(w)==36 and min(w)>=0 and abs(sum(w)-1)<1e-9
        # Reintroducing Cassini changes only the Enceladus likelihood.
        logs = {(r["fit"],int(r["case"])):float(r["log_relative_likelihood"])
                for r in infer.rows(data["weights.csv"]) if int(r["n"])==n}
        for i in range(36):
            ice = float(index[i,n,"enceladus"]["ice_m"])/1000
            assert math.isclose(logs["all_four",i],logs["hold_cassini",i]-.5*((ice-20)/6)**2,rel_tol=1e-10)
    assert infer.normalize([-10000,-10000])==[.5,.5]
    flows=infer.rows(data["flow.csv"])
    assert {r["layer"] for r in flows}=={"ice","ocean"}
    for r in flows:
        assert float(r["balance"])<1e-8 and float(r["divergence"])<1e-8
        assert (float(r["speed"])>0)==(float(r["ra"])>0)
        assert math.isclose(float(r["vertical_w_m2"]),float(r["mean_flux_w_m2"])*float(r["advective"]),
                            rel_tol=1e-9,abs_tol=1e-14)
    cells = infer.rows(data["volume.csv"])
    assert len(cells)==8192
    for layer in ("ocean","ice"):
        group = [r for r in cells if r["layer"]==layer]
        assert len({(r["x"],r["y"],r["z"]) for r in group})==4096
        assert abs(sum(float(r["basal_flux_ratio"]) for r in group)/4096-1)<1e-8
        for axis in ("u","v","w"):
            assert min(float(r[axis]) for r in group)<0<max(float(r[axis]) for r in group)
    print("S20",len(index),"coupled endpoints,",len(flows),"local cases verified in both modes")


if __name__=="__main__":
    audit(sys.argv[1:])
