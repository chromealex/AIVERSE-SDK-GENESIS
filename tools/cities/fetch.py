"""The rows of Overture around the cities of places.py: raw/<city>-<type>.parquet. fetch.py paris,moscow"""
import pickle,sys,math,time,os
import pyarrow.parquet as pq,pyarrow.fs as fs,pyarrow as pa,pyarrow.compute as pc
from concurrent.futures import ThreadPoolExecutor
from places import CITIES
S=fs.S3FileSystem(anonymous=True,region='us-west-2',connect_timeout=20,request_timeout=60)
COL={'building':['id','geometry','bbox','height','num_floors','min_height','roof_shape','roof_height','class','subtype','facade_color','facade_material','roof_color','is_underground','has_parts','num_floors_underground'],
'building_part':['building_id','geometry','bbox','height','num_floors','min_height','min_floor','roof_shape','roof_height','facade_color','facade_material','roof_color','is_underground'],
'segment':['geometry','bbox','class','subclass','subtype','width_rules','road_flags','rail_flags','road_surface'],
'infrastructure':['geometry','bbox','class','subtype','height'],'land':['geometry','bbox','class','subtype'],'land_use':['geometry','bbox','class','subtype'],'water':['geometry','bbox','class','subtype']}
def box(c):
    la,lo,h=CITIES[c]; a=h/111.2; b=a/math.cos(math.radians(la)); return lo-b,lo+b,la-a,la+a
def get(c,typ):
    o=f'raw/{c}-{typ}.parquet'
    if os.path.exists(o): return
    x0,x1,y0,y1=box(c); g=[r for r in pickle.load(open(f'idx-{typ}.pkl','rb')) if r[2]<x1 and r[3]>x0 and r[4]<y1 and r[5]>y0]
    def one(r):
        for k in range(4):
            try:
                f=pq.ParquetFile(S.open_input_file(r[0])); names=[n for n in COL[typ] if n in f.schema_arrow.names]
                t=f.read_row_group(r[1],columns=names); b=t['bbox'].combine_chunks()
                m=pc.and_(pc.and_(pc.less(b.field('xmin'),x1),pc.greater(b.field('xmax'),x0)),pc.and_(pc.less(b.field('ymin'),y1),pc.greater(b.field('ymax'),y0)))
                return t.filter(m)
            except OSError as e:
                if k==3: raise
    t=time.time()
    with ThreadPoolExecutor(12) as p: ts=list(p.map(one,g))
    T=pa.concat_tables(ts); pq.write_table(T,o); print(c,typ,len(g),len(T),round(time.time()-t,1),flush=True)
os.makedirs('raw',exist_ok=True)
for c in sys.argv[1].split(','):
    for t in COL: get(c,t)
