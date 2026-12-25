"""raw/*.parquet -> cells of zoom 14: OUT/<city>/<x>-<y>.bin, the format of examples/planet/Town.h. pack.py cells paris moscow"""
import sys,math,os,struct,collections,json
import numpy as np,shapely,pyarrow.parquet as pq
from shapely import STRtree
from places import CITIES
Z=14; N=1<<Z; Q=32768
USE={k:i for i,ks in enumerate([(),('residential','apartments','dormitory','terrace','semidetached_house'),('house','detached','bungalow','villa','cabin','farm','hut','static_caravan','houseboat','ger'),('commercial','office','civic','government','public','hotel','medical','hospital','library'),('retail','supermarket','kiosk'),('industrial','warehouse','manufacture','factory','hangar','storage_tank','silo','digester','service','transformer_tower'),
 ('religious','church','cathedral','chapel','mosque','temple','synagogue','monastery','shrine','presbytery','wayside_shrine'),('education','school','university','college','kindergarten','entertainment','stadium','sports_hall','sports_centre','grandstand','pavilion','museum','transportation','train_station'),('outbuilding','garage','garages','shed','carport','agricultural','barn','greenhouse','stable','sty','cowshed','boathouse','toilets','guardhouse','parking'),('roof',)]) for k in ks}
ROOF={k:i for i,k in enumerate(['','flat','gabled','hipped','pyramidal','skillion','mansard','dome','onion','round','half_hipped','gambrel','saltbox'])}
STUFF={k:i for i,k in enumerate(['','plaster','brick','concrete','glass','metal','stone','wood'])}; STUFF.update(cement_block=3,timber_framing=1,clay=2,marble=6,sandstone=6)
ROAD={k:i for i,k in enumerate(['','motorway','trunk','primary','secondary','tertiary','residential','unclassified','living_street','service','pedestrian','footway','cycleway','path','steps','track','rail','tram'])}; ROAD.update(unknown=9,bridleway=13)
WIDE=[6,15,14,13,11,9,7,7,5.5,4,6,1.8,2,1.2,2.2,2.6,3.2,2.8]
AREA={'park':1,'grass':1,'garden':1,'village_green':1,'recreation_ground':1,'dog_park':1,'flowerbed':1,'golf_course':1,'meadow':1,'cemetery':1,'grassland':1,'orchard':1,'nature_reserve':0,'wood':2,'forest':2,'scrub':2,'shrubbery':2,
 'pitch':3,'track':4,'playground':4,'pedestrian':5,'plaza':5,'traffic_island':1,'parking':6,'railway':7,'beach':8,'sand':8,'construction':9,'brownfield':9,'landfill':9,'garages':6}
def color(s):
    try: s=s.strip().lstrip('#'); return tuple(int(s[i:i+2],16) for i in (0,2,4)) if len(s)==6 else None
    except Exception: return None
class W:
    def __init__(s): s.b=bytearray()
    def u(s,v):
        v=int(v)
        while v>127: s.b.append(v&127|128); v>>=7
        s.b.append(v)
    def i(s,v): v=int(v); s.u(v*2 if v>=0 else -v*2-1)
    def byte(s,v): s.b.append(int(max(0,min(255,v))))
    def line(s,a,at):
        # a: n x 2 ints of the cell; `at` runs on through the file
        s.u(len(a))
        for x,y in a.tolist(): s.i(x-at[0]); s.i(y-at[1]); at[0],at[1]=x,y
def merc(g):
    c=shapely.get_coordinates(g); la=np.radians(c[:,1])
    return shapely.set_coordinates(g,np.stack([(c[:,0]+180)/360*N,(1-np.arcsinh(np.tan(la))/np.pi)/2*N],1))
def table(c,t): return pq.read_table(f'raw/{c}-{t}.parquet')
def geo(t): return merc(shapely.from_wkb(np.array(t['geometry'].to_pylist(),object)))
def rings(p): return [p.exterior]+list(p.interiors)
def ints(r,x,y,keep=3):
    a=np.round((shapely.get_coordinates(r)-(x,y))*Q).astype(np.int64)
    if len(a)==0: return None
    a=a[np.r_[True,(np.diff(a,axis=0)!=0).any(1)]]
    if keep==3 and len(a)>1 and (a[0]==a[-1]).all(): a=a[:-1]
    return a if len(a)>=keep else None
