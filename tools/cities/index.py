"""Boxes of the row groups of Overture's files: which parts of terabytes are worth asking. index.py buildings/building transportation/segment ..."""
import pyarrow.parquet as pq,pyarrow.fs as fs,sys,time,pickle
from concurrent.futures import ThreadPoolExecutor
S=fs.S3FileSystem(anonymous=True,region='us-west-2',connect_timeout=20,request_timeout=60)
def index(theme,typ):
    root=f'overturemaps-us-west-2/release/2026-12-16.0/theme={theme}/type={typ}/'
    fl=[f for f in S.get_file_info(fs.FileSelector(root)) if f.path.endswith('.parquet')]
    def one(f):
        for k in range(4):
            try: m=pq.ParquetFile(S.open_input_file(f.path)).metadata; break
            except Exception as e:
                if k==3: raise
        r=[]
        n=[m.schema.column(i).path for i in range(m.num_columns)]
        c=[n.index('bbox.'+q) for q in ('xmin','xmax','ymin','ymax')]
        for g in range(m.num_row_groups):
            s=[m.row_group(g).column(i).statistics for i in c]
            r.append((f.path,g,s[0].min,s[1].max,s[2].min,s[3].max,m.row_group(g).num_rows))
        return r
    t=time.time()
    with ThreadPoolExecutor(32) as p: out=[x for r in p.map(one,fl) for x in r]
    print(theme,typ,len(fl),sum(f.size for f in fl)/1e9,len(out),time.time()-t,flush=True); pickle.dump(out,open(f'idx-{typ}.pkl','wb'))
for a in sys.argv[1:]: index(*a.split('/'))
