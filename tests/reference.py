"""Report size comparisons for the adult male reference in an independent dataset."""
import csv
import hashlib
from pathlib import Path
import sys
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"examples"))
from bake import unpack, vectors, require

SHA = "e468eb5787b8ba6c716a86378cf476ba9bd8c57e09493f0fc65b1b8f33e48db8"


def measure(path):
    doc,data=unpack(path.read_bytes())
    recipe=doc["asset"]["extras"]["genesis"]
    require(recipe["lineage"]=="human" and recipe.get("specimen","human")=="human"
            and recipe["input"]["gravityMilliG"]==1000, "Use the Earth reference adult")
    points=np.concatenate([vectors(doc,data,p["attributes"]["POSITION"])
                           for p in doc["meshes"][0]["primitives"]])
    top=points[points[:,1]>points[:,1].max()-.16]
    return np.array([np.ptp(points[:,1]), np.ptp(top[:,0]), np.ptp(top[:,2])])*1000


def main(csv_path, specimens):
    require(hashlib.sha256(csv_path.read_bytes()).hexdigest()==SHA,"Check reference dataset")
    columns=("stature","headbreadth","headlength")
    with csv_path.open(encoding="latin1") as file:
        data=np.array([[int(row[c]) for c in columns] for row in csv.DictReader(file)])
    require(data.shape==(4082,3),"Unexpected survey size")
    low,median,high=np.percentile(data,[5,50,95],axis=0)
    print(columns,"mm",low,median,high)
    for path in specimens:
        values=measure(path)
        print(path.parent.name,values.round(1), "in central 90%",(low<=values)&(values<=high))
        # Hair, ears and head orientation confound head dimensions. Report only.
        require(low[0]<=values[0]<=high[0],"Stature outside reference range")


if __name__=="__main__":
    require(len(sys.argv)>=3,"Supply ANSUR II male CSV and one or more GLBs")
    main(Path(sys.argv[1]),[Path(x) for x in sys.argv[2:]])
