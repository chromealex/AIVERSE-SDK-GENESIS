"""Adds (or replaces) the `co2self` table of src/ExoplanetOpacity.h from the json of
co2_wings.py. Below 10 kPa, where the json has no entries, it copies the `co2`
table (Doppler-dominated lines: neither the broadening gas nor the far wings matter).

  python3 write_co2self.py <co2self.json> <src/ExoplanetOpacity.h>
"""
import sys, json, math, re
from co2_wings import P, T
data = json.load(open(sys.argv[1]))
path = sys.argv[2]
text = open(path).read()
def f(x): return "%.17g" % x
def block(name):
    i = text.index("inline constexpr double %s[np][nt][bands][gpts]={" % name)
    return i, text.index("\n};\n", i) + 4
i, j = block("co2")
rows = re.findall(r"^  \{.*\},$", text[i:j], re.M)
assert len(rows) == len(P) * len(T)
L = ["// CO2 lines in a CO2 air: self-broadened, sub-Lorentzian far wings to 500 cm-1",
     "// (Perrin & Hartmann 1989; tools/validation/co2_wings.py), ln k as `co2`; below 10 kPa a copy of it.",
     "inline constexpr double co2self[np][nt][bands][gpts]={"]
for pi, p in enumerate(P):
    L.append(" {")
    for ti, t in enumerate(T):
        key = "%g %g" % (p, t)
        if key in data:
            L.append("  {" + ",".join("{" + ",".join(f(math.log(max(v, 1e-30))) for v in row) + "}" for row in data[key]) + "},")
        else:
            L.append(rows[pi * len(T) + ti])
    L.append(" },")
L.append("};")
new = "\n".join(L) + "\n"
if "co2self[np]" in text:
    a = text.index("// CO2 lines in a CO2 air")
    b = text.index("\n};\n", a) + 4
    text = text[:a] + new + text[b:]
else:
    text = text[:j] + new + text[j:]
text = text.replace("//   co2cia     CO2-CO2 pairs", "//   co2self    CO2 lines broadened by CO2 with far wings (co2_wings.py, write_co2self.py)\n//   co2cia     CO2-CO2 pairs", 1) if "//   co2self" not in text else text
open(path, "w").write(text)
