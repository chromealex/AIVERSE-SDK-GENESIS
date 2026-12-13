"""Independent streaming reader. No SDK imports or writes to simulation."""
import hashlib
import json
import sys
import packets

KEYS = [f"v19p{i:02}" for i in (*range(4), *range(40,44))]
ARMS = "baseline metabolism competition reproduction lifecycle environment joint".split()
ZERO = dict(bias=0, share=0, tag=0)


def need(ok, reason):
    if not ok:
        raise ValueError(reason)


def match(row, **expected):
    for k,v in expected.items():
        need(row[k] == v and type(row[k]) == type(v), k)


def unique(items):
    result = dict(items)
    need(len(items) == len(result), "duplicate field")
    return result


def invalid(_):
    raise ValueError("not integer")


def decode(line):
    return json.loads(line, object_pairs_hook=unique, parse_float=invalid,
                      parse_constant=invalid)


class History:
    def __init__(self):
        self.live = {0:0,1:0}
        self.peak = self.last = self.total = self.deaths = 0
        self.empty = self.hit = None
        self.branch = set()
        self.grew = False
        self.persistence = "insufficient"

    def close(self, t, links, dead):
        old = self.live.copy()
        need(set(dead) <= old.keys(), "unknown death")
        for p in dead:
            del self.live[p]
        self.deaths += len(dead)
        for child,p in links:
            need(p in old and p not in dead and child not in old and
                 child not in self.live, "parent")
            self.live[child] = old[p]+1
            self.total += 1
            self.last = t
            if p in self.branch:
                self.branch.add(child)
                self.grew = True
        self.level = max(self.live.values(), default=-1)
        self.peak = max(self.peak,self.level)
        if not self.live and self.empty is None:
            self.empty = t
        if self.level >= 1000 and self.hit is None:
            self.hit = t
            self.branch = {p for p,d in self.live.items() if d >= 1000}
        if self.hit and t <= self.hit+96:
            self.branch.intersection_update(self.live)
            if not self.branch:
                self.persistence = "fail"
            elif t == self.hit+96:
                self.persistence = "pass" if self.grew else "fail"

    def report(self,t):
        return dict(maxDepth=self.peak,liveDepth=self.level,alive=len(self.live),
                    births=self.total,deaths=self.deaths,lastBirth=self.last,
                    emptyAt=self.empty,reachedAt=self.hit,
                    reach="pass" if self.hit else "fail",after96=self.persistence,
                    pause96=bool(self.live) and t-self.last>=96)


def lots(items):
    need([x["id"] for x in items]==list(range(16)), "lot identity")
    return [(x["pool"],x["owner"]) for x in items]


