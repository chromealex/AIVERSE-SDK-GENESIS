"""One local update per experiment. No state fed back to Ecology."""
import argparse
import csv
from fractions import Fraction as F
import hashlib
import io
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
BIO = HERE.parents[1] / "biosphere"
sys.path.insert(0, str(BIO))
from audit import balance

CASES = {"baseline42": (64, 983), "iceOff42": (106, 911), "exchangeOff42": (57, 985)}
SCALES = (1, 10, 100, 1000)
LEDGER_SHA256 = "3bb9fb2131b35269839074249c80e7820fca37d9caccb495fce03812352788b6"


def exact_update(amount, capacity, growth, mortality):
    """Single rational Euler step, no rate truncation or projection to count."""
    ratio = max(-1, min(1, (capacity - amount) / capacity)) if capacity else -1
    return max(0, amount * (1 + F(growth * ratio - mortality, 1000)))


def signed_update(n, k, growth, mortality, carry):
    # int(Fraction) truncates toward zero, unlike Python // for negative operands.
    ratio = max(-1000, min(1000, int(F(1000*(k-n), k)))) if k else -1000
    logistic = int(F(n*growth*ratio, 1000))
    delta = carry + logistic - n*mortality
    return ratio, logistic, delta


def terminal(row, scale):
    n, k, r, m, c = (int(row[key]) for key in ("N", "K", "growth", "mortality", "carryIn"))
    opening = n + F(c, 1000)
    reference = exact_update(opening, k, r, m)
    extra, rem = divmod(c*scale, 1000)
    ns, ks = n*scale + extra, k*scale
    assert (ns + F(rem, 1000)) / scale == opening
    ratio, g, delta = signed_update(ns, ks, r, m, rem)
    lower, residual = divmod(1000*ns + delta, 1000)
    assert 0 <= lower < 10**9
    assert balance(ns, ks, r, m, rem) == (g, lower, residual)
    if scale == 1:
        assert (g, lower, residual) == tuple(int(row[x]) for x in ("logistic", "observed", "carryOut"))
        assert lower == 0 and residual == CASES[row["id"]][1]
        assert balance(0, ks, r, m, residual) == (0, 0, residual)
    # Condition on the single post-rate amount. Stochastic rounding *replaces*
    # floor+carry, so the residual must not be added again after a draw.
    outcomes = [lower + (u < residual) for u in range(1000)]
    expected = F(sum(outcomes), 1000*scale)
    assert expected == F(ns*1000 + delta, 1000*scale)
    assert outcomes.count(lower+1) == residual
    trunc_delta = int(F(delta, 1000))
    assert ns + trunc_delta + F(delta - 1000*trunc_delta, 1000) == expected*scale
    assert expected == F(lower, scale) + F(residual, 1000*scale)
    return dict(id=row["id"], tick=row["tick"], scale=scale,
                N=ns, K=ks, growth=r, mortality=m, carryIn=rem,
                ratioMilli=ratio, logistic=g, deltaMilli=delta,
                floorN=lower, carryOut=residual, truncDeltaN=ns+trunc_delta,
                signedCarryOut=delta-1000*trunc_delta,
                nearestN=round(expected*scale), zeroDraws=outcomes.count(0),
                upperDraws=residual, floorOriginal=str(F(lower, scale)),
                expectedOriginal=str(expected), exactOriginal=str(reference),
                rateError=str(expected-reference))


def results():
    raw = (BIO / "ledger.csv").read_bytes()
    assert hashlib.sha256(raw).hexdigest() == LEDGER_SHA256, "ledger differs from c5bbcbb"
    selected = list(csv.DictReader(io.StringIO(raw.decode())))
    rows = []
    for case, (tick, _) in CASES.items():
        window = [x for x in selected if x["id"] == case and x["region"] == "47"]
        prev, end = window[-2:]
        assert int(end["tick"]) == tick == int(prev["tick"])+1
        assert prev["observed"] == end["N"] == "1" and end["introduced"] == "0"
        assert prev["carryOut"] == end["carryIn"]
        rows.extend(terminal(end, scale) for scale in SCALES)
    # Cross-check the original wet endpoint, then signed and saturation edges.
    with (BIO / "resolution.csv").open() as f:
        old = [x for x in csv.DictReader(f) if x["id"] == "exchangeOff42"]
    wet = [x for x in rows if x["id"] == "exchangeOff42"]
    assert len(old) == len(wet) == 4
    for x, y in zip(old, wet):
        assert [int(x[k]) for k in ("scale", "logistic", "after", "carryOut")] == [
            y[k] for k in ("scale", "logistic", "floorN", "carryOut")]
    # Discarding carry after a deficit has a distinct cumulative effect.
    # Control repeats only the dry baseline rates with a unit count.
    with_carry, dropped, c = 1, 1, 0
    for _ in range(20):
        _, with_carry, c = balance(with_carry, 0, 70, 93, c)
        _, dropped, _ = balance(dropped, 0, 70, 93, 0)
    assert (with_carry, c, dropped) == (0, 837, 0)
    # A marginally positive increment must accumulate when carry is retained.
    with_carry, dropped, c = 1, 1, 0
    for _ in range(1000):
        _, with_carry, c = balance(with_carry, 9, 108, 94, c)
        _, dropped, _ = balance(dropped, 9, 108, 94, 0)
    assert (with_carry, c, dropped) == (2, 0, 1)
    assert signed_update(4, 3, 100, 0, 0) == (-333, -133, -133)
    assert balance(4, 3, 100, 0, 0) == (-133, 3, 867)
    assert signed_update(7, 3, 100, 0, 0) == (-1000, -700, -700)
    assert balance(1, 0, 70, 93, 163) == (-70, 1, 0)
    assert balance(1, 0, 70, 93, 162) == (-70, 0, 999)
    assert exact_update(F(1), 14, 84, 93) == F(985, 1000)
    return rows


if __name__ == "__main__":
    if not __debug__:
        raise SystemExit("Require assertions")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    data = results()
    stream = io.StringIO()
    writer = csv.DictWriter(stream, fieldnames=data[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(data)
    expected = stream.getvalue().encode()
    file = HERE / "terminal.csv"
    if args.write:
        file.write_bytes(expected)
    assert file.read_bytes() == expected
    print("Rounding: 12 terminal comparisons, 12000 exact residue outcomes and boundary checks passed")
