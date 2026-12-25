# Built-up share from ESA WorldCover: per 3-degree tile a block of 1/240 degree (464 m) shares 0..255
import os,re,sys,time,urllib.request
os.environ.update(GDAL_DISABLE_READDIR_ON_OPEN="EMPTY_DIR",CPL_VSIL_CURL_ALLOWED_EXTENSIONS=".tif",GDAL_HTTP_MAX_RETRY="4",GDAL_HTTP_RETRY_DELAY="1",GDAL_NUM_THREADS="1")
import rasterio,numpy as np
from concurrent.futures import ThreadPoolExecutor
H="https://esa-worldcover.s3.eu-central-1.amazonaws.com/"
keys,t=[], ""
while True:
    p=urllib.request.urlopen(H+"?list-type=2&prefix=v200/2021/map/"+(f"&continuation-token={urllib.request.quote(t,safe='')}" if t else ""),timeout=60).read().decode()
    keys+=[k for k in re.findall(r"<Key>([^<]+)</Key>",p) if k.endswith("_Map.tif")]
    m=re.search(r"<NextContinuationToken>([^<]+)<",p)
    if not m: break
    t=m[1]
os.makedirs("built",exist_ok=True); N=720; S=4     # cells in 3 degrees, samples a cell
def one(k):
    o="built/"+re.search(r"_([NS]\d\d[EW]\d\d\d)_",k)[1]+".npy"
    if os.path.exists(o): return 0
    for _ in range(3):
        try:
            with rasterio.open("/vsicurl/"+H+k) as d: x=d.read(1,out_shape=(N*S,N*S))
            b=(x==50); a=b.reshape(N,S,N,S).mean((1,3)); np.save(o,np.round(a*255).astype(np.uint8)); return 0
        except Exception as e: err=e
    return 1
if len(sys.argv)>1: keys=[k for k in keys if sys.argv[1] in k]
t0=time.time()
with ThreadPoolExecutor(48) as p: print(len(keys),'bad',sum(p.map(one,keys)),time.time()-t0)
