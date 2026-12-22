import json,time,urllib.request,urllib.error
def get(u):
    t=time.time()
    try:
        with urllib.request.urlopen(urllib.request.Request(u,headers={"User-Agent":"genesis-site traffic snapshot","Accept":"application/json"}),timeout=60) as r: b=r.read(); c=r.status; h=dict(r.headers)
    except urllib.error.HTTPError as e: b=e.read(); c=e.code; h=dict(e.headers)
    except Exception as e: print(u,repr(e)); return None
    print(u,c,len(b),round(time.time()-t,2),{k:v for k,v in h.items() if k.lower() in("access-control-allow-origin","cache-control","retry-after","server") or "rate" in k.lower()},flush=True)
    time.sleep(1.5)
    try: return json.loads(b)
    except Exception: print(b[:300]); return None
B="https://api.adsb.lol"
o=get(B+"/openapi.json") or get(B+"/api/openapi.json")
if o:
    print(json.dumps(o.get("info"))[:1500])
    for p,v in o["paths"].items(): print(p,json.dumps(v)[:400])
for p in ("/v2/point/50/8/250","/v2/point/50/8/1000","/v2/type/B738","/v2/type/A320","/v2/type/A388"):
    j=get(B+p)
    if j:
        a=j.get("ac") or []; print(len(a),{k:v for k,v in j.items() if k!="ac"}); print(json.dumps(a[:2]))
        lat=[x["lat"] for x in a if "lat" in x]; lon=[x["lon"] for x in a if "lon" in x]
        if lat: print(len(lat),min(lat),max(lat),min(lon),max(lon))
for u in ("https://rata.digitraffic.fi/api/v1/train-locations/latest/",):
    j=get(u); print(j if not isinstance(j,list) else (len(j),j[:2]))
