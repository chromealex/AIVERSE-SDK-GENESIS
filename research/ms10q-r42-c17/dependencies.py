"""Audit exact pinned files and reachability via live origin heads. No branch names emitted."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys


def git(*args):
    return subprocess.check_output(["git",*args],stderr=subprocess.DEVNULL)


def audit(remote):
    controls=("8558f981","c0f62cec","2fd36ebd","34d7d4ff","76d310e6","94b6acf7","817a032a","94af10aa")
    files=[]
    commits=set()
    for short in controls:
        commits.add(git("rev-parse",short).decode().strip())
    for tag,pin,driver,count in (("4","35cca8e9","de882ba9",17),("41","25818cda","ec5ac98b",10),
                                 ("42","a671a602","c4a231fd",9)):
        path=f"research/ms10q-r{tag}-c23/FREEZE.md"
        lock=git("show",pin+":"+path).decode()
        commits.add(git("rev-parse",pin).decode().strip())
        entries=[l.split() for l in lock.splitlines() if l.startswith("- ")]
        if len(entries)!=count:
            raise ValueError("manifest coverage")
        for parts in entries:
            filename,expected=parts[1],parts[-1]
            rev=driver if len(parts)==3 or parts[2]=="C23" else parts[2]
            commit=git("rev-parse",rev).decode().strip()
            data=git("show",commit+":"+filename)
            if hashlib.sha256(data).hexdigest()!=expected:
                raise ValueError("file digest")
            commits.add(commit)
            files.append(dict(path=filename,commit=commit,sha256=expected))
    e2={}
    for module in ("events","relative"):
        name=f":morphospace/{module}.py"
        content=git("show","8558f981"+name)
        e2[module]=hashlib.sha256(content).hexdigest()
        if git("show","641b3118"+name)!=content:
            raise ValueError("E2 identity")
    report=dict(files=files,commits=sorted(commits),E2ModulesEqual=True,E2Packaged=e2)
    if remote:
        heads={l.split()[0].decode() for l in git("ls-remote","--heads","origin").splitlines()}
        reachable=set()
        for rev in heads:
            if subprocess.run(["git","cat-file","-e",rev],stderr=subprocess.DEVNULL).returncode==0:
                reachable.add(rev)
        missing=set(commits)
        # Restrict traversal to the owner bases, avoiding disclosure of unrelated refs.
        for rev in sorted(reachable):
            if not missing:
                break
            history=set(git("rev-list",rev,"^447cb6b9").decode().splitlines())
            missing.difference_update(history)
        report.update(missing=sorted(missing),remoteVerified=len(commits)-len(missing))
    return report


if __name__=="__main__":
    result=audit("--origin" in sys.argv)
    print(json.dumps(result,sort_keys=True,indent=2))
    sys.exit(int(bool(result.get("missing"))))
