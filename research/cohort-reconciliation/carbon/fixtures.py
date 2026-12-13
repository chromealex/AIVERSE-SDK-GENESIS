"""Regenerate small public arithmetic examples. No bridge or external files."""
import argparse
import csv
from io import StringIO
from pathlib import Path

from oracle import allocate


CASES = (
    # name, opening, founder, supply after external debits, count, carries, efficiency
    ("empty_supply", 0, 0, 0, 3, 0, 0, 700),
    ("partial", 0, 0, 3, 2, 0, 0, 700),
    ("fraction_first", 0, 0, 1, 1, 0, 0, 700),
    ("fraction_second", 0, 0, 1, 1, 0, 700, 700),
    ("empty_count", 7, 0, 3, 0, 19, 800, 700),
    ("quota_reduced", 12, 0, 0, 1, 9, 0, 700),
    ("unavailable_turnover", 20, 0, 0, 5, 0, 0, 1000),
    ("founder_aged", 0, 20, 2, 5, 0, 0, 700),
    ("disabled", 1, 0, 3, 3, 2, 800, 0),
    ("saturated", 3, 0, 9, 1, 0, 600, 700),
)


def table():
    rows = []
    for name, old, founder, supply, n, tc, ac, eff in CASES:
        out = allocate(old, founder, supply, n, tc, ac, eff)
        residual = out["live"]+out["detritus"]-old-founder-supply
        if residual:
            raise ArithmeticError(name)
        rows.append(dict(case=name, turnover_in=tc, uptake_in=ac,
                         assimilation_permille=eff, **out, residual=residual))
    buf = StringIO()
    writer = csv.DictWriter(buf, list(rows[0]), lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    return buf.getvalue().encode()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true")
    path = Path(__file__).with_name("synthetic.csv")
    data = table()
    if parser.parse_args().write:
        path.write_bytes(data)
    if path.read_bytes() != data:
        raise ValueError("Synthetic carbon results differ")
    print(f"Verified {len(CASES)} carbon examples.")
