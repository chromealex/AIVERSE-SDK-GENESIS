"""Read local module pins in memory. Default probe uses two synthetic segments only."""
import copy
import importlib.abc
import importlib.util
import json
from pathlib import Path
import subprocess
import sys
from unittest.mock import patch

sys.path[:0] = [".","tests"]
import audit
from morphospace import q1, traits
from morphospace_geometry import require


class Source(importlib.abc.Loader, importlib.abc.MetaPathFinder):
    def __init__(self,pins):
        self.pins = pins

    def find_spec(self,name,path,target=None):
        if name == "morphospace.r4" or name.startswith("morphospace.r4."):
            return importlib.util.spec_from_loader(name,self,is_package=name=="morphospace.r4")

    def exec_module(self,mod):
        part = mod.__name__.partition("morphospace.r4")[2].strip(".") or "__init__"
        path = "morphospace/r4/"+part+".py"
        blob = subprocess.check_output(["git","show",self.pins[part]+":"+path])
        mod.__file__ = path
        exec(compile(blob,path,"exec"),mod.__dict__)


def observe(v,seed,body,slots,stats):
    from morphospace import r4
    from morphospace.r4 import extract, field, uv
    witness = {}

    def capture(name,func):
        def call(*args,**kwargs):
            result = func(*args,**kwargs)
            witness[name] = copy.deepcopy(result)
            return result
        return call

    before = q1.digest(body)
    with patch.object(extract,"extract",capture("raw",extract.extract)), \
         patch.object(uv,"build",capture("surface",uv.build)):
        data,sidecar = r4.export_active(v,seed,body,slots=slots,stats=stats)
    require(q1.digest(body)==before,"plan drift")
    stats["stage"] = "audit"
    result = audit.validate(data,sidecar,v,seed,body,witness["raw"],witness["surface"],
                            field.prepare(body),field.distance)
    stats["stage"] = "verified"
    return result


def synthetic():
    if "--frozen" in sys.argv:
        from frozen import verify_lock
        pins = verify_lock()
    else:
        pins = json.loads(Path(__file__).with_name("synthetic.json").read_text())
    sys.meta_path.insert(0,Source(pins))
    v = traits.validate(dict(version="morphospace/1",plant=0,cover="cloth"))
    body = dict(parts=[dict(id=k,parent=p,role=r,cover="cloth",color=c,
                            points=[[0,0,0],[0,0,z]],radii=[[.2,.2],[.2,.2]])
                       for k,p,r,c,z in (("x",None,"body",[.1,.2,.3,1],.5),
                                          ("y","x","sensor",[.3,.4,.5,1],-.5))])
    # C6 567cacb synthetic cylinder. Add only required material intent.
    if "--cylinder" in sys.argv:
        body = dict(parts=[dict(id="axis",parent=None,role="body",cover="cloth",
                                points=[[0.,0.,-1.],[0.,0.,1.]],
                                radii=[[1.,1.],[1.,1.]],color=[.5,.5,.5,1.])])
    failures = 0
    for seed in (42,43):
        stats = {}
        try:
            print("synthetic",seed,observe(v,seed,body,None,stats))
        except ValueError as exc:
            failures += 1
            print("synthetic refusal",seed,stats.get("stage"),str(exc))
    return failures


if __name__=="__main__":
    sys.exit(int(bool(synthetic())))