def flat(g): return [q for q in (g.geoms if hasattr(g,'geoms') else [g]) if q.geom_type=='Polygon' and not q.is_empty] if g is not None else []
def pack(city,out):
    la,lo,h=CITIES[city]; k=h*1000/(40075016.7*math.cos(math.radians(la)))*N; cx=(lo+180)/360*N; cy=(1-math.asinh(math.tan(math.radians(la)))/math.pi)/2*N
    X0,X1,Y0,Y1=math.floor(cx-k),math.ceil(cx+k),math.floor(cy-k),math.ceil(cy+k); metre=N/40075016.7/math.cos(math.radians(la))
    # keep only whole cells that were downloaded for the most part
    cells=[(x,y) for x in range(X0,X1) for y in range(Y0,Y1) if min(x+1,cx+k)-max(x,cx-k)>.6 and min(y+1,cy+k)-max(y,cy-k)>.6]
    box=shapely.box(np.array([c[0] for c in cells]),np.array([c[1] for c in cells]),np.array([c[0]+1 for c in cells]),np.array([c[1]+1 for c in cells])); at={c:i for i,c in enumerate(cells)}
    B=collections.defaultdict(list)
    b=table(city,'building'); p=table(city,'building_part'); gb=geo(b); gp=geo(p); b=b.drop_columns(['geometry','bbox']).to_pylist(); p=p.drop_columns(['geometry','bbox']).to_pylist()
    host={r['id']:r for r in b}; whole={r['id']:g for r,g in zip(b,gb)}; cover=collections.defaultdict(float)
    for r,g in zip(p,gp):
        if not r['is_underground']: cover[r['building_id']]+=g.area
    tall=[0,0]
    def put(r,g,part):
        if r['is_underground']: return
        o=host.get(r['building_id'],r) if part else r
        use=USE.get(o.get('class'),USE.get(o.get('subtype'),0)); hh=r.get('height'); fl=r.get('num_floors')
        if hh is None and fl is None and part: hh,fl=o.get('height'),o.get('num_floors')
        for q in flat(g):
            m=q.representative_point() if not q.is_valid else q.centroid
            c=(math.floor(m.x),math.floor(m.y))
            if c not in at or q.area/metre**2<6: continue
            B[c].append((r,q,part,use,hh,fl)); tall[0]+=1; tall[1]+=(hh is not None)+0.0
    for r,g in zip(b,gb):
        if r['has_parts'] and cover[r['id']]>.6*g.area: continue
        put(r,g,False)
    for r,g in zip(p,gp):
        o=host.get(r['building_id'])
        if o and cover[o['id']]>.6*whole[o['id']].area or (r.get('height') or 0)>0 or r.get('num_floors'): put(r,g,True)
    # streets
    s=table(city,'segment'); gs=geo(s); s=s.drop_columns(['geometry','bbox']).to_pylist(); R=collections.defaultdict(list); tree=STRtree(box); margin=40*metre
    fat=shapely.buffer(box,margin,join_style='mitre'); hit=STRtree(fat)
    for r,g in zip(s,gs):
        t=r['subtype']; c=r['class']
        if t=='water' or c in ('subway','funicular','ferry','monorail'): continue
        kind=ROAD['tram'] if c=='tram' else ROAD['rail'] if t=='rail' else ROAD.get(c or '',9)
        wide=(r['width_rules'] or [{}])[0].get('value') or WIDE[kind]*(.6 if r.get('subclass') in ('link','sidewalk') and kind<11 else 1)
        cuts={0.,1.}; fl=(r['road_flags'] or [])+(r.get('rail_flags') or [])
        for f in fl: cuts|=set(f['between'] or [])
        cuts=sorted(cuts); L=g.length
        for a,e in zip(cuts,cuts[1:]):
            on={v for f in fl if (f['between'] or [0,1])[0]<=a+1e-9 and (f['between'] or [0,1])[1]>=e-1e-9 for v in f['values']}
            if on&{'is_tunnel','is_under_construction','is_abandoned','is_indoor'}: continue
            q=g if (a,e)==(0,1) else shapely.ops.substring(g,a*L,e*L)
            if q.geom_type!='LineString': continue
            bridge='is_bridge' in on; surf=(r.get('road_surface') or [{}])[0].get('value') or ''
            flags=bridge|2*(surf in('gravel','dirt','unpaved'))|4*(surf in('paving_stones',))|8*(r.get('subclass')=='crosswalk')|16*(r.get('subclass')=='link')
            for i in hit.query(q):
                if bridge:  # a deck stays whole, in the cell of its middle
                    m=q.interpolate(.5,normalized=True); part=[q] if box[i].contains(m) else []
                else: z=q.intersection(fat[i]); part=[z] if z.geom_type=='LineString' else [u for u in getattr(z,'geoms',[]) if u.geom_type=='LineString']
                for u in part: R[cells[i]].append((kind,flags,wide,u))
    # ground cover
    A=collections.defaultdict(list); pts=collections.defaultdict(lambda:[[],[],[]])
    def area(g,kind):
        if not g.is_valid: g=shapely.make_valid(g)
        for i in tree.query(g):
            for q in flat(g.intersection(box[i])):
                q=q.simplify(.4*metre)
                for q in flat(q):
                    if q.area/metre**2>12: A[cells[i]].append((kind,q,g.area))
    for t in ('land_use','land','water'):
        T=table(city,t); G=geo(T)
        for c,u,g in zip(T['class'].to_pylist(),T['subtype'].to_pylist(),G):
            if g.geom_type=='Point':
                if t=='land' and c=='tree':
                    e=(math.floor(g.x),math.floor(g.y))
                    if e in at: pts[e][1].append((g.x,g.y))
                continue
            if g.geom_type=='LineString':
                if c=='tree_row':
                    n=max(2,int(g.length/metre/8)); 
                    for v in range(n):
                        m=g.interpolate(v/(n-1),normalized=True); e=(math.floor(m.x),math.floor(m.y))
                        if e in at: pts[e][1].append((m.x,m.y))
                continue
            kind=10 if t=='water' and u!='physical' else AREA.get(c,0)
            if kind: area(g,kind)
    T=table(city,'infrastructure'); G=geo(T)
    for c,g in zip(T['class'].to_pylist(),G):
        if g.geom_type in('Polygon','MultiPolygon'):
            if c in('parking','pier','platform'): area(g,6 if c=='parking' else 5)
            continue
        j={'street_lamp':0,'traffic_signals':2}.get(c)
        if j is None or g.geom_type!='Point': continue
        e=(math.floor(g.x),math.floor(g.y))
        if e in at: pts[e][j].append((g.x,g.y))
    total=0; blobs={}
    for x,y in cells:
        w=W(); w.b+=b'TWN1'; w.byte(Z); w.u(x); w.u(y); p0=[Q//2,Q//2]
        w.u(len(B[x,y]))
        rows=B[x,y]
        def key(t): m=t[1].centroid; return (int((m.y-y)*24),int((m.x-x)*24)*(1 if int((m.y-y)*24)%2 else -1))
        rows.sort(key=key)
        for r,q,part,use,hh,fl in rows:
            rr=[a for a in (ints(e,x,y) for e in rings(q)) if a is not None]
            if not rr or len(rr[0])<3: rr=[]
            fc,rc=color(r.get('facade_color') or ''),color(r.get('roof_color') or ''); mh=r.get('min_height') or 0
            w.byte((hh is not None)|2*(fl is not None)|4*part|8*(mh>0)|16*(fc is not None)|32*(rc is not None)|64*(r.get('roof_height') is not None))
            w.byte(use|ROOF.get(r.get('roof_shape') or '',0)<<4); w.byte(STUFF.get(r.get('facade_material') or '',0))
            if hh is not None: w.u(round(max(hh,0)*10))
            if fl is not None: w.byte(fl)
            if mh>0: w.u(round(mh*10))
            for cc in (fc,rc):
                if cc: w.b+=bytes(cc)
            if r.get('roof_height') is not None: w.byte(r['roof_height']*5)
            w.u(len(rr))
            for a in rr: w.line(a,p0)
        w.u(len(R[x,y]))
        for kind,flags,wide,u in sorted(R[x,y],key=lambda t:-t[0]):
            a=ints(u.simplify(.15*metre),x,y,2); w.byte(kind); w.byte(flags); w.byte(wide*5); w.line(a if a is not None else np.zeros((0,2),int),p0)
        w.u(len(A[x,y]))
        for kind,q,big in sorted(A[x,y],key=lambda t:-t[2]):
            rr=[a for a in (ints(e,x,y) for e in rings(q)) if a is not None]; w.byte(kind); w.u(len(rr))
            for a in rr: w.line(a,p0)
        for l in pts[x,y]:
            w.u(len(l)); a=np.round((np.array(l).reshape(-1,2)-(x,y))*Q).astype(int); a=a[np.lexsort((a[:,0],a[:,1]//1500))]
            for u,v in a.tolist(): w.i(u-p0[0]); w.i(v-p0[1]); p0[0],p0[1]=u,v
        blobs[x,y]=bytes(w.b)
    os.makedirs(f'{out}/{city}',exist_ok=True); import zlib
    for (x,y),d in blobs.items(): z=zlib.compress(d,9); total+=len(z); open(f'{out}/{city}/{x}-{y}.bin','wb').write(z)
    n=sum(map(len,B.values())); info=dict(id=city,lat=la,lon=lo,z=Z,cells=sorted(map(list,cells)),buildings=n,heightKnown=round(sum(t[4] is not None for v in B.values() for t in v)/max(n,1),3),floorsKnown=round(sum(t[4] is not None or t[5] is not None for v in B.values() for t in v)/max(n,1),3))
    print(city,len(cells),'cells',n,'buildings',{k:v for k,v in info.items() if 'Known' in k},'roads',sum(map(len,R.values())),'MB',round(total/1e6,2),flush=True)
    json.dump(info,open(f'{out}/{city}/info.json','w'))
import shapely.ops
if __name__=='__main__':
    for c in sys.argv[2:]: pack(c,sys.argv[1])
