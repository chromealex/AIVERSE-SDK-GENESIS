from audit import *
from paired import NAMES
PIN="35cca8e9a265993a49dbd00c06dfd8561cc1a9f1"
CODE="de882ba9f2a9c6991e022481ab760a46121b5694"


def checked():
    need(freeze(PIN)["freeze"]==PIN,"freeze")
    need(git("rev-parse",PIN+"^").decode().strip()==CODE,"code")
    need(git("diff","--name-only",CODE,PIN).decode().splitlines()==[C+"FREEZE.md"],"late edits")
    raw=blob(PIN,C+"FREEZE.md")
    text=raw.decode()
    need(all(x in text for x in (BASE,REG,CODE,E2,S11)),"source")
    modules={}
    pins=json.loads(blob(CODE,C+"pins.json"))
    files=re.findall(r"^- (\S+) (\S+) ([a-f0-9]{64})$",text,re.M)
    need(len(files)==len(pins)+5,"list")
    for path,owner,h in files:
        rev=CODE if owner=="C23" else owner
        need(hashlib.sha256(blob(rev,path)).hexdigest()==h,"source drift")
        if rev!=CODE:
            need(pins[path]==[rev,h],"pin drift")
        if path.startswith("morphospace/r4/"):
            modules[Path(path).stem]=dict(pin=rev,sha256=h)
    need(set(modules)==set(NAMES)|{"contacts"},"incomplete")
    return dict(freeze=PIN,document=hashlib.sha256(raw).hexdigest(),modules=modules)


if __name__=="__main__":
    print(json.dumps(checked(),sort_keys=True,indent=2))
