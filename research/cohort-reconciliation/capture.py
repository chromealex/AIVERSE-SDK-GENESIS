"""Collect paired histories from a separate published checkout, never write its files."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import zlib

HERE = Path(__file__).resolve().parent
SDK = Path(os.environ["COLD_ROOT"])
BUILD = Path(os.environ["BUILD_ROOT"])
PIN = "66736ba9523373deed86a71f188180fea4ce7a33"
PAIRS = [(seed, ice) for seed in (42,1,4,7) for ice in (0,1000)]
sys.path.insert(0,str(SDK/"tests"))
from check_cold_ocean import audit, invoke


def validate():
    if not __debug__:
        raise SystemExit("Assertions required")
    assert subprocess.check_output(["git","rev-parse","HEAD"],cwd=SDK,text=True).strip()==PIN
    assert not subprocess.check_output(["git","status","--porcelain","--untracked-files=no"],cwd=SDK)
    for file,digest in [
        ("tests/check_cold_cohorts.py","b7e26dd0990d2ed1c11511162efee75ce54bfe23af25f226ed7854ec84c43c05"),
        ("docs/cold-cohorts.csv","dee9e1a0549a1dba0a1168a3e80704defca7f661c8bd2ba73f5c8461cb8b32cd")]:
        assert hashlib.sha256((SDK/file).read_bytes()).hexdigest()==digest
    for name in ("research/population-physics/grid.py","src/population/budget.py"):
        assert (SDK/name).read_bytes()==(HERE.parents[1]/name).read_bytes()


def file(seed,ice):
    return BUILD/f"cold-{PIN[:7]}-{seed}-{ice}.z"


def read(seed,ice):
    return json.loads(zlib.decompress(file(seed,ice).read_bytes()))


def capture(seed,ice):
    cfg = dict(seed=seed,sourceRegion=47,iceFeedbackPermille=ice,interval=1,mapInterval=1,
               coldChemistry=1,coldWork=1,coldExchange=1)
    for mode in (0,1):
        data = invoke(BUILD/"native"/f"specimens{mode}","earth-cold-ocean",**cfg)
        assert data["schema"]==24 and data["elementBalance"]
        assert not data["energyResidualJ"] and not data["sinkResidualMilliJ"]
        assert all(data["settings"][k]==v for k,v in cfg.items())
        rows = data["history"]
        assert [x["tick"] for x in rows]==list(range(513))
        audit(rows,data["settings"])
        if mode==0:
            control = data
        else:
            assert control==data
    raw = json.dumps(data,separators=(",",":")).encode()
    file(seed,ice).write_bytes(zlib.compress(raw,1))
    print(seed,ice,hashlib.sha256(raw).hexdigest(),flush=True)


if __name__=="__main__":
    validate()
    for pair in PAIRS:
        capture(*pair)
