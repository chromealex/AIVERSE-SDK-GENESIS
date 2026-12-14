"""Synthetic-only integration of the registered R4 calls, without native SDK."""
from check import module, geometry, c10, textures, subprocess
import morphospace.r4 as path

pins={
    "extract":"4afe84fc36a34ee0c7b4b9b8e7b490768a1e16b5",
    "materials":"465e66387ea32b19ec4be678d00c90236fd41298",
    "attribution":"1a30c1c5e6715ed628a2d2ef6daa843130738243",
    "rig":"2e5353238c66167beda14b4dd94b01648e49f2dd",
    "tree":"1fce98fc28f9c8cb5ce74284a2ae5ebcdff40cd0",
    "refine":"6c0457ca780a09e3365e726ee78cb617ee7deb6c",
    "field":"c4d85e082c7330b2c6a12dafb2de27aa9dd0a215",
    "union":"e07733912c66c909793f4c527ddfd26bccb855a4",
}
for name,pin in pins.items():
    module(name,pin)
source="morphospace/r4/__init__.py"
code=subprocess.check_output(["git","show","b8dfa9c59e340b9f83cf07418d48de37f3808f03:"+source])
exec(compile(code,source,"exec"),path.__dict__)

plan={"parts":[dict(id="a0",parent=None,points=[[0.,0.,-.7],[0.,0.,.7]],
                    radii=[[.4,.4]]*2,role="body",cover="skin",color=[1.]*4)]}
vector={"version":"morphospace/1","plant":0,"cover":"skin"}
for seed in (42,43):
    stats={}
    try:
        data,meta=path.export_active(vector,seed,plan,stats=stats)
        stats["stage"]="geometry"
        g=geometry.validate(data)
        stats["stage"]="materials"
        c10.validate(data,plan,meta,expected=c10.expectations(plan,seed,textures.build))
        print(seed,"decoded",g["triangles"],meta["sha256"])
    except ValueError as exc:
        print(seed,"refused",stats["stage"],str(exc))
