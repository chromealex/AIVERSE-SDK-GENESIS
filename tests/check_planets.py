"""Audit catalog units, explicit unknowns, extended inputs and the last living group."""
import json
from pathlib import Path
import sys
from check_physiology import verify
from planets import catalog, layers, profile, simulate


def check(native):
    worlds=catalog()
    profiles=layers()
    assert len(worlds)==11 and set(profiles)=={"jupiter","saturn","uranus","neptune"}
    for key,rows in profiles.items():
        assert len(rows)>=2 and len({row["pressurePa"] for row in rows})==len(rows)
        anchor=profile(key,100000)
        assert not anchor["betweenCatalogLevels"] and anchor["temperatureC"]==worlds[key]["temperatureC"]
        middle=profile(key,50000)
        assert middle["betweenCatalogLevels"] and middle["temperatureC"]<anchor["temperatureC"]
        try:
            profile(key,1)
        except ValueError:
            pass
        else:
            raise AssertionError("Profile extrapolated outside observations")
    for mode in ("specimens0","specimens1"):
        bridge=native/mode
        total=0
        for key,record in worlds.items():
            assert all(record[k] for k in ("formation","structure","atmosphere","surface","sources"))
            assert all(url.startswith("https://") for url in record["sources"])
            extrasolar=record["level"]=="unknown"
            if extrasolar:
                assert record["temperatureC"] is None and record["pressurePa"] is None
            cases=("temperate","dry") if extrasolar else ("reference",)
            pressures=[r["pressurePa"] for r in profiles[key]] if key in profiles else [None]
            for case in cases:
                for pressure in pressures:
                    run=simulate(bridge,record,case,pressure=pressure)
                    result=run["result"]
                    verify(result)
                    total+=1
                    inputs=run["input"]
                    forcing=result["forcing"]
                    assert forcing["wide"] and result["generation"]==192
                    for k in ("pressurePa","temperatureC","oxygenPpm","gravityMilliG"):
                        assert forcing[k]==inputs[k],(key,k)
                    expected=run["catalogDerived"]["meanFluxEarth"]
                    assert abs(forcing["meanFluxMicroEarth"]*1e-6-expected)<max(.000025,expected*.001)
                    if key=="mercury":
                        assert forcing["pressurePicoPa"]==500 and run["assumptions"]["pressureAtUpperBound"]
                    if key=="venus":
                        assert forcing["carbonDioxideMilliPa"]==8878000000
                    if extrasolar:
                        assert "pressurePa" in run["assumptions"] and "temperatureC" in run["assumptions"]
                        assert run["outcome"]["actualLife"]=="unknown"
                    if key=="proxima-b":
                        assert "gravityMS2" in run["assumptions"] and run["catalogDerived"]["densityEarth"] is None
                    if key=="earth" or case=="temperate":
                        assert result["count"]>0 and run["outcome"]["ecosystem"]=="occupied"
                    else:
                        empty=result["emptyAt"]
                        assert 0<result["extinctAt"]<=empty<=192 and run["outcome"]["ecosystem"]=="empty"
                        assert all(result["stocks"][k]==0 for k in ("producers","grazers","predators","recyclers"))
                        assert "anatomy" not in result and "organs" not in result
                        assert any(row["generation"]==empty for row in result["history"])
                        before=simulate(bridge,record,case,empty-1,pressure=pressure)
                        assert before["outcome"]["ecosystem"]=="occupied"
                    if mode=="specimens0":
                        suffix="" if pressure is None else "-"+str(pressure)+"Pa"
                        f=Path(__file__).resolve().parents[1]/"docs/planets"/(key+"-"+case+suffix+".json")
                        assert run==json.loads(f.read_text())
        far=simulate(bridge,worlds["earth"],"reference",overrides=dict(orbitMilliAU=3000))
        assert abs(far["result"]["forcing"]["meanFluxMicroEarth"]-111126)<20
        print(mode,total,"catalog and atmospheric runs verified",flush=True)


if __name__=="__main__":
    check(Path(sys.argv[1]))
