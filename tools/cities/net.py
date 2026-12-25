# Main roads and railways of the whole Earth out of Overture's segments: lines of six kinds, thinned to about 15 m. net.py PART PARTS
import pickle,sys,time,os,numpy as np,shapely
import pyarrow as pa,pyarrow.parquet as pq,pyarrow.fs as fs,pyarrow.compute as pc
from concurrent.futures import ThreadPoolExecutor
S=fs.S3FileSystem(anonymous=True,region='us-west-2',connect_timeout=20,request_timeout=60)
KIND={'motorway':1,'trunk':2,'primary':3,'secondary':4,'standard_gauge':16,'narrow_gauge':16,'light_rail':16,'monorail':0,'funicular':0}
I=pickle.load(open('idx-segment.pkl','rb')); part,parts=int(sys.argv[1]),int(sys.argv[2]); os.makedirs('net',exist_ok=True); fl=sorted({r[0] for r in I})[part::parts]
def one(r):
    for k in range(5):
        try:
            t=pq.ParquetFile(S.open_input_file(r[0]),pre_buffer=True).read_row_group(r[1],columns=['geometry','class','subtype','subclass','rail_flags']); break
        except OSError:
            if k==4: raise
            time.sleep(1+k)
    c=t['class'].to_pylist(); s=t['subtype'].to_pylist(); u=t['subclass'].to_pylist()
    kind=np.array([0 if (b=='rail' and d in('siding','yard','spur')) or b=='water' or (b=='road' and d=='link' and a not in('motorway','trunk')) else 16 if b=='rail' and a in('unknown','broad_gauge') else KIND.get(a,0) for a,b,d in zip(c,s,u)],np.uint8)
    w=np.flatnonzero(kind); 
    if not len(w): return None
    g=shapely.from_wkb(t['geometry'].combine_chunks().take(pa.array(w)).to_numpy(zero_copy_only=False)); kind=kind[w]
    y=shapely.get_y(shapely.get_point(g,0)); k=np.cos(np.radians(y))
    g=shapely.simplify(g,.00012,preserve_topology=False); xy,ix=shapely.get_coordinates(g,return_index=True)
    return kind,np.bincount(ix,minlength=len(g)).astype(np.int32),np.round(xy*1e6).astype(np.int32)
for p in fl:
    o='net/'+p.split('/')[-1][:10]+'.npz'
    if os.path.exists(o): continue
    t=time.time(); g=[r for r in I if r[0]==p]
    with ThreadPoolExecutor(12) as e: q=[x for x in e.map(one,g) if x]
    np.savez(o,kind=np.concatenate([x[0] for x in q]),n=np.concatenate([x[1] for x in q]),xy=np.concatenate([x[2] for x in q])); print(o,len(g),sum(len(x[0]) for x in q),sum(len(x[2]) for x in q),round(time.time()-t,1),flush=True)
