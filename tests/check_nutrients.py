"""Audit N and S as labels in the existing mobile element reservoirs."""


def audit_nutrients(rows,cfg):
    """Check all dense observations, including the opening state."""
    assert len(rows)==cfg["generations"]+1
    assert all(("nutrients" in row)==bool(cfg["nutrientCycles"]) for row in rows)
    if not cfg["nutrientCycles"]:
        return
    initial=rows[0]["nutrients"]
    inventories={name:initial[name]["mineralMmol"] for name in ("nitrogen","sulfur")}
    for tick,row in enumerate(rows):
        n=row["nutrients"]
        assert row["tick"]==n["tick"]==tick
        prev=rows[tick-1] if tick else None
        oxygen=prev["oxygenPpm"] if tick else 0
        carbon=sum(prev["biomass"]["livingMmol"]) if tick and "biomass" in prev else 0
        water=row["liquidPermille"][0] if tick else 0
        assert (n["oxygenPpm"],n["livingCMmol"],n["waterPermille"])==(oxygen,carbon,water)
        activity=100+400*(1000*oxygen//(oxygen+10000))//1000
        for name,ratio,scale in (("nitrogen",6,100),("sulfur",100,1)):
            pool=n[name]
            mobile=sum(pool[k] for k in ("mineralMmol","boundMmol","detritusMmol"))
            assert mobile+pool["depositedMmol"]==inventories[name],(tick,name)
            assert all(value>=0 for value in pool.values())
            assert pool["availablePermille"]==min(1000,pool["mineralMmol"]//scale)
            if not tick:
                assert all(not value for key,value in pool.items() if key not in ("mineralMmol","availablePermille"))
                continue

            old=prev["nutrients"][name]
            settled,released=pool["settledMmol"],pool["releasedMmol"]
            assert 0<=settled<=inventories[name]-old["depositedMmol"]
            assert 0<=released<=old["depositedMmol"]
            assert pool["depositedMmol"]==old["depositedMmol"]+settled-released
            if not row["geology"]["liquidWaterMmol"]:
                assert not settled and not released

            # Reconstruct the surviving labels using cumulative boundaries.
            accessible=max(0,old["mineralMmol"]-settled)
            detritus=max(0,old["mineralMmol"]+old["detritusMmol"]-settled)-accessible
            bound=mobile-accessible-released-detritus
            assert min(bound,detritus,accessible)>=0
            demand=detritus*water*cfg["nutrientRecyclingPermille"]*activity+old["recyclingCarry"]
            recycled,carry=divmod(demand,10**9)
            assert pool["recycledMmol"]==recycled
            assert pool["recyclingCarry"]==(carry if recycled<detritus else 0)
            target=(carbon+ratio-1)//ratio
            retained=min(target,bound-bound//20)
            room=min(target-retained,accessible+released)
            uptake,carry=divmod(room*water+old["uptakeCarry"],1000)
            assert pool["uptakeMmol"]==uptake and pool["uptakeCarry"]==(carry if uptake<room else 0)
            assert pool["turnoverMmol"]==bound-retained
            assert pool["boundMmol"]==retained+uptake<=target
            assert pool["detritusMmol"]==detritus-recycled+bound-retained
            assert pool["mineralMmol"]==accessible+released-uptake+recycled
        assert n["limitationPermille"]==min(n["nitrogen"]["availablePermille"],n["sulfur"]["availablePermille"])
        if not n["limitationPermille"]:
            assert not row["fixedMmol"] and not row.get("hydrothermal",{}).get("fixedMmol",0)
