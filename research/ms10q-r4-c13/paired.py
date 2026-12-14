"""Staged C23 interface checks. Only a locked candidate may see real inputs."""
from audit import *
import tempfile,importlib,contextlib
from inputs import m,jobs
from controls import config_check

NAMES=("__init__","tree","refine","field","union","extract","attribution","materials","uv","rig")


@contextlib.contextmanager
def stage(pins):
    need(set(pins) in (set(NAMES),set(NAMES)|{"contacts"}),"module set")
    root=Path(os.environ["BUILD_ROOT"]).resolve()
    need(not root.is_relative_to(ROOT),"external")
    with tempfile.TemporaryDirectory(dir=root) as folder:
        d=Path(folder)
        (d/"r4").mkdir()
        for name,sha in pins.items():
            f="r4/"+name+".py"
            (d/f).write_bytes(blob(sha,"morphospace/"+f))
        (d/"morphospace_sections_s11.py").write_bytes(blob(S11,"research/ms10q-r3-c4/morphospace_sections_s11.py"))
        sys.path[:0]=[folder,str(ROOT/"tests"),str(ROOT/S)]
        m.__path__.insert(0,folder)
        try:
            yield importlib.import_module("morphospace.r4")
        finally:
            m.__path__.remove(folder)
            del sys.path[:3]


def synthetic():
    pins=json.loads(Path(__file__).with_name("synthetic-pins.json").read_text())
    with stage(pins) as r4:
        from morphospace.r4 import field,union

        plan=dict(parts=[dict(id="p",parent=None,points=[[0.,0.,0.],[0.,0.,1.]],
                              radii=[[.25,.25],[.25,.25]],color=[.5,.5,.5,1.])])
        h=m.q1.digest(plan)
        primitives=field.prepare(plan)
        config_check(r4.config(primitives))
        sample=union.prepare(primitives)
        need(sample((0.,0.,.5))[0]<0<sample((1.,0.,.5))[0],"sign")
        results=[]
        for _ in range(2):
            stats={}
            try:
                mesh=r4.build(plan,stats=stats)
            except ValueError as exc:
                stats.update(refused=str(exc).split()[0])
            else:
                need(set(mesh["faceParts"])=={"p"},"identity")
                stats.update(surface=m.q1.digest(mesh))
            need(m.q1.digest(plan)==h,"plan changed")
            results.append(stats)
        need(results[0]==results[1],"replay")
        return results[0]


if __name__=="__main__":
    print(json.dumps(synthetic(),sort_keys=True))
