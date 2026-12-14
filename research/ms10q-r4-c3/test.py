"""Private in-memory replay. No images, identifiers or raw exceptions in output."""
import base64
from collections import Counter
import json
import os
import struct
import subprocess
import sys

import morphospace as m
from morphospace import textures
import replay


def cases(mode,engine):
    if engine=="frozen":
        from trial import cases as registered
        from morphospace import relative,relative_snapshot,events
        from unittest.mock import patch
        original=relative.prepare
        packets=[]
        def prepare(a,b,seed):
            snap=relative_snapshot.snapshot(a,b,events.TICKS//2,seed,mode)
            v=snap["vector"]
            packets.append(snap)
            return original(v["a"],v["b"],snap["seed"])
        with patch.object(relative,"prepare",prepare):
            jobs=list(registered())
        assert len(jobs)==6 and len(packets)==4
        for v,seed,plan,slots,_ in jobs:
            if slots is None:
                v=m.snapshot(v,seed,mode)["vector"]
                assert plan==m.plan(v,seed)
            yield v,seed,plan,slots
        return
    if engine=="analytic":
        for seed in (42,43):
            v=dict(version="morphospace/1",plant=0,cover="skin")
            snap=m.snapshot(v,seed,mode)
            plan={"parts":[dict(id="a0",parent=None,points=[[0.,0.,-.7],[0.,0.,.7]],
                        radii=[[.4,.4]]*2,role="body",cover="skin",color=[1.]*4)]}
            yield snap["vector"],seed,plan,None
        return
    if engine=="bicone":
        from fixture5 import fixture
        for seed in (42,43):
            for shared in (False,True):
                body,surface,_=fixture(shared)
                v=dict(m.traits.defaults(),cover="scales")
                yield m.snapshot(v,seed,mode)["vector"],seed,body,surface
        return
    for seed in (42,43):
        for cover in ("smooth","bark"):
            vector = dict(version="morphospace/1",plant=0,head=0,neck=0,tail=0,
                          sensorSize=0,cover=cover)
            snap = m.snapshot(vector,seed,mode)
            v = snap["vector"]
            yield v,seed,m.plan(v,seed),None


def worker(engine,mode):
    if engine in ("r4","analytic","frozen"):
        from morphospace import r4
    for v,seed,plan,slots in cases(mode,engine):
        stats = {}
        digest = m.q1.digest(plan)
        try:
            if engine=="bicone":
                from morphospace import covers,glb
                from morphospace.r4 import rig,uv,materials
                surface=slots
                skin=rig.build(plan,surface)
                assert uv.check_skin(surface,skin)>0
                fields=covers.resolve(v,plan)
                pbr=materials.build(plan,surface,fields,seed)
                raw=glb.export(surface,skin,pbr)
                audit=m.q1.bind(raw,plan,surface,pbr)
            elif engine in ("r4","analytic","frozen"):
                raw,audit = r4.export_active(v,seed,plan,slots=slots,stats=stats)
            else:
                raw,audit = m.q1.export_active(v,seed,plan,slots=slots)
        except ValueError as exc:
            result = dict(stage=stats.get("stage","q1"),reason=str(exc),digest=digest)
        else:
            result = dict(data=base64.b64encode(raw).decode(),audit=audit,plan=plan,
                          seed=seed,digest=digest)
        assert m.q1.digest(plan) == digest
        print(json.dumps(result,separators=(",",":"),allow_nan=False),flush=True)


def controls(raw,plan,audit,seed):
    size = struct.unpack_from("<I",raw,12)[0]
    doc = json.loads(raw[20:20+size])
    binary = bytearray(raw[28+size:])
    original = replay.inspect(raw,plan,audit,seed)

    def pack():
        text = json.dumps(doc,sort_keys=True,separators=(",",":")).encode()
        text += b" "*(-len(text)%4)
        return (struct.pack("<4s4I",b"glTF",2,28+len(text)+len(binary),len(text),0x4e4f534a)
                +text+struct.pack("<2I",len(binary),0x004e4942)+binary)

    def reject(s=seed):
        data = pack()
        try:
            replay.inspect(data,plan,dict(audit,sha256=replay.gate.digest(data)),s)
        except ValueError:
            return
        raise AssertionError("missed rejection")

    def isolate(layer):
        diff = replay.compare(original,replay.layers(pack(),audit))
        assert {k for k in diff if not diff[k]} == {"glb",layer}

    assert pack() == raw
    attrs = doc["meshes"][0]["primitives"][0]["attributes"]
    view = doc["accessors"][attrs["TEXCOORD_0"]]["bufferView"]
    offset = doc["bufferViews"][view]["byteOffset"]
    binary[offset] ^= 1
    isolate("uv")
    binary[offset] ^= 1
    mat = doc["materials"][0]
    factors = mat["pbrMetallicRoughness"]
    prior = factors["metallicFactor"]
    factors["metallicFactor"] = .5
    isolate("pbr")
    reject()
    factors["metallicFactor"] = prior
    reject(seed+1)
    image = doc["images"][0]
    image["uri"] = "forbidden"
    reject()
    del image["uri"]
    offset = doc["bufferViews"][image["bufferView"]]["byteOffset"]+50
    binary[offset] ^= 1
    reject()
    binary[offset] ^= 1
    del mat["normalTexture"]
    reject()


def run(engine):
    results = []
    for mode in (0,1):
        for repeat in range(2):
            env = dict(os.environ,PYTHONHASHSEED=str(100*mode+repeat))
            proc = subprocess.run([sys.executable,"-B",__file__,engine,str(mode)],
                                  stdout=subprocess.PIPE,stderr=subprocess.PIPE,env=env)
            if proc.returncode:
                raise RuntimeError("worker failed at "+str(proc.stderr.splitlines()[-1].split(b":")[0][:28]) if proc.stderr else "worker failed")
            results.append(list(map(json.loads,proc.stdout.splitlines())))
    counts = Counter(workers=4)
    expected={"analytic":2,"frozen":6}.get(engine,4)
    assert len(results[0]) == expected
    diffs = Counter()
    for group in zip(*results,strict=True):
        assert len({r["digest"] for r in group}) == 1
        if any("stage" in r for r in group):
            assert all(group[0]==r for r in group)
            counts["refused_"+group[0]["stage"]] += 1
            if group[0]["reason"] in ("ambiguous mixed leaf","collapsed or folded dual triangle","missing mixed incident leaf","R4 max_nodes exceeded","R4 max_leaves exceeded","sample budget","R4 depth exhausted","leaf budget exceeded","node budget","leaf budget","contact gap","contact unknown","R4 attribution: swallowed source"):
                counts[group[0]["reason"]] += 1
            continue
        records = []
        for r in group:
            data = base64.b64decode(r["data"],validate=True)
            record = replay.inspect(data,r["plan"],r["audit"],r["seed"])
            if not records:
                controls(data,r["plan"],r["audit"],r["seed"])
                counts["maps"] += sum(map(len,record["png"]))
            records.append(record)
        counts["cases"] += 1
        for a,b in ((0,1),(2,3),(0,2),(1,3)):
            counts["processPairs" if a//2==b//2 else "modePairs"] += 1
            for key,ok in replay.compare(records[a],records[b]).items():
                diffs[key] += int(not ok)
    print(engine,json.dumps(dict(counts,diff=diffs),sort_keys=True))
    if any(diffs.values()) or counts["cases"] != expected:
        sys.exit(1)


if __name__=="__main__":
    if not __debug__:
        raise RuntimeError("assertions required")
    if len(sys.argv)==3:
        worker(sys.argv[1],int(sys.argv[2]))
    else:
        for cover in m.traits.COVERS:
            left,right = [textures.build(cover,s) for s in (42,43)]
            assert set(left)==set(right)=={"baseColor","normal","metallicRoughness"}
            for k in left:
                assert replay.gate.pixels(left[k]) != replay.gate.pixels(right[k])
        run(sys.argv[1])
