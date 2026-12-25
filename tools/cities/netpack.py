# net/*.npz -> cells/net/<x>-<y>.bin: main roads and railways in tiles of zoom 8, format of Town.h with roads alone.
import numpy as np,shapely,glob,os,sys,time,zlib
from multiprocessing import Pool
t0=time.time(); F=sorted(glob.glob('net/*.npz')); Q=32768; Z=8; N=256
D=[np.load(f) for f in F]; kind=np.concatenate([d['kind'] for d in D]); n=np.concatenate([d['n'] for d in D]).astype(np.int64); xy=np.concatenate([d['xy'] for d in D]).astype(np.float64)/1e6
print(len(kind),'lines',len(xy),'points',round(time.time()-t0),'s',flush=True)
la=np.radians(np.clip(xy[:,1],-85,85)); P=np.stack([(xy[:,0]+180)/360*N,(1-np.arcsinh(np.tan(la))/np.pi)/2*N],1); del xy,la
at=np.r_[0,np.cumsum(n)]; ok=n>1
def ext(f,c): return f.reduceat(P[:,c],at[:-1])
x0,x1,y0,y1=(np.floor(v).astype(int) for v in (ext(np.minimum,0),ext(np.maximum,0),ext(np.minimum,1),ext(np.maximum,1)))
one=ok&(x0==x1)&(y0==y1); i=np.flatnonzero(one); I=[i]; K=[y0[i]*N+x0[i]]
for j in np.flatnonzero(ok&~one):
    for y in range(y0[j],y1[j]+1):
        for x in range(x0[j],x1[j]+1): I.append([j]); K.append([y*N+x])
I=np.concatenate(I); K=np.concatenate(K); o=np.argsort(K,kind='stable'); I=I[o]; K=K[o]; keys,start=np.unique(K,return_index=True); start=np.r_[start,len(K)]; print(len(keys),'tiles',round(time.time()-t0),'s',flush=True)
WIDE={1:12,2:11,3:9,4:8,16:3.2}
def u(b,v):
    while v>127: b.append(v&127|128); v>>=7
    b.append(v)
def z(b,v): u(b,v*2 if v>=0 else -v*2-1)
def tile(k):
    key=int(keys[k]); X,Y=key%N,key//N; ids=I[start[k]:start[k+1]]; b=bytearray(b'TWN1'); b.append(Z); u(b,X); u(b,Y); u(b,0); rows=[]
    lat=np.arctan(np.sinh(np.pi*(1-2*(Y+.5)/N))); tol=28/(40075016.7*np.cos(lat)/N/Q)
    for q in np.unique(kind[ids]):
        s=ids[kind[ids]==q]; c=n[s]; pos=np.repeat(at[s]-np.r_[0,np.cumsum(c)[:-1]],c)+np.arange(c.sum())
        g=shapely.linestrings((P[pos]-(X,Y))*Q,indices=np.repeat(np.arange(len(s)),c)); g=g[~shapely.is_empty(g)]
        g=shapely.line_merge(shapely.multilinestrings(g)); 
        g=shapely.intersection(shapely.simplify(shapely.get_parts(g),tol,preserve_topology=False),shapely.box(0,0,Q,Q)); g=shapely.get_parts(g); g=g[(shapely.get_type_id(g)==1)&(shapely.length(g)>tol*2)]
        # Neighbours follow each other, so the steps between lines stay short.
        m=shapely.get_coordinates(shapely.centroid(g)); 
        for j in np.lexsort((m[:,0],m[:,1]//1500)): rows.append((int(q),np.round(shapely.get_coordinates(g[j])).astype(int)))
    u(b,len(rows)); p=[Q//2,Q//2]; pts=0
    for q,a in rows:
        a=a[np.r_[True,(np.diff(a,axis=0)!=0).any(1)]]; pts+=len(a); b.append(q); b.append(0); b.append(int(WIDE[q]*5)); u(b,len(a))
        for x,y in a.tolist(): z(b,x-p[0]); z(b,y-p[1]); p[0],p[1]=x,y
    b+=bytes(4); d=zlib.compress(bytes(b),9); open(f'cells/net/{X}-{Y}.bin','wb').write(d); return len(d),pts
if __name__=='__main__':
    os.makedirs('cells/net',exist_ok=True)
    with Pool(4) as p: r=p.map(tile,range(len(keys)),chunksize=16)
    r=np.array(r); print('MB',r[:,0].sum()/1e6,'largest',r[:,0].max(),'points M',r[:,1].sum()/1e6,round(time.time()-t0),'s')
