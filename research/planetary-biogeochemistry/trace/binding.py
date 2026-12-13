"""Finite organic/inorganic ligand assay and model coverage of the SDK table."""
import argparse
from collections import Counter
import csv
import io
from itertools import product
from math import fsum, isfinite
from pathlib import Path
import re

HERE = Path(__file__).parent
SRC = HERE.parents[2] / "src"
PRIORITY = set("Mo Ni Co Zn Cu Mn Mg Ca Se W V B I".split())


def catalog():
    atoms = re.findall(r'\{(\d+),"([A-Z][a-z]?)",', (SRC/"ElementData.h").read_text())
    eq = re.findall(r'^\s*\{"[^"]+",[^,]+,"([A-Za-z ]+)"\},', (SRC/"SpeciationData.h").read_text(), re.M)
    counts = Counter(k for tags in eq for k in tags.split())
    with (HERE/"evidence.csv").open() as f:
        evidence = list(csv.DictReader(f))
    if (len(atoms) != 118 or len(set(k for i, k in atoms)) != 118 or
            len(eq) != 946 or len(evidence) != 13 or
            set(r["element"] for r in evidence) != PRIORITY or
            any(not all(row.values()) for row in evidence)):
        raise ValueError("unexpected registry")
    scope = dict(P="phosphate", Si="silicate", C="carbon", N="nitrogen",
                 S="sulfur", Fe="iron", Ca="carbon ledger", O="O2 equivalents",
                 H="H2 equivalents", Al="buffered surface")
    for pos, (z, symbol) in enumerate(atoms, 1):
        if pos != int(z):
            raise ValueError("atomic number mismatch")
        if symbol in PRIORITY:
            status = "external observations or experiments"
        elif symbol in scope:
            status = "process control"
        elif counts[symbol]:
            status = "SDK thermodynamic entries only"
        else:
            status = "insufficient data reviewed"
        yield z, symbol, scope.get(symbol, "out of dynamic scenario"), counts[symbol], status


def split(x, kg, org, inorganic, korg, kinorg):
    """X total and ligand capacities in mol, K in kg solution/mol. Return free and complexes."""
    if None in (x, kg, org, inorganic, korg, kinorg):
        return None
    if not all(type(v) in (float, int) and isfinite(v) and 0 <= v <= 1e30
               for v in (x, kg, org, inorganic, korg, kinorg)):
        raise ValueError("invalid ligand assay")
    if not kg:
        return None

    def bound(free):
        return tuple(total * (k*free/(kg + k*free))
                     for total, k in ((org, korg), (inorganic, kinorg)))

    lo, hi = 0., x
    for _ in range(100):
        mid = (lo + hi)/2
        if mid + fsum(bound(mid)) > x:
            hi = mid
        else:
            lo = mid
    answer = lo, *bound(lo)
    if abs(fsum(answer)-x) > 1e-18 or min(answer) < 0:
        raise ArithmeticError("unresolved ligand budget")
    return answer


def available(parts, accessibility=None):
    if parts is None or accessibility is None:
        return None
    if len(accessibility) != 3 or not all(0 <= v <= 1 for v in accessibility):
        raise ValueError("invalid form access")
    return fsum(x*y for x, y in zip(parts, accessibility))


def experiment():
    for o, i in product((0., .5e-6, 2.e-6), repeat=2):
        for a, b in ((1,1), (.1,1), (10,1), (1,.1), (1,10)):
            parts = split(1e-6, 1000., o, i, 1e9*a, 1e8*b)
            yield (o, i, 1e9*a, 1e8*b, *parts, available(parts, (1,0,0)),
                   available(parts, (1,0,1)), fsum(parts)-1e-6)


def save(name, header, rows, write):
    content = io.StringIO()
    out = csv.writer(content, lineterminator="\n")
    out.writerow(header.split())
    for row in rows:
        out.writerow([format(v, ".12g") if isinstance(v, float) else v for v in row])
    path = HERE / name
    if write:
        path.write_text(content.getvalue())
    if path.read_text() != content.getvalue():
        raise ValueError(name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--write", action="store_true")
    write = parser.parse_args().write
    save("registry.csv", "Z symbol dynamicScope sdkEquationCount evidenceStatus", catalog(), write)
    save("ligands.csv", "orgMol inorgMol Korg Kinorg freeMol orgBoundMol inorgBoundMol freeOnlyMol labileMol residualMol", experiment(), write)
