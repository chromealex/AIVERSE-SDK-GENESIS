"""Compare two interpolants against the archived Galileo ASI descent fit."""
from hashlib import sha256
import math
from pathlib import Path
import sys

from planets import layers, profile


def compare(path):
    data=path.read_bytes()
    if sha256(data).hexdigest()!="85cb03e024e4c26342545abad4b19ed960400e29137bfd5bb8f8701bcdd70d79":
        raise ValueError("Expected the original Galileo descent.tab")
    points=layers()["jupiter"]
    old,new=[],[]
    for row in data.splitlines():
        bar,kelvin=map(float,row.split()[2:4])
        # Omit endpoints and the neighborhood used to fit the 10 bar knot.
        if not (1.1<=bar<=9.8 or 10.2<=bar<=21.9):
            continue
        p=round(bar*100000)
        a,b=points[1:3] if bar<10 else points[2:4]
        t=math.log(p/a["pressurePa"])/math.log(b["pressurePa"]/a["pressurePa"])
        linear=round((1-t)*a["temperatureC"]+t*b["temperatureC"])
        old.append(abs(linear+273.15-kelvin))
        new.append(abs(profile("jupiter",p)["temperatureC"]+273.15-kelvin))
    for label,errors in (("T vs log P",old),("log T vs log P",new)):
        print(f"{label} n={len(errors)} MAE={sum(errors)/len(errors):.3f} K max={max(errors):.3f} K")
    if sum(new)>=sum(old) or max(new)>=max(old):
        raise ValueError("The new interpolation did not reduce both errors")


if __name__=="__main__":
    compare(Path(sys.argv[1]))
