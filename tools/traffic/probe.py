import json,urllib.request
o=json.load(urllib.request.urlopen(urllib.request.Request("https://api.adsb.lol/api/openapi.json",headers={"User-Agent":"genesis-site traffic snapshot"}),timeout=60))
for l in o["info"]["description"].split("\n"): print("|",l)
print({k:v for k,v in o["info"].items() if k!="description"}); print(o.get("components",{}).get("securitySchemes"),o.get("components",{}).get("responses"))
r=urllib.request.urlopen(urllib.request.Request("https://rata.digitraffic.fi/api/v1/train-locations/latest/",headers={"Accept-Encoding":"gzip","Digitraffic-User":"genesis-site","Origin":"https://example.org"}),timeout=60)
import gzip; b=r.read(); j=json.loads(gzip.decompress(b)); print(dict(r.headers)); print(len(b),len(j),j[:3])
