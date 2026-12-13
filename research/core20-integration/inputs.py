"""Verify committed owner snapshots against hashes and, if present, Git objects."""
from pathlib import Path
import os,json,hashlib,subprocess
from reference import HERE

def require(test):
    if not test:
        raise ValueError("Core20 inputs")

def compare(sha,source,dest):
    if os.getenv("C17_OFFLINE")=="1":
        return
    p=subprocess.run(["git","show",sha+":"+source],capture_output=True,
        env=dict(os.environ,GIT_NO_LAZY_FETCH="1"))
    if p.returncode==0:
        require(p.stdout==dest.read_bytes())

def verify():
    sources=json.loads((HERE/"owners.json").read_text())
    for item in sources.values():
        p=Path(item["path"])
        require(hashlib.sha256(p.read_bytes()).hexdigest()==item["sha256"])
        compare(item["sha"],str(p),p)
    compare("8283f12","research/mol1-chemistry/first.json",HERE/"mol1.json")
    compare("18a1677","research/core20-validation/validation.py",HERE/"readers/validation.py")
    compare("457dafa","research/core20-regression/audit.py",HERE/"readers/audit.py")
    require(hashlib.sha256((HERE/"golden.json").read_bytes()).hexdigest()==
            json.loads((HERE/"sources.json").read_text())["projections_sha256"])
    print("verified owner hashes",len(sources))

if __name__=="__main__":
    verify()
