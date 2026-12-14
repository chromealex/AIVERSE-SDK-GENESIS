from audit import *
import tempfile, contextlib

EARLY={"field":"7abcc3ba93534bb20768c7809ca859dbc6ba7fed",
       "contacts":"5c26b99337bec28ab9bbeb1a44c3f8051b2883e5",
       "union":"c32e170928d0958d89f301014850a8e201a5ffe8"}
PEER="3cc79fe14e400c187dbbbdd7e5472ea4fb982bdc"
FINAL="f6d79d04f5bb104538ab257f2ff940666d81a756"
T="research/ms10q-r42-c17/"


@contextlib.contextmanager
def stage(pin=None):
    rows=sources()
    root=Path(os.environ["BUILD_ROOT"]).resolve()
    need(not root.is_relative_to(ROOT),"external")
    with tempfile.TemporaryDirectory(dir=root) as temp:
        dest=Path(temp)
        (dest/"r4").mkdir()
        path=M+"contacts.py"
        (dest/"legacy.py").write_bytes(blob(rows[path][0],path))
        if pin:
            info=freeze(pin)
            need(info.get("freeze")==pin,"not frozen")
            rows.update(info["patches"])
        else:
            for name,rev in EARLY.items():
                path=M+name+".py"
                rows[path]=(rev,sha(blob(rev,path)))
        src={}
        for path,(rev,sig) in rows.items():
            f=Path(path).name
            if path.startswith(M):
                target=dest/"r4"/f
                src[f]=sig
            elif f in ("trial.py","morphospace_sections_s11.py","morphospace_boundary.py"):
                target=dest/f
            else:
                continue
            data=blob(rev,path)
            need(sha(data)==sig,"overlay mismatch")
            target.write_bytes(data)
        for f in ("certificates.py","replay.py"):
            (dest/f).write_bytes(blob(FINAL if pin else PEER,T+f))
        if pin:
            (dest/"schedule41.py").write_bytes((dest/"legacy.py").read_bytes())
            (dest/"adapter.py").write_bytes(blob("aa25e6c98dd0adc83e282545bee916d79f97bdba",T+"probe.py"))
            (dest/"independent25.py").write_bytes(blob("2fd36ebd271af55367b927db0d2042a9772b99e2","research/ms10q-r42-c25/proof.py"))
            for folder,f in [(D,"six.py"),("research/ms10q-r4-c17/","matrix.py")]:
                (dest/f).write_bytes(blob(C17,folder+f))
        need(not git("diff","--name-only",SDK,"HEAD","--","tests","src","research/ms10q-package",
                 "morphospace",":(exclude)morphospace/r4"),"SDK changed")
        lock=dest/"lock.json"
        lock.write_text(json.dumps(dict(freeze=pin,sources=src)))
        os.environ["R4_LOCK"]=str(lock)
        sys.path[:0]=[temp,str(ROOT),str(ROOT/"tests"),str(ROOT/"research/ms10q-package")]
        import morphospace as m
        m.__path__.insert(0,temp)
        os.chdir(ROOT)
        yield m


def cylinders():
    from morphospace.r4 import field,contacts,union
    import proof,legacy,replay
    def part(i,x):
        return dict(id=i,parent=None if i=="a" else "a",points=[[x,0.,0.],[x,0.,1.]],
                    radii=[[.5,.5]]*2,color=[1.]*4)
    rows=[]
    for offset in (.5,1.,2.):
        plan=dict(parts=[part("a",0.),part("b",offset)])
        ps=field.prepare(plan)
        owners=("a","b")
        r=contacts.prepare(ps)(owners)
        need(r["kind"]==cylinder((0,0,0,1,.5),(offset,0,0,1,.5)),"analytic")
        proof.verify(ps,owners,r,legacy,field)
        valid=admit(r["kind"])
        if valid:
            union.checked(plan,ps)
        else:
            rejected(union.checked,plan,ps)
        bad=dict(r,proof=dict(r["proof"],sha256="0"*64))
        rejected(proof.verify,ps,owners,bad,legacy,field)
        rejected(contacts.verify,ps,owners,bad)
        rejected(proof.verify,ps,owners,dict(r,kind="overlap" if offset==1 else "unknown"),legacy,field)
        peer=replay.replay(field,legacy,ps,owners)
        rows.append(dict(exact=r["kind"],admitted=valid,c17=peer["kind"],same=digest(peer)==digest(r)))
    return rows


if __name__=="__main__":
    with stage(*sys.argv[1:]):
        print(json.dumps(cylinders(),sort_keys=True,indent=2))
