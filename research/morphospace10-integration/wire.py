"""Cross-check the C18 wire fixtures through both shipping plugin drivers."""
import hashlib
import json
from pathlib import Path
import subprocess
import morphospace as m

HERE=Path(__file__).parent/"results"


def verify():
    owner=json.loads((HERE/"request.json").read_bytes())
    # Cases and immutable digest list from C18 1f79d401.
    cases={
        "owner":owner["vector"],
        "minimal":m.traits.loads('{"version":"morphospace/1","plant":0}'),
        "round":m.traits.loads(
            '{"version":"morphospace/1","plant":0.500000000000000055511151231257827021181583404541015625,'
            '"tilt":-0.0,"variation":1e-7,"leafWidth":0.0001,'
            '"appendages":[{"kind":"wing"},{"kind":"blade","layout":"single"}]}'),
        "mixed":m.traits.loads('{"version":"morphospace/1","plant":0.25,"length":2,"axes":3}'),
    }
    for p in Path("morphospace/references").glob("*.json"):
        cases[p.stem]=m.read(p)
    for line in (HERE/"packets.txt").read_text().splitlines():
        digest,n,seed,name=line.split()
        request=('{"seed":'+seed+',"vector":'+m.traits.canonical(cases.pop(name))+'}').encode()
        response=b'{"schema":"morphospace/1","snapshot":'+request+b',"sha256":"'+digest.encode()+b'"}'
        if len(request)!=int(n) or hashlib.sha256(request).hexdigest()!=digest:
            raise ValueError("wire request")
        if name=="owner" and (request!=(HERE/"request.json").read_bytes().rstrip(b"\n")
                              or response!=(HERE/"response.json").read_bytes().rstrip(b"\n")):
            raise ValueError("recorded wire bytes")
        for mode in (0,1):
            actual=subprocess.check_output([m._binary(mode)],input=request+b"\n",timeout=30)
            if actual!=response+b"\n":
                raise ValueError("wire response")
    if cases:
        raise ValueError("incomplete cases")
    print("C18 exact wire fixtures 18 x 2")


if __name__=="__main__":
    verify()
