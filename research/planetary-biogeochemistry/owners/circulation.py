"""Scalar face reference, equal-area rows on a sphere. No prescribed currents."""
from math import asin, cos, sin, sqrt, pi, tau, fsum
from transport import ocean, state, parcel, commit, residual, mix_fraction, require, DAY, R

OMEGA = 7.292115e-5
RADIUS = 6371000.
AREA = 4*pi*RADIUS**2/2048


def neighbors(i):
    y,x = divmod(i,64)
    return y*64+(x+1)%64, i-64, y*64+(x-1)%64, i+64


def geometry(i):
    s = 1-(i//64+.5)/16
    length = RADIUS*tau*sqrt(1-s*s)/64
    return s,length,AREA/length


def initial(sdk, mask, h):
    b, bed = {}, {}
    for i,land in enumerate(mask):
        if land:
            continue
        s,_,_ = geometry(i)
        z = h*(1+.2*cos(tau*(i%64)/64))
        bed[i] = z
        t = 8-10.2*abs(s)/(.96875)
        # Liquid-equivalent initial enthalpy. Ice is diagnosed, never assigned.
        b[i] = ocean(1028*z*AREA,t,35+sin(tau*i/64),1. if i%64 == 31 else 0.)
    return b, bed


def velocity(f, ax, ay, drag=1.e-4):
    return ((drag*ax+f*ay)/(drag**2+f*f), (drag*ay-f*ax)/(drag**2+f*f))


def faces(sdk, b, bed, rotation, wind, detailed=True, reverse=False):
    st = {i:state(sdk,x) for i,x in b.items()}
    level = {i:(x["water"]+x["salt"])/(1028*AREA)-bed[i] for i,x in b.items()}
    def head(i,j):
        if j not in b:
            return 0.
        baroclinic = min(bed[i],bed[j])*(st[i]["rho"]-st[j]["rho"])/(2*1028)
        return level[i]-level[j]+(baroclinic if detailed else 0.)
    force = {}
    for i in b:
        s,dx,dy = geometry(i)
        e,n,w,south = neighbors(i)
        force[i] = (9.81*(head(i,e)-head(i,w))/(2*dx),
                    9.81*(head(i,n)-head(i,south))/(2*dy))
    for i in sorted(b,reverse=reverse):
        s,dx,dy = geometry(i)
        for axis,j in enumerate(neighbors(i)[:2]):
            if j not in b:
                continue
            h = min(bed[i],bed[j])
            f = 2*OMEGA*rotation*(s+geometry(j)[0])/2
            ax,ay = [(force[i][k]+force[j][k])/2 for k in (0,1)]
            if axis == 0:
                ax = 9.81*head(i,j)/dx
            else:
                ay = 9.81*head(i,j)/((dy+geometry(j)[2])/2)
            ax += wind/(1028*h)
            u = velocity(f,ax,ay)[axis]
            width = dy if axis == 0 else RADIUS*tau/64*sqrt(1-(s+1/32)**2)
            yield i,j,axis,u,u*h*width*1028


def step(sdk,b,bed,rot,wind,dt,detailed=True,reverse=False):
    packets = []
    vectors = {i:[0.,0.] for i in b}
    gross = 0.
    for i,j,axis,u,flux in faces(sdk,b,bed,rot,wind,detailed,reverse):
        donor,target = (i,j) if flux >= 0 else (j,i)
        vectors[i][axis] += u/2
        vectors[j][axis] += u/2
        gross += abs(flux)*dt
        packets.append(("face",donor,target,parcel(b[donor],state(sdk,b[donor]),abs(flux)*dt)))
    # Each face already checked its own parcel. The combined debit must
    # exclude ice as well, even with multiple receiving neighbours.
    check_liquid(sdk, b, packets)
    return commit(b,packets),vectors,gross


def check_liquid(sdk, b, packets):
    demand = {}
    for _,src,_,p in packets:
        demand.setdefault(src,[]).append(p["water"])
    for src, amounts in demand.items():
        require(fsum(amounts) <= state(sdk,b[src])["liquid_kg"], "ice unavailable")


def linked(mask):
    wet = {i for i,k in enumerate(mask) if not k}
    sizes = []
    while wet:
        todo, count = [wet.pop()], 0
        while todo:
            count += 1
            for j in neighbors(todo.pop()):
                if j in wet:
                    todo.append(j)
                    wet.remove(j)
        sizes.append(count)
    return sizes


def maps(sdk, put):
    land = [(sdk.lib.row(y)>>x)&1 for y in range(32) for x in range(64)]
    wall = [i%64 in (0,32) for i in range(2048)]
    gate = wall.copy()
    gate[16*64+32] = False
    oceanic = [False]*2048
    block = [18 <= i%64 < 46 and 5 <= i//64 < 27 for i in range(2048)]
    require(len(linked(wall)) == 2 and len(linked(gate)) == 1, "strait")
    scenarios = [(f"B{k}",land,100,r,.05,True) for k,r in enumerate((0,.1,1,4,-1),1)]
    scenarios += [("B6",oceanic,100,1,.05,True),("B7",block,100,1,.05,True),
                  ("B8",wall,100,1,.05,True),("B9",gate,100,1,.05,True),
                  ("B10a",land,50,1,.05,True),("B10b",land,200,1,.05,True),
                  ("noWind",land,100,1,0.,True),("barotropic",land,100,1,.05,False),
                  ("rest",land,100,1,0.,False)]
    for name, mask, depth, rot, stress, full in scenarios:
        base, bed = initial(sdk,mask,depth)
        b, transport, peak = base,0.,0.
        for t in range(4):
            new,uv,q = step(sdk,b,bed,rot,stress,3600,full)
            if name == "B3" and t == 0:
                require(new == step(sdk,b,bed,rot,stress,3600,full,True)[0], "edge order")
            peak = max(peak,max(residual(base,new).values()))
            b,transport = new,transport+q
        v = [sqrt(x*x+y*y) for x,y in uv.values()]
        put("basins",case=name, wet=len(b), components=len(linked(mask)), depth_m=depth,
            omega_ratio=rot, stress_Pa=stress, density=full, mean_m_s=fsum(v)/len(v),
            peak_m_s=max(v), gross_kg=transport, max_rel=peak,
            tag_east=fsum(x["tag"] for i,x in b.items() if i%64>32))
        require(peak<=1e-10,"grid residual")
        if name == "rest":
            require(max(v)<1e-10,"still water")
        if name == "B3":
            for i,box in sorted(b.items()):
                z = state(sdk,box)
                put("fields",cell=i,y=i//64,x=i%64,t_s=14400,T_C=z["T"],SP=z["SP"],
                    ice_kg_m2=z["ice_kg"]/AREA,east_m_s=uv[i][0],north_m_s=uv[i][1],
                    density=z["eos"],DIC_mol=box["DIC"])
    return land


def advection(put):
    for shift in (0.,.5):
        old = None
        for n in (8,16,32,64):
            start = [2+sin(tau*(j+.5+shift)/n) for j in range(n)]
            x = start
            for _ in range(4*n):
                x = [.75*t+.25*x[j-1] for j,t in enumerate(x)]
            e = [abs(a-b) for a,b in zip(start,x)]
            l1 = fsum(e)/n
            put("mesh",n=n,shift=shift,L1=l1,Linf=max(e),sum_error=abs(fsum(x)-fsum(start)),
                decreases=old is None or l1<old)
            require(min(x)>0 and abs(fsum(x)-fsum(start)) < 1e-10, "advection budget")
            old = l1


def layers(sdk, put):
    for cap in ("stable","salty_cold","fresh"):
        for n in (1,2,5):
            for K in (1e-5,1e-3):
                dz = 100/n
                # Integrate the same two piecewise-constant halves over each cell.
                top_t,top_sp = {"stable":(8,35),"salty_cold":(1,36),"fresh":(1,33)}[cap]
                boxes = {}
                for i in range(n):
                    w = max(0.,min(1., n/2-i))
                    boxes[i] = ocean(1028*dz,4+w*(top_t-4),35+w*(top_sp-35),w*dz)
                start = boxes
                inversions = 0
                for tick in range(24):
                    st = [state(sdk,x) for x in boxes.values()]
                    changes = []
                    for i in range(n-1):
                        unstable = st[i]["rho"]>st[i+1]["rho"]
                        inversions += unstable
                        frac = .25 if unstable else mix_fraction(K,3600,dz)
                        m = 1028*dz*frac
                        for j,k in ((i,i+1),(i+1,i)):
                            changes.append(("vertical",j,k,parcel(boxes[j],st[j],m)))
                    boxes = commit(boxes,changes)
                for i,x in boxes.items():
                    z = state(sdk,x)
                    put("vertical",case=cap,n=n,K_m2_s=K,layer=i,z_m=(i+.5)*dz,
                        P_Pa=101325+9.81*1028*(i+.5)*dz,volume_m3=z["liquidSolutionKg"]/z["rho"],
                        solution_kg=z["liquidSolutionKg"],salt_kg=x["salt"],T_C=z["T"],SP=z["SP"],
                        rho=z["rho"],H_J=x["H"],phase=z["phase"],DIC_mol=x["DIC"],tag=x["tag"],
                        inversions=inversions,residual=max(residual(start,boxes).values()))
