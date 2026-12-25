"""Versioned E2 transport through the existing native ECS snapshot."""
import hashlib
import json
import subprocess
from . import _binary, events, traits, relative
from .q1 import require


def decode(raw,request):
    expected=(b'{"schema":"morphospace/1","snapshot":'+request+
              b',"sha256":"'+hashlib.sha256(request).hexdigest().encode()+b'"}')
    require(raw==expected,"E2 wire mismatch")
    return json.loads(raw)["snapshot"]


def batch(a,b,ticks,seed,mode=0):
    head=('{"seed":%d,"vector":{"a":%s,"b":%s,"t14":' %
          (traits.validate_seed(seed),traits.canonical(a),traits.canonical(b)))
    packets=[]
    for t in ticks:
        require(type(t) is int and 0<=t<=events.TICKS,"invalid t14")
        packets.append((head+str(t)+',"version":"'+relative.VERSION+'"}}').encode())
    require(packets,"empty batch")
    proc=subprocess.run([_binary(mode)],input=b"\n".join(packets)+b"\n",
                        stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=90)
    lines=proc.stdout.splitlines()
    require(not proc.returncode and len(lines)==len(packets),"E2 admission")
    return [decode(x,y) for x,y in zip(lines,packets)]


def snapshot(a,b,t14,seed,mode=0):
    return batch(a,b,[t14],seed,mode)[0]


def samples(a,b,ticks,seed,mode=0):
    packets=batch(a,b,ticks,seed,mode)
    first=packets[0]
    v=first["vector"]
    path=relative.prepare(v["a"],v["b"],first["seed"])
    for p in packets:
        yield path.at_tick(p["vector"]["t14"])


def generate(a,b,t14,seed,mode=0):
    row=next(samples(a,b,[t14],seed,mode))
    from .q1 import export_active
    return export_active(row["vector"],row["seed"],row["plan"],slots=row["slots"])
