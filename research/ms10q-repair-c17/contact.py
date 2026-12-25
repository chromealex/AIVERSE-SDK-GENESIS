"""Owner certificates, isolated analytical results only."""
import json
from pathlib import Path
import subprocess
import sys

root,sha=sys.argv[1:]
def copy(rev,file):
    blob=subprocess.check_output(["git","show",rev+":"+file],cwd=root)
    Path(Path(file).name).write_bytes(blob)
for name in ("v2.jsonl","certificates.jsonl"):
    copy("54ec843128a4cc10cbfdf69f91d7ac17a653c862","research/ms10q-events-contacts/"+name)
for name in ("checks.py","replay.py","results.jsonl"):
    copy(sha,"research/ms10q-repair-c12/"+name)
subprocess.run([sys.executable,"-B","checks.py"],stdout=subprocess.DEVNULL,check=True)
raw=subprocess.check_output([sys.executable,"-B","replay.py","."])
if raw!=Path("results.jsonl").read_bytes():
    raise ValueError("contact certificates")
rows=list(map(json.loads,raw.splitlines()))
print(json.dumps(dict(owner=sha,certificates=len(rows),matched=sum(r["matched"] for r in rows),
                      indirectRejected=sum("refusal" in r for r in rows))))
