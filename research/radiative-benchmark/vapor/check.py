"""Recompute H2O contrasts from Schmidt et al. (2010), Tables 1 and 3."""
import argparse
import csv
import math
from decimal import Decimal as D
from io import StringIO
from pathlib import Path

OUT = Path(__file__).with_name("contrasts.csv")
# Table 1, parts per thousand of G. All perturbations below are radiative.
# H = vapor, C = CO2, L = clouds, X = remaining absorbers.
REMOVE = {"": 0, "H": 390, "C": 140, "HC": 576, "L": 145, "HL": 669}
ADD = {"": 0, "H": 619, "C": 246, "HC": 791, "L": 363, "HL": 809}
# Table 3, adjusted TOA anomalies in 0.1 W/m² (LW, SW, published net).
ADJUSTED = {0: (-537, -59, -597), 2: (114, 5, 120)}


def column(edges_pa, humidity, gravity):
    """Hydrostatic vapor mass per area, q in kg/kg, top-to-bottom edges."""
    if len(edges_pa) != len(humidity) + 1 or not humidity or not math.isfinite(gravity) or gravity <= 0:
        raise ValueError("Invalid column shape or gravity")
    total = 0
    for upper, lower, q in zip(edges_pa, edges_pa[1:], humidity):
        if not (0 <= upper < lower and math.isfinite(lower) and 0 <= q <= 1):
            raise ValueError("Invalid pressure order or specific humidity")
        total += (lower - upper) * q
    return total / gravity


def check():
    # Synthetic constant-q columns. No GENESIS index enters this conversion.
    for edges in ([0, 100000], [0, 30000, 100000]):
        if column(edges, [0.002] * (len(edges) - 1), 10) != 20:
            raise ValueError("Mass or vertical resolution error")
    for args in (([5, 4], [0], 10), ([0, 5], [2], 10), ([0, 5], [], 10),
                 ([0, math.inf], [0.2], 10), ([0, 5], [0.2], math.inf)):
        try:
            column(*args)
        except ValueError:
            continue
        raise RuntimeError("Bad column accepted")


def report():
    stream = StringIO()
    w = csv.writer(stream, lineterminator="\n")
    w.writerow(["table", "background", "vapor_from", "vapor_to", "G_from_pct",
                "G_to_pct", "delta_G_155_Wm2", "delta_G_153_4_Wm2",
                "adj_LW_Wm2", "adj_SW_Wm2", "adj_net_Wm2"])
    # Hold the indicated background fixed, then enable only H2O absorption.
    for table, backgrounds in ((REMOVE, ("CLX", "LX", "CX")), (ADD, ("none", "C", "L"))):
        for other, background in zip(("", "C", "L"), backgrounds):
            if table is REMOVE:
                before, after = 1000 - table["H" + other], 1000 - table[other]
            else:
                before, after = table[other], table["H" + other]
            if not 0 <= before < after <= 1000:
                raise ValueError("Unexpected marginal contribution")
            fraction = D(after - before) / 1000
            w.writerow([1, background, 0, 1, D(before)/10, D(after)/10,
                        fraction*155, fraction*D("153.4"), "", "", ""])
    for factor, (lw, sw, net) in ADJUSTED.items():
        if abs(lw + sw - net) > 1 or (factor-1)*net <= 0:
            raise ValueError("Adjusted flux sign or rounding error")
        w.writerow([3, "CLX", 1, factor, "", "", "", "", D(lw)/10, D(sw)/10, D(net)/10])
    return stream.getvalue().encode("ascii")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    check()
    data = report()
    if args.write:
        OUT.write_bytes(data)
    if OUT.read_bytes() != data:
        raise SystemExit("Vapor benchmark CSV mismatch")
    print("Vapor: 6 fixed-climate contrasts, 2 adjusted TOA contrasts, column checks passed")
