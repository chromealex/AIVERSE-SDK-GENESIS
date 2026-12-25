"""Cross-check coupled physiology, independent controls and reference cutaways."""
import json
from pathlib import Path
import subprocess
import sys
from check_origins import CONTROLS, capture, inspect
from bake import unpack
from physiology import develop


def run(bridge,inputs,mode="--physiology"):
    return json.loads(subprocess.check_output([bridge,json.dumps(inputs),mode]))


def verify(result):
    assert result["schema"]==7 and result["experiment"]=="physiology"
    assert result["history"][0]["generation"]==0 and result["history"][0]["count"]==500
    assert result["history"][-1]["generation"]==result["generation"]
    for row in result["history"]:
        if row["count"]>0:
            assert all(0<=v<=1000 for v in row["organs"].values())
        else:
            assert "anatomy" not in row and "organs" not in row
        if not row.get("step"):
            assert row["generation"]==0 or row["count"]==0
            continue
        step=row["step"]
        meal=step["reserved"]
        assert 0<=meal["taken"]<=meal["requested"]
        assert meal["returned"]==meal["taken"]//3
        assert sum(meal[k] for k in ("detritus","producers","grazers","recyclers"))==meal["taken"]
        assert all(0<=meal[k]<=row["stocks"][k] for k in ("detritus","producers","grazers","recyclers"))
        net=step["baseMilli"]+step["gainMilli"]-step["upkeepMilli"]-step["movementMilli"]
        assert abs(step["netMilli"]-net)<=3 and abs(row["energyMilli"]-step["netMilli"])<=1
        assert 0<=step["capacityMilli"]<=1000 and step["movementMilli"]>=0


def compare(bridge,planet):
    full=run(bridge,planet)
    verify(full)
    assert full==run(bridge,planet)
    old=run(bridge,planet,"--origins")
    off=run(bridge,dict(planet,organs=0,feedback=0,movement=0))
    assert len(off["history"])==len(old["history"])
    for row,ref in zip(off["history"],old["history"]):
        assert all(row[k]==v for k,v in ref.items())
    controls={}
    for key in ("organs","movement","feedback"):
        r=run(bridge,dict(planet,**{key:0}))
        verify(r)
        assert not r["enabled"][key]
        if key=="organs":
            assert not any(r["organs"].values()) and r["step"]["gainMilli"]==r["step"]["upkeepMilli"]==0
        if key=="movement":
            assert r["step"]["movementMilli"]==r["step"]["speedMmPerSecond"]==0
        if key=="feedback":
            assert r["stocks"]==off["stocks"] and r["step"]["reserved"]["taken"]==0
        controls[key]=r["count"]
    controls["origins"]=old["count"]
    return full,controls


def check(native,captures=None):
    results={}
    for mode in ("specimens0","specimens1"):
        bridge=native/mode
        results[mode]={}
        for world,other in CONTROLS.items():
            planet=dict(preset=world)
            full,controls=compare(bridge,planet)
            assert full["status"]=="living" and full["count"]>0
            assert dict(full,preset=other["preset"])==run(bridge,other)
            assert full["step"]["parentCount"]==run(bridge,dict(planet,generations=191))["count"]
            results[mode][world]=dict(count=full["count"],disabled=controls)
            print(mode,world,full["count"],controls,flush=True)
            if captures and mode=="specimens0":
                blob,size,recipe=develop(bridge,planet)
                assert recipe==dict(full,input=planet,seed=17)
                inspect(blob,size,recipe)
                capture(captures/world,blob,size,recipe)
                doc,_=unpack(blob)
                assert {"digestion","transport","exchange"}<={m["name"] for m in doc["materials"]}
        for mechanism in ("organs","feedback","movement"):
            assert any(r["count"]!=r["disabled"][mechanism] for r in results[mode].values())
        dry=run(bridge,dict(rainMm=0))
        verify(dry)
        assert dry["status"]=="extinct" and 0<dry["extinctAt"]<192
        assert "step" not in dry and "anatomy" not in dry
        try:
            develop(bridge,dict(rainMm=0))
        except ValueError:
            pass
        else:
            raise AssertionError("Extinct specimen exported")
    return results


if __name__=="__main__":
    results=check(*map(Path,sys.argv[1:]))
    if len(sys.argv)>2:
        assert results==json.loads((Path(__file__).resolve().parents[1]/"docs/physiology/controls.json").read_text())
