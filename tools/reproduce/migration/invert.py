"""Invert the S23 steady torque budget using S22 heat requirements."""
import csv
import json
import math
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "locking"))
from summary import requirements, rows

K2 = .382
TIMES = (5, 9, 20)
SINKS = (0, 5, 25)


class Pair:
    """Power in GW, time in Gyr, torque in N m, inverse Q in units of 1e-4."""
    def __init__(self, data):
        cases = {(r["migration"], r["split"]): r for r in data}
        full = cases["inertial_tp6", "enceladus_only"]
        common = cases["inertial_tp6", "equal_k2q"]
        t = float(full["t_tide_gyr"])
        # P*t = slope*(f - neutral). Two S23 solutions define the line.
        top = t * float(full["excess_gw"])
        self.slope = (top - t*float(common["excess_gw"])) / (1-float(common["enceladus_share"]))
        self.neutral = 1 - top/self.slope
        self.scale = t * float(full["torque_e_nm"])
        self.units = [float(common[f"torque_{m}_nm"]) * K2 * 1e-4 /
                      float(common[f"k2q_{m}"]) for m in ("e", "d")]
        if not (0 < self.neutral < 1 and self.slope > 0 and min(self.units) > 0):
            raise ValueError("invalid reference")
        for r in data:
            f = self.share(float(r["t_tide_gyr"]), float(r["excess_gw"]))
            if not math.isclose(f, float(r["enceladus_share"]), abs_tol=1e-10):
                raise ValueError("inconsistent S23 row")

    def share(self, t, watts_gw):
        if not (math.isfinite(t) and t > 0 and math.isfinite(watts_gw) and watts_gw >= 0):
            raise ValueError("expected a positive time and nonnegative power")
        return self.neutral + watts_gw*t/self.slope

    def torques(self, t, power):
        f = self.share(t, power)
        return self.scale*f/t, self.scale*(1-f)/t

    def fit(self, row, sink):
        heat, e, se, d, sd = row
        te, td = e*self.units[0], d*self.units[1]
        central = self.scale/(te+td)
        residual = self.slope*(te/(te+td)-self.neutral)/central - heat
        # Intersect the two torque bounds in inverse time at P = heat + sink.
        shift = self.scale*(heat+sink)/self.slope
        lo, hi = 0., math.inf
        for mean, err, unit, frac, bias in (
            (e, se, self.units[0], self.neutral, shift),
            (d, sd, self.units[1], 1-self.neutral, -shift)
        ):
            lo = max(lo, (max(0., mean-err)*unit-bias)/(self.scale*frac))
            hi = min(hi, ((mean+err)*unit-bias)/(self.scale*frac))
        feasible = hi >= lo and hi > 0
        return (heat, sink, central, residual, 1/hi if feasible else "",
                1/lo if feasible and lo > 0 else "", *(int(lo <= 1/t <= hi) for t in TIMES))


def save(path, columns, records):
    with path.open("w", newline="", encoding="utf-8") as f:
        out = csv.writer(f, lineterminator="\n")
        out.writerow(columns.split())
        for record in records:
            out.writerow([format(v, ".11g") if isinstance(v, float) else v for v in record])


def generate(locking, core, dest):
    pair = Pair(rows(locking))
    inputs = requirements(core)
    dest.mkdir(parents=True, exist_ok=True)
    grid, limits = [], []
    for t in TIMES:
        for sink in SINKS:
            for group, powers in inputs.items():
                shares = []
                for i, heat in enumerate(powers):
                    f = pair.share(t, heat+sink)
                    te, td = pair.torques(t, heat+sink)
                    grid.append((group, i, t, sink, heat, f, int(f <= 1), te, td))
                    shares.append(f)
                limits.append((group, t, sink, len(shares), min(shares), max(shares),
                               sum(f <= 1 for f in shares), 23.84/t, 23.84*4**(1/3)/t))
    save(dest/"thresholds.csv", "group index gyr dione_gw need_gw min_share possible torque_e_nm torque_d_nm", grid)
    save(dest/"ranges.csv", "group gyr dione_gw cases low high possible e_cm_yr d_cm_yr", limits)
    design = json.loads((HERE/"protocol.json").read_text(encoding="utf-8"))
    save(dest/"fits.csv", "imposed_gw dione_gw central_gyr remaining_gw min_gyr max_gyr at5 at9 at20",
         (pair.fit(row, sink) for row in design["fits"] for sink in SINKS))


if __name__ == "__main__":
    generate(*(Path(x) for x in sys.argv[1:]))