def check(lines,key,arm,windows=2048,budget=None):
    need(key in KEYS and arm in ARMS, "scope")
    h = History()
    initial = windows*40 if budget is None else budget
    solar,chem,heat,spill = initial,960,0,0
    stock = [("bound",0),("bound",1)]+[("free",-1)]*14
    nodes = [dict(id=i,energy_J=50,born=-1,parent=-1,founder=i,depth=0,
                  sleep=False,bits=ZERO) for i in (0,1)]
    life = [dict(id=i,age=0,damage=0,patch=i) for i in (0,1)]
    prev = None
    run = f"C21-{key}-{arm}-16-{windows}-900-{initial}-960"
    coexist = 0
    steps = 0
    summary = False
    digest = hashlib.sha256()
    for line in lines:
        need(not summary, "trailing")
        digest.update(line)
        s = decode(line)
        match(s,schema="core21/1",runId=run,pairId=key,variant=arm,step_s=900)
        if s["type"]=="summary":
            need(steps==windows,"early summary")
            match(s,windows=windows,heat_J=heat,spill_J=spill,firstExtinct=h.empty or 0,
                  massResidual_mg=0,energyResidual_J=0,coexist=coexist,
                  solarRemaining_J=solar,chemicalRemaining_J=chem,extinct=not nodes,
                  **{k:h.report(steps)[k] for k in
                     ("maxDepth","liveDepth","births","deaths","alive","lastBirth")})
            summary = True
            continue
        i = steps
        need(i<windows,"overflow")
        match(s,type="step",pairId=key,variant=arm,index=i,begin_s=i*900,end_s=(i+1)*900,
              nodes=nodes,life=life)
        need(lots(s["lots"])==stock and (prev is None or prev==s["lots"]), "opening")
        light = min(80,solar) if i%16<8 else 0
        match(s,light_J=light,chemical_J=min(20,chem))
        patches = s["patches_J"]
        need(len(patches)==2 and sum(patches)==light and
             all(x>=0 and x%10==0 for x in patches),"patches")
        need(len(s["rows"])==len(nodes),"rows")
        packets.geography(s)
        following,ages,links,dead = {},{},[],set()
        newstock = [("free",-1) if p=="waste" else (p,n) for p,n in stock]
        tickets = []
        used = [0,0]
        fuel = waste = 0
        for rank,(n,a,r) in enumerate(zip(nodes,life,s["rows"])):
            p,e = n["id"],n["energy_J"]
            match(r,id=p)
            asleep,died = r["sleep"],r["dead"]
            need(type(asleep)==type(died)==bool and r["patch"] in (0,1),"flags")
            u,paid = r["upkeep_J"],r["paid_J"]
            floor = u+int(asleep!=n["sleep"])
            need(1<=u<=10 and min(e,floor)<=paid<=e and
                 (not died or paid==e) and (died or e>=floor),"fees")
            match(r,paid_J=min(e,floor),dead=e<floor)
            lifecycle = arm in ("joint","lifecycle")
            damage = min(100,a["damage"]+int(not n["sleep"])) if lifecycle else 0
            rest = lifecycle and light<10 and chem<10 and (e<=8 or damage>=50)
            match(r,sleep=rest,damage=damage)
            need(0<=r["damage"]<=100,"damage")
            discount = n["bits"]["bias"] if arm in ("joint","metabolism") else 0
            match(r,upkeep_J=1 if asleep else 4-discount)
            x,y = r["light"],r["chemical"]
            need(min(x,y)>=0 and x+y<=r["demand"]<=4 and
                 (not (asleep or died) or r["demand"]==0),"packets")
            used[r["patch"]] += 10*x
            fuel += 10*y
            child,lot = r["child"],r["lot"]
            cost,gift,threshold = r["cost_J"],r["child_J"],r["threshold_J"]
            need(1<=gift<=cost<=threshold<=100,"tariff")
            extra = (n["bits"]["bias"]+n["bits"]["share"]
                     if arm in ("joint","reproduction") else 0)
            match(r,cost_J=20+extra,child_J=14,threshold_J=45+extra)
            draw = hashlib.sha256(f"C21/{key}/{i}/{p}/birth".encode()).hexdigest()
            if not (asleep or died) and draw[0]<'8' and e>=threshold and e-paid>=cost:
                tickets.append((draw,p))
            if child!=-1:
                need(not (asleep or died) and draw[0]<'8' and e>=threshold and
                     e-paid>=cost and child==2+16*i+rank, "unfunded birth")
                need(0<=lot<16 and stock[lot]==newstock[lot]==("free",-1),"lot debit")
                newstock[lot] = ("bound",child)
                bits = r["bits"]
                need(set(bits)==set(ZERO) and all(v in (0,1) for v in bits.values()),"bits")
                for label,b in bits.items():
                    raw = hashlib.sha256(f"C21/{key}/{i}/{p}/{label}".encode()).digest()
                    flip = arm in ("joint","metabolism") and raw[0]<32
                    need(b==n["bits"][label]^flip,"inheritance")
                links.append(dict(id=child,parent=p,depth=h.live[p]+1,born=i,
                                  founder=n["founder"],bits=bits))
                following[child] = dict(links[-1],energy_J=gift,sleep=False)
                ages[child] = dict(id=child,age=0,damage=0,patch=r["patch"])
            else:
                need(lot==-1,"unpaired")
                cost = gift = 0
            credit = 8*x+6*y
            close = e-paid-cost+credit
            delta = paid+2*x+4*y+cost-gift
            match(r,credit_J=credit,debit_J=paid+cost,close_J=close,heat_J=delta)
            need(0<=close<=100 and e-paid+credit<=100,"cap")
            waste += delta
            if died:
                dead.add(p)
                newstock[stock.index(("bound",p))] = ("waste",-1)
            else:
                following[p] = dict(n,energy_J=close,sleep=asleep)
                ages[p] = dict(id=p,age=a["age"]+1,damage=r["damage"],patch=r["patch"])
        packets.verify(s)
        if arm in ("joint","reproduction"):
            tickets.sort()
        available = [j for j,(pool,_) in enumerate(stock) if pool=="free"]
        need({p:j for (_,p),j in zip(tickets,available)}==
             {r["id"]:r["lot"] for r in s["rows"] if r["lot"]!=-1},"reservation")
        need(sum(used)<=light and fuel<=min(20,chem),"overdraft")
        if arm in ("competition","environment","joint"):
            need(all(a<=b for a,b in zip(used,patches)),"patch overdraft")
        solar -= light
        chem -= fuel
        heat += waste
        spill += light-sum(used)
        nodes = [following[p] for p in sorted(following)]
        life = [ages[p] for p in sorted(ages)]
        steps += 1
        h.close(steps,[(b["id"],b["parent"]) for b in links],dead)
        coexist += int(len({n["founder"] for n in nodes})==2)
        match(s,coexist=coexist,extinct=not nodes,births=links,closing=nodes,closingLife=life,solarUsed_J=sum(used),
              chemicalUsed_J=fuel,heat_J=waste,spill_J=light-sum(used),
              solarRemaining_J=solar,chemicalRemaining_J=chem,maxDepth=h.peak,liveDepth=h.level)
        prev = s["closingLots"]
        need(lots(prev)==newstock,"mass")
        for j,(old,new) in enumerate(zip(stock,newstock)):
            cause = s["lots"][j]["cause"]
            need(bool(cause) and (i or cause==f"opening/m{j}"),"cause")
            if old!=new:
                event = dict(free="release",bound="bind",waste="death")[new[0]]
                actor = old[1] if event=="death" else new[1]
                cause = f"C12/{key}/{arm}/{i}/m{j}/{event}/{actor}"
            match(prev[j],cause=cause)
        stock = newstock
        need(heat+spill+solar+chem+sum(n["energy_J"] for n in nodes)==initial+1060,"J")
    if not summary:
        return dict(audit="insufficient",reason="missing summary")
    result = h.report(steps)
    if windows<2048 and not h.hit:
        result["reach"] = "insufficient"
    return dict(audit="pass",pairId=key,variant=arm,windows=steps,heat_J=heat,
                spill_J=spill,chemicalRemaining_J=chem,coexist=coexist,sha256=digest.hexdigest(),**result)


def audit(*args):
    try:
        return check(*args)
    except (ValueError,TypeError,KeyError,IndexError,AttributeError) as err:
        return dict(audit="fail",reason=str(err)[:80])


if __name__=="__main__":
    result = audit(sys.stdin.buffer,*sys.argv[1:])
    print(json.dumps(result))
    sys.exit({"pass":0,"fail":1,"insufficient":2}[result["audit"]])
