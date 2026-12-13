"""Finite-horizon extinction vs quantisation. Python 3.10+."""
import argparse
import csv
import hashlib
import io
import math
from pathlib import Path
from random import Random
from statistics import NormalDist
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "src"))
from population.stochastic import Census, Process, project, rounded

REPS = 10000
SCALES = (1, 10, 100, 1000)
H = 8


def wilson(hits):
    p = hits/REPS
    z = NormalDist().inv_cdf(0.975)
    width = z*math.sqrt(p*(1-p)/REPS + z*z/(4*REPS**2))
    return tuple(min(1., max(0., (p + z*z/(2*REPS) + sign*width)/(1+z*z/REPS)))
                 for sign in (-1, 1))


def ensemble(sample, p0, mean, variance):
    hits, total = 0, 0
    for _ in range(REPS):
        n = sample()
        assert n >= 0
        hits += n == 0
        total += n
    assert abs(hits/REPS-p0) <= 6*math.sqrt(p0*(1-p0)/REPS) + 1/REPS
    assert abs(total/REPS-mean) <= 6*math.sqrt(variance/REPS) + 1e-10
    lo, hi = wilson(hits)
    return dict(p0=p0, zero=hits, trials=REPS, low95=lo, high95=hi,
                mean=mean, sampledMean=total/REPS)


def inputs():
    raw = (ROOT / "research/population-resolution/ledger.csv").read_bytes()
    assert hashlib.sha256(raw).hexdigest() == "74e281436901738619ca7ebb6c2dee4d524a60af4cc2ab80216ad29af68da16b"
    samples = []
    for row in csv.DictReader(io.StringIO(raw.decode())):
        if row["scale"] != "1" or row["closing"] != "0" or row["opening"] != "1":
            continue
        assert row["founders"] == "0" and row["loss"] == row["mortality"]
        g, m = int(row["logistic"]), int(row["mortality"])
        assert int(row["carry_in"]) + g - m + 1000 == int(row["carry_out"])
        p = Process(max(g,0)/1000, (m-min(g,0))/1000, 1)
        samples.append((row["scenario"]+row["tick"], 1, p))
    assert {s[0] for s in samples} == {"base64", "iceOff106", "exchangeOff57"}
    return samples + [
        ("pause", 1, Process(0,0,1)),
        ("critical", 1, Process(.1,.1,10)),
        ("sameDrift", 1, Process(.177,.193,1)),
        ("up", 1, Process(.2,.1,5)),
        ("cross", 16, Process(.04,.24,16)),
        ("above", 16, Process(.1,.1,16)),
    ]


def compare():
    methods, scales, times = [], [], []
    for index, (case, n, p) in enumerate(inputs()):
        target, variance, q = p.moments(n)
        seed = 420000 + 100*index
        meta = dict(case=case, count=n, birth=p.birth, death=p.death, horizon=p.duration)
        for steps in (1, 4, 16, 64, 256, 1024):
            mean, prob = p.discrete(n, steps)
            assert abs(prob-q) <= max(1e-12, 4/steps)
            times.append(dict(case=case, steps=steps, mean=mean, p0=prob,
                              errorMean=mean-target, errorP0=prob-q))
        ref = Random(seed)
        stats = ensemble(lambda: p.sample(n,ref), q, target, variance)
        methods.append(dict(**meta, method="CTMC", seed=seed, **stats))
        hybrid = Random(seed+1)
        # When n>H the deterministic leg contributes no variance.
        if n <= H:
            hv = variance
        elif p.death <= p.birth:
            hv = 0
        else:
            t = max(0., p.duration-math.log(n/H)/(p.death-p.birth))
            hv = Process(p.birth, p.death, t).moments(H)[1]
        stats = ensemble(lambda: p.sample(n,hybrid,H), p.hybrid_p0(n,H), target, hv)
        methods.append(dict(**meta, method="hybrid", seed=seed+1, **stats))
        for j,s in enumerate(SCALES):
            lower, up = project(target, s)
            rng = Random(seed+2+j)
            p0 = 0 if lower else 1-up
            rounding = ensemble(lambda: rounded(target,s,rng), p0, target, up*(1-up)/(s*s))
            assert math.isclose((lower+up)/s, target, rel_tol=1e-14)
            # One physical transition is one whole original count, not a grid quantum.
            assert p.moments((n*s)//s)[2] == q
            many_q = p.moments(n*s)[2]
            assert math.isclose(many_q, q**s, rel_tol=1e-12, abs_tol=1e-300)
            scales.append(dict(case=case, scale=s, seed=seed+2+j, meanODE=target,
                               floorUnits=lower/s, remainder=up/s, nearestUnits=round(target*s)/s,
                               p0FixedCount=q, p0IfPhysicalCountScaled=many_q,
                               log10P0IfPhysicalCountScaled=math.log10(q)*s if q else "-inf",
                               **rounding))
    return {"ensemble": methods, "projection": scales, "time": times}


def tests():
    assert Process(0,.1,1).moments(0) == (0.,0.,1.)
    assert Process(.2,0,1).moments(1)[2] == 0
    assert Process(.1,.1,10).moments(1) == (1.,2.,.5)
    assert math.isclose(Process(0,.163,1).moments(1)[2], -math.expm1(-.163))
    assert math.isclose(Process(.1,.1+1e-12,10).moments(1)[2], .5, abs_tol=1e-10)
    assert Process(.3,.3,4).moments(1)[2] > Process(.1,.1,4).moments(1)[2]
    assert Process(0,.2,6).sample(0,Random(2)) == 0
    assert Process(.2,.3,1).discrete(0,64) == (0.,1.)
    assert abs(Process(0,.163,1).discrete(1,64)[1] + math.expm1(-.163)) < 1e-14
    assert Process(.2,.1,1).discrete(1,1)[1] < Process(.2,.1,1).moments(1)[2]
    assert Process(.1,.1,10).discrete(1,1)[1] < .5
    assert Census(0,1).status == "paused" and Census(0,1).resume() == Census(1)
    assert Census().status == "extinct" and Census().resume() == Census()
    residue = Census(residue=.985)
    assert residue.status == "zero_with_residue" and residue.resume() == residue
    assert residue.external(1).active == 1
    for invalid in [lambda: Process(-1,0,1), lambda: Process(1,1,float("nan")),
                    lambda: project(1,0), lambda: Process(1,0,64).sample(1,Random(1)),
                    lambda: Census(-1), lambda: Census(residue=1)]:
        try:
            invalid()
        except ValueError:
            continue
        raise AssertionError("Invalid input accepted")


if __name__ == "__main__":
    if not __debug__:
        raise SystemExit("Require assertions")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    tests()
    for name, rows in compare().items():
        out = io.StringIO()
        writer = csv.DictWriter(out, fieldnames=rows[0], lineterminator="\n")
        writer.writeheader()
        for row in rows:
            writer.writerow({k: format(v, ".11g") if isinstance(v,float) else v for k,v in row.items()})
        file = HERE/(name+".csv")
        if args.write:
            file.write_bytes(out.getvalue().encode())
        assert file.read_bytes() == out.getvalue().encode()
        print(name, len(rows), "rows checked")
