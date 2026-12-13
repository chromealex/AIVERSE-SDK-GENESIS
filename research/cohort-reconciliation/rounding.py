"""Exact fractions isolate arithmetic from removal of the final unit."""
from fractions import Fraction as F
import sys
from replay import inputs, save


def variants(rows,rule):
    # All treatments start immediately AFTER the same reported transfer.
    a=rows[0]
    index=F(1000*a.closing+a.carry_out)
    first_change=first_zero=None
    at_loss=None
    for r in rows[1:]:
        n=index//1000
        ratio=max(-1,F(r.K-n,r.K)) if r.K else -1
        if rule in ("sdk","ratioOnly"):
            ratio=F(int(1000*ratio),1000)
        flow=n*r.growth*ratio
        if rule in ("sdk","productOnly"):
            flow=int(flow)
        index+=flow-n*r.mortality
        assert index>=0
        if rule=="sdk":
            assert index==1000*r.closing+r.carry_out
        if first_change is None and index!=1000*r.closing+r.carry_out:
            first_change=r.tick
        if index<1000 and first_zero is None:
            first_zero=r.tick
        if at_loss is None and not r.closing:
            at_loss=float(index/1000)
    return dict(seed=a.seed,ice=a.ice,rule=rule,first_delta=first_change,
                index_at_sdk_zero=at_loss,first_zero=first_zero,end_index=float(index/1000))


if __name__=="__main__":
    if not __debug__:
        raise SystemExit("Enable assertions")
    out=[variants(rows,rule) for rows in inputs().values()
         for rule in ("sdk","ratioOnly","productOnly","exact")]
    save("rounding",out,"--write" in sys.argv)
