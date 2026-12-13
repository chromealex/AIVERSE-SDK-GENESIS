"""Offline finite-volume C2 control. One snapshot, a private plan, one checked commit."""
from dataclasses import dataclass, asdict, replace
from math import exp, floor, fsum, isfinite
import json
from competition.allocate import allocate

EPS = 1e-10
SPECIES = "C W O N P H D DN DP Z ZN ZP".split()
# C = CO2, W = H2O, O = O2, N = NH3, P = H3PO4, H = H2.
# D and Z carry CH2O plus separate unmodified N and P equivalents.
@dataclass(frozen=True)
class Group:
    b: float = 8.
    n: int = 2
    q: float = 4.
    r: float = 0.
    damage: float = 0.
    store: float = 0.
    nitrogen: float = .1
    phosphorus: float = .01
    mode: str = "work"
    phase: str = "active"
    origin: str = "founder"
    rate: float = .25
    progress: float = 0.  # J of work already done and dissipated, never spendable


@dataclass(frozen=True)
class Box:
    pools: dict
    groups: dict
    region: str = "47"
    energy: float = 100.


def box(groups=None, region="47", energy=100., **kw):
    s=dict.fromkeys(SPECIES,0.)
    s.update(C=16.,W=1000.,O=16.,N=10.,P=1.,D=5.,DN=.5,DP=.05)
    s.update(kw)
    w=Box(s,groups if groups is not None else {"a":Group()},region,energy)
    validate(w)
    return w


def checkpoint(w):
    return json.dumps(dict(pools=w.pools,groups={k:asdict(g) for k,g in w.groups.items()},
                           region=w.region,energy=w.energy),sort_keys=True,allow_nan=False)


def restore(data):
    x=json.loads(data)
    if set(x)!={"region","energy","groups","pools"} or set(x["pools"])!=set(SPECIES):
        raise ValueError("Incomplete checkpoint")
    if any(set(g)!=set(Group.__dataclass_fields__) for g in x["groups"].values()):
        raise ValueError("Incomplete group")
    return box({k:Group(**v) for k,v in x["groups"].items()},x["region"],x["energy"],**x["pools"])


@dataclass(frozen=True)
class Rules:
    rest: float = .01
    entry: float = .1
    wake: float = .1
    capacity: float = .2
    leak: float = .001
    age: float = .001
    recycle: float = .1
    burial: float = 0.
    turnover: float = .025
    policy: str = "fair"
    growth_first: bool = False
    staged: bool = False


def validate(w):
    s=w.pools
    if not isfinite(w.energy) or w.energy<=0:
        raise ValueError("Invalid chemical potential")
    if set(s)!=set(SPECIES) or any(x is None or not isfinite(x) or x<0 for x in s.values()):
        raise ValueError("Incomplete or invalid environmental inventory")
    if s["D"]==0 and (s["DN"] or s["DP"]):
        raise ValueError("Unassigned detrital nutrients")
    for g in w.groups.values():
        if (any(not isfinite(x) or x<0 for x in (g.b,g.q,g.r,g.damage,g.store,g.nitrogen,
                                                   g.phosphorus,g.rate,g.progress))
            or (g.progress and (not g.n or g.progress>=5*g.q))
            or type(g.n)!=int or g.n<0 or (g.q and bool(g.n)!=bool(g.b)) or (not g.q and g.n)
            or g.n*g.q/2>g.b+EPS or g.mode not in ("work","hydrogen","organic","sensitive")
            or g.phase not in ("active","limited","rest","damaged","dead")
            or (g.phase=="dead")!=bool(g.b==0) or (not g.b and (g.r or g.store or g.damage))
            or (g.b and g.damage>=.5*g.b)):
            raise ValueError("Invalid group")


def inventory(w):
    """mmol atoms and chemical J. Bound oxygen of the reserve is counted once."""
    s=w.pools
    gs=list(w.groups.values())
    live=fsum(g.b for g in gs)
    pair=fsum(g.r for g in gs)
    org=live+pair+s["D"]+s["Z"]
    n=s["N"]+s["DN"]+s["ZN"]+fsum(g.nitrogen*g.b for g in gs)
    p=s["P"]+s["DP"]+s["ZP"]+fsum(g.phosphorus*g.b+g.store for g in gs)
    return dict(C=s["C"]+org,H=2*(s["W"]+org+s["H"])+3*(n+p),
                O=2*(s["C"]+s["O"]+pair)+org+s["W"]+4*p,
                N=n,P=p,J=w.energy*org+100*s["H"])


