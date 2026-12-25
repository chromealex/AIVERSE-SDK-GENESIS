"""Check dry-gas balance, population trajectories and the fixed-camera CO2 series."""
from pathlib import Path
import hashlib
import json
import sys
import subprocess

from growth import develop, inspect, require, verify_mesh


def main(native,cache,folder):
    scenes=set()
    widths=[]
    for ppm in (180,420,1000):
        dest=folder/f"tree-{ppm}"
        report=json.loads((dest/"result.json").read_text())
        size,_=inspect(dest,"tree",1000,calibrate=False)
        scenes.add((dest/"scene.json").read_bytes())
        widths.append(size[0])
        histories=[]
        for mode in (0,1):
            bridge=native/f"specimens{mode}"
            history=[]
            for ticks in (0,8,32,64,192):
                planet=dict(carbonDioxidePpm=ppm,generations=ticks)
                reply=json.loads(subprocess.check_output([bridge,json.dumps(planet),"--grow"]))
                air=reply["atmosphere"]
                require(sum(air[key+"Ppm"] for key in ("oxygen","nitrogen","carbonDioxide","argon"))
                        ==1000000,"Unbalanced dry mixture")
                require(air["compactPermille"]+air["spreadingPermille"]==1000,"Invalid population")
                require(air["oxygenMilliPa"]==21065468,"Oxygen changed in a CO2 trial")
                history.append(air["spreadingPermille"])
            require(history[0]==500,"Different founders")
            if ppm==420:
                require(history==[500]*len(history),"Neutral reference drifted")
            else:
                require(all((b-a)*(ppm-420)>0 for a,b in zip(history,history[1:])),"Selection reversed")
            histories.append(history)
            data,_,recipe=develop(bridge,{"carbonDioxidePpm":ppm},17,cache)
            verify_mesh(data,recipe)
            if mode==0:
                require(hashlib.sha256(data).hexdigest()==report["glbSha256"],"Replay changed")
        require(max(abs(a-b) for a,b in zip(*histories))<=2,"Mode difference exceeds two per mille")
        print(ppm,histories[0])
    require(len(scenes)==1 and widths[0]<widths[1]<widths[2],"Camera or crown response changed")


if __name__=="__main__":
    main(*(Path(x) for x in sys.argv[1:]))
