"""Cross-check schema 17 volcanic inventories against every incoming gas source."""
from check_geochemistry import balance


def audit_volcanic(rows,cfg):
    """Audit the dense, tick-zero-inclusive history, including a disabled volcanic source."""
    assert len(rows)==cfg["generations"]+1
    early,late=cfg["earlyH2Permille"],cfg["lateH2Permille"]
    gases=("CO2","H2")
    budgets={k:cfg["volcanic"+k+"Mmol"] for k in gases}
    combined=sum(budgets.values())
    # Integrate the complete unrounded request from the start, independently
    # of the C++ stepwise remainders. Clipping is applied per species.
    requested=dict.fromkeys(gases,0)
    released=dict.fromkeys(gases,0)
    background=dict.fromkeys(gases,0)
    carry=dict.fromkeys(gases,0)
    natural=dict.fromkeys(gases,0)
    external=dict.fromkeys(gases,0)
    carbon,iron,hydrogen,oxygen,phosphorus=balance(rows[0])
    p_added=last_p=0
    for tick,row in enumerate(rows):
        assert row["tick"]==tick
        p,g,d=row["planet"],row["geology"],row["outgassing"]
        assert ("volcanicFlux" in row)==bool(combined)
        v=row.get("volcanicFlux",{})
        activity=p["volcanismPermille"] if tick else 0
        assert 0<=activity<=1000
        target=early+((late-early)*max(0,tick-1)+255)//511
        if combined:
            assert v["targetH2Permille"]==target,(tick,target)
        events=[pulse for pulse in cfg.get("pulses",[]) if pulse["tick"]==tick]
        for kind,name in (("impact","Impacts"),("eruption","Eruptions")):
            assert g[name.lower()]==p["generated"+name]+sum(e["kind"]==kind for e in events)
        flux={}
        for gas,share in zip(gases,(1000-target,target),strict=True):
            suffix=gas+"Mmol"
            raw=gas.lower()+"Mmol"
            requested[gas]+=combined*share*activity
            demand,fraction=divmod(requested[gas],512000000)
            total=min(budgets[gas],demand)
            stock=budgets[gas]-total
            flux[gas]=total-released[gas]
            released[gas]=total
            if combined:
                assert v[raw]==flux[gas] and v["total"+suffix]==total,(tick,gas)
                assert v["remaining"+suffix]==stock
                assert v["carry"+gas]==(fraction if stock else 0)

            # The older passive reservoir has a different release law.
            initial=cfg["mantle"+suffix]
            opening=initial-background[gas]
            passive,carry[gas]=divmod(opening*activity*cfg["outgasPermille"]+carry[gas],128000000)
            background[gas]+=passive
            assert d["released"+suffix]==passive and d["total"+suffix]==background[gas]
            assert d[raw]==initial-background[gas]>=0
            assert d["carry"+suffix]==(carry[gas] if d[raw] else 0)
            if not d[raw]:
                carry[gas]=0

            cumulative=p[gas.lower()+"TotalMmol"]
            erupted=cumulative-natural[gas]
            assert erupted>=0 and (not erupted or p["generatedEruptions"])
            natural[gas]=cumulative
            manual=sum(e.get(raw,0) for e in events)
            added=flux[gas]+passive+erupted+manual
            external[gas]+=added
            assert g["added"+suffix]==added and g["external"+suffix]==external[gas],(tick,gas)

        amount=sum(flux.values())
        if combined:
            actual=(2000*flux["H2"]+amount)//(2*amount) if amount else -1
            assert v["actualH2Permille"]==actual
        natural_p=p["phosphorusTotalMmol"]
        extra_p=natural_p-last_p+sum(e.get("phosphorusMmol",0) for e in events)
        last_p=natural_p
        p_added+=extra_p
        assert g["addedPMmol"]==extra_p and g["externalPMmol"]==p_added
        c,h=external["CO2"],external["H2"]
        assert balance(row)==(carbon+c,iron,hydrogen+2*h,oxygen+2*c,phosphorus+p_added),tick
        assert g["externalPotentialJ"]==-394*c
        if tick:
            prev=rows[tick-1]
            assert row["co2Mmol"]==(prev["co2Mmol"]+g["addedCO2Mmol"]+row["oxidizedMmol"]
                                    -row["fixedMmol"]-row["reducedMmol"]
                                    +g["returnedCO2Mmol"]-g["weatheredCO2Mmol"])
            assert g["reducedHydrogenMmol"]==(prev["geology"]["reducedHydrogenMmol"]
                                              +g["addedH2Mmol"]-2*g["hydrogenSinkMmol"])
            assert row["oxygenPpm"]==(prev["oxygenPpm"]+row["fixedMmol"]-row["oxidizedMmol"]
                                      -g["ironSinkMmol"]-g["hydrogenSinkMmol"])
