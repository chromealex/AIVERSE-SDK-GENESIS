"""Recreate independent saturation pressures, without consulting the SDK."""
import csv
import io
import math
from pathlib import Path
import sys
import CoolProp
from CoolProp.CoolProp import PropsSI

if CoolProp.__version__ != "7.2.0":
    sys.exit("Expected CoolProp 7.2.0")
buf = io.StringIO(newline="")
writer = csv.writer(buf, lineterminator="\n")
writer.writerow(["name", "mK", "Pa"])
for name, fluid, stop in [("H2O", "Water", 580), ("NH3", "Ammonia", 395), ("CH4", "Methane", 190)]:
    start = math.floor(PropsSI("Ttriple", fluid))+1
    for i in range(101):
        t = 1000*start+10*i*(stop-start)
        writer.writerow([name, t, f"{PropsSI('P', 'T', t/1000, 'Q', 0, 'HEOS::'+fluid):.6f}"])
path = Path("saturation_reference.csv")
if sys.argv[1:] == ["--write"]:
    path.write_text(buf.getvalue())
for x, y in zip(list(csv.reader(buf.getvalue().splitlines()))[1:],
                list(csv.reader(path.read_text().splitlines()))[1:], strict=True):
    if x[:2] != y[:2] or abs(float(x[2])-float(y[2])) > 1e-4:
        sys.exit("Independent reference changed")
print("HEOS saturation table verified")
