"""Run from the staged package, without reference names in the generator."""
from pathlib import Path
import hashlib
import json
import struct
import sys
import morphospace as m


def main():
    directory = Path(m.__file__).parent/"references"
    files = sorted(directory.glob("*.json"))
    if len(files)!=14:
        raise ValueError("reference coverage")
    for p in files:
        v=m.read(p)
        raw=m.generate(v,42,int(sys.argv[1]))
        magic,version,length,n,tag=struct.unpack_from("<4sIIII",raw)
        if (magic,version,length,tag)!=(b"glTF",2,len(raw),0x4e4f534a):
            raise ValueError("header")
        doc=json.loads(raw[20:20+n])
        if not doc["skins"][0]["joints"] or "uri" in doc["buffers"][0]:
            raise ValueError("skin or external payload")
        print(p.stem,hashlib.sha256(raw).hexdigest(),flush=True)
    for bad in (-1,2**32,False,None):
        try:
            m.snapshot(v,bad)
        except ValueError:
            continue
        raise ValueError("invalid seed")


if __name__=="__main__":
    main()
