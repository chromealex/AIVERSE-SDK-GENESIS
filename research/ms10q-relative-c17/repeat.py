"""Direct byte replay of every emitted E2 midpoint. Pipes only."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import morphospace as m
from morphospace import relative_snapshot as wire, events
from morphospace.q1 import require
from schedule import pairs

if len(sys.argv)>1:
    i,seed,mode=map(int,sys.argv[1:])
    a,b=list(pairs())[i]
    raw,audit=wire.generate(a,b,events.TICKS//2,seed,mode)
    sys.stdout.buffer.write(raw)
else:
    rows=[r for r in map(json.loads,Path("mid.jsonl").read_text().splitlines()) if r["status"]=="exported"]
    cases={(r["pair"],r["seed"]):r["sha256"] for r in rows}
    require(len(rows)==2*len(cases)>0,"emitted roster")
    for (i,s),sha in sorted(cases.items()):
        def run(mode):
            return subprocess.check_output([sys.executable,"-B",__file__,str(i),str(s),str(mode)])
        first=run(0)
        require(hashlib.sha256(first).hexdigest()==sha,"archive")
        for mode in (0,1,1):
            require(run(mode)==first,"byte drift")
    print(json.dumps(dict(cases=len(cases),workersPerCase=4,byteEqual=True)))