def balance(a,z,incoming,heat,unused):
    if any(not isfinite(x) or x<0 for x in (incoming,heat,unused)):
        raise ArithmeticError("Invalid work or heat")
    delta={k:z[k]-a[k] for k in a}
    delta["J"]+=heat+unused-incoming
    if any(abs(x)>(1e-6 if k=="J" else 1e-7) for k,x in delta.items()):
        raise ArithmeticError(delta)
    return delta


def fuel(mode,j,e=100.):
    if mode=="hydrogen":
        return {"H":j/50,"O":j/100}
    if mode=="organic":
        return {"D":2*j/e,"O":2*j/e}
    return {"J":j}


def add(d,key,x):
    d[key]=d.get(key,0.)+x


def step(w, work, wet, dt=1., rules=Rules(), temperature=288.):
    """work is integrated external work in this interval, wet is accessibility 0..1."""
    validate(w)
    if (not all(x is not None and isfinite(x) and x>=0 for x in
                (work,wet,dt,temperature,rules.rest,rules.entry,rules.wake,rules.capacity,
                 rules.leak,rules.age,rules.recycle,rules.burial,rules.turnover))
        or not 0<dt<=1 or wet>1 or not 0<rules.rest<=1 or not temperature):
        raise ValueError("Missing or invalid boundary")
    if not rules.staged and any(g.progress for g in w.groups.values()):
        raise ValueError("Partial division needs the staged policy")
    e=w.energy
    stock=dict(w.pools,J=work)
    products=dict.fromkeys(SPECIES,0.)
    ids=sorted(w.groups)
    state={k:asdict(w.groups[k]) for k in ids}
    logs={}
    active=set()

    def debit(k,r,x):
        if x<0 or x>stock[r]+EPS:
            raise ArithmeticError((r,x,stock[r]))
        stock[r]=max(0.,stock[r]-x)
        if k is not None:
            logs[k]["take_"+r]+=x

    def emit(k,r,x):
        if x<0:
            raise ArithmeticError((r,x))
        products[r]+=x
        if k is not None:
            logs[k]["give_"+r]+=x

    def oxidize(k,x):
        # Paired reserve + bound O2 -> CO2 + water. Leaks return no usable work.
        y=state[k]
        if x>y["r"]+EPS:
            raise ArithmeticError("Overdrawn pair")
        y["r"]=max(0.,y["r"]-x)
        emit(k,"C",x)
        emit(k,"W",x)

    def pay_pair(k,amount):
        t=logs[k]
        x=min(state[k]["r"],2*amount/e)
        oxidize(k,x)
        t["burn"]+=x
        t["paid"]+=e*x/2
        t["heat"]+=e*x
        t["need"]+=amount
        return e*x/2

    def consume_detritus(k,x):
        before=stock["D"]
        debit(k,"D",x)
        for tag in "NP":
            flow=stock["D"+tag]*min(1.,x/before) if before else 0.
            debit(k,"D"+tag,flow)
            emit(k,tag,flow)

    def convert(k,j):
        t=logs[k]
        mode=w.groups[k].mode
        if mode=="hydrogen":
            debit(k,"H",j/50)
            debit(k,"O",j/100)
            emit(k,"W",j/50)
            t["heat"]+=j
        elif mode=="organic":
            consume_detritus(k,2*j/e)
            debit(k,"O",2*j/e)
            emit(k,"W",2*j/e)
            emit(k,"C",2*j/e)
            t["heat"]+=j
        else:
            debit(k,"J",j)
        t["work"]+=j

    def remove(k,x):
        y=state[k]
        t=logs[k]
        share=x/y["b"]
        y["damage"]*=1-share
        release=y["store"]*share
        y["store"]-=release
        emit(k,"D",x)
        emit(k,"DN",y["nitrogen"]*x)
        emit(k,"DP",y["phosphorus"]*x+release)
        y["b"]-=x
        t["lost"]+=x

    def die(k,cause):
        y=state[k]
        t=logs[k]
        if y["b"]:
            remove(k,y["b"])
        # Unrecovered paired material dissipates on irreversible failure.
        t["spill"]+=y["r"]
        t["heat"]+=e*y["r"]
        oxidize(k,y["r"])
        t["deaths"]+=y["n"]
        y.update(n=0,phase="dead",damage=0.,store=0.,progress=0.)
        t["death"]=cause

    def share(req):
        grant=allocate(stock,req,rules.policy)
        for k,r in req.items():
            if grant[k]<1-EPS:
                binding=[a for a in r if r[a] and
                    stock[a]-fsum(grant[z]*req[z].get(a,0) for z in req)<EPS]
                logs[k]["limit"]="|".join(sorted(binding)) or "bundle"
        return grant

    upkeep={}
    for k in ids:
        g=w.groups[k]
        y=state[k]
        t=logs[k]=dict.fromkeys(("need paid heat work burn leak spill charge growth lost repair "
                                "entry sleep wake births deaths split transport active").split(),0.)
        t.update({op+r:0. for op in ("take_","give_") for r in stock})
        t.update(death="",limit="",stop="",wakeable="",origin=g.origin,phase_in=g.phase,
                 active_required=0.,exit_short=0.,opening=g.b,reserve_in=g.r,region=w.region,group=k,opportunity=0.)
        if not g.b:
            continue
        if g.r>rules.capacity*g.b+EPS:
            raise ValueError("Initial reserve above capacity")
        leak=g.r*(1-exp(-rules.leak*dt))
        oxidize(k,leak)
        t["leak"]=leak
        t["heat"]+=e*leak
        if wet and (g.phase!="rest" or y["r"]*e/2+EPS>=rules.wake*10*g.b):
            upkeep[k]=fuel(g.mode,10*g.b*dt,e)
            t["opportunity"]=min(stock[r]/v for r,v in fuel(g.mode,1.,e).items())
    grants=share(upkeep)
    for k in ids:
        g=w.groups[k]
        if not g.b:
            continue
        y,t=state[k],logs[k]
        cost=10*g.b
        t["active_required"]=cost*dt
        t["exit_short"]=max(0.,cost*rules.wake-y["r"]*e/2) if wet and g.phase=="rest" else 0.
        if grants.get(k,0.)<1-1e-13:
            t["stop"]="dry" if not wet else ("wake_cost" if k not in upkeep else "work")
            if g.phase!="rest":
                t["entry"]=pay_pair(k,cost*rules.entry)
            t["sleep"]=pay_pair(k,cost*dt*rules.rest)
            y["phase"]="rest"
            y["damage"]+=g.b*(1-exp(-rules.age*dt))
            if t["need"]-t["paid"]>EPS:
                die(k,"unpaid")
            elif y["damage"]>=.5*g.b:
                die(k,"damage")
            continue
        if g.phase=="rest":
            t["wake"]=pay_pair(k,cost*rules.wake)
        convert(k,cost*dt)
        t["paid"]+=cost*dt
        t["need"]+=cost*dt
        t["heat"]+=cost*dt
        t["active"]=dt
        y["phase"]="active"
        risk=.02+(.4 if g.mode=="sensitive" and w.pools["O"]>1 else 0.)
        y["damage"]+=(g.b-g.damage)*(1-exp(-risk*dt))
        active.add(k)
    # Repair costs 50 J per damaged mmol. Never repair on prospective products.
    jobs={k:fuel(w.groups[k].mode,state[k]["damage"]*50,e) for k in sorted(active)}
    grants=share(jobs)
    for k in sorted(active):
        y,t=state[k],logs[k]
        j=y["damage"]*50
        repair=grants[k]*y["damage"]
        convert(k,50*repair)
        t["need"]+=j
        t["repair"]=repair
        t["paid"]+=50*repair
        t["heat"]+=50*repair
        y["damage"]-=repair
        if y["damage"]>=.5*y["b"]:
            die(k,"damage")
            active.remove(k)
        elif y["damage"]>EPS:
            y["phase"]="damaged"
    # Resolve multi-resource bundles only against the remaining opening inventory.
    stages=["charge","growth"]
    if rules.growth_first:
        stages.reverse()
    for stage in stages:
        targets={}
        req={}
        for k in sorted(active):
            g=w.groups[k]
            y=state[k]
            amount=(max(0.,rules.capacity*g.b-y["r"]) if stage=="charge" else
                    g.rate*wet*dt*max(0.,g.b-y["damage"]))
            if not amount:
                continue
            targets[k]=amount
            bundle=fuel(g.mode,2*e*amount,e)
            bundle.update(C=amount,W=amount)
            if stage=="growth":
                bundle["N"]=amount*g.nitrogen
                bundle["P"]=max(0.,amount*g.phosphorus-y["store"])
            req[k]=bundle
        fractions=share(req)
        for k in req:
            y,t=state[k],logs[k]
            x=targets[k]*fractions[k]
            convert(k,2*e*x)
            debit(k,"C",x)
            debit(k,"W",x)
            t["heat"]+=e*x
            t[stage]+=x
            if stage=="growth":
                debit(k,"N",x*y["nitrogen"])
                used=min(y["store"],x*y["phosphorus"])
                debit(k,"P",x*y["phosphorus"]-used)
                y["store"]-=used
                y["b"]+=x
                emit(k,"O",x)
                if fractions[k]<1-EPS and y["phase"]=="active":
                    y["phase"]="limited"
            else:
                y["r"]+=x
    # Pay discrete division overhead from current flux, after synthesis.
    divides={}
    for k in sorted(active):
        y=state[k]
        if y["q"]:
            extra=max(0,floor(y["b"]/y["q"]+1e-12)-y["n"])
            if extra:
                divides[k]=extra
    grants=share({k:fuel(w.groups[k].mode,5*state[k]["q"]*n-state[k]["progress"],e) for k,n in divides.items()})
    for k,n in divides.items():
        y,t=state[k],logs[k]
        unit=5*y["q"]
        if rules.staged:
            j=grants[k]*(unit*n-y["progress"])
            done=y["progress"]+j
            births=min(n,floor(done/unit+1e-12))
            y["progress"]=max(0.,done-unit*births)
        else:
            births=floor(grants[k]*n+1e-12)
            j=unit*births
        convert(k,j)
        t["split"]=j
        t["heat"]+=j
        t["births"]=births
        y["n"]+=births
    # Pay to transport a small internal phosphorus buffer.
    requests={}
    for k in sorted(active):
        y=state[k]
        p=max(0.,.1*y["phosphorus"]*y["b"]-y["store"])
        requests[k]=dict(fuel(y["mode"],10*p,e),P=p)
    grants=share(requests)
    for k in requests:
        y,t=state[k],logs[k]
        p=requests[k]["P"]*grants[k]
        convert(k,10*p)
        debit(k,"P",p)
        y["store"]+=p
        t["transport"]=10*p
        t["heat"]+=10*p
        remove(k,w.groups[k].b*(1-exp(-rules.turnover*dt)))
        if y["q"]:
            viable=min(y["n"],floor(2*y["b"]/y["q"]+1e-12))
            t["deaths"]+=y["n"]-viable
            y["n"]=viable
            if not viable:
                die(k,"last_unit")
        excess=max(0.,y["r"]-rules.capacity*y["b"])
        oxidize(k,excess)
        t["spill"]+=excess
        t["heat"]+=e*excess
    # Detritus produced this step is in products, never in stock.
    mineral=burial=0.
    if stock["D"]:
        rate=rules.recycle*wet*min(1.,max(0.,(temperature-250)/38))
        mineral=min(stock["D"]*(1-exp(-rate*dt)),stock["O"])
        consume_detritus(None,mineral)
        debit(None,"O",mineral)
        emit(None,"C",mineral)
        emit(None,"W",mineral)
        for tag in ("","N","P"):
            x=stock["D"+tag]*(1-exp(-rules.burial*dt))
            debit(None,"D"+tag,x)
            emit(None,"Z"+tag,x)
            if not tag:
                burial=x
    unused=stock.pop("J")
    result=Box({r:stock[r]+products[r] for r in SPECIES},
               {k:Group(**v) for k,v in state.items()},w.region,e)
    validate(result)
    heat=fsum(t["heat"] for t in logs.values())+e*mineral
    residual=balance(inventory(w),inventory(result),work,heat,unused)
    for k,t in logs.items():
        g=result.groups[k]
        if abs(t["opening"]+t["growth"]-t["lost"]-g.b)>EPS:
            raise ArithmeticError("Biomass mismatch")
        if abs(t["reserve_in"]+t["charge"]-t["burn"]-t["leak"]-t["spill"]-g.r)>EPS:
            raise ArithmeticError("Reserve mismatch")
        if t["paid"]>t["need"]+EPS:
            raise ArithmeticError("Overpaid")
        t.update(unpaid=max(0.,t["need"]-t["paid"]),live=g.b,phase=g.phase,
                 viable=g.n if g.q else None,reported=floor(g.b/g.q) if g.q else None,
                 fraction=(g.b/g.q)%1 if g.q else None,reserve=g.r,stored_J=e*g.r,
                 structural=.6*(g.b-g.damage),functional=.4*(g.b-g.damage),
                 damaged=g.damage,inactive=g.b if g.phase=="rest" else 0.,
                 active_C=g.b if t["active"] and g.b else 0.,store_P=g.store,
                 wakeable=("none" if not g.b else "active" if g.phase!="rest" else
                           "funded" if g.r*e/2+EPS>=rules.wake*10*g.b else "insufficient"),
                 reason=t["death"] or t["stop"] or t["limit"] or g.phase)
    return result,logs,dict(incoming=work,unused=unused,heat=heat,mineral=mineral,burial=burial,
                            **{"error_"+k:v for k,v in residual.items()})
