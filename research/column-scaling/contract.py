"""Check the integrated C1 interface directly on the current checkout."""
import csv
import os
from pathlib import Path
import subprocess
import tempfile

from verify import near, require

def read(name):
    with open(name) as f:
        return list(csv.DictReader(f))


def main():
    require(Path("../planetary-validation/scale.csv").read_bytes() ==
            Path("baseline.csv").read_bytes(), "source snapshot")
    columns, water = read("columns.csv"), read("water.csv")
    inputs = "".join(" ".join(row[key] for key in ("area_m2","dry_kg","vapor_kg","dry_ppm"))+"\n"
                     for row in columns)
    with tempfile.TemporaryDirectory(dir=os.environ["BUILD_ROOT"]) as temp:
        dest=Path(temp)
        for mode in (0,1):
            exe=dest/"contract"
            subprocess.run(["c++","-std=c++20",f"-DAIVERSE_NUMERIC_FLOAT={mode}",
                            "-I","../../src","contract.cpp","-o",exe],check=True)
            output=subprocess.check_output([exe],input=inputs,text=True).splitlines()
            lid,bottom,top=map(float,output[0].split())
            require((lid,bottom,top)==(100,32,-32),"C1 boundary orientation")
            for row,raw in zip(columns,output[1:],strict=True):
                for actual,key in zip(raw.split(),("dry_ppm","c1_dryPa","P_Pa","c1_surfacePa"),strict=True):
                    near(actual,row[key],key)
            for row in water:
                near(bottom*float(row["exposed_m2"])*3600,row["input_J"],"C1 energy")
            print("C1 interface",mode,len(columns),"columns",len(water),"flux integrations")


if __name__=="__main__":
    main()
