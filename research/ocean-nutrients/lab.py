"""Secondary laboratory comparison on the screened section."""
import csv
import subprocess
from observations import section


def compare_lab(build, baseline, uniform):
    with open("observations/bottles.csv") as f:
        rows = [r for r in csv.DictReader(f) if section.exclusion(r) == "retained"]
    if len(rows) != 1605:
        raise ValueError("unexpected lab cohort")
    observed = [float(r["PH_TOT"]) for r in rows]
    predictions = {}
    for key, pair in [("year1", baseline), ("uniform256", uniform), ("measured", None)]:
        batch = "".join(" ".join([*(r[k] for k in (*section.CHEM[:3], "PH_TMP")),
                                  *(map(str, pair) if pair else [r[k] for k in section.PAIR])])
                        + "\n" for r in rows)
        outputs = [subprocess.check_output([build/("samples"+mode)], input=batch, text=True)
                   for mode in ("0", "1")]
        if outputs[0] != outputs[1]:
            raise ArithmeticError("lab modes disagree")
        values = [float(x.split()[0]) for x in outputs[0].splitlines()]
        if len(values) != 3*len(rows) or not all(0 < x < 14 for x in values):
            raise ArithmeticError("invalid pH")
        if predictions.setdefault("omitted", values[1::3]) != values[1::3]:
            raise ArithmeticError("control changed")
        predictions[key] = values[2::3]
    for key, data in predictions.items():
        delta = [p-o for p, o in zip(data, observed)]
        diff = [abs(c-o)-abs(e) for c, o, e in zip(predictions["omitted"], observed, delta)]
        yield [key, len(data), *section.errors(delta), sum(v > 0 for v in diff),
               diff.count(0), sum(v < 0 for v in diff)]
