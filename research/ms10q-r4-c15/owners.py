"""Load isolated owner modules by immutable revision without modifying trees."""
from types import ModuleType
import subprocess
import sys
import morphospace

R4="morphospace.r4"
package=ModuleType(R4)
package.__path__=[]
package.__package__=R4
sys.modules[R4]=morphospace.r4=package


def install(name,rev):
    path="morphospace/r4/"+name+".py"
    code=subprocess.check_output(["git","show",rev+":"+path])
    if name=="__init__":
        module=package
    else:
        key=R4+"."+name
        module=ModuleType(key)
        module.__package__=R4
        sys.modules[key]=module
        setattr(package,name,module)
    exec(compile(code,path,"exec"),module.__dict__)
    return module


field=install("field","c4d85e082c7330b2c6a12dafb2de27aa9dd0a215")
union=install("union","e07733912c66c909793f4c527ddfd26bccb855a4")
refine=install("refine","6c0457ca780a09e3365e726ee78cb617ee7deb6c")
tree=install("tree","1fce98fc28f9c8cb5ce74284a2ae5ebcdff40cd0")
extract=install("extract","bc2b27727fcabc67a96a81ec3571750bcfcf3f60")
attribution=install("attribution","1a30c1c5e6715ed628a2d2ef6daa843130738243")
uv=install("uv","029f91d2acc03f94ab2bb0b4d72d0ecf9c28eb19")
rig=install("rig","2e5353238c66167beda14b4dd94b01648e49f2dd")
materials=install("materials","97e4e488cb4ec875c3d638a691251e3610cac67a")
__init__=install("__init__","b8dfa9c59e340b9f83cf07418d48de37f3808f03")
