"""Regenerate the atmospheric fits from verified atlas files, see docs/absorption-atmosphere.md."""
import hashlib
import math
import sys
from pathlib import Path

# Local input file names match those in the atlas. Hashes are for original bytes.
sources = [
    ("ozone", "O3_Brion(1998)_295K_195-830nm(1nm).txt", 195, 700,
     "6145d871ae896bda661ed3812f5e49ced378db086b0eb56aea19ff29e3ebbfe3"),
    ("schumann", "O2_Yoshino(2005)_295K_130.04-175.24nm.txt", 131, 175,
     "27fad7eb922b61a8c137edef7842fd111d08006a67c865a1a7d7872675eceb7f"),
    ("herzberg", "O2_Yoshino(1988)_298K_205-240nm(rec).txt", 205, 240,
     "e6a5bbd572e2eb5f9d90297d37b94d6992c686e50b68c3333d13e5eb344181ee"),
]


def fit(data, lo, hi):
    # Approximate ln(sigma / m²), retaining knots until every point is
    # within 0.005 in log space. Clip to whole nm inside each continuum.
    x, y = zip(*[(float(w), math.log(float(c) * 1e-4))
                 for w, c in (line.split() for line in data.splitlines())])
    if not (x[0] <= lo < hi <= x[-1] and all(a < b for a, b in zip(x, x[1:]))):
        raise SystemExit("invalid atlas grid")

    def boundary(w):
        j = next(i for i, t in enumerate(x) if t >= w)
        if x[j] == w:
            return y[j]
        return y[j-1] + (w - x[j-1]) / (x[j] - x[j-1]) * (y[j] - y[j-1])

    nodes = [(lo, boundary(lo)), *((w, v) for w, v in zip(x, y) if lo < w < hi), (hi, boundary(hi))]
    error = 0.

    def split(i, j):
        nonlocal error
        a, b = nodes[i]
        c, d = nodes[j]
        b, d = round(b, 6), round(d, 6)
        gap, k = max((abs(v - (b + (w-a)/(c-a)*(d-b))), k)
                     for k, (w, v) in enumerate(nodes[i:j+1], i))
        if gap <= .005:
            error = max(error, gap)
            return [(a, b)]
        return split(i, k) + split(k, j)

    knots = split(0, len(nodes)-1) + [(hi, round(nodes[-1][1], 6))]
    print(lo, hi, len(knots), "knots, max |log error|", format(error, ".6g"), file=sys.stderr)
    return knots


def generate(directory):
    print("""#pragma once
// Generated with fit_atmosphere.py from Brion and Yoshino laboratory spectra.
// Derived coefficients, provenance and units in docs/absorption-atmosphere.md.
namespace absorption::atmosphere::detail {
struct Knot { double nm, logM2; };""")
    for name, file, lo, hi, digest in sources:
        try:
            raw = (directory / file).read_bytes()
        except OSError:
            raise SystemExit("atlas input unavailable for " + name)
        if hashlib.sha256(raw).hexdigest() != digest:
            raise SystemExit("unexpected atlas bytes for " + name)
        knots = fit(raw, lo, hi)
        print(f"inline constexpr Knot {name}[] = {{")
        for i in range(0, len(knots), 4):
            print("    " + "".join(f"{{{w:g},{v:.6f}}}," for w, v in knots[i:i+4]))
        print("};")
    print("} // namespace absorption::atmosphere::detail")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: fit_atmosphere.py ATLAS_DIRECTORY")
    generate(Path(sys.argv[1]))
