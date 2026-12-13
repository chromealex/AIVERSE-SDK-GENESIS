"""One-step shortwave contrasts on the fixed modern input. Python 3.9+."""
import argparse
import csv
from decimal import Decimal
import hashlib
import io
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
REF = "7ee20b8444960543eaca5e4a6e42e574b804cbd8"
HASH = "ca7fca7b855b3a86842ba4d1da1daac7de90cc6a88b5e6ebb700b9306429ae98"
# history.csv at REF: f up to 511 -> iceCells(511), offset(512),
# fluxPermille(512), albedoUsed(512), absorbedPermille(512).
OPENINGS = {0: (688, -11, 1000, 279, 721),
            500: (964, -11, 1000, 340, 660),
            1000: (1092, -11, 1000, 417, 583)}


def require(ok, label):
    if not ok:
        raise ValueError(label)


def albedo(ice, feedback, offset):
    # Glaciation.h observeIce, then PlanetHistory.h climate.
    require(0 <= ice <= 1000 and 0 <= feedback <= 1000 and -40 <= offset <= 40,
            "invalid permille")
    return 290 + (260 * ice * feedback) // 1_000_000 + offset


def verify_history():
    raw = (ROOT / "research/planetary/ice-albedo/history.csv").read_bytes()
    require(hashlib.sha256(raw).hexdigest() == HASH, "unrecognized history")
    rows = list(csv.DictReader(io.StringIO(raw.decode())))
    require(len(rows) == 1539, "history length")
    for f in OPENINGS:
        seq = [r for r in rows if int(r["feedbackPermille"]) == f]
        require([int(r["tick"]) for r in seq] == list(range(513)), "tick sequence")
        previous = 0
        for row in seq:
            ice = int(row["iceCells"]) * 1000 // 2048
            require(ice == int(row["icePermille"]), "ice index")
            used = albedo(previous, f, int(row["offset"]))
            require(used == int(row["albedoUsed"]), "opening rather than closing ice")
            absorbed = int(row["fluxPermille"]) * (1000 - used) // 1000
            require(absorbed == int(row["absorbedPermille"]), "absorbed fraction")
            previous = ice
        opening = (int(seq[511]["iceCells"]),) + tuple(int(seq[512][k]) for k in
                   ("offset", "fluxPermille", "albedoUsed", "absorbedPermille"))
        require(OPENINGS[f] == opening, "offline snapshot")
    print("Verified 1539 planetary states at", REF)


def experiment():
    with (ROOT / "data/climate-sources.csv").open(encoding="utf-8") as file:
        refs = {r["id"]: r for r in csv.DictReader(file)}
    incoming, reflected = (Decimal(refs[name]["value"]) for name in ("EBAF", "SW"))
    require((incoming, reflected) == (340, Decimal("99.1")), "CERES common scale")
    require(albedo(0, 1000, 0) == 290 and albedo(1000, 1000, 0) == 550, "endpoints")
    # At tick 55 using closing ice would incorrectly yield 550 instead of 529.
    require(albedo(1890 * 1000 // 2048, 1000, 0) == 529, "lag control")

    def power(permille):
        return incoming * permille / 1000

    for prior, (cells, geography, flux, recorded, absorbed) in OPENINGS.items():
        require(flux == 1000, "modern incident normalization")
        ice = cells * 1000 // 2048
        for offset in (geography, 0):
            for f in OPENINGS:
                a = albedo(ice, f, offset)
                r, s = power(a), power(1000 - a)
                fixed = power(albedo(ice, 0, offset))
                delta = r - fixed
                geo = r - power(albedo(ice, f, 0))
                require(r + s == incoming and delta == incoming - fixed - s, "closure")
                require(geo == power(offset), "geography contrast")
                if prior == f and geography == offset:
                    require(a == recorded and s == power(absorbed), "diagonal")
                yield dict(priorF=prior, ice511Permille=ice, offset512Permille=offset,
                           testF=f, albedoPermille=a, incomingWm2=f"{incoming:.2f}",
                           reflectedWm2=f"{r:.2f}", absorbedWm2=f"{s:.2f}",
                           iceDeltaReflectedWm2=f"{delta:.2f}", iceDeltaAbsorbedWm2=f"{-delta:.2f}",
                           mapDeltaReflectedWm2=f"{geo:.2f}", absorbedBiasWm2=f"{reflected-r:.2f}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--verify-history", action="store_true", help="uses the pinned local history table")
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    if args.verify_history:
        verify_history()
    rows = list(experiment())
    buf = io.StringIO()
    writer = csv.DictWriter(buf, rows[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    out = HERE / "pairs.csv"
    data = buf.getvalue().encode()
    if args.write:
        out.write_bytes(data)
    else:
        require(out.read_bytes() == data, "pairs.csv mismatch")
    print(f"{len(rows)} matched states, exact shortwave closure")


if __name__ == "__main__":
    main()
