"""Confirm owner files and ledger corruption rejections. Never read unpinned branches."""
from pathlib import Path
import sys
import hashlib, json, os, subprocess
sys.path.insert(0,str(Path(__file__).resolve().parent/"readers"))
from audit import audit

HERE=Path(__file__).resolve().parent

def require(test):
    if not test:
        raise ValueError("Core21 evidence mismatch")

def checkfile(p,ref,sha,expected):
    require(hashlib.sha256(p.read_bytes()).hexdigest()==expected)
    if os.getenv("C17_OFFLINE")!="1":
        git=subprocess.run(["git","show",sha+":"+ref],capture_output=True,
                           env=dict(os.environ,GIT_NO_LAZY_FETCH="1"))
        if git.returncode==0:
            require(git.stdout==p.read_bytes())

def verify():
    sources=json.loads((HERE/"owners.json").read_text())
    require(len(sources)==22)
    for o in sources.values():
        checkfile(Path(o["file"]),o["file"],o["sha"],o["sha256"])
    reader=json.loads((HERE/"sources.json").read_text())["validator"]
    checkfile(HERE/"readers/audit.py","research/core21-validation/audit.py",
              reader["sha"],reader["sha256"])
    checkfile(HERE/"readers/packets.py","research/core21-validation/packets.py",
              reader["sha"],reader["packets"])
    lines=(HERE/"results/first.jsonl").read_bytes().splitlines(keepends=True)
    def result(rows):
        return audit(rows,"v19p00","joint",16,81920)["audit"]
    require(result(lines)=="pass" and result(lines[:-1])=="insufficient")
    require(result(lines[:1]+lines)=="fail" and result(lines[1:])=="fail")
    for group,field in [("rows","paid_J"),("closing","energy_J"),("closingLots","owner"),
                        ("births","parent"),("births","depth")]:
        trial=lines.copy()
        for idx,line in enumerate(lines[:-1]):
            rec=json.loads(line)
            if rec[group]:
                rec[group][0][field]+=1
                trial[idx]=(json.dumps(rec)+"\n").encode()
                break
        require(result(trial)=="fail")
    print("22 owner hashes, C13 reader, 7 rejected copies and incomplete stream OK")

if __name__=="__main__":
    verify()
