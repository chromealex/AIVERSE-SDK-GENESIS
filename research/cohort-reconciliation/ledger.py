"""Audit one source. Preserve actual SDK values separately from replayed flows."""
import csv
import io
import sys
import subprocess
from pathlib import Path
from carbon.multi import audit_multi
from discrete.oracle import step, SCHEMA
from capture import HERE, BUILD, read, validate, PAIRS
sys.path[:0] = [str(HERE.parent/"biosphere"),str(HERE.parent/"population-physics")]
from audit import sites
from refugia.replay import frame


def save(name, records, write):
    stream = io.StringIO()
    w = csv.DictWriter(stream, list(records[0]), lineterminator="\n")
    w.writeheader()
    w.writerows(records)
    path = HERE/(name+".csv")
    if write:
        path.write_bytes(stream.getvalue().encode())
    assert path.read_bytes()==stream.getvalue().encode(), name
    print(name,len(records),flush=True)


def path_counts(rows,entry):
    text = ''.join(' '.join(map(str,frame(r)))+'\n' for r in rows[entry:])
    raw = subprocess.check_output([BUILD/'cohort-routes'],text=True,input=text)
    return [(-1,-1)]*entry+[tuple(map(int,x.split())) for x in raw.splitlines()]


def census(rows):
    t = next((r["tick"] for r in rows if r["prebiotic"]["transferredMmol"]),None)
    assert t is not None, "No founders: record no-entry condition separately"
    assert sum(bool(r["prebiotic"]["transferredMmol"]) for r in rows)==1
    return t


def make(seed,ice):
    data = read(seed,ice)
    history = data["history"]
    entry = census(history)
    routes = path_counts(history,entry)
    records,checks = [],[]
    for t in range(1,513):
        previous,r = history[t-1:t+1]
        eco,old = r["ecosystems"],previous["ecosystems"]
        p,m = r["processes"],r["membranes"]
        s = r["coupling"]["sources"][0]
        a = r["marine"]["sources"][0]
        c = audit_multi(previous,r,data["settings"]["assimilationPermille"])
        assert len(r["marine"]["sources"])==1 and s["region"]==a["region"]==47
        assert not eco["grossMoved"] and not r["aerobicJ"] and not r["oxygenPpm"]
        assert sum(eco["chemical"])==eco["chemical"][46]==s["population"]==c["count"]
        assert r["planet"]["population"]==sum(eco["photo"])+s["population"]
        assert not any(eco["ammonia"]+eco["methane"])
        density = [x+y for x,y in zip(old["photo"],old["chemical"],strict=True)]
        scores,g = sites(r,density,previous["prebiotic"]["firstPopulation"]<0)
        area,water,score,k,added = scores[46]
        assert water==p["localWater"]==s["localWater"]
        n = old["chemical"][46]+added
        prev_line = previous["lines"][1]
        tolerance = prev_line["tolerance"] if prev_line["bornAt"]>=0 else 100
        mortality = 90+tolerance*40//1000
        if old["chemical"][46]:
            mortality += (1000-mortality)*r["clock"]["dryMortalityPermille"]//1000
        carry = previous["coupling"]["sources"][0]["carryMilli"]
        assert not added or not carry
        d = step(n,k,g,mortality,carry)
        assert not d["clamp_delta"] and not r["lines"][1]["toxicity"]
        assert (d["closing"],d["carry_out"])==(s["population"],s["carryMilli"])
        # births and deaths are reconstructed chemical fluxes, not consumer FoodWeb fields.
        checks.append(dict(zip(SCHEMA,(f"{seed}-{ice}-{t}",n,k,g,mortality,carry,
                    d["births"],d["deaths"],s["population"],s["carryMilli"]),strict=True)))
        local = p["workJ"][46]-a["workSpentJ"]
        assert m["workJ"]==p["usableJ"]-a["workSpentJ"]==m["costJ"]+m["usefulJ"]
        work = local*m["usefulJ"]/max(1,m["workJ"])
        assert 0<=work<=local<=m["workJ"]
        wet,supplied = routes[t]
        # Density ablation at fixed chemical, climate and trait inputs.
        # sites() includes an observed-opportunity assertion, so recompute the
        # exact (integer) difference of ceilings upstream of the chemical multiplier.
        nutrients = r["nutrients"]
        stress = (1000-r["planet"]["stressPermille"])*nutrients["sulfur"]["availablePermille"]//1000
        values = []
        for j,(ar,liquid,reported,_,_) in enumerate(scores):
            limit = min(liquid,min(1000,r["co2Mmol"]//10)*1000//800,
                        nutrients["nitrogen"]["availablePermille"],
                        r["spatialChemistry"]["phosphorusPermille"][j]*1000//850)
            support = limit*stress//1000
            chem = (min(1000,m["usefulJ"]*3//10)*(local if j==46 else p["workJ"][j])
                    //max(m["workJ"],1)) if j==46 or t>entry else 0
            def site_score(count):
                return support*8000*ar//max(1,8000*ar+count*2048)*chem//1000
            assert site_score(density[j])==reported
            values.append((ar,site_score(old["chemical"][j])))
        k2 = (3*area*values[46][1]+1024)//2048
        g2 = 70+(sum(x*y for x,y in values)//max(1,sum(x for x,y in values if y)))*3//10
        b = r["biomass"]
        records.append(dict(seed=seed,ice=ice,tick=t,entry=entry,water=water,
            temp_mK=p["sourceTemperature"],paths=wet,supplied_paths=supplied,score=score,
            area=area,photo47=eco["photo"][46],global_N=r["planet"]["population"],
            photo_live=b["livingMmol"][0],opening=old["chemical"][46],added=added,
            K=k,growth=g,mortality=mortality,carry_in=carry,ratio=d["ratio_milli"],
            births=d["births"],deaths=d["deaths"],closing=s["population"],carry_out=s["carryMilli"],
            no_photo_K=k2,no_photo_growth=g2,local_J=p["workJ"][46],copy_J=a["workSpentJ"],
            world_J=m["workJ"],membrane_J=m["costJ"],useful_J=m["usefulJ"],potential_J=work,
            X=p["remainingC"][46],H2=p["remainingH2"][46],transferred=c["transferred"],
            founder=c["founder"],supply=c["supply"],opening_C=c["opening"],ceiling_C=c["ceiling"],
            turnover=c["turnover"],uptake=c["uptake"],live=c["live"],detritus=c["detritus"],
            bound=c["bound"],organic=r["cMmol"],shortfall=c["shortfall"],turnover_carry=c["turnover_carry"],
            uptake_carry=c["uptake_carry"],residual=c["residual"]))
    return records,checks


if __name__=="__main__":
    validate()
    subprocess.run(["c++","-std=c++20","-O2",HERE.parent/"biosphere/refugia/driver.cpp",
                    "-o",BUILD/"cohort-routes"],check=True)
    records,checks = [],[]
    for seed,ice in PAIRS:
        a,b = make(seed,ice)
        records.extend(a)
        checks.extend(b)
    save("sdk",records,"--write" in sys.argv)
    save("native",checks,"--write" in sys.argv)
