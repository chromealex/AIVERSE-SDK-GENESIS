"""Audit only. Input events must be matched to funding before admission."""


def need(ok,why):
    if not ok:
        raise ValueError(why)


def natural(x):
    return type(x) is int and x>=0


class Lineage:
    def __init__(self,founders):
        need(type(founders) is list and all(natural(u) for u in founders)
             and len(founders)==len(set(founders)),"founders")
        self.depth={u:0 for u in founders}
        self.root={u:u for u in founders}
        self.link={u:None for u in founders}
        self.live=set(founders)
        self.best=founders[0] if founders else None
        self.empty=self.reached=self.after=None
        self.index=self.nb=self.nd=0
        self.total_births=self.total_deaths=self.coexist=0
        self.live_depth=0 if founders else None

    def step(self,x):
        need(type(x) is dict and natural(x.get("index")) and x["index"]==self.index,"window")
        births,deaths=x.get("births"),x.get("deaths")
        need(type(births) is list and type(deaths) is list and all(natural(u) for u in deaths)
             and len(deaths)==len(set(deaths)) and self.live.issuperset(deaths),"deaths")
        surviving=self.live.difference(deaths)
        new={}
        for child in births:
            need(type(child) is dict,"birth")
            u,p=child.get("id"),child.get("parent")
            need(natural(u) and natural(p) and u not in self.link and u not in new and p in surviving,"parent")
            d=self.depth[p]+1
            for k,val in (("depth",d),("founder",self.root[p]),("born",self.index)):
                if k in child:
                    need(natural(child[k]) and child[k]==val,k)
            new[u]=p
        for u,p in new.items():
            self.link[u]=p
            self.depth[u]=self.depth[p]+1
            self.root[u]=self.root[p]
            if self.depth[u]>self.depth[self.best]:
                self.best=u
        self.live=surviving.union(new)
        self.coexist+=int(len({self.root[u] for u in self.live})>=2)
        self.live_depth=max((self.depth[u] for u in self.live),default=None)
        if not self.live and self.empty is None and self.best is not None:
            self.empty=self.index
        if self.reached is None and (self.live_depth or 0)>=1000:
            self.reached=self.index
            self.crossing={u for u in self.live if self.depth[u]>=1000}
        elif self.reached is not None and self.index==self.reached+1:
            self.after=bool(self.crossing & self.live or self.crossing.intersection(new.values()))
        self.nb,self.nd=len(births),len(deaths)
        self.total_births+=self.nb
        self.total_deaths+=self.nd
        self.index+=1

    def report(self):
        path=[]
        u=self.best
        while u is not None:
            path.append(u)
            u=self.link[u]
        return dict(maxDepth=len(path)-1 if path else None,lastLiveDepth=self.live_depth,
                    living=len(self.live),emptyAt=self.empty,reachedAt=self.reached,after1000=self.after,
                    lastBirths=self.nb,lastDeaths=self.nd,witness=path[::-1])


def lineage(founders,windows):
    walk=Lineage(founders)
    for x in windows:
        walk.step(x)
    return walk.report()
